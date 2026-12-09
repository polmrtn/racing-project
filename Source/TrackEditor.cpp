#include "TrackEditor.h"
#include "Track.h"
#include "Globals.h"

#define EDITOR_PAN_SPEED 1200.0f // screen pixels per second when moving the camera

void TrackEditor::Init(Track* _track, const char* _save_path)
{
	track = _track;
	save_path = _save_path;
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
			camera.zoom = saved_zoom;

		LOG("Track editor %s", active ? "ON" : "OFF");
	}

	if (!active)
		return;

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

	// Left click: new waypoint at the end of the list
	if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		track->waypoints.push_back(GetScreenToWorld2D(GetMousePosition(), camera));

	// Right click or Backspace: remove the last one
	if ((IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) || IsKeyPressed(KEY_BACKSPACE)) && !track->waypoints.empty())
		track->waypoints.pop_back();

	// Ctrl + S: save
	if (IsKeyDown(KEY_LEFT_CONTROL) && IsKeyPressed(KEY_S))
		track->SaveWaypoints(save_path);
}

void TrackEditor::DrawWorld() const
{
	if (active)
		track->DrawWaypoints();
}

void TrackEditor::DrawScreen() const
{
	if (!active)
		return;

	DrawRectangle(0, 0, SCREEN_WIDTH, 110, Fade(BLACK, 0.7f));
	DrawText("TRACK EDITOR (F2 to close)", 10, 10, 20, YELLOW);
	DrawText("Arrows/WASD: move   Wheel: zoom", 10, 38, 16, WHITE);
	DrawText("Left click: add   Right click/Backspace: remove last", 10, 58, 16, WHITE);
	DrawText(TextFormat("Ctrl+S: save   Waypoints: %d", (int)track->waypoints.size()), 10, 78, 16, WHITE);
}