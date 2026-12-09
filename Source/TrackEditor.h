#pragma once

#include "raylib.h"

class Track;

// Debug tool (F2): place the track waypoints with the mouse and save them.
// While it is on, the game is paused and the camera moves freely
class TrackEditor
{
public:
	void Init(Track* track, const char* save_path);

	// Reads the input and moves the camera. Call it every frame
	void Update(Camera2D& camera);

	void DrawWorld() const;   // waypoints over the map (inside the camera)
	void DrawScreen() const;  // help text (fixed on screen)

	bool IsActive() const { return active; }

private:
	Track* track = nullptr;
	const char* save_path = nullptr;
	bool active = false;
	float saved_zoom = 1.0f; // camera zoom before opening the editor, restored when closing it
};