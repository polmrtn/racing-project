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

#define COUNTDOWN_SECONDS 0.0 //3.0 // 3, 2, 1... before the race starts
#define RACE_LAPS 1 // laps to finish the race
#define AI_LANE_OFFSET 25.0f   // px from the center line to the left/right lanes

enum class GameState
{
	TITLE_SCREEN,      // title screen, waiting for Enter
	COUNTDOWN,  // 3, 2, 1: cars can't move yet
	RACING,     // the race is on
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
	
	Car* player; // also in entities: kept here to follow it with the camera
	PlayerController player_controller; // reads the keyboard for the player car

	std::vector<Car*> rivals; // also in entities: kept here to drive them
	std::vector<AIController> ais; // one per rival (same order): each one remembers its own drift
	std::vector<Vector2> lanes[3];  // left, center, right: the lines the rivals follow

	Track track; // circuit image + waypoints
	TrackEditor editor; // F2: waypoint editor (debug tool)
};