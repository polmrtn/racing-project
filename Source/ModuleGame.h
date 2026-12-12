#pragma once

#include "Globals.h"
#include "Module.h"
#include "Track.h"
#include "raylib.h"
#include <vector>
#include "Entities/Entity.h"
#include "Timer.h"
#include "Entities/Car.h"
#include "Controllers/PlayerController.h"
#include "TrackEditor.h"
#include "Entities/Wall.h"
#include "Entities/Road.h"
#include "Controllers/AIController.h"
#include "ModuleAudio.h"
#include "Night.h"
#include "TireMarks.h"
#include "Smoke.h"

#define COUNTDOWN_SECONDS 3.0 //3.0 // 3, 2, 1... before the race starts
#define RACE_LAPS 1 // laps to finish the race
#define PAUSE_MUSIC_FACTOR 0.4f // music volume while paused, as a part of the normal one

#define MUSIC_RACE "Assets/audio/music/music_race.ogg"
#define MUSIC_VOLUME 0.5f

#define CRASH_MIN_SPEED 2.0f     // m/s: slower bumps make no sound
#define CRASH_COOLDOWN 0.3f      // s between crash sounds (one hit touches several times)

#define ENGINE_PITCH_MIN 0.8f    // engine pitch stopped
#define ENGINE_PITCH_MAX 1.6f    // engine pitch at top speed (more with nitro)
#define ENGINE_NITRO_PITCH 0.3f  // extra engine pitch while the nitro is on
#define ENGINE_PITCH_SMOOTH 6.0f // how fast the extra pitch comes and goes

#define MUSIC_LOOP_START 0.0f   // s: where the loop starts again (after the intro)
#define MUSIC_LOOP_END   200.0f // s: just before the fade-out

#define GO_SHOW_TIME 1.0f      // s the "GO!" stays on screen after the countdown
#define GO_PITCH 1.5f          // the start beep: the countdown beep, higher

#define FINISH_STOP_SPEED 0.2f // m/s: below this the player's car counts as stopped -> result screen
#define KMH_PER_MS 40.0f // game m/s -> km/h shown to the player (4.5 m/s = 180 km/h): our cars are small, so scaled up

#define INTRO_IMAGE "Assets/ui/intro.png" // optional: if it exists it is drawn instead of the placeholder text
#define INTRO_FADE_TIME 1.5f              // s of fade in from black

#define SHAKE_CRASH 5.0f  // px of shake for a crash at top speed (less when slower)
#define SHAKE_NITRO 0.6f  // px of soft wobble while the nitro is on

enum class GameState
{
	INTRO,         // opening screen (game name and team), Enter goes to the title
	COUNTDOWN,  // 3, 2, 1: cars can't move yet
	RACING,     // the race is on
	FINISHING,  // the player crossed the line: an autopilot slows his car down
	RESULT      // race finished: show the result
};

class PhysBody;

class ModuleGame : public Module
{
public:
	ModuleGame(Application* app, bool start_enabled = true);
	~ModuleGame();

	bool Start();
	update_status Update();
	update_status PostUpdate();
	bool CleanUp();

	// HUD: drawn after the world, fixed on screen
	void DrawUI() const;
	void DrawNitroBar() const;

	// Changes the state and runs what happens when entering it
	void ChangeState(GameState new_state);

	void OnCollision(PhysBody* bodyA, PhysBody* bodyB) override;
	void OnCollisionEnd(PhysBody* bodyA, PhysBody* bodyB) override;

	// Every entity goes through here: it listens to its collisions
	void AddEntity(PhysicEntity* entity);
	void DestroyEntity(PhysicEntity* entity);
	void DestroyAllEntities();
	// Physical walls: one per barrier of the track + the map limits
	void CreateWalls();
	// Road sensors built from the waypoints
	void CreateRoad();
	// Moves the car's progress forward. Returns true the frame it completes a lap
	bool UpdateProgress(Car* car);
	// Player back on the starting grid, progress and timers at zero
	void ResetRace();

public:
	std::vector<PhysicEntity*> entities;

	GameState state;
	Timer state_timer; // time since we entered the current state
	
	// Race times (seconds). best_lap stays for the whole session; < 0 = no lap done yet
	Timer lap_timer;
	Timer race_timer;
	float last_lap = -1.0f;
	float best_lap = -1.0f;
	float race_time = 0.0f;
	int final_position = 0;  // player's place when he crossed the finish line
	float top_speed = 0.0f;       // m/s: the fastest the player went this race
	bool paused = false; // P / Esc during the race

	Car* player; // also in entities: kept here to follow it with the camera
	PlayerController player_controller; // reads the keyboard for the player car
	AIController player_autopilot; // drives the player's car after the finish line (steering only)
	Texture2D intro_texture = { 0 }; // id 0 = not loaded (no image yet): text placeholder
	TireMarks tire_marks; // skid marks on the road
	Smoke smoke; // drift smoke from the rear wheels

	std::vector<Car*> rivals; // also in entities: kept here to drive them
	std::vector<AIController> ais; // one per rival (same order): each one remembers its own drift
	std::vector<Vector2> lanes[3];  // left, center, right: only drawn with F1 (the AI computes its lane itself)
	std::vector<Car*> cars;  // every car in the race (player + rivals), for the AI to see the others
	std::vector<float> lap_times; // seconds of each lap of this race, in order

	Track track; // circuit image + waypoints
	TrackEditor editor; // F2: waypoint editor (debug tool)

	// Sound ids (NO_FX if the file is missing: it just does not sound)
	int fx_engine = NO_FX;
	int fx_drift = NO_FX;
	int fx_crash = NO_FX;
	int fx_beep = NO_FX;
	int fx_go = NO_FX;
	int fx_lap = NO_FX;
	int fx_finish = NO_FX;

	float nitro_pitch = 0.0f;   // smoothed extra engine pitch from the nitro
	int last_beep = 0;          // countdown number that already beeped
	Timer crash_timer;          // time since the last crash sound

	Night night; // dark layer + car lights

	int debug_selected = 0; // value of the debug panel the keys change

private: 
	// How far a car is in the race: waypoints passed (laps included), minus a bit for the distance left to the next one
	float RaceScore(const Car* car) const;

	// Player's place right now: 1 + rivals ahead of him
	int GetPlayerPosition() const;

	// Engine and drift loops of the player's car (only while racing)
	void UpdateCarSounds();

	// Rivals: AI input and race progress (while racing and after the player finishes)
	void UpdateRivals();

	void DrawIntro() const;

	// Freezes or unfreezes the race: physics, clocks, car sounds, quieter music
	void SetPaused(bool p);
	// Pause only makes sense while cars are moving (not in menus or in the editor)
	bool CanPause() const;

	// F1 panel: Q/E change the selected value, 1-4 select it, 0 resets all
	void UpdateDebugPanel();
	void DrawDebugPanel() const;
};