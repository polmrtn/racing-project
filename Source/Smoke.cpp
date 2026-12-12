#include "Smoke.h"
#include "Entities/Car.h"
#include "ModulePhysics.h"
#include <math.h>

Smoke::Smoke() : particles(SMOKE_MAX)
{
}

void Smoke::Clear()
{
	for (Particle& p : particles)
		p.age = SMOKE_LIFE;
	for (float& owed : to_emit)
		owed = 0.0f;
	next = 0;
}

// Random number between -1 and 1
static float RandomSigned()
{
	return GetRandomValue(-1000, 1000) / 1000.0f;
}

void Smoke::Update(const std::vector<Car*>& cars)
{
	float dt = fminf(GetFrameTime(), 0.25f);

	// Move, slow down and age the living particles
	for (Particle& p : particles)
	{
		if (p.age >= SMOKE_LIFE)
			continue;
		p.position.x += p.velocity.x * dt;
		p.position.y += p.velocity.y * dt;
		float slow = fmaxf(0.0f, 1.0f - SMOKE_DRAG * dt);
		p.velocity.x *= slow;
		p.velocity.y *= slow;
		p.age += dt;
	}

	if (to_emit.size() != cars.size())
		to_emit.resize(cars.size(), 0.0f);

	for (size_t i = 0; i < cars.size(); ++i)
	{
		const Car& car = *cars[i];
		if (!car.IsDrifting())
		{
			to_emit[i] = 0.0f;
			continue;
		}

		// The car's speed in px/s: the smoke is dragged along a bit
		b2Vec2 v = car.body->body->GetLinearVelocity();
		Vector2 carry = { v.x * PIXELS_PER_METER * SMOKE_CARRY, v.y * PIXELS_PER_METER * SMOKE_CARRY };

		Vector2 left, right;
		car.GetRearWheels(left, right);

		// SMOKE_RATE per second, whatever the FPS: the fractions are kept for the next frame
		to_emit[i] += SMOKE_RATE * dt;
		while (to_emit[i] >= 1.0f)
		{
			Emit(left, { carry.x + RandomSigned() * SMOKE_SPREAD, carry.y + RandomSigned() * SMOKE_SPREAD });
			Emit(right, { carry.x + RandomSigned() * SMOKE_SPREAD, carry.y + RandomSigned() * SMOKE_SPREAD });
			to_emit[i] -= 1.0f;
		}
	}
}

// Into the oldest slot
void Smoke::Emit(Vector2 position, Vector2 velocity)
{
	particles[next].position = position;
	particles[next].velocity = velocity;
	particles[next].age = 0.0f;
	next = (next + 1) % SMOKE_MAX;
}

void Smoke::Draw() const
{
	for (const Particle& p : particles)
	{
		if (p.age >= SMOKE_LIFE)
			continue;

		// 0 when born, 1 when gone: bigger and more transparent as it gets older
		float t = p.age / SMOKE_LIFE;
		float radius = SMOKE_SIZE_START + (SMOKE_SIZE_END - SMOKE_SIZE_START) * t;
		Color color = { 200, 200, 200, (unsigned char)(SMOKE_ALPHA * (1.0f - t)) };
		DrawCircleV(p.position, radius, color);
	}
}