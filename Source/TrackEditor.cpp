#include "TrackEditor.h"
#include "Track.h"
#include "Globals.h"

#define EDITOR_PAN_SPEED 1200.0f // screen pixels per second when moving the camera

void TrackEditor::Init(Track* _track, const char* _waypoints_path, const char* _barriers_path)
{
	track = _track;
	waypoints_path = _waypoints_path;
	barriers_path = _barriers_path;
}

void TrackEditor::Update(Camera2D& camera)
{
	// F2: open / close
	if (IsKeyPressed(KEY_F2))
	{
		active = !active;

		if (active)
		{
			saved_zoom = camera.zoom;
			camera.rotation = 0.0f; // north up: easier to place points
		}
		else
		{
			camera.zoom = saved_zoom;
			drawing_barrier = false;
		}

		LOG("Track editor %s", active ? "ON" : "OFF");
	}

	if (!active)
		return;

	// Tab: switch what the mouse edits
	if (IsKeyPressed(KEY_TAB))
	{
		mode = (mode == EditorMode::WAYPOINTS) ? EditorMode::BARRIERS : EditorMode::WAYPOINTS;
		drawing_barrier = false;
	}

	float dt = GetFrameTime();

	// Move the camera (divided by the zoom: same speed on screen at any zoom)
	float step = EDITOR_PAN_SPEED * dt / camera.zoom;
	if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A))  camera.target.x -= step;
	if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) camera.target.x += step;
	if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))    camera.target.y -= step;
	if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))  camera.target.y += step;

	// Mouse wheel: zoom in / out
	float wheel = GetMouseWheelMove();
	if (wheel != 0.0f)
		camera.zoom = fmaxf(0.1f, fminf(3.0f, camera.zoom * (1.0f + wheel * 0.1f)));

	// Mouse in map pixels
	Vector2 mouse = GetScreenToWorld2D(GetMousePosition(), camera);

	if (mode == EditorMode::WAYPOINTS)
		EditWaypoints(mouse);
	else
		EditBarriers(mouse);

	// Ctrl + S: save both files
	if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_S))
	{
		track->SaveWaypoints(waypoints_path);
		track->SaveBarriers(barriers_path);
	}
}

void TrackEditor::EditWaypoints(Vector2 mouse)
{
	// Left click: new waypoint at the end of the list
	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		track->waypoints.push_back(mouse);

	// Right click or Backspace: remove the last one
	if ((IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_BACKSPACE)) && !track->waypoints.empty())
		track->waypoints.pop_back();
}

void TrackEditor::EditBarriers(Vector2 mouse)
{
	// Left click: add a point to the barrier being drawn (or start a new one)
	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
	{
		if (!drawing_barrier)
		{
			track->barriers.push_back({});
			drawing_barrier = true;
		}
		track->barriers.back().push_back(mouse);
	}

	// Enter: this barrier is done, the next click starts another one
	if (IsKeyPressed(KEY_ENTER) && drawing_barrier)
	{
		// A barrier needs at least 2 points to be a line
		if (track->barriers.back().size() < 2)
			track->barriers.pop_back();

		drawing_barrier = false;
	}

	// Right click or Backspace: remove the last point (and the barrier if it ends up empty)
	if ((IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_BACKSPACE)) && !track->barriers.empty())
	{
		track->barriers.back().pop_back();

		if (track->barriers.back().empty())
		{
			track->barriers.pop_back();
			drawing_barrier = false;
		}
		else
			drawing_barrier = true; // keep editing this one
	}
}

void TrackEditor::DrawWorld() const
{
	if (!active)
		return;

	track->DrawWaypoints();
	track->DrawBarriers();
}

void TrackEditor::DrawScreen() const
{
	if (!active)
		return;

	bool waypoints_mode = (mode == EditorMode::WAYPOINTS);

	DrawRectangle(0, 0, SCREEN_WIDTH, 130, Fade(BLACK, 0.7f));
	DrawText(TextFormat("TRACK EDITOR - %s (Tab)", waypoints_mode ? "WAYPOINTS" : "BARRIERS"), 10, 10, 20, waypoints_mode ? YELLOW : ORANGE);
	DrawText("Arrows/WASD: move   Wheel: zoom   F2: close", 10, 38, 16, WHITE);
	DrawText("Left click: add   Right click/Backspace: remove last", 10, 58, 16, WHITE);
	if (!waypoints_mode)
		DrawText("Enter: finish this barrier", 10, 78, 16, WHITE);
	DrawText(TextFormat("Ctrl+S: save   Waypoints: %d   Barriers: %d",
		(int)track->waypoints.size(), (int)track->barriers.size()), 10, 100, 16, WHITE);
}