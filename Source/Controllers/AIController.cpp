#include "Controllers/AIController.h"
#include "ModulePhysics.h"
#include "Race.h"

#define AI_AIM_DISTANCE     70.0f             // px along the road: the AI steers towards the centerline this far ahead
#define AI_BRAKE_DECEL      5.0f              // m/s^2 the AI counts on when planning a stop (less than the real brake: safety margin)
#define AI_BRAKE_LOOKAHEAD  450.0f            // px of road checked for curves to brake for
#define AI_CURVE_WINDOW     100.0f            // px of road used to measure how tight a curve is
#define AI_CORNER_MARGIN    0.85f              // takes curves at 85% of the max speed it computes
#define AI_DRIFT_ENTER      (70.0f * DEG2RAD) // the road turns more than this ahead = start drifting
#define AI_DRIFT_EXIT       (10.0f * DEG2RAD) // less than this left of the curve = stop drifting
#define AI_DRIFT_LOOKAHEAD  250.0f            // px of road ahead checked to decide the drift
#define AI_DRIFT_FLIP       (10.0f * DEG2RAD) // the road right in front bends this much the other way = S-bend, release
#define AI_STEER_SMOOTH     15.0f              // how fast the AI turns its wheel (lower = softer)
#define AI_DRIFT_SPEED_BONUS 1.15f // drifting: takes the curve 15% faster (brakes less)
#define AI_COUNTERSTEER      0.3f  // drifting and needing more than this to the other side: let go of the drift
#define AI_DRIFT_MIN_STEER   0.15f // drifting: the wheel is always at least this much into the drift (the car locks its side on it)
#define AI_NITRO_LOOKAHEAD  400.0f            // px of road ahead that must be almost straight to use the nitro
#define AI_NITRO_MAX_TURN   (15.0f * DEG2RAD) // "almost straight": the road turns less than this in that stretch
#define AI_NITRO_MIN_CHARGE 0.5f              // only starts with at least half a bar (no tiny bursts)

// ---- Small vector helpers ----

// Signed angle from vector "from" to vector "to", radians. Positive = "to" is clockwise (to the right on screen)
static float SignedAngle(Vector2 from, Vector2 to)
{
	float cross = from.x * to.y - from.y * to.x;
	float dot = from.x * to.x + from.y * to.y;
	return atan2f(cross, dot);
}

static float Length(Vector2 v)
{
	return sqrtf(v.x * v.x + v.y * v.y);
}

static Vector2 Sub(Vector2 a, Vector2 b)
{
	return { a.x - b.x, a.y - b.y };
}

// ---- AIController ----

CarInput AIController::GetInput(const Car& car, const std::vector<Vector2>& waypoints)
{
	CarInput input;
	input.accelerate = true;

	if (waypoints.size() < 3)
		return input;

	// What the AI looks at: where the car is, where its nose points, how fast it goes (m/s)
	int x, y;
	car.body->GetPosition(x, y);
	Vector2 position = { (float)x, (float)y };
	b2Vec2 nose = car.body->body->GetWorldVector(b2Vec2(0.0f, -1.0f));
	Vector2 forward = { nose.x, nose.y };
	float speed = car.body->body->GetLinearVelocity().Length();

	// Where the car is on the road (the progress "next" is already 100 px ahead: too far to plan from)
	int near = Nearest(position, car.progress.next_waypoint, waypoints);

	// Drift: the long look decides if a curve is worth a drift, the short one sees S-bends
	float turn_ahead = TurnAlong(near, AI_DRIFT_LOOKAHEAD, waypoints);
	float turn_near = TurnAlong(near, AI_CURVE_WINDOW, waypoints);
	input.handbrake = UpdateDrift(turn_ahead, turn_near);

	// Steering towards a point a bit ahead on the road
	float wanted = Steer(position, forward, AimPoint(position, near, waypoints), speed);

	// Drifting and the road asks to turn the other way:
	// a lot -> let go of the drift; a little -> keep the wheel straight (turning back would break the drift)
	if (drift_side != 0 && wanted * drift_side < -AI_COUNTERSTEER)
	{
		drift_side = 0;
		input.handbrake = false;
	}
	else if (drift_side != 0 && wanted * drift_side < 0.0f)
		wanted = 0.0f;

	// Smooth wheel: moves towards the wanted value a bit each frame, like a person
	float t = fminf(AI_STEER_SMOOTH * fminf(GetFrameTime(), 0.25f), 1.0f);
	steer += (wanted - steer) * t;
	input.steer = steer;

	// The car takes the drift's side from the wheel on its first frame, and breaks the drift if the wheel
	// goes the other way. The smoothed wheel may still point the old way: send at least a bit into the drift
	if (drift_side != 0 && input.steer * drift_side < AI_DRIFT_MIN_STEER)
		input.steer = drift_side * AI_DRIFT_MIN_STEER;

	input.brake = ShouldBrake(position, speed, input.handbrake, near, waypoints);
	input.nitro = UseNitro(car, near, input.brake, input.handbrake, waypoints);

	return input;
}

