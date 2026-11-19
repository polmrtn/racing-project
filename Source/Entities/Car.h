#pragma once

#include "Entities/Entity.h"

#define CAR_HALF_WIDTH  16 
#define CAR_HALF_HEIGHT 32
#define CAR_ENGINE_ACCEL 15.0f
#define CAR_TOP_SPEED 10.0f // m/s (500 px/s): where engine and drag balance
#define CAR_TURN_RATE 3.0f // rad/s at top speed with the wheel fully turned (~170 deg/s)
#define CAR_BRAKE_DECEL 12.0f // m/s^2 lost while braking
#define CAR_GRIP 2.0f // friction coefficient of the tires sideways: max sideways accel = grip * g
#define CAR_DRIFT_GRIP 0.4f        // sideways grip with the handbrake: the car slides
#define CAR_DRIFT_TURN_BOOST 1.0f  // the nose turns faster while drifting
#define CAR_HANDBRAKE_DECEL 3.0f   // m/s^2 lost while drifting (much less than braking)
#define CAR_DRIFT_MAX_ANGLE (35.0f * DEG2RAD) // max angle between the nose and the motion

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

private:
	void Draw() const;
	void ApplyEngine();
	void ApplyDrag();
	void ApplySteering();
	void ApplyBrake();
	void ApplyGrip();

	CarInput input;
};
