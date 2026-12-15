#include "Entities/Car.h"
#include "ModulePhysics.h"
#include "raylib.h"

CarTuning car_tuning; // the one shared copy (see Car.h)

Car::Car(PhysBody* body, Color _color, float _engine_factor)
	: PhysicEntity(body, EntityType::CAR), color(_color), engine_factor(_engine_factor)
{
	// Continuous collision against other dynamic bodies (rival cars): fast cars never pass through each other
	body->body->SetBullet(true);
}

void Car::Update()
{
	// A drift is locked to the side it started: steering the other way breaks it
    // until the handbrake is released and pressed again
	UpdateDriftSide();
	if (drift_broken)
		input.handbrake = false; // everything below behaves as if there was no handbrake

	// Count how long the brake is held (back to 0 when released)
	brake_time = input.brake ? brake_time + fminf(GetFrameTime(), 0.25f) : 0.0f;

	// Brake lights: braking or drifting (handbrake), then they count down (short taps do not flicker)
	bool lights = input.brake || input.handbrake;
	brake_light = lights ? CAR_BRAKE_LIGHT_HOLD : fmaxf(0.0f, brake_light - fminf(GetFrameTime(), 0.25f));

	UpdateNitro();
	ApplyEngine();
	ApplyDrag();
	ApplyBrake();
	ApplySteering();
	ApplyGrip();
	
	// Drawing only: turn the car further from its motion, so drifts look wider. Smoothed
	float target_slide;
	if (input.handbrake)
	{
		// Drifting: look sideways towards the drift's side, fully from CAR_DRIFT_VISUAL_SPEED up
		// (by the side, not by how much the wheel turns: the AI drifts with small wheel corrections too)
		float speed_factor = fminf(body->body->GetLinearVelocity().Length() / CAR_DRIFT_VISUAL_SPEED, 1.0f);
		target_slide = drift_side * CAR_DRIFT_VISUAL_ANGLE * speed_factor;
	}
	else
		target_slide = -GetDriftAngle() * CAR_DRIFT_VISUAL_EXTRA; // normal driving: only the real slip, a bit wider

	float t = fminf(CAR_DRIFT_VISUAL_SMOOTH * fminf(GetFrameTime(), 0.25f), 1.0f);
	visual_slide += (target_slide - visual_slide) * t;
	
	Draw();
}

// Push the car forward while accelerating
void Car::ApplyEngine()
{
	b2Body* b = body->body;

	// Reverse gear: push backwards (along the tail), gently
	if (IsReversing())
	{
		b2Vec2 back = -b->GetWorldVector(b2Vec2(0.0f, -1.0f));
		b->ApplyForceToCenter(b->GetMass() * CAR_REVERSE_ACCEL * back, true);
		return;
	}
	if (!input.accelerate)
		return;

	// "Forward" for the car: its local up (the sprite faces up), turned into world coordinates
	b2Vec2 push = b->GetWorldVector(b2Vec2(0.0f, -1.0f));

	// Drifting: push along the motion, not along the nose.
	// The nose is turned sideways, so pushing along it would bend the path into a circle
	b2Vec2 velocity = b->GetLinearVelocity();
	if (input.handbrake && velocity.Length() > 0.1f)
		push = (1.0f / velocity.Length()) * velocity;

	// Holding the brake fades the engine out: 1 at first, 0 after CAR_BRAKE_FULL_TIME
	float engine = fmaxf(0.0f, 1.0f - brake_time / CAR_BRAKE_FULL_TIME);

	// Nitro: the engine pushes harder, so the top speed rises by itself (drag stays the same)
	float accel = (CAR_ENGINE_ACCEL + (nitro_on ? NITRO_ACCEL : 0.0f)) * engine_factor;

	// F = m * a
	b->ApplyForceToCenter(engine * b->GetMass() * accel * push, true);
}

// Air and rolling resistance: grows with speed, so the car reaches a top speed by itself
// F = -m * k * v. Balance with the engine (m * a = m * k * v_max) gives k = a / v_max
void Car::ApplyDrag()
{
	b2Body* b = body->body;

	// On the grass the drag grows: the same engine reaches a lower top speed
	float k = CAR_ENGINE_ACCEL / car_tuning.top_speed;
	if (IsOnGrass())
		k *= GRASS_DRAG_MULT;
	b->ApplyForceToCenter(-b->GetMass() * k * b->GetLinearVelocity(), true);
}

// Constant force against the motion while braking. It stops the car, it never pushes it backwards
void Car::ApplyBrake()
{
	// Reverse gear: the brake key drives backwards, it does not brake
	if (IsReversing())
		return;
	// Brake: strong. Handbrake: a little (drifting costs some speed)
	float decel = 0.0f;
	if (input.brake)
		decel = CAR_BRAKE_DECEL;
	else if (input.handbrake)
		decel = CAR_HANDBRAKE_DECEL;

	if (decel == 0.0f)
		return;

	b2Body* b = body->body;
	b2Vec2 velocity = b->GetLinearVelocity();

	// Almost stopped: nothing left to brake (avoids shaking around zero)
	float speed = velocity.Length();
	if (speed < 0.1f)
		return;

	// Direction of the motion, length 1
	b2Vec2 direction = (1.0f / speed) * velocity;

	b->ApplyForceToCenter(-b->GetMass() * decel * direction, true);
}

