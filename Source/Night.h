#pragma once

#include "raylib.h"
#include <vector>

class Car;

#define NIGHT_COLOR      Color{ 5, 5, 25, 225 }  // the darkness: almost black, a bit blue, almost opaque
#define HEADLIGHT_LENGTH 260.0f                  // px the headlights reach
#define HEADLIGHT_WIDTH  110.0f                  // px from the center to each side, at the far end
#define HEADLIGHT_ALPHA  230                     // how much darkness the headlights erase at the car (255 = all)
#define CAR_GLOW_RADIUS  45.0f                   // px of soft light around each car (so it is seen)
#define CAR_GLOW_ALPHA   140

// Night: a dark layer over the world with holes where the lights are.
// The lights are drawn into a texture (the lightmap) that is then laid over the world
class Night
{
public:
	void Init(int width, int height);
	void Unload();

	// Call between the world and the HUD. Lights follow the cars and the camera
	void Draw(const Camera2D& camera, const std::vector<Car*>& cars);

private:
	// Cone in front of the car, bright at the nose and fading to nothing at the far end
	void DrawHeadlights(const Car& car) const;

	RenderTexture2D lightmap = { 0 };
	bool loaded = false;
};