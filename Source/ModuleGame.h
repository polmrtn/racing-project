#pragma once

#include "Globals.h"
#include "Module.h"
#include "raylib.h"
#include <vector>

#include "Timer.h"
#include "Track.h"
#include "TrackEditor.h"
#include "Night.h"
#include "TireMarks.h"
#include "Smoke.h"
#include "ModuleAudio.h"
#include "Entities/Entity.h"
#include "Entities/Car.h"
#include "Entities/Wall.h"
#include "Entities/Road.h"
#include "Controllers/PlayerController.h"
#include "Controllers/AIController.h"
#include "Forest.h"
#include "Entities/Cone.h"

// Race
#define COUNTDOWN_SECONDS 3.0f   // 3, 2, 1... before the race starts
#define RACE_LAPS 3              // laps to finish the race
#define TRACK_COUNT 2            // tracks to choose from (see track_list in ModuleGame.cpp)
#define TRACK_PREVIEW_WIDTH  180  // px of the track's miniature on the select screen
#define TRACK_PREVIEW_HEIGHT 600
#define GO_SHOW_TIME 1.0f        // s the "GO!" stays on screen after the countdown
#define FINISH_STOP_SPEED 0.2f   // m/s: below this the player's car counts as stopped -> result screen
#define KMH_PER_MS 40.0f         // game m/s -> km/h shown to the player (4.5 m/s = 180 km/h): our cars are small, so scaled up

// Screens
#define INTRO_IMAGE "Assets/intro/INTRO.png" // optional: if it exists it is drawn instead of the placeholder text
#define INTRO_FADE_TIME 1.5f              // s of fade in from black

// Twinkling stars over the intro image: each one lights up, fades out, and later shows up somewhere else
#define INTRO_STAR_IMAGE "Assets/intro/star.png"
#define INTRO_STAR_COUNT 6         // stars at the same time (at most)
#define INTRO_STAR_SIZE_MIN 20.0f  // px on screen (width: the height keeps the image's proportions)
#define INTRO_STAR_SIZE_MAX 36.0f
#define INTRO_STAR_APPEAR_TIME 0.6f // s to light up (0 = at once)
#define INTRO_STAR_FADE_MIN 1.6f   // s to fade out
#define INTRO_STAR_FADE_MAX 2.8f
#define INTRO_STAR_DELAY_MIN 0.5f  // s hidden before appearing again
#define INTRO_STAR_DELAY_MAX 2.5f
#define INTRO_STAR_MIN_DISTANCE 110.0f // px: a new star tries not to appear closer than this to a visible one
// Where they can appear, as parts of the intro image (0..1): the sky, but not over the title and the names
#define INTRO_STAR_SKY_BOTTOM 0.58f
#define INTRO_TEXT_LEFT   0.16f
#define INTRO_TEXT_RIGHT  0.84f
#define INTRO_TEXT_TOP    0.14f
#define INTRO_TEXT_BOTTOM 0.56f
#define PAUSE_MUSIC_FACTOR 0.4f           // music volume while paused, as a part of the normal one

// Music
#define MUSIC_RACE "Assets/audio/music/music_race.ogg"
#define MUSIC_VOLUME 0.5f
#define MUSIC_LOOP_START 0.0f    // s: where the loop starts again
#define MUSIC_LOOP_END   200.0f  // s: just before the fade-out

// Sound effects
#define GO_PITCH 1.5f            // the start beep: the countdown beep, higher
#define CRASH_MIN_SPEED 2.0f     // m/s: slower bumps make no sound
#define CRASH_COOLDOWN 0.3f      // s between crash sounds (one hit touches several times)
#define ENGINE_PITCH_MIN 0.8f    // engine pitch stopped
#define ENGINE_PITCH_MAX 1.6f    // engine pitch at top speed (more with nitro)
#define ENGINE_NITRO_PITCH 0.3f  // extra engine pitch while the nitro is on
#define ENGINE_PITCH_SMOOTH 6.0f // how fast the extra pitch comes and goes

// Camera
#define SHAKE_CRASH 5.0f         // px of shake for a crash at top speed (less when slower)
#define SHAKE_NITRO 1.5f         // px of soft wobble while the nitro is on

// One image per car: [0] is the player, [1..5] are the rivals
#define CAR_SPRITE_COUNT 6

#define CONE_IMAGE "Assets/props/cone.png"
#define CONE_MIN_TURN  (80.0f * DEG2RAD)   // only curves sharper than this get a cone
#define CONE_HAIRPIN   (150.0f * DEG2RAD)  // sharper than this: three cones along the inside
#define CONE_OFFSET    71.0f               // px from the centerline: on the shoulder, just off the asphalt

enum class GameState
{
	INTRO,      // opening screen (game name and team): Enter starts the race, Esc quits
	TRACK_SELECT,  // choose the track with left/right, Enter starts the race, Esc back to the intro
	COUNTDOWN,  // 3, 2, 1: cars can't move yet
	RACING,     // the race is on
	FINISHING,  // the player crossed the line: an autopilot slows his car down
	RESULT      // race finished: show the result
};

class PhysBody;

// A twinkling star on the intro screen
struct IntroStar
{
	Vector2 position = { 0.0f, 0.0f }; // center, screen px
	float size = 0.0f;                 // px wide
	float fade_time = 1.0f;            // s it takes to fade out (after lighting up)
	float age = 0.0f;                  // s since it appeared
	float delay = 1.0f;                // s hidden before it appears again (> 0: hidden)
};

class ModuleGame : public Module
{
public:
	ModuleGame(Application* app, bool start_enabled = true);
	~ModuleGame();

