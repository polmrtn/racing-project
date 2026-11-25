#include "Globals.h"
#include "Application.h"
#include "ModuleWindow.h"
#include "ModuleRender.h"
#include <math.h>

ModuleRender::ModuleRender(Application* app, bool start_enabled) : Module(app, start_enabled)
{
    background = RAYWHITE;
    camera = { 0 };
    camera.offset = { SCREEN_WIDTH / 2.0f, SCREEN_HEIGHT * 2.0f / 3.0f };
    camera.zoom = CAMERA_ZOOM; 
}

// Destructor
ModuleRender::~ModuleRender()
{}

// Called before render is available
bool ModuleRender::Init()
{
	LOG("Creating Renderer context");
	bool ret = true;

	return ret;
}

// PreUpdate: clear buffer
update_status ModuleRender::PreUpdate()
{
    BeginDrawing();
    ClearBackground(background);
    BeginMode2D(camera);

	return UPDATE_CONTINUE;
}

// Update: debug camera
update_status ModuleRender::Update()
{
	return UPDATE_CONTINUE;
}

// PostUpdate present buffer to screen
update_status ModuleRender::PostUpdate()
{
    // Draw everything in our batch!
    DrawFPS(10, 10);

    EndDrawing();

	return UPDATE_CONTINUE;
}

// Called before quitting
bool ModuleRender::CleanUp()
{
	return true;
}

void ModuleRender::SetBackgroundColor(Color color)
{
	background = color;
}

// Draw to screen
bool ModuleRender::Draw(Texture2D texture, int x, int y, const Rectangle* section, double angle, int pivot_x, int pivot_y) const
{
	bool ret = true;

	float scale = 1.0f;
    Vector2 position = { (float)x, (float)y };
    Rectangle rect = { 0.f, 0.f, (float)texture.width, (float)texture.height };

    if (section != NULL) rect = *section;

    position.x = (float)(x-pivot_x) * scale;
    position.y = (float)(y-pivot_y) * scale;

	rect.width *= scale;
	rect.height *= scale;

    DrawTextureRec(texture, rect, position, WHITE);

	return ret;
}

bool ModuleRender::DrawText(const char * text, int x, int y, Font font, int spacing, Color tint) const
{
    bool ret = true;

    Vector2 position = { (float)x, (float)y };

    DrawTextEx(font, text, position, (float)font.baseSize, (float)spacing, tint);

    return ret;
}

// Smooth follow: each frame the camera moves and turns a fraction of what is left
void ModuleRender::FollowTarget(float target_x, float target_y, float angle)
{
    // Position
    const float smooth = 10.0f; // higher = snappier
    float t = fminf(smooth * GetFrameTime(), 1.0f);

    camera.target.x += (target_x - camera.target.x) * t;
    camera.target.y += (target_y - camera.target.y) * t;

    // Rotation: turn the world the opposite way, so "angle" ends up pointing up on screen
    float desired = -angle;

    // Shortest way: from 350 to 10 is +20, not -340 (keep the difference in -180..180)
    float diff = fmodf(desired - camera.rotation + 180.0f, 360.0f);
    if (diff < 0.0f)
        diff += 360.0f;
    diff -= 180.0f;

    float t_rot = fminf(CAMERA_ROT_SMOOTH * GetFrameTime(), 1.0f);
    // Smooth step, but never faster than the limit: big jumps turn slowly instead of snapping
    float step = diff * t_rot;
    float max_step = CAMERA_MAX_ROT_SPEED * GetFrameTime();
    camera.rotation += fmaxf(-max_step, fminf(step, max_step));
}

void ModuleRender::EndWorld()
{
    EndMode2D();
}