// The wheels turn the car only while it moves: the faster it goes, the faster it turns
void Car::ApplySteering()
{
	b2Body* b = body->body;

	// Speed along the car's nose (negative when going backwards)
	b2Vec2 forward = b->GetWorldVector(b2Vec2(0.0f, -1.0f));
	float forward_speed = b2Dot(b->GetLinearVelocity(), forward);

	// 0 when stopped, 1 from CAR_FULL_TURN_SPEED up: braking makes the turning circle smaller
	float speed_factor = b2Clamp(forward_speed / CAR_FULL_TURN_SPEED, -1.0f, 1.0f);

	// Stuck against a wall (almost stopped): keep some turning, so the car can point away and drive off
	if (speed_factor >= 0.0f)
		speed_factor = fmaxf(speed_factor, CAR_STUCK_TURN);

	// Turn rate we want (positive angle = clockwise on screen = right)
	float target = input.steer * car_tuning.turn_rate * speed_factor;

	// Drifting: the nose swings into the curve faster
	if (input.handbrake)
		target *= CAR_DRIFT_TURN_BOOST;
	// On the grass the tires bite less: the car turns slower
	if (IsOnGrass())
		target *= GRASS_TURN_MULT;

	// Drift angle: between where the car moves and its nose (or its tail, going backwards)
	b2Vec2 right = b->GetWorldVector(b2Vec2(1.0f, 0.0f));
	float lateral_speed = b2Dot(b->GetLinearVelocity(), right);
	float drift_angle = atan2f(lateral_speed, fabsf(forward_speed));

	// Already sideways enough: don't let the nose turn further that way (countersteer still works).
	// Only going forwards: in reverse there are no drifts
	bool turning_further = (target * drift_angle) < 0.0f;
	if (forward_speed > 0.0f && fabsf(drift_angle) > CAR_DRIFT_MAX_ANGLE && turning_further)
		target = 0.0f;

	// Impulse = inertia * change in angular velocity: reaches the target turn rate now
	b->ApplyAngularImpulse(b->GetInertia() * (target - b->GetAngularVelocity()), true);
}

// The tires stop the car sliding sideways, up to their friction limit (mu * N).
// Within the limit the car follows its nose; beyond it, the car slides
void Car::ApplyGrip()
{
	b2Body* b = body->body;

	// "Right" for the car, in world coordinates
	b2Vec2 right = b->GetWorldVector(b2Vec2(1.0f, 0.0f));

	// Sideways part of the velocity
	float lateral_speed = b2Dot(b->GetLinearVelocity(), right);

	// Impulse that would cancel it completely: change of momentum = m * v
	b2Vec2 impulse = -b->GetMass() * lateral_speed * right;

	// Handbrake: much less grip, the car slides sideways
	float grip = input.handbrake ? car_tuning.drift_grip : car_tuning.grip;
	
	if (IsOnGrass())
		grip *= GRASS_GRIP_MULT;

	// The tires can only give mu * N * dt, with N = m * g (normal force against the floor)
	float max_impulse = grip * b->GetMass() * GRAVITY_Z * fminf(GetFrameTime(), 0.25f);;

	// Too much: give the maximum, the rest slides
	if (impulse.Length() > max_impulse)
		impulse = (max_impulse / impulse.Length()) * impulse;

	b->ApplyLinearImpulseToCenter(impulse, true);
}

// The sprite fitted inside the body's size (keeping its proportions), rotated like the car,
// or a colored box while there is no sprite
void Car::Draw() const
{
	float x, y;
	body->GetPosition(x, y);
	float angle = GetDrawAngle() * RAD2DEG;

	float width = CAR_HALF_WIDTH * 2.0f;
	float height = CAR_HALF_HEIGHT * 2.0f;

	if (sprite.id != 0)
	{
		// Biggest scale that fits both sides: a narrow car is as long as the body, but thinner (not stretched)
		float scale = fminf(width / sprite.width, height / sprite.height);
		width = sprite.width * scale;
		height = sprite.height * scale;

		Rectangle source = { 0.0f, 0.0f, (float)sprite.width, (float)sprite.height }; // the whole image
		Rectangle dest = { x, y, width, height };
		Vector2 origin = { width / 2.0f, height / 2.0f }; // rotate around the center
		DrawTexturePro(sprite, source, dest, origin, angle, WHITE);
	}
	else
	{
		Rectangle dest = { x, y, width, height };
		Vector2 origin = { width / 2.0f, height / 2.0f };
		DrawRectanglePro(dest, origin, angle, color);
	}
}

