#define _CRT_SECURE_NO_WARNINGS 

#include "Track.h"
#include "Globals.h"
#include <stdio.h>

void Track::Load(const char* image_path, const char* waypoints_path)
{
	texture = LoadTexture(image_path);

	// Waypoints: one "x y" per line
	waypoints.clear();

	FILE* file = fopen(waypoints_path, "r");
	if (file == NULL)
	{
		LOG("No waypoints file yet: %s", waypoints_path);
		return;
	}

	float x, y;
	while (fscanf(file, "%f %f", &x, &y) == 2)
		waypoints.push_back({ x, y });

	fclose(file);
	LOG("Loaded %d waypoints from %s", (int)waypoints.size(), waypoints_path);
}

void Track::Unload()
{
	UnloadTexture(texture);
	waypoints.clear();
}

// The image's top-left corner at world (0, 0): image pixels = world pixels
void Track::Draw() const
{
	DrawTexture(texture, 0, 0, WHITE);
}
bool Track::SaveWaypoints(const char* path) const
{
	FILE* file = fopen(path, "w");
	if (file == NULL)
	{
		LOG("Could not save waypoints to %s", path);
		return false;
	}

	for (const Vector2& point : waypoints)
		fprintf(file, "%.0f %.0f\n", point.x, point.y);

	fclose(file);
	LOG("Saved %d waypoints to %s", (int)waypoints.size(), path);
	return true;
}

void Track::DrawWaypoints() const
{
	int count = (int)waypoints.size();

	for (int i = 0; i < count; ++i)
	{
		// Line to the next one; the last one goes back to the first (closed circuit)
		const Vector2& next = waypoints[(i + 1) % count];
		DrawLineEx(waypoints[i], next, 3.0f, YELLOW);
	}

	for (int i = 0; i < count; ++i)
	{
		// The first one (start/finish) in green
		DrawCircleV(waypoints[i], 8.0f, (i == 0) ? GREEN : RED);
		DrawText(TextFormat("%d", i), (int)waypoints[i].x + 10, (int)waypoints[i].y - 10, 20, WHITE);
	}
}