// Closest waypoint to the car, searched around its progress (both ways: if the car left the road,
// the closest one may be ahead of its progress)
int AIController::Nearest(Vector2 position, int next, const std::vector<Vector2>& waypoints) const
{
	int count = (int)waypoints.size();
	int best = next;
	float best_distance = Length(Sub(waypoints[next], position));

	for (int k = -10; k <= 10; ++k)
	{
		int i = (next + k + count) % count; // around the progress, wrapping around the loop
		float distance = Length(Sub(waypoints[i], position));
		if (distance < best_distance)
		{
			best = i;
			best_distance = distance;
		}
	}
	return best;
}

// 1. Projects the car on the centerline (the closest point of the segment it is on)
// 2. Walks AI_AIM_DISTANCE px forward along the centerline from there
Vector2 AIController::AimPoint(Vector2 position, int near, const std::vector<Vector2>& waypoints) const
{
	int count = (int)waypoints.size();

	// The car is on the segment before or after its nearest waypoint: keep the closest projection
	int start = near;
	Vector2 projection = waypoints[near];
	float best = 1e9f;
	for (int s = -1; s <= 0; ++s)
	{
		int i = (near + s + count) % count;
		Vector2 a = waypoints[i];
		Vector2 b = waypoints[(i + 1) % count];
		Vector2 ab = Sub(b, a);
		Vector2 ap = Sub(position, a);

		// How far along a->b the car is (0 = at a, 1 = at b), clamped to the segment
		float len2 = fmaxf(ab.x * ab.x + ab.y * ab.y, 1.0f);
		float t = fmaxf(0.0f, fminf(1.0f, (ap.x * ab.x + ap.y * ab.y) / len2));
		Vector2 p = { a.x + ab.x * t, a.y + ab.y * t };

		float d = Length(Sub(position, p));
		if (d < best)
		{
			best = d;
			start = i;
			projection = p;
		}
	}

	// Walk forward along the centerline
	float left = AI_AIM_DISTANCE;
	Vector2 current = projection;
	for (int k = 1; k <= count; ++k)
	{
		Vector2 next_point = waypoints[(start + k) % count];
		Vector2 step = Sub(next_point, current);
		float step_length = Length(step);

		if (step_length >= left)
			return { current.x + step.x * (left / step_length), current.y + step.y * (left / step_length) };

		left -= step_length;
		current = next_point;
	}
	return current;
}

// Pure pursuit: the arc from the car through the aim point has curvature k = 2 sin(a) / L
// (a = angle of the point off the nose, L = its distance). Driving it at speed v needs a turn
// rate w = v * k. The wheel at full lock gives CAR_TURN_RATE (less when slow), so wheel = w / that
float AIController::Steer(Vector2 position, Vector2 forward, Vector2 target, float speed) const
{
	Vector2 to_target = Sub(target, position);
	float angle = SignedAngle(forward, to_target);
	float distance = PIXEL_TO_METERS(fmaxf(Length(to_target), 1.0f));

	float curvature = 2.0f * sinf(angle) / distance;  // 1/m, signed
	float wanted_turn = speed * curvature;           // rad/s the arc asks for

	// What the wheel gives at full lock at this speed (same rule as Car::ApplySteering)
	float full_lock = CAR_TURN_RATE * fmaxf(fminf(speed / CAR_FULL_TURN_SPEED, 1.0f), CAR_STUCK_TURN);

	return fmaxf(-1.0f, fminf(1.0f, wanted_turn / full_lock));
}

