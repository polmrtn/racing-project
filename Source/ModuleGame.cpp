#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModulePhysics.h"

#include <algorithm>

// Starting grid, behind the finish line (2 columns, 3 rows). Slot 0 is the player
static const Vector2 grid[] = {
	{ 1300.0f, 4670.0f }, { 1360.0f, 4670.0f },
	{ 1300.0f, 4730.0f }, { 1360.0f, 4730.0f },
	{ 1300.0f, 4790.0f }, { 1360.0f, 4790.0f },
};

// Rivals: placeholder colors and engine strength (a bit different so they spread out)
static const Color rival_colors[] = { BLUE, GREEN, PURPLE, ORANGE, SKYBLUE };
static const float rival_engines[] = { 1.0f, 1.03f, 1.06f, 1.08f, 1.1f };
#define RIVAL_COUNT 5

#define TRACK_IMAGE     "Assets/track/track_00.png"
#define TRACK_WAYPOINTS "Assets/track/track_00.txt"
#define TRACK_BARRIERS  "Assets/track/track_00_barriers.txt"

ModuleGame::ModuleGame(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	state = GameState::TITLE_SCREEN;
	player = NULL;
}

ModuleGame::~ModuleGame()
{
}

// Load assets and build the scene
bool ModuleGame::Start()
{
	track.Load(TRACK_IMAGE, TRACK_WAYPOINTS, TRACK_BARRIERS);
	lanes[0] = track.BuildLane(-AI_LANE_OFFSET);
	lanes[1] = track.BuildLane(0.0f);
	lanes[2] = track.BuildLane(AI_LANE_OFFSET);
	editor.Init(&track, TRACK_WAYPOINTS, TRACK_BARRIERS);
	CreateWalls();
	CreateRoad();

	App->renderer->SetBackgroundColor(Color{ 20, 45, 25, 255 }); //provisional, dark grass
	
	// Player car, on the first slot of the grid
	player = new Car(App->physics->CreateCapsule((int)grid[0].x, (int)grid[0].y, CAR_HALF_WIDTH, CAR_HALF_HEIGHT));
	AddEntity(player);

	// Rivals on the next slots
	for (int i = 0; i < RIVAL_COUNT; ++i)
	{
		Vector2 slot = grid[i + 1];
		Car* rival = new Car(App->physics->CreateCapsule((int)slot.x, (int)slot.y, CAR_HALF_WIDTH, CAR_HALF_HEIGHT),
			rival_colors[i], rival_engines[i]);
		rivals.push_back(rival);
		ais.push_back(AIController());
		AddEntity(rival);
	}

	return true;
}

// Unload assets
bool ModuleGame::CleanUp()
{
	DestroyAllEntities();
	player = NULL; 
	rivals.clear(); // they were deleted with the rest of the entities
	ais.clear();
	track.Unload();

	return true;
}

update_status ModuleGame::Update()
{
	// F2 editor: reads its keys and moves the camera itself while it is open
	editor.Update(App->renderer->camera);

	// Track first: everything else is drawn on top of it
	track.Draw();

	// Debug: the lanes the rivals follow (over the road, under the cars)
	if (App->physics->IsDebug())
	{
		for (int l = 0; l < 3; ++l)
			for (size_t i = 0; i < lanes[l].size(); ++i)
				DrawLineV(lanes[l][i], lanes[l][(i + 1) % lanes[l].size()], SKYBLUE);
	}

	if (editor.IsActive())
	{
		// Game paused: no orders, the car rolls to a stop by drag
		if (player != NULL)
			player->SetInput(CarInput());
		for (Car* rival : rivals)
			rival->SetInput(CarInput()); // no orders unless racing (RACING gives them below)
	}
	else
	{
		for (Car* rival : rivals)
			rival->SetInput(CarInput()); // no orders unless racing (RACING gives them below)

		switch (state)
		{
		case GameState::TITLE_SCREEN:
			if (IsKeyPressed(KEY_ENTER))
				ChangeState(GameState::COUNTDOWN);
			break;

		case GameState::COUNTDOWN:
			if (state_timer.ReadSec() >= COUNTDOWN_SECONDS)
				ChangeState(GameState::RACING);
			break;

		case GameState::RACING:
			for (int i = 0; i < (int)rivals.size(); ++i)
			{
				rivals[i]->SetInput(ais[i].GetInput(*rivals[i], lanes[i % 3]));
				UpdateProgress(rivals[i]);
			}
			if (player != NULL)
			{
				player->SetInput(player_controller.GetInput());

				bool was_started = player->progress.started;
				bool lap_done = UpdateProgress(player);

				// First time over the finish line: the clocks start
				if (!was_started && player->progress.started)
				{
					lap_timer.Start();
					race_timer.Start();
				}

				// Lap completed: save its time, keep the best one, next lap
				if (lap_done)
				{
					last_lap = (float)lap_timer.ReadSec();
					if (best_lap < 0.0f || last_lap < best_lap)
						best_lap = last_lap;
					lap_timer.Start();

					if (player->progress.laps >= RACE_LAPS)
					{
						race_time = (float)race_timer.ReadSec();
						ChangeState(GameState::RESULT);
					}
				}
			}
			break;

		case GameState::RESULT:
			if (IsKeyPressed(KEY_ENTER))
				ChangeState(GameState::TITLE_SCREEN);
			break;
		}

		// The camera follows the player car
		if (player != NULL)
		{
			int x, y;
			player->body->GetPosition(x, y);
			App->renderer->FollowTarget((float)x, (float)y, player->GetHeading());
		}
	}

	for (PhysicEntity* entity : entities)
		entity->Update();

	// Waypoints on top of the map and the cars
	editor.DrawWorld();

	return UPDATE_CONTINUE;
}

// Runs after the physics debug draw: the world is done, now the HUD
update_status ModuleGame::PostUpdate()
{
	App->renderer->EndWorld();
	DrawUI();
	editor.DrawScreen();

	return UPDATE_CONTINUE;
}


void ModuleGame::ChangeState(GameState new_state)
{
	state = new_state;
	state_timer.Start();
	LOG("Game state: %d", (int)state);

	// Every race starts clean
	if (state == GameState::COUNTDOWN)
		ResetRace();
}

// Seconds -> "m:ss.cc" (e.g. 83.456 -> "1:23.45")
static const char* FormatTime(float seconds)
{
	if (seconds < 0.0f)
		return "--:--.--";

	int minutes = (int)(seconds / 60.0f);
	float rest = seconds - minutes * 60.0f;
	return TextFormat("%d:%05.2f", minutes, rest);
}

// Time, position, nitro... (screen coordinates, does not move with the camera)
void ModuleGame::DrawUI() const
{
	switch (state)
	{
	case GameState::TITLE_SCREEN:
		DrawText("PRESS ENTER", 170, 450, 30, BLACK);
		break;

	case GameState::COUNTDOWN:
	{
		// 3, 2, 1 from the time left
		int number = (int)(COUNTDOWN_SECONDS - state_timer.ReadSec()) + 1;
		DrawText(TextFormat("%d", number), 255, 420, 60, RED);
		break;
	}

	case GameState::RACING:
		DrawNitroBar();
		if (player != NULL)
		{
			// Before the start line the clocks are not running yet
			float lap_now = player->progress.started ? (float)lap_timer.ReadSec() : 0.0f;
			int lap_shown = player->progress.started ? player->progress.laps + 1 : 1;

			DrawText(TextFormat("LAP %d/%d", lap_shown < RACE_LAPS ? lap_shown : RACE_LAPS, RACE_LAPS), 10, 50, 24, WHITE);
			DrawText(TextFormat("TIME  %s", FormatTime(lap_now)), 10, 80, 20, WHITE);
			DrawText(TextFormat("LAST  %s", FormatTime(last_lap)), 10, 104, 20, LIGHTGRAY);
			DrawText(TextFormat("BEST  %s", FormatTime(best_lap)), 10, 128, 20, GOLD);
		}
		break;

	case GameState::RESULT:
		DrawText("FINISH!", 190, 380, 40, WHITE);
		DrawText(TextFormat("TOTAL  %s", FormatTime(race_time)), 160, 440, 26, WHITE);
		DrawText(TextFormat("BEST LAP  %s", FormatTime(best_lap)), 140, 475, 26, GOLD);
		DrawText("ENTER to restart", 165, 540, 22, LIGHTGRAY);
		break;
	}
}

// Nitro bar at the bottom of the screen (placeholder until the art team's HUD)
void ModuleGame::DrawNitroBar() const
{
	if (player == NULL)
		return;

	const int width = 200, height = 16;
	const int x = (SCREEN_WIDTH - width) / 2; // centered
	const int y = SCREEN_HEIGHT - 50;

	// Frame
	DrawRectangle(x - 2, y - 2, width + 4, height + 4, BLACK);
	DrawRectangle(x, y, width, height, DARKGRAY);

	// Fill: as long as the charge (0..1). Brighter while the nitro is on
	Color fill = player->IsNitroOn() ? SKYBLUE : BLUE;
	DrawRectangle(x, y, (int)(width * player->GetNitro()), height, fill);

	DrawText("NITRO", x, y - 22, 18, WHITE);
}

// Never create or destroy bodies here: the world is locked during Step()
void ModuleGame::OnCollision(PhysBody* bodyA, PhysBody* bodyB)
{
	// Bodies without an entity (e.g. Box2D's ground for the mouse joint)
	if (bodyA->entity == NULL || bodyB->entity == NULL)
		return;

	// Car enters a piece of road (only when A is the car, so it counts once)
	if (bodyA->entity->GetType() == EntityType::CAR && bodyB->entity->GetType() == EntityType::ROAD)
		((Car*)bodyA->entity)->OnRoadEnter();
}

void ModuleGame::OnCollisionEnd(PhysBody* bodyA, PhysBody* bodyB)
{
	if (bodyA->entity == NULL || bodyB->entity == NULL)
		return;

	// Car leaves a piece of road
	if (bodyA->entity->GetType() == EntityType::CAR && bodyB->entity->GetType() == EntityType::ROAD)
		((Car*)bodyA->entity)->OnRoadExit();
}

void ModuleGame::AddEntity(PhysicEntity* entity)
{
	entity->body->entity = entity;
	entity->body->listener = this;
	entities.push_back(entity);
}

void ModuleGame::DestroyEntity(PhysicEntity* entity)
{
	entities.erase(std::find(entities.begin(), entities.end(), entity));
	App->physics->DestroyBody(entity->body);
	delete entity;
}

void ModuleGame::DestroyAllEntities()
{
	for (PhysicEntity* entity : entities)
	{
		App->physics->DestroyBody(entity->body);
		delete entity;
	}
	entities.clear();
}

void ModuleGame::CreateWalls()
{
	// Guardrails drawn in the editor
	for (const std::vector<Vector2>& barrier : track.barriers)
	{
		if (barrier.size() >= 2)
			AddEntity(new Wall(App->physics->CreateWall(barrier.data(), (int)barrier.size())));
	}

	// Map limits: a closed rectangle around the whole image
	Vector2 limits[4] = {
		{ 0.0f, 0.0f },
		{ track.GetWidth(), 0.0f },
		{ track.GetWidth(), track.GetHeight() },
		{ 0.0f, track.GetHeight() }
	};
	AddEntity(new Wall(App->physics->CreateWall(limits, 4, true)));
}

void ModuleGame::CreateRoad()
{
	// A loop needs at least 2 waypoints
	if (track.waypoints.size() < 2)
		return;

	AddEntity(new Road(App->physics->CreateRoad(track.waypoints.data(), (int)track.waypoints.size(), ROAD_WIDTH)));
}

bool ModuleGame::UpdateProgress(Car* car)
{
	int count = (int)track.waypoints.size();
	if (count < 2)
		return false;

	RaceProgress& progress = car->progress;

	int x, y;
	car->body->GetPosition(x, y);

	// Any waypoint in the next stretch of road counts, not only the next one:
	// going a bit wide and missing one does not block the lap.
	// Keep the furthest one reached (k = how many waypoints ahead of "next")
	int reached = -1;
	float along = 0.0f; // px of road from "next" to the waypoint being checked
	for (int k = 0; k < count && along <= WAYPOINT_SKIP_DISTANCE; ++k)
	{
		int i = (progress.next_waypoint + k) % count;
		float dx = track.waypoints[i].x - x;
		float dy = track.waypoints[i].y - y;

		if (sqrtf(dx * dx + dy * dy) <= WAYPOINT_REACH_RADIUS)
			reached = k;

		Vector2 next = track.waypoints[(i + 1) % count];
		along += sqrtf((next.x - track.waypoints[i].x) * (next.x - track.waypoints[i].x) +
			(next.y - track.waypoints[i].y) * (next.y - track.waypoints[i].y));
	}

	if (reached < 0)
		return false; // none reached yet

	// Did we pass the finish line (waypoint 0) in this jump? From "next" to "next + reached"
	bool at_finish_line = (progress.next_waypoint == 0) || (progress.next_waypoint + reached >= count);

	// Everything up to the reached waypoint is done: aim at the one after it
	progress.next_waypoint = (progress.next_waypoint + reached + 1) % count;

	if (!at_finish_line)
		return false;

	// Finish line: the first time it only starts the race, after that it is a full lap
	if (!progress.started)
	{
		progress.started = true;
		return false;
	}

	++progress.laps;
	return true;
}

void ModuleGame::ResetRace()
{
	if (player != NULL)
		player->ResetTo(grid[0].x, grid[0].y, 0.0f); // facing up, behind the finish line

	for (int i = 0; i < (int)rivals.size(); ++i) {
		rivals[i]->ResetTo(grid[i + 1].x, grid[i + 1].y, 0.0f);
		ais[i] = AIController(); // forget the last race's drift and steering
	}

	last_lap = -1.0f;
	race_time = 0.0f;
	// best_lap is NOT reset: it is the best of the whole session
}