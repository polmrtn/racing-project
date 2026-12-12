#pragma once

#include "raylib.h"
#include <vector>

class Car;

#define SMOKE_MAX        600     // particles alive at once (the oldest is reused when full)
#define SMOKE_RATE       40.0f   // particles per second from each rear wheel while drifting
#define SMOKE_LIFE       0.8f    // s a particle lasts
#define SMOKE_SIZE_START 4.0f    // px radius when born
#define SMOKE_SIZE_END   18.0f   // px radius when it disappears (smoke spreads)
#define SMOKE_ALPHA      110     // how thick a new particle is (0..255)
#define SMOKE_SPREAD     25.0f   // px/s of random push in any direction
#define SMOKE_CARRY      0.3f    // part of the car's speed a particle keeps (it is dragged along a bit)
#define SMOKE_DRAG       2.0f    // how fast particles slow down

// Drift smoke: small gray circles from the rear wheels that grow, slow down and fade out
class Smoke
{
public:
	Smoke();

	void Update(const std::vector<Car*>& cars); // not called while paused
	void Draw() const;
	void Clear();

private:
	struct Particle
	{
		Vector2 position, velocity;  // px, px/s
		float age = SMOKE_LIFE;      // born old = invisible (empty slot)
	};

	void Emit(Vector2 position, Vector2 velocity);

	std::vector<Particle> particles; // ring buffer, SMOKE_MAX long
	int next = 0;
	std::vector<float> to_emit;      // per car: particles owed (fractions add up between frames)
};