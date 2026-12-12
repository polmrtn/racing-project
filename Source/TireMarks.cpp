#include "TireMarks.h"
#include "Entities/Car.h"
#include "ModulePhysics.h"
#include <math.h>

TireMarks::TireMarks() : marks(MARK_MAX)
{
}

void TireMarks::Clear()
{
	for (Mark& mark : marks)
		mark.age = MARK_LIFETIME;
	for (Trail& trail : trails)
		trail.drifting = false;
	next = 0;
}

void TireMarks::Update(const std::vector<Car*>& cars)
{
	float dt = fminf(GetFrameTime(), 0.25f);

	// Older every frame (dead ones stay at the lifetime: invisible until reused)
	for (Mark& mark : marks)
		mark.age = fminf(mark.age + dt, MARK_LIFETIME);

	if (trails.size() != cars.size())
		trails.resize(cars.size());

	for (size_t i = 0; i < cars.size(); ++i)
	{
		const Car& car = *cars[i];
		Trail& trail = trails[i];

		// Rear wheels, as drawn
		Vector2 left, right_wheel;
		car.GetRearWheels(left, right_wheel);

		if (!car.IsDrifting())
		{
			trail.drifting = false;
			continue;
		}

		// Drift just started: the marks begin here
		if (!trail.drifting)
		{
			trail.left = left;
			trail.right = right_wheel;
			trail.drifting = true;
			continue;
		}

		// Moved enough: a piece of mark under each wheel, from where it was to where it is
		float dx = left.x - trail.left.x, dy = left.y - trail.left.y;
		if (dx * dx + dy * dy >= MARK_STEP * MARK_STEP)
		{
			Add(trail.left, left);
			Add(trail.right, right_wheel);
			trail.left = left;
			trail.right = right_wheel;
		}
	}
}

// Into the oldest slot: when the buffer is full the oldest mark disappears
void TireMarks::Add(Vector2 from, Vector2 to)
{
	marks[next].from = from;
	marks[next].to = to;
	marks[next].age = 0.0f;
	next = (next + 1) % MARK_MAX;
}

void TireMarks::Draw() const
{
	for (const Mark& mark : marks)
	{
		if (mark.age >= MARK_LIFETIME)
			continue;

		// Fades from MARK_ALPHA (new) to 0 (gone)
		float life = 1.0f - mark.age / MARK_LIFETIME;
		Color color = { 10, 10, 10, (unsigned char)(MARK_ALPHA * life) };
		DrawLineEx(mark.from, mark.to, MARK_WIDTH, color);
	}
}