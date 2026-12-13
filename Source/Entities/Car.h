#pragma once

#include "raylib.h"
#include "Entities/Entity.h"
#include "Race.h"

#define CAR_HALF_WIDTH  12 
#define CAR_HALF_HEIGHT 20
#define CAR_ENGINE_ACCEL 10.8f
#define CAR_TOP_SPEED 4.5f // m/s (225 px/s): where engine and drag balance
#define CAR_TURN_RATE 1.5f // rad/s at top speed with the wheel fully turned (~86 deg/s)
#define CAR_FULL_TURN_SPEED 1.5f // m/s: from this speed up the wheel turns the car at full rate (slower = tighter turns)
#define CAR_STUCK_TURN 0.4f // turn rate kept when (almost) stopped, as a fraction of the full rate: lets a stuck car turn away from a wall
#define CAR_BRAKE_DECEL 6.0f // m/s^2 against the motion while braking
#define CAR_BRAKE_FULL_TIME 1.0f // seconds holding the brake until the engine is fully cut (then the car stops)
#define CAR_BRAKE_LIGHT_HOLD 0.3f // s the brake lights stay on after the last frame braking (no flicker)
#define CAR_REVERSE_ACCEL 3.0f  // m/s^2 backwards (top reverse speed = this / drag k = ~1.25 m/s)
#define CAR_REVERSE_START 0.3f  // m/s: holding the brake below this forward speed = reverse gear

#define CAR_GRIP 2.0f // friction coefficient of the tires sideways: max sideways accel = grip * g
#define CAR_DRIFT_GRIP 0.8f        // sideways grip with the handbrake: the car slides
#define CAR_DRIFT_TURN_BOOST 1.8f  // the nose turns faster while drifting
#define CAR_HANDBRAKE_DECEL 3.0f   // m/s^2 lost while drifting (much less than braking)
#define CAR_DRIFT_MAX_ANGLE (35.0f * DEG2RAD) // max angle between the nose and the motion
#define CAR_DRIFT_VISUAL_EXTRA 0.8f   // drawing only: the car looks this much more sideways (0.8 = +80%)
#define CAR_DRIFT_VISUAL_SMOOTH 8.0f  // how fast the drawn angle follows (lower = softer swing)
#define CAR_DRIFT_VISUAL_ANGLE (40.0f * DEG2RAD) // drawing only: how sideways the car looks drifting at full steer
#define CAR_DRIFT_VISUAL_SPEED 2.0f // m/s: from this speed up, a drift looks fully sideways

#define NITRO_ACCEL 5.4f                        // m/s^2 extra from the engine while the nitro is on
#define NITRO_CHARGE_TIME 4.0f                  // seconds of drifting to fill the bar
#define NITRO_DURATION 2.0f                     // seconds a full bar lasts

#define GRASS_DRAG_MULT 3.0f // drag x3 on the grass: top speed / 3
#define GRASS_GRIP_MULT 0.6f // the tires hold less on the grass
#define GRASS_TURN_MULT 0.6f // the wheel turns the car less on the grass (60%)

// Driving values the debug panel (F1) can change while playing. They start at the defines above.
// Shared by every car (player and AI)
struct CarTuning
{
	float grip = CAR_GRIP;
	float drift_grip = CAR_DRIFT_GRIP;
	float turn_rate = CAR_TURN_RATE;
	float top_speed = CAR_TOP_SPEED;
};
extern CarTuning car_tuning;

struct CarInput
{
	bool accelerate = false;
	bool brake = false;
	float steer = 0.0f; // -1 left, 0 straight, 1 right
	bool handbrake = false;
	bool nitro = false;
};

class Car : public PhysicEntity
{
public:
	// color: placeholder drawing. engine_factor: 1 = normal, 1.1 = 10% stronger engine (and top speed)
	Car(PhysBody* body, Color color = RED, float engine_factor = 1.0f);

	void Update() override;
	void SetInput(const CarInput& new_input) { input = new_input; }
	void Draw() const override;

	// Sprite drawn instead of the placeholder box. The texture belongs to ModuleGame: the car only borrows it
	void SetSprite(Texture2D texture) { sprite = texture; }

	// Teleports the car, stopped, facing "angle" (radians, 0 = up). Clears its race and drift state
	void ResetTo(float x, float y, float angle);
	
	// Direction the car travels, in degrees (0 = up, clockwise). For the camera
	float GetHeading() const;
	
	// Nitro bar from 0 (empty) to 1 (full). For the HUD
	float GetNitro() const { return nitro; }
	bool IsNitroOn() const { return nitro_on; }
	
	// Road sensors touched / left (from ModuleGame::OnCollision / OnCollisionEnd)
	void OnRoadEnter() { ++road_contacts; }
	void OnRoadExit() { --road_contacts; }
	bool IsOnGrass() const { return road_contacts <= 0; }
	
	// Really drifting: handbrake (not broken) into a drift that started steering, and moving.
	// Charges the nitro and plays the tire screech
	bool IsDrifting() const;
	
	// Angle the car is drawn at (radians): the body's plus the exaggerated drift. The lights use it too
	float GetDrawAngle() const;
	
	// Brake lights on: braking or drifting now, or a moment ago (CAR_BRAKE_LIGHT_HOLD)
	bool IsBrakeLightOn() const { return brake_light > 0.0f; }

	// Nose and right side of the car as drawn (with the exaggerated drift), length 1
	void GetDrawAxes(Vector2& forward, Vector2& right) const;

	// Where the rear wheels are, as drawn (skid marks and smoke start there)
	void GetRearWheels(Vector2& left, Vector2& right) const;

	RaceProgress progress; // filled by ModuleGame, read by the HUD and the AI

private:
	void ApplyEngine();
	void ApplyDrag();
	void ApplySteering();
	void ApplyBrake();
	void ApplyGrip();
	void UpdateNitro();
	void UpdateDriftSide();

	// Angle between the nose and the motion, in radians (0 = going straight)
	float GetDriftAngle() const;
	// Speed along the nose (m/s, negative when going backwards)
	float GetForwardSpeed() const;
	// Brake held with the car (almost) stopped or already going back: reverse gear
	bool IsReversing() const;

	CarInput input;
	float brake_time = 0.0f; // seconds the brake has been held
	float nitro = 0.0f;     // bar, 0..1
	bool nitro_on = false;  // pushing with nitro this frame
	float visual_slide = 0.0f; // extra rotation used only to draw the car (radians), smoothed
	int drift_side = 0;         // side of the current drift: -1 left, 1 right, 0 not chosen yet
	bool drift_broken = false;  // steered to the other side mid-drift: no drift until the handbrake is released
	int road_contacts = 0; // road sensor pieces the car is touching now (0 = on the grass)
	
	Color color;
	Texture2D sprite = { 0 }; // id 0 = no sprite: draws the placeholder box
	
	float engine_factor;
	float brake_light = 0.0f; // s left with the brake lights on
};
