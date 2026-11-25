#pragma once
#include "Module.h"
#include "Globals.h"

#include <limits.h>

#define CAMERA_ROT_SMOOTH 2.0f // how fast the camera turns after the car (lower = more delay)
#define CAMERA_ZOOM 1.5f // >1 closer (bigger, less road ahead), <1 farther
#define CAMERA_MAX_ROT_SPEED 90.0f // deg/s: the camera never turns faster than this

class ModuleRender : public Module
{
public:
	ModuleRender(Application* app, bool start_enabled = true);
	~ModuleRender();

	bool Init();
	update_status PreUpdate();
	update_status Update();
	update_status PostUpdate();
	bool CleanUp();

    void SetBackgroundColor(Color color);
	bool Draw(Texture2D texture, int x, int y, const Rectangle* section = NULL, double angle = 0, int pivot_x = 0, int pivot_y = 0) const;
    bool DrawText(const char* text, int x, int y, Font font, int spacing, Color tint) const;

	// Moves the camera so "target" (world pixels) sits at the lower third of the screen,
	// and turns it so "angle" (degrees, 0 = up, clockwise) points up on screen. Both smoothed
	void FollowTarget(float target_x, float target_y, float angle = 0.0f);

	// Stops drawing in world space: what comes next (HUD) stays fixed on screen
	void EndWorld();

public:

	Color background;
    Camera2D camera;
};