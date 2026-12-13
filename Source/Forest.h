#pragma once

#include "raylib.h"
#include <vector>

#define TREE_IMAGE_COUNT   13       // Assets/props/tree_00.png ... tree_12.png
#define TREE_JITTER        0.45f    // how far from its cell's center a tree can move (part of the step): no visible grid
#define TREE_ROAD_MARGIN   20.0f    // px kept free between the road's edge and a canopy (shoulder + guardrail)
#define TREE_SEED          2026u    // fixed: the same forest every time
#define TREE_GRID_STEP     45.0f    // px between trees: dense, the canopies overlap and hide all the grass
#define TREE_SCALE_MIN     0.8f     // size variety
#define TREE_SCALE_MAX     1.3f
#define TREE_CANOPY        0.22f    // canopy radius as a part of the image width (the rest is soft shadow)
#define TREE_MAP_MARGIN    400.0f   // px of forest outside the map image too: no empty edge when the camera gets close
#define TREE_SCALE_TINY    0.3f     // smallest bush allowed in narrow strips of grass (between two roads)
#define TREE_TRUNK         0.05f    // trunk radius as a part of the image width (what the cars hit, not the canopy)

// A forest covering all the grass, never over the road. Drawn over the cars (a car on the grass goes under them)
class Forest
{
public:
	void Load();
	void Unload();

	// Random spots inside the map, away from the road (centerline + road width) and from each other
	void Place(const std::vector<Vector2>& waypoints, float road_width, float map_width, float map_height);

	// Only the trees on screen
	void Draw(const Camera2D& camera) const;
	// Trunks the cars can hit: centers and radii of the trees inside the map
	void GetTrunks(float map_width, float map_height, std::vector<Vector2>& centers, std::vector<float>& radii) const;
private:
	struct Tree
	{
		Vector2 position;
		int image;      // which of the textures
		float scale;
		float rotation; // degrees
	};

	// Distance from a point to the road's centerline (closest segment)
	float DistanceToRoad(Vector2 point, const std::vector<Vector2>& waypoints) const;

	std::vector<Texture2D> textures;
	std::vector<Tree> trees;
};