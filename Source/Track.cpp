#define _CRT_SECURE_NO_WARNINGS 

#include "Track.h"
#include "Globals.h"
#include <stdio.h>
#include <math.h>

std::vector<Vector2> Track::BuildLane(float offset) const
{
	int count = (int)waypoints.size();
	std::vector<Vector2> lane(count);

	for (int i = 0; i < count; ++i)
	{
		// Direction of the road here: from the previous waypoint to the next one (smoother than one segment)
		Vector2 prev = waypoints[(i - 1 + count) % count];
		Vector2 next = waypoints[(i + 1) % count];
		float dx = next.x - prev.x;
		float dy = next.y - prev.y;
		float length = sqrtf(dx * dx + dy * dy);

		if (length < 0.001f)
		{
			lane[i] = waypoints[i];
			continue;
		}

		// Right of the direction on screen (y goes down): (-dy, dx), normalized
		lane[i] = { waypoints[i].x - dy / length * offset,
					waypoints[i].y + dx / length * offset };
	}
	return lane;
}

void Track::Load(const char* image_path, const char* waypoints_path, const char* barriers_path)
{
	texture = LoadTexture(image_path);

	// Waypoints: one "x y" per line
	waypoints.clear();

	FILE* file = fopen(waypoints_path, "r");
	if (file == NULL) {
		LOG("No waypoints file yet: %s", waypoints_path);
	}
	else
	{
		float x, y;
		while (fscanf(file, "%f %f", &x, &y) == 2)
			waypoints.push_back({ x, y });

		fclose(file);
		LOG("Loaded %d waypoints from %s", (int)waypoints.size(), waypoints_path);
	}

	// Barriers: one per line, "count x y x y ..."
	barriers.clear();

	file = fopen(barriers_path, "r");
	if (file == NULL)
	{
		LOG("No barriers file yet: %s", barriers_path);
		return;
	}

	int count;
	while (fscanf(file, "%d", &count) == 1)
	{
		std::vector<Vector2> barrier;
		float x, y;
		for (int i = 0; i < count && fscanf(file, "%f %f", &x, &y) == 2; ++i)
			barrier.push_back({ x, y });

		barriers.push_back(barrier);
	}

	fclose(file);
	LOG("Loaded %d barriers from %s", (int)barriers.size(), barriers_path);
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

bool Track::SaveBarriers(const char* path) const
{
	FILE* file = fopen(path, "w");
	if (file == NULL)
	{
		LOG("Could not save barriers to %s", path);
		return false;
	}

	for (const std::vector<Vector2>& barrier : barriers)
	{
		fprintf(file, "%d", (int)barrier.size());
		for (const Vector2& point : barrier)
			fprintf(file, " %.0f %.0f", point.x, point.y);
		fprintf(file, "\n");
	}

	fclose(file);
	LOG("Saved %d barriers to %s", (int)barriers.size(), path);
	return true;
}

// Open lines: unlike the waypoints, the last point does NOT connect back to the first
void Track::DrawBarriers() const
{
	for (const std::vector<Vector2>& barrier : barriers)
	{
		for (int i = 0; i + 1 < (int)barrier.size(); ++i)
			DrawLineEx(barrier[i], barrier[i + 1], 4.0f, ORANGE);

		for (const Vector2& point : barrier)
			DrawCircleV(point, 6.0f, ORANGE);
	}
}
