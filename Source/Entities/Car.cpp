#include "Entities/Car.h"
#include "ModulePhysics.h"
#include "raylib.h"

Car::Car(PhysBody* body) : PhysicEntity(body, EntityType::CAR)
{
}

void Car::Update()
{
	ApplyEngine();
	Draw();
}

// Push the car forward while accelerating
void Car::ApplyEngine()
{
	if (!input.accelerate)
		return;

	b2Body* b = body->body;

	// "Forward" for the car: its local up (the sprite faces up), turned into world coordinates
	b2Vec2 forward = b->GetWorldVector(b2Vec2(0.0f, -1.0f));

	// F = m * a
	b->ApplyForceToCenter(b->GetMass() * CAR_ENGINE_ACCEL * forward, true);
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