#pragma once

#include "raylib.h"

class Track;

// What the mouse edits
enum class EditorMode
{
	WAYPOINTS, // centerline of the road (closed loop)
	BARRIERS   // guardrails (open lines, several)
};

// Debug tool (F2): place the track waypoints and barriers with the mouse and save them.
// While it is on, the game is paused and the camera moves freely
class TrackEditor
{
public:
	void Init(Track* track, const char* waypoints_path, const char* barriers_path);

	// Reads the input and moves the camera. Call it every frame
	void Update(Camera2D& camera);

	void DrawWorld() const;   // waypoints and barriers over the map (inside the camera)
	void DrawScreen() const;  // help text (fixed on screen)

	bool IsActive() const { return active; }

private:
	void EditWaypoints(Vector2 mouse);
	void EditBarriers(Vector2 mouse);

	Track* track = nullptr;
	const char* waypoints_path = nullptr;
	const char* barriers_path = nullptr;

	bool active = false;
	EditorMode mode = EditorMode::WAYPOINTS;
	bool drawing_barrier = false; // true: clicks add points to the last barrier
	float saved_zoom = 1.0f;      // camera zoom before opening the editor, restored when closing it
};