// Where the car is going: a blend of its velocity and its nose, so it never jumps
float Car::GetHeading() const
{
	b2Body* b = body->body;
	b2Vec2 nose = b->GetWorldVector(b2Vec2(0.0f, -1.0f));
	b2Vec2 velocity = b->GetLinearVelocity();
	float speed = velocity.Length();

	// How much the velocity counts: 0 when slow, 1 from 3 m/s. Going backwards (bounce): 0
	float weight = 0.0f;
	if (speed > 0.01f && b2Dot(velocity, nose) > 0.0f)
		weight = b2Clamp(speed / 3.0f, 0.0f, 1.0f);

	// Mix both directions (vectors, not angles: no jump at 359 -> 0)
	b2Vec2 direction = weight * ((1.0f / fmaxf(speed, 0.01f)) * velocity) + (1.0f - weight) * nose;

	// Angle measured from "up" (0, -1), clockwise on screen
	return atan2f(direction.x, -direction.y) * RAD2DEG;
}

// Angle between where the nose points and where the car moves (radians, 0 = straight)
float Car::GetDriftAngle() const
{
	b2Body* b = body->body;
	b2Vec2 forward = b->GetWorldVector(b2Vec2(0.0f, -1.0f));
	b2Vec2 right = b->GetWorldVector(b2Vec2(1.0f, 0.0f));
	b2Vec2 velocity = b->GetLinearVelocity();

	// Measured from the tail when going backwards: reversing straight is 0, not 180 degrees
	return atan2f(b2Dot(velocity, right), fabsf(b2Dot(velocity, forward)));
}

float Car::GetDrawAngle() const
{
	return body->GetRotation() + visual_slide;
}

// Drifting fills the bar; holding nitro empties it while pushing harder
void Car::UpdateNitro()
{
	float dt = fminf(GetFrameTime(), 0.25f);

	// Charging: only during a real drift (same rule as the tire screech)
	if (IsDrifting())
		nitro = fminf(1.0f, nitro + dt / NITRO_CHARGE_TIME);

	// Nitro on only while held, with charge left and not drifting (handbrake): drifting charges it, it can't spend it
	nitro_on = input.nitro && nitro > 0.0f && !input.handbrake;
	if (nitro_on)
		nitro = fmaxf(0.0f, nitro - dt / NITRO_DURATION);
}

void Car::UpdateDriftSide()
{
	// Handbrake released: forget the drift, the next one can go either way
	if (!input.handbrake)
	{
		drift_side = 0;
		drift_broken = false;
		return;
	}

	// Side of the steering this frame (0 = straight)
	int steer_side = (input.steer > 0.0f) ? 1 : (input.steer < 0.0f) ? -1 : 0;

	// The first side we steer to while drifting is the drift's side
	if (drift_side == 0)
		drift_side = steer_side;

	// Steering to the opposite side: the drift is broken
	else if (steer_side == -drift_side)
		drift_broken = true;
}

void Car::ResetTo(float x, float y, float angle)
{
	b2Body* b = body->body;
	b->SetTransform(b2Vec2(PIXEL_TO_METERS(x), PIXEL_TO_METERS(y)), angle);
	b->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
	b->SetAngularVelocity(0.0f);
	body->SavePrevious(); // teleported: do not draw it sliding from where it was

	input = CarInput();
	progress = RaceProgress();
	nitro = 0.0f;
	nitro_on = false;
	brake_time = 0.0f;
	brake_light = 0.0f;
	visual_slide = 0.0f;
	drift_side = 0;
	drift_broken = false;
}

// A real drift: handbrake, moving, started by steering into it (drift_side) and not broken
// (steering the other way). Letting go of the wheel mid-drift still counts
bool Car::IsDrifting() const
{
	// No handbrake, broken drift (steered the other way), or pressed going straight
	if (!input.handbrake || drift_broken || drift_side == 0)
		return false;

	return body->body->GetLinearVelocity().Length() > 1.0f;
}

void Car::GetDrawAxes(Vector2& forward, Vector2& right) const
{
	float angle = GetDrawAngle();
	forward = { sinf(angle), -cosf(angle) };  // "up" (0, -1) turned by the angle
	right = { cosf(angle), sinf(angle) };     // (1, 0) turned by the angle
}

void Car::GetRearWheels(Vector2& left, Vector2& right) const
{
	Vector2 forward, side;
	GetDrawAxes(forward, side);
	float x, y;
	body->GetPosition(x, y);

	// A bit inside the back corners of the car
	float back = CAR_HALF_HEIGHT - 6.0f;
	float across = CAR_HALF_WIDTH - 3.0f;
	Vector2 rear = { x - forward.x * back, y - forward.y * back };
	left = { rear.x - side.x * across, rear.y - side.y * across };
	right = { rear.x + side.x * across, rear.y + side.y * across };
}

float Car::GetForwardSpeed() const
{
	b2Body* b = body->body;
	return b2Dot(b->GetLinearVelocity(), b->GetWorldVector(b2Vec2(0.0f, -1.0f)));
}

bool Car::IsReversing() const
{
	return input.brake && GetForwardSpeed() < CAR_REVERSE_START;
}