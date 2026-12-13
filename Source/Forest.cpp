#include "Forest.h"
#include <math.h>
#include <random>

void Forest::Load()
{
	for (int i = 0; i < TREE_IMAGE_COUNT; ++i)
	{
		const char* path = TextFormat("Assets/props/tree_%02d.png", i);
		if (FileExists(path))
			textures.push_back(LoadTexture(path));
	}
}

void Forest::Unload()
{
	for (Texture2D& texture : textures)
		UnloadTexture(texture);
	textures.clear();
	trees.clear();
}

float Forest::DistanceToRoad(Vector2 p, const std::vector<Vector2>& waypoints) const
{
	float best = 1e9f;
	int count = (int)waypoints.size();
	for (int i = 0; i < count; ++i)
	{
		Vector2 a = waypoints[i];
		Vector2 b = waypoints[(i + 1) % count];
		float dx = b.x - a.x, dy = b.y - a.y;
		float length2 = fmaxf(dx * dx + dy * dy, 1.0f);

		// Closest point of the segment a-b to p (t = 0 at a, 1 at b)
		float t = fmaxf(0.0f, fminf(1.0f, ((p.x - a.x) * dx + (p.y - a.y) * dy) / length2));
		float cx = a.x + dx * t - p.x, cy = a.y + dy * t - p.y;
		best = fminf(best, sqrtf(cx * cx + cy * cy));
	}
	return best;
}

void Forest::Place(const std::vector<Vector2>& waypoints, float road_width, float map_width, float map_height)
{
	trees.clear();
	if (textures.empty() || waypoints.size() < 2)
		return;

	// Our own generator with a fixed seed: the same forest every run, and it does not touch raylib's random
	std::mt19937 random(TREE_SEED);
	std::uniform_real_distribution<float> unit(0.0f, 1.0f);

	float free_road = road_width / 2.0f + TREE_ROAD_MARGIN; // px from the centerline that must stay clear

	// One tree per cell of a grid over the whole map (and a margin around it), moved a bit from the cell's center
	for (float cy = -TREE_MAP_MARGIN; cy < map_height + TREE_MAP_MARGIN; cy += TREE_GRID_STEP)
	{
		for (float cx = -TREE_MAP_MARGIN; cx < map_width + TREE_MAP_MARGIN; cx += TREE_GRID_STEP)
		{
			Tree tree;
			tree.image = (int)(unit(random) * textures.size()) % (int)textures.size();
			tree.scale = TREE_SCALE_MIN + (TREE_SCALE_MAX - TREE_SCALE_MIN) * unit(random);
			tree.rotation = unit(random) * 360.0f;
			tree.position = { cx + (unit(random) * 2.0f - 1.0f) * TREE_GRID_STEP * TREE_JITTER,
							  cy + (unit(random) * 2.0f - 1.0f) * TREE_GRID_STEP * TREE_JITTER };

			// Away from the road: its canopy must not reach it. Not enough room? Shrink it to the biggest that fits
			// (a small bush in a narrow strip of grass), or skip the cell if not even that fits
			float road = DistanceToRoad(tree.position, waypoints);
			float width = (float)textures[tree.image].width;
			float room = road - free_road;                        // px of canopy radius that fit here
			float fit_scale = room / (width * TREE_CANOPY);       // the scale with exactly that radius
			if (fit_scale < TREE_SCALE_TINY)
				continue;                                         // too close to the road
			tree.scale = fminf(tree.scale, fit_scale);            // keep its random size if it fits, else shrink it

			trees.push_back(tree);
		}
	}
}

void Forest::Draw(const Camera2D& camera) const
{
	for (const Tree& tree : trees)
	{
		const Texture2D& texture = textures[tree.image];
		float size = texture.width * tree.scale;

		// Skip the ones off screen
		Vector2 screen = GetWorldToScreen2D(tree.position, camera);
		float r = size * camera.zoom;
		if (screen.x < -r || screen.x > GetScreenWidth() + r || screen.y < -r || screen.y > GetScreenHeight() + r)
			continue;

		Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
		Rectangle dest = { tree.position.x, tree.position.y, size, size * texture.height / texture.width };
		Vector2 origin = { dest.width / 2.0f, dest.height / 2.0f };
		DrawTexturePro(texture, source, dest, origin, tree.rotation, WHITE);
	}
}
void Forest::GetTrunks(float map_width, float map_height, std::vector<Vector2>& centers, std::vector<float>& radii) const
{
	for (const Tree& tree : trees)
	{
		// The ones outside the map are only scenery: the map limits keep the cars away from them
		if (tree.position.x < 0.0f || tree.position.y < 0.0f || tree.position.x > map_width || tree.position.y > map_height)
			continue;

		centers.push_back(tree.position);
		radii.push_back(textures[tree.image].width * TREE_TRUNK * tree.scale);
	}
}