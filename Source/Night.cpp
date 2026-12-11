#include "Night.h"
#include "Entities/Car.h"
#include "ModulePhysics.h"
#include "rlgl.h"

void Night::Init(int width, int height)
{
	lightmap = LoadRenderTexture(width, height);
	loaded = IsRenderTextureReady(lightmap);
}

void Night::Unload()
{
	if (loaded)
		UnloadRenderTexture(lightmap);
	loaded = false;
}

void Night::Draw(const Camera2D& camera, const std::vector<Car*>& cars)
{
	if (!loaded)
		return;

	// 1. The darkness, then the lights erase holes in it (in world coordinates, like the cars)
	BeginTextureMode(lightmap);
	ClearBackground(NIGHT_COLOR);
	BeginMode2D(camera);

	// Custom blend: whatever is drawn erases the darkness. result = darkness * (1 - light alpha)
	// The cone is drawn by hand: no culling, so the order of its corners does not matter
	rlDisableBackfaceCulling();
	rlSetBlendFactors(RL_ZERO, RL_ONE_MINUS_SRC_ALPHA, RL_FUNC_ADD);
	BeginBlendMode(BLEND_CUSTOM);

	for (const Car* car : cars)
	{
		int x, y;
		car->body->GetPosition(x, y);
		DrawCircleGradient(x, y, CAR_GLOW_RADIUS, Color{ 255, 255, 255, CAR_GLOW_ALPHA }, Color{ 255, 255, 255, 0 });
		DrawHeadlights(*car);
	}

	EndBlendMode(); // draws everything above with the custom blend
	rlEnableBackfaceCulling();

	EndMode2D();
	EndTextureMode();

	// 2. Over the world. Render textures are stored upside down (OpenGL): a negative height flips it
	Rectangle source = { 0.0f, 0.0f, (float)lightmap.texture.width, -(float)lightmap.texture.height };
	DrawTextureRec(lightmap.texture, source, { 0.0f, 0.0f }, WHITE);
}

void Night::DrawHeadlights(const Car& car) const
{
	b2Body* b = car.body->body;
	// Same angle the car is drawn at (with the exaggerated drift), not the physical body's
	float angle = car.GetDrawAngle();
	Vector2 forward = { sinf(angle), -cosf(angle) };  // the nose: "up" (0, -1) turned by the angle
	Vector2 right = { cosf(angle), sinf(angle) };     // the car's right: (1, 0) turned by the angle

	int x, y;
	car.body->GetPosition(x, y);

	// Near edge: the car's nose, as wide as the car. Far edge: HEADLIGHT_LENGTH ahead, much wider
	Vector2 nose = { x + forward.x * CAR_HALF_HEIGHT, y + forward.y * CAR_HALF_HEIGHT };
	Vector2 far = { nose.x + forward.x * HEADLIGHT_LENGTH, nose.y + forward.y * HEADLIGHT_LENGTH };

	Vector2 near_left = { nose.x - right.x * CAR_HALF_WIDTH, nose.y - right.y * CAR_HALF_WIDTH };
	Vector2 near_right = { nose.x + right.x * CAR_HALF_WIDTH, nose.y + right.y * CAR_HALF_WIDTH };
	Vector2 far_left = { far.x - right.x * HEADLIGHT_WIDTH, far.y - right.y * HEADLIGHT_WIDTH };
	Vector2 far_right = { far.x + right.x * HEADLIGHT_WIDTH, far.y + right.y * HEADLIGHT_WIDTH };

	// Two triangles with a color per corner: the GPU blends it, so the light fades along the cone
	rlBegin(RL_TRIANGLES);
	rlColor4ub(255, 255, 255, HEADLIGHT_ALPHA); rlVertex2f(near_left.x, near_left.y);
	rlColor4ub(255, 255, 255, HEADLIGHT_ALPHA); rlVertex2f(near_right.x, near_right.y);
	rlColor4ub(255, 255, 255, 0);               rlVertex2f(far_right.x, far_right.y);

	rlColor4ub(255, 255, 255, HEADLIGHT_ALPHA); rlVertex2f(near_left.x, near_left.y);
	rlColor4ub(255, 255, 255, 0);               rlVertex2f(far_right.x, far_right.y);
	rlColor4ub(255, 255, 255, 0);               rlVertex2f(far_left.x, far_left.y);
	rlEnd();
}