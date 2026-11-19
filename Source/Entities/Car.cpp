#include "Entities/Car.h"
#include "ModulePhysics.h"
#include "raylib.h"

Car::Car(PhysBody* body) : PhysicEntity(body, EntityType::CAR)
{
}

void Car::Update()
{
	ApplyEngine();
	ApplyDrag();
	ApplyBrake();
	ApplySteering();
	Draw();
}

// Push the car forward while accelerating
void Car::ApplyEngine()
{
	if (!input.accelerate || input.brake)
		return;

	b2Body* b = body->body;

	// "Forward" for the car: its local up (the sprite faces up), turned into world coordinates
	b2Vec2 forward = b->GetWorldVector(b2Vec2(0.0f, -1.0f));

	// F = m * a
	b->ApplyForceToCenter(b->GetMass() * CAR_ENGINE_ACCEL * forward, true);
}

// Air and rolling resistance: grows with speed, so the car reaches a top speed by itself
// F = -m * k * v. Balance with the engine (m * a = m * k * v_max) gives k = a / v_max
void Car::ApplyDrag()
{
	b2Body* b = body->body;

	float k = CAR_ENGINE_ACCEL / CAR_TOP_SPEED;
	b->ApplyForceToCenter(-b->GetMass() * k * b->GetLinearVelocity(), true);
}

// Constant force against the motion while braking. It stops the car, it never pushes it backwards
void Car::ApplyBrake()
{
	if (!input.brake)
		return;

	b2Body* b = body->body;
	b2Vec2 velocity = b->GetLinearVelocity();

	// Almost stopped: nothing left to brake (avoids shaking around zero)
	float speed = velocity.Length();
	if (speed < 0.1f)
		return;

	// Direction of the motion, length 1
	b2Vec2 direction = (1.0f / speed) * velocity;

	b->ApplyForceToCenter(-b->GetMass() * CAR_BRAKE_DECEL * direction, true);
}

// The wheels turn the car only while it moves: the faster it goes, the faster it turns
void Car::ApplySteering()
{
	b2Body* b = body->body;

	// Speed along the car's nose (negative when going backwards)
	b2Vec2 forward = b->GetWorldVector(b2Vec2(0.0f, -1.0f));
	float forward_speed = b2Dot(b->GetLinearVelocity(), forward);

	// 0 when stopped, 1 at top speed
	float speed_factor = b2Clamp(forward_speed / CAR_TOP_SPEED, -1.0f, 1.0f);

	// Turn rate we want (positive angle = clockwise on screen = right)
	float target = input.steer * CAR_TURN_RATE * speed_factor;

	// Impulse = inertia * change in angular velocity: reaches the target turn rate now
	b->ApplyAngularImpulse(b->GetInertia() * (target - b->GetAngularVelocity()), true);
}

// Placeholder: a red box rotated like the body (the sprite comes later)
void Car::Draw() const
{
	int x, y;
	body->GetPosition(x, y);

	Rectangle rect = { (float)x, (float)y, CAR_HALF_WIDTH * 2.0f, CAR_HALF_HEIGHT * 2.0f };
	Vector2 origin = { (float)CAR_HALF_WIDTH, (float)CAR_HALF_HEIGHT }; // rotate around the center
	DrawRectanglePro(rect, origin, body->GetRotation() * RAD2DEG, RED);
}