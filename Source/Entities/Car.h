#pragma once

#include "Entities/Entity.h"

#define CAR_HALF_WIDTH  12 
#define CAR_HALF_HEIGHT 20
#define CAR_ENGINE_ACCEL 12.0f
#define CAR_TOP_SPEED 5.0f // m/s (500 px/s): where engine and drag balance
#define CAR_TURN_RATE 1.5f // rad/s at top speed with the wheel fully turned (~170 deg/s)
#define CAR_BRAKE_DECEL 6.0f // m/s^2 against the motion while braking (the engine keeps pushing: the car slows down, it does not stop)
#define CAR_BRAKE_FULL_TIME 1.0f // seconds holding the brake until the engine is fully cut (then the car stops)
#define CAR_GRIP 2.0f // friction coefficient of the tires sideways: max sideways accel = grip * g
#define CAR_DRIFT_GRIP 0.8f        // sideways grip with the handbrake: the car slides
#define CAR_DRIFT_TURN_BOOST 1.8f  // the nose turns faster while drifting
#define CAR_HANDBRAKE_DECEL 3.0f   // m/s^2 lost while drifting (much less than braking)
#define CAR_DRIFT_MAX_ANGLE (35.0f * DEG2RAD) // max angle between the nose and the motion
#define NITRO_ACCEL 6.0f                        // m/s^2 extra from the engine while the nitro is on
#define NITRO_CHARGE_TIME 3.0f                  // seconds of drifting to fill the bar
#define NITRO_DURATION 2.0f                     // seconds a full bar lasts
#define NITRO_MIN_DRIFT_ANGLE (10.0f * DEG2RAD) // drifting less than this does not charge
#define NITRO_KEEP_DRIFT_ANGLE (3.0f * DEG2RAD) // once charging, keeps charging down to this angle

struct CarInput
{
	bool accelerate = false;
	bool brake = false;
	float steer = 0.0f; // -1 left, 0 straight, 1 right
	bool handbrake = false;
	bool nitro = false;
};

class Car : public PhysicEntity
{
public:
	Car(PhysBody* body);

	void Update() override;
	void SetInput(const CarInput& new_input) { input = new_input; }

	// Direction the car travels, in degrees (0 = up, clockwise). For the camera
	float GetHeading() const;
	// Nitro bar from 0 (empty) to 1 (full). For the HUD
	float GetNitro() const { return nitro; }
	bool IsNitroOn() const { return nitro_on; }

private:
	void Draw() const;
	void ApplyEngine();
	void ApplyDrag();
	void ApplySteering();
	void ApplyBrake();
	void ApplyGrip();
	void UpdateNitro();

	// Angle between the nose and the motion, in radians (0 = going straight)
	float GetDriftAngle() const;

	CarInput input;
	float brake_time = 0.0f; // seconds the brake has been held
	float nitro = 0.0f;     // bar, 0..1
	bool nitro_on = false;  // pushing with nitro this frame
	bool drift_charging = false; // a drift started (> MIN angle) and is still going (> KEEP angle)
};
