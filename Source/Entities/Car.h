#pragma once

#include "Entities/Entity.h"

#define CAR_HALF_WIDTH  16 
#define CAR_HALF_HEIGHT 32
#define CAR_ENGINE_ACCEL 15.0f
#define CAR_TOP_SPEED 10.0f // m/s (500 px/s): where engine and drag balance
#define CAR_TURN_RATE 3.0f // rad/s at top speed with the wheel fully turned (~170 deg/s)
#define CAR_BRAKE_DECEL 12.0f // m/s^2 lost while braking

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

	CarInput input;
};
