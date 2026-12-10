#pragma once

#include "raylib.h"
#include <vector>

#define ROAD_WIDTH 130.0f // px of asphalt: the art team keeps this width on every track

// The circuit: its image and its waypoints (centerline of the road, in race order).
// Walls, grass, AI and finish line will be built from the waypoints
class Track
{
public:
	// Loads the image, the waypoints and the barriers (missing files = none yet, not an error)
	void Load(const char* image_path, const char* waypoints_path, const char* barriers_path);
	void Unload();

	void Draw() const;

	// Writes the waypoints to a file, one "x y" per line
	bool SaveWaypoints(const char* path) const;

	// Points, numbers and the lines between them (closed loop). For the editor and debug
	void DrawWaypoints() const;

	// One barrier per line: point count, then "x y" for each point
	bool SaveBarriers(const char* path) const;

	void DrawBarriers() const;

	float GetWidth() const { return (float)texture.width; }
	float GetHeight() const { return (float)texture.height; }

public:
	std::vector<Vector2> waypoints; // world pixels; the first one is the start/finish line
	std::vector<std::vector<Vector2>> barriers; // each barrier is an open line of points (guardrails)
	std::vector<Vector2> BuildLane(float offset) const; // The center line moved sideways "offset" px (+ right, - left of the driving direction)
private:
	Texture2D texture = { 0 };
};