	bool Start();
	update_status Update();
	update_status PostUpdate();
	bool CleanUp();

	void OnCollision(PhysBody* bodyA, PhysBody* bodyB) override;
	void OnCollisionEnd(PhysBody* bodyA, PhysBody* bodyB) override;

private:
	// ---- Game flow ----

	// Changes the state and runs what happens when entering it
	void ChangeState(GameState new_state);
	// Cars back on the starting grid, progress, times, marks and smoke cleared
	void ResetRace();
	// Freezes or unfreezes the race: physics, clocks, car sounds, quieter music
	void SetPaused(bool p);
	// Pause only makes sense while cars are moving (not in menus or in the editor)
	bool CanPause() const;

	// ---- Scene ----

	// Every entity goes through here: it listens to its collisions
	void AddEntity(PhysicEntity* entity);
	void DestroyEntity(PhysicEntity* entity);
	void DestroyAllEntities();
	// Physical walls: one per barrier of the track + the map limits
	void CreateWalls();
	// Road sensors built from the waypoints
	void CreateRoad();
	// Everything that depends on the track: image, waypoints, barriers, and what is placed from them
	void LoadTrack(int index);
	// Destroys what LoadTrack made (walls, road, trunks, cones). The cars stay
	void UnloadTrack();

	// ---- Race ----

	// Rivals: AI input and race progress (while racing and after the player finishes)
	void UpdateRivals();
	// Moves the car's progress forward. Returns true the frame it completes a lap
	bool UpdateProgress(Car* car);
	// How far a car is in the race: waypoints passed (laps included), minus a bit for the distance left to the next one
	float RaceScore(const Car* car) const;
	// Player's place right now: 1 + rivals ahead of him
	int GetPlayerPosition() const;

	// ---- Sound ----

	// Engine and drift loops of the player's car (only while racing)
	void UpdateCarSounds();

	// ---- HUD and screens (drawn after the world, fixed on screen) ----

	void DrawUI() const;
	void DrawIntro() const;
	void DrawTrackSelect() const;
	// Where the intro image is drawn on the screen (scaled to fit, at the top, centered)
	Rectangle GetIntroImageRect() const;
	// Intro stars: all hidden, each one waiting a random time to appear
	void ResetIntroStars();
	// Intro stars: fade the visible ones, bring back the hidden ones when their wait is over
	void UpdateIntroStars();
	// Puts a star at a random free place of the sky, starting to light up
	void SpawnIntroStar(IntroStar& star) const;
	void DrawNitroBar() const;

	// F1 panel: Q/E change the selected value, 1-4 select it, 0 resets all
	void UpdateDebugPanel();
	void DrawDebugPanel() const;

	// A cone on the inside of each sharp curve, at its apex (three on hairpins)
	void PlaceCones();

	// ---- State ----

	GameState state = GameState::INTRO;
	Timer state_timer;      // time since we entered the current state
	bool paused = false;    // P / Esc during the race

	// ---- Scene ----

	std::vector<PhysicEntity*> entities;
	Track track;            // circuit image, waypoints and barriers
	int current_track = 0;  // index in track_list
	int selected_track = 0; // the one shown on the select screen (loaded when Enter is pressed)
	Texture2D track_previews[TRACK_COUNT] = { 0 }; // small copies of the track images for the select screen
	TrackEditor editor;     // F2: waypoint and barrier editor (debug tool)
	Night night;            // dark layer, car lights, street lamps
	TireMarks tire_marks;   // skid marks on the road
	Smoke smoke;            // drift smoke from the rear wheels
	std::vector<Vector2> lanes[3]; // left, center, right: only drawn with F1 (the AI computes its lane itself)
	Texture2D intro_texture = { 0 }; // id 0 = not loaded (no image yet): text placeholder
	Color intro_background = BLACK; // color of the intro image's corner: fills the screen where the image does not reach
	Texture2D star_texture = { 0 }; // id 0 = not loaded: no stars on the intro
	IntroStar intro_stars[INTRO_STAR_COUNT];
	Texture2D car_textures[CAR_SPRITE_COUNT] = { 0 }; // id 0 = not loaded: that car stays a colored box
	Forest forest; // trees on the grass
	Texture2D cone_texture = { 0 };
	std::vector<Cone*> cones;   // also in entities: kept here to reset them and light them

	// ---- Cars ----

	Car* player = NULL;                    // also in entities: kept here to drive it and follow it with the camera
	PlayerController player_controller;    // reads the keyboard for the player car
	AIController player_autopilot;         // drives the player's car after the finish line (steering only)
	std::vector<Car*> rivals;              // also in entities: kept here to drive them
	std::vector<AIController> ais;         // one per rival (same order): each one remembers its own drift and lane
	std::vector<Car*> cars;                // every car in the race (player + rivals), for the AI to see the others

	// ---- Race times (seconds). best_lap stays for the whole session; < 0 = no lap done yet ----

	Timer lap_timer;
	Timer race_timer;
	float last_lap = -1.0f;
	float best_laps[TRACK_COUNT] = { -1.0f, -1.0f }; // best lap of each track this session; < 0 = none yet
	float race_time = 0.0f;
	std::vector<float> lap_times; // each lap of this race, in order
	int final_position = 0;       // player's place when he crossed the finish line
	float top_speed = 0.0f;       // m/s: the fastest the player went this race

	// ---- Sound ids (NO_FX if the file is missing: it just does not sound) ----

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

	// ---- Debug panel ----

	int debug_selected = 0;     // value of the debug panel the keys change
};