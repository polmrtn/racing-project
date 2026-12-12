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

#define TAIL_LIGHT_SIDE    8.0f                     // px from the car's center to each tail light
#define TAIL_LIGHT_RADIUS  10.0f                    // red glow while driving
#define TAIL_BRAKE_RADIUS  20.0f                    // bigger glow while braking
#define TAIL_LIGHT_COLOR   Color{ 255, 30, 30, 110 }
#define TAIL_BRAKE_COLOR   Color{ 255, 40, 40, 230 }

#define NITRO_FLAME_LENGTH 20.0f   // px behind the car (it flickers around this)
#define NITRO_FLAME_WIDTH  4.0f    // px from the center to each side, at the car
#define NITRO_FLAME_SIDE   7.0f    // px to the right of the car's center: the exhaust pipe
#define NITRO_FLAME_OUTER  Color{ 60, 140, 255, 220 }  // blue outside
#define NITRO_FLAME_INNER  Color{ 220, 240, 255, 230 } // almost white core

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

	// Two red glows at the back of the car, bigger and brighter while braking
	void DrawTailLights(const Car& car) const;

	// Blue flame out of the back of the car while its nitro is on. It flickers
	void DrawNitroFlame(const Car& car) const;

	RenderTexture2D lightmap = { 0 };
	bool loaded = false;
};