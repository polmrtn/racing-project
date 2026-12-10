#pragma once

#include "raylib.h"
#include "Entities/Car.h"
#include <vector>

// Drives a car along the waypoints: follows a point a bit ahead on the road, drifts into
// sharp curves and brakes in time to take each curve at a speed it can handle.
// Everything is measured in distance along the road, so it works with few or many waypoints.
// It remembers its drift and its steering between frames: one AIController per rival
class AIController
{
public:
	CarInput GetInput(const Car& car, const std::vector<Vector2>& waypoints);

private:
	// Index of the waypoint closest to the car (searched around its progress)
	int Nearest(Vector2 position, int next, const std::vector<Vector2>& waypoints) const;

	// Point on the road's centerline, "AI_AIM_DISTANCE" px ahead of where the car is (between waypoints if needed)
	Vector2 AimPoint(Vector2 position, int near, const std::vector<Vector2>& waypoints) const;

	// -1..1: the wheel needed to drive on the arc that passes through the aim point (pure pursuit)
	float Steer(Vector2 position, Vector2 forward, Vector2 target, float speed) const;

	// How much the road turns along "length" px from waypoint "start" (radians, signed: + right, - left)
	float TurnAlong(int start, float length, const std::vector<Vector2>& waypoints) const;

	// Starts, keeps, ends or switches the drift (hysteresis + S-bend check). Returns true while drifting
	bool UpdateDrift(float turn_ahead, float turn_near);

	// True if we go too fast to slow down in time for some curve in the next stretch
	bool ShouldBrake(Vector2 position, float speed, bool drifting, int start, const std::vector<Vector2>& waypoints) const;

	// Fastest speed (m/s) on a curve of this radius (m) without leaving the road
	float CurveSpeed(float radius) const;

	// Nitro on long straights: starts with enough charge, holds until the straight or the bar ends
	bool UseNitro(const Car& car, int near, bool braking, bool drifting, const std::vector<Vector2>& waypoints);

	int drift_side = 0;  // current drift: -1 left, 1 right, 0 not drifting
	float steer = 0.0f;  // smoothed steering wheel, -1..1
	bool nitro_on = false;  // remembers if it is using the nitro (so it holds it through the straight)
};