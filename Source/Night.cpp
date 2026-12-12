#include "Night.h"
#include "Entities/Car.h"
#include "ModulePhysics.h"
#include "rlgl.h"

// Triangle with one color at its base (a, b) and another at its tip: the GPU blends between them
static void DrawGradientTriangle(Vector2 a, Vector2 b, Vector2 tip, Color base, Color tip_color)
{
	rlBegin(RL_TRIANGLES);
	rlColor4ub(base.r, base.g, base.b, base.a);                     rlVertex2f(a.x, a.y);
	rlColor4ub(base.r, base.g, base.b, base.a);                     rlVertex2f(b.x, b.y);
	rlColor4ub(tip_color.r, tip_color.g, tip_color.b, tip_color.a); rlVertex2f(tip.x, tip.y);
	rlEnd();
}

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

	// 3. Lights on top of the darkness: added color, so they glow instead of just showing the road
	BeginMode2D(camera);
	rlDisableBackfaceCulling();
	BeginBlendMode(BLEND_ADDITIVE);
	for (const Car* car : cars)
	{
		DrawTailLights(*car);
		DrawNitroFlame(*car);
	}
	EndBlendMode(); // draws everything above with the additive blend
	rlEnableBackfaceCulling();
	EndMode2D();
}

void Night::DrawHeadlights(const Car& car) const
{
	b2Body* b = car.body->body;
	// Same angle the car is drawn at (with the exaggerated drift), not the physical body's
	Vector2 forward, right;
	car.GetDrawAxes(forward, right);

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

void Night::DrawTailLights(const Car& car) const
{
	Vector2 forward, right;
	car.GetDrawAxes(forward, right);

	int x, y;
	car.body->GetPosition(x, y);

	// Back of the car, a bit inside the edge
	Vector2 back = { x - forward.x * (CAR_HALF_HEIGHT - 2), y - forward.y * (CAR_HALF_HEIGHT - 2) };

	bool braking = car.IsBrakeLightOn();
	float radius = braking ? TAIL_BRAKE_RADIUS : TAIL_LIGHT_RADIUS;
	Color inner = braking ? TAIL_BRAKE_COLOR : TAIL_LIGHT_COLOR;
	Color outer = { inner.r, inner.g, inner.b, 0 }; // same red, fading to nothing

	// One light on each side of the back
	for (int side = -1; side <= 1; side += 2)
	{
		Vector2 light = { back.x + right.x * TAIL_LIGHT_SIDE * side, back.y + right.y * TAIL_LIGHT_SIDE * side };
		DrawCircleGradient((int)light.x, (int)light.y, radius, inner, outer);
	}
}

void Night::DrawNitroFlame(const Car& car) const
{
	if (!car.IsNitroOn())
		return;

	Vector2 forward, right;
	car.GetDrawAxes(forward, right);
	int x, y;
	car.body->GetPosition(x, y);

	// Base: the exhaust, at the back of the car a bit to its right
	Vector2 back = { x - forward.x * CAR_HALF_HEIGHT + right.x * NITRO_FLAME_SIDE,
					 y - forward.y * CAR_HALF_HEIGHT + right.y * NITRO_FLAME_SIDE };

	// Flicker: a different length every frame, between 80% and 120%
	float length = NITRO_FLAME_LENGTH * (0.8f + GetRandomValue(0, 40) / 100.0f);

	// Two layers: a long blue flame and a short white core inside it. Both fade to nothing at the tip
	for (int layer = 0; layer < 2; ++layer)
	{
		float l = (layer == 0) ? length : length * 0.5f;
		float w = (layer == 0) ? NITRO_FLAME_WIDTH : NITRO_FLAME_WIDTH * 0.5f;
		Color color = (layer == 0) ? NITRO_FLAME_OUTER : NITRO_FLAME_INNER;
		Color tip_color = { color.r, color.g, color.b, 0 };

		Vector2 a = { back.x - right.x * w, back.y - right.y * w };
		Vector2 b = { back.x + right.x * w, back.y + right.y * w };
		Vector2 tip = { back.x - forward.x * l, back.y - forward.y * l };
		DrawGradientTriangle(a, b, tip, color, tip_color);
	}

	// Soft blue glow at the base
	DrawCircleGradient((int)back.x, (int)back.y, 10.0f, Color{ 60, 140, 255, 120 }, Color{ 60, 140, 255, 0 });
}