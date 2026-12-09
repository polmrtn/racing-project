#pragma once

#include "raylib.h"
#include <vector>

// The circuit: its image and its waypoints (centerline of the road, in race order).
// Walls, grass, AI and finish line will be built from the waypoints
class Track
{
public:
	// Loads the image and the waypoints file (missing file = no waypoints yet, not an error)
	void Load(const char* image_path, const char* waypoints_path);
	void Unload();

	void Draw() const;

	// Writes the waypoints to a file, one "x y" per line
	bool SaveWaypoints(const char* path) const;

	// Points, numbers and the lines between them (closed loop). For the editor and debug
	void DrawWaypoints() const;
public:
	std::vector<Vector2> waypoints; // world pixels; the first one is the start/finish line

private:
	Texture2D texture = { 0 };
};