#pragma once

#include "raylib.h"
#include <vector>

class Car;

#define MARK_MAX       2000    // marks kept at once (the oldest is reused when full)
#define MARK_LIFETIME  4.0f    // s until a mark is gone
#define MARK_STEP      6.0f    // px a wheel moves before a new piece of mark is added
#define MARK_WIDTH     3.0f    // px
#define MARK_ALPHA     160     // how dark a fresh mark is (0..255)

// Skid marks left on the road by the rear wheels while drifting. They fade out over time
class TireMarks
{
public:
	TireMarks();

	// Ages the marks and adds new ones under the cars that drift. Not called while paused
	void Update(const std::vector<Car*>& cars);
	// Over the road, under the cars
	void Draw() const;
	// New race: no marks
	void Clear();

private:
	struct Mark
	{
		Vector2 from, to;
		float age = MARK_LIFETIME; // born old = invisible (empty slot)
	};

	// Where a car's rear wheels were when it last left a mark
	struct Trail
	{
		Vector2 left, right;
		bool drifting = false;
	};

	void Add(Vector2 from, Vector2 to);

	std::vector<Mark> marks;   // ring buffer, MARK_MAX long
	int next = 0;              // slot the next mark goes in
	std::vector<Trail> trails; // one per car, same order as "cars"
};