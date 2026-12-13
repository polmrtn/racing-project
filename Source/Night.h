#pragma once

#include "raylib.h"
#include <vector>

class Car;
class Cone; 

#define NIGHT_COLOR      Color{ 20, 18, 75, 185 }  // the darkness: an indigo tint over everything, the scene still shows through
#define HEADLIGHT_LENGTH 260.0f                  // px the headlights reach
#define HEADLIGHT_WIDTH  110.0f                  // px from the center to each side, at the far end
#define HEADLIGHT_ALPHA  170                     // how much darkness the headlights erase at the car (255 = all)
#define HEADLIGHT_TINT   Color{ 255, 220, 90, 25 }  // warm yellow added over the beam (alpha = how strong)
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

#define LAMP_SPACING    220.0f   // px of road between two lamps (they alternate sides)
#define LAMP_RADIUS     170.0f   // px of light on the ground: reaches the next lamp, no dark gaps
#define LAMP_MARGIN     18.0f                       // px from the road's edge to the lamp
#define LAMP_ALPHA      200                         // how much darkness a lamp erases at its center
#define LAMP_TINT       Color{ 255, 160, 60, 45 }   // warm orange added over the lit area

#define BARRIER_LIGHT_START    23.0f   // px from the start of a barrier to its first reflector (the post of the first piece)
#define BARRIER_LIGHT_SPACING  48.0f   // px between reflectors (one piece of guardrail)
#define BARRIER_LIGHT_RADIUS   9.0f    // px of red glow
#define BARRIER_LIGHT_COLOR    Color{ 255, 40, 30, 210 }
#define BARRIER_BLINK_SPEED    5.0f    // rad/s of the blink (~0.8 blinks per second)
#define BARRIER_BLINK_WAVE     0.6f    // phase step from one light to the next: the blink runs along the barrier

#define CONE_LIGHT_RADIUS  4.0f    // small: just a blinking bulb on the tip
#define CONE_LIGHT_COLOR   Color{ 255, 170, 40, 230 }   // amber
#define CONE_BLINK_SPEED   9.0f                         // rad/s: faster than the guardrails (~1.4 blinks per second)

// Night: a dark layer over the world with holes where the lights are.
// The lights are drawn into a texture (the lightmap) that is then laid over the world
class Night
{
public:
	void Init(int width, int height);
	void Unload();

	// Call between the world and the HUD. Lights follow the cars and the camera
	void Draw(const Camera2D& camera, const std::vector<Car*>& cars, const std::vector<Cone*>& cones);

	// Street lamps along the track: every LAMP_SPACING px, outside the road, alternating sides
	void PlaceLamps(const std::vector<Vector2>& waypoints, float road_width);
	// The lamp posts themselves, in the world (before the darkness)
	void DrawLampPosts() const;
	// Blinking red lights on the guardrails' reflectors (one per post, along each barrier)
	void PlaceBarrierLights(const std::vector<std::vector<Vector2>>& barriers);

private:
	// Cone in front of the car, 'color' at the nose and fading to nothing at the far end.
	// White in the lightmap (erases darkness), yellow in the additive pass (the warm beam)
	void DrawHeadlights(const Car& car, Color color) const;

	// Two red glows at the back of the car, bigger and brighter while braking
	void DrawTailLights(const Car& car) const;

	// Blue flame out of the back of the car while its nitro is on. It flickers
	void DrawNitroFlame(const Car& car) const;

	// Is this world point (with this radius around it) on screen?
	bool IsVisible(Vector2 point, float radius, const Camera2D& camera) const;

	std::vector<Vector2> barrier_lights; // world positions of the reflectors
	std::vector<Vector2> lamps; // world positions
	RenderTexture2D lightmap = { 0 };
	bool loaded = false;
};