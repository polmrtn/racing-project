#pragma once

#include "raylib.h"
#include "Entities/Entity.h"

#define CONE_RADIUS   5        // px of collision (the sprite is 12x13)
#define CONE_DENSITY  0.3f     // light: a car pushes it away easily
#define CONE_DAMPING  3.0f     // top view has no gravity: damping plays the floor's friction, a hit cone slides and stops
#define CONE_TIP_OFFSET  5.0f   // px from the center of the sprite to its tip (the top of the image)

// A traffic cone on the inside of a curve. Knocked away by the cars, back to its spot every race
class Cone : public PhysicEntity
{
public:
	Cone(PhysBody* body, Texture2D texture, Vector2 home);

	void Update() override { Draw(); }
	void Draw() const override;

	// Back to where it was placed, still (new race)
	void ResetToHome();
	Vector2 GetPosition() const;

	// The tip of the cone, turned with the body: where its light is
	Vector2 GetTipPosition() const;

private:
	Texture2D texture; // borrowed from ModuleGame
	Vector2 home;
};