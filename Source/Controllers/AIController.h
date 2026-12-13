#pragma once

#include "raylib.h"
#include "Entities/Car.h"
#include <vector>

#define AI_STUCK_SPEED  0.3f   // m/s: slower than this...
#define AI_STUCK_TIME   1.0f   // ...for this long = stuck (against a wall or another car)
#define AI_REVERSE_TIME 1.0f   // s backing up to get free
#define AI_LANE_WIDTH 25.0f  // px between lanes: the lanes are -25, 0 and +25 from the center

// Drives a car along the waypoints: follows a point a bit ahead on the road (moved sideways to its lane),
// drifts into sharp curves, brakes in time, uses the nitro on straights and changes lane to overtake.
// It remembers its drift, steering, nitro and lane between frames: one AIController per rival
class AIController
{
public:
	// preferred_lane: px from the center line where this rival likes to drive (+ right, - left)
	AIController(float preferred_lane = 0.0f) : preferred_lane(preferred_lane), lane(preferred_lane), target_lane(preferred_lane) {}

	// cars: every car in the race (this one included, it is skipped)
	CarInput GetInput(const Car& car, const std::vector<Vector2>& waypoints, const std::vector<Car*>& cars);

private:
	// Index of the waypoint closest to the car (searched around its progress)
	int Nearest(Vector2 position, int next, const std::vector<Vector2>& waypoints) const;

	// Point "AI_AIM_DISTANCE" px ahead on the center line, moved "offset" px sideways (to the lane)
	Vector2 AimPoint(Vector2 position, int near, float offset, const std::vector<Vector2>& waypoints) const;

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

	// Picks the lane to drive on (overtaking) and moves "lane" towards it
	void UpdateLane(const std::vector<Vector2>& others);

	// No car in this lane from "behind" px back to AI_PASS_LOOK px ahead
	bool LaneFree(float lane_offset, float behind, const std::vector<Vector2>& others) const;

	int drift_side = 0;          // current drift: -1 left, 1 right, 0 not drifting
	float steer = 0.0f;          // smoothed steering wheel, -1..1
	bool nitro_on = false;       // remembers if it is using the nitro (so it holds it through the straight)
	float stuck_time = 0.0f;    // s going slower than AI_STUCK_SPEED
	float reverse_time = 0.0f;  // s of reverse left (> 0: backing up to get unstuck)
	float preferred_lane = 0.0f; // px from the center where it likes to drive
	float lane = 0.0f;           // px from the center where it drives now (moves smoothly)
	float target_lane = 0.0f;    // px from the center where it wants to go
};