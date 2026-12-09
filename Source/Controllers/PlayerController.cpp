#include "Controllers/PlayerController.h"
#include "raylib.h"

CarInput PlayerController::GetInput() const
{
	CarInput input;

	// The car always accelerates: the player only steers, drifts and uses nitro
	input.accelerate = true;

	// -1 left, 1 right (both keys = 0)
	float right = (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) ? 1.0f : 0.0f;
	float left = (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) ? 1.0f : 0.0f;
	input.steer = right - left;

	// Brake: slows the car down (the engine stops pushing meanwhile)
	input.brake = IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S);
	// Handbrake: the tires lose grip and the car drifts
	input.handbrake = IsKeyDown(KEY_SPACE);
	// Nitro: extra push while held (only if the bar has charge)
	input.nitro = IsKeyDown(KEY_UP) || IsKeyDown(KEY_W);

	return input;
}