// Walks the road from "start", adding how much it turns at each waypoint, until "length" px
float AIController::TurnAlong(int start, float length, const std::vector<Vector2>& waypoints) const
{
	int count = (int)waypoints.size();
	float turn = 0.0f;
	float distance = 0.0f;

	for (int k = 0; k < count; ++k)
	{
		Vector2 a = waypoints[(start + k) % count];
		Vector2 b = waypoints[(start + k + 1) % count];
		Vector2 c = waypoints[(start + k + 2) % count];

		distance += Length(Sub(b, a));
		if (distance > length)
			break;

		turn += SignedAngle(Sub(b, a), Sub(c, b));
	}

	return turn;
}

// Hysteresis: a drift starts above ENTER and lasts until the curve left is below EXIT.
// S-bends: when the road right in front turns the other way, release (and do not start a drift against it)
bool AIController::UpdateDrift(float turn_ahead, float turn_near)
{
	// Side of a sharp curve ahead (0 = no sharp curve)
	int sharp_side = 0;
	if (turn_ahead > AI_DRIFT_ENTER) sharp_side = 1;
	if (turn_ahead < -AI_DRIFT_ENTER) sharp_side = -1;

	if (drift_side == 0)
	{
		if (sharp_side * turn_near >= 0.0f)
			drift_side = sharp_side;            // start only if the road in front agrees
	}
	else if (sharp_side == -drift_side)
		drift_side = 0;                         // sharp curve to the other side ahead
	else if (turn_near * drift_side < -AI_DRIFT_FLIP)
		drift_side = 0;                         // the road in front already bends the other way
	else if (turn_ahead * drift_side < AI_DRIFT_EXIT)
		drift_side = 0;                         // the curve is over

	return drift_side != 0;
}

// Walks the road ahead. At each waypoint, how tight the road is there (radius = length / turn
// over a short window) gives the speed for that spot. Brake if we could not slow down to it in time
// (constant deceleration: v_now^2 = v_curve^2 + 2 a d)
bool AIController::ShouldBrake(Vector2 position, float speed, bool drifting, int start, const std::vector<Vector2>& waypoints) const
{
	int count = (int)waypoints.size();
	float distance = Length(Sub(waypoints[start], position)); // px from the car to the waypoint being checked

	for (int k = 0; k < count && distance < AI_BRAKE_LOOKAHEAD; ++k)
	{
		int i = (start + k) % count;

		// How tight the road is here: turn over a short stretch -> radius = length / angle
		float turn = fmaxf(fabsf(TurnAlong(i, AI_CURVE_WINDOW, waypoints)), 0.05f);
		float radius = PIXEL_TO_METERS(AI_CURVE_WINDOW) / turn;

		float curve_speed = CurveSpeed(radius);

		// Drifting: the curve can be taken a bit faster, so brake a bit less
		if (drifting)
			curve_speed *= AI_DRIFT_SPEED_BONUS;

		float max_speed_now = sqrtf(curve_speed * curve_speed + 2.0f * AI_BRAKE_DECEL * PIXEL_TO_METERS(distance));

		if (speed > max_speed_now)
			return true;

		distance += Length(Sub(waypoints[(i + 1) % count], waypoints[i]));
	}

	return false;
}

// The centripetal accel v^2 / R cannot be more than the tires give (mu * g): v = sqrt(mu * g * R).
// The wheel also limits it: v = turn_rate * R. The lowest limit wins.
// Planned with normal grip; while drifting, ShouldBrake adds AI_DRIFT_SPEED_BONUS on top
float AIController::CurveSpeed(float radius) const
{
	float speed = fminf(CAR_TURN_RATE * radius, sqrtf(CAR_GRIP * GRAVITY_Z * radius));
	return speed * AI_CORNER_MARGIN;
}

bool AIController::UseNitro(const Car& car, int near, bool braking, bool drifting, const std::vector<Vector2>& waypoints)
{
	// A straight: the road ahead barely turns
	bool straight = fabsf(TurnAlong(near, AI_NITRO_LOOKAHEAD, waypoints)) < AI_NITRO_MAX_TURN;
	bool can_use = straight && !braking && !drifting && car.GetNitro() > 0.0f;

	if (!can_use)
		nitro_on = false;                                    // straight over, braking, drifting or empty
	else if (!nitro_on && car.GetNitro() >= AI_NITRO_MIN_CHARGE)
		nitro_on = true;                                     // start: only with enough charge

	return nitro_on;
}