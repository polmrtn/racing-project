#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModulePhysics.h"

#include <algorithm>

// Starting grid, behind the finish line (2 columns, 3 rows). The rivals first, the player in the last slot
static const Vector2 grid[] = {
	{ 1300.0f, 4670.0f }, { 1360.0f, 4670.0f },
	{ 1300.0f, 4730.0f }, { 1360.0f, 4730.0f },
	{ 1300.0f, 4790.0f }, { 1360.0f, 4790.0f },
};

// Rivals: placeholder colors and engine strength (a bit different so they spread out)
static const Color rival_colors[] = { BLUE, GREEN, PURPLE, ORANGE, SKYBLUE };
static const float rival_engines[] = { 1.0f, 1.03f, 1.06f, 1.08f, 1.1f };
#define RIVAL_COUNT 5
#define PLAYER_SLOT RIVAL_COUNT // the player starts last: the rivals take the first slots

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
	night.Init(SCREEN_WIDTH, SCREEN_HEIGHT);
	lanes[0] = track.BuildLane(-AI_LANE_WIDTH);
	lanes[1] = track.BuildLane(0.0f);
	lanes[2] = track.BuildLane(AI_LANE_WIDTH);
	editor.Init(&track, TRACK_WAYPOINTS, TRACK_BARRIERS);
	CreateWalls();
	CreateRoad();

	App->renderer->SetBackgroundColor(Color{ 20, 45, 25, 255 }); //provisional, dark grass

	// Player car, on the first slot of the grid
	player = new Car(App->physics->CreateCapsule((int)grid[PLAYER_SLOT].x, (int)grid[PLAYER_SLOT].y, CAR_HALF_WIDTH, CAR_HALF_HEIGHT));
	AddEntity(player);
	cars.push_back(player);

	// Rivals on the next slots
	for (int i = 0; i < RIVAL_COUNT; ++i)
	{
		Vector2 slot = grid[i];
		Car* rival = new Car(App->physics->CreateCapsule((int)slot.x, (int)slot.y, CAR_HALF_WIDTH, CAR_HALF_HEIGHT),
			rival_colors[i], rival_engines[i]);
		rivals.push_back(rival);
		ais.push_back(AIController(((i % 3) - 1) * AI_LANE_WIDTH)); // lanes -1, 0, +1
		cars.push_back(rival);
		AddEntity(rival);
	}

	// Sounds: the id of each one is kept in its variable
	fx_engine = App->audio->LoadFx("Assets/audio/fx/engine.wav");
	fx_drift = App->audio->LoadFx("Assets/audio/fx/drift.wav");
	fx_crash = App->audio->LoadFx("Assets/audio/fx/crash.wav");
	fx_beep = App->audio->LoadFx("Assets/audio/fx/beep.wav");
	fx_go = App->audio->LoadFx("Assets/audio/fx/beep.wav");    // same beep...
	fx_lap = App->audio->LoadFx("Assets/audio/fx/lap.wav");
	fx_finish = App->audio->LoadFx("Assets/audio/fx/finish.wav");

	App->audio->PlayMusic(MUSIC_RACE, MUSIC_VOLUME);
	App->audio->SetMusicLoop(MUSIC_LOOP_START, MUSIC_LOOP_END);
	App->audio->SetFxPitch(fx_go, GO_PITCH);                    // ...higher: the start signal

	return true;
}

// Unload assets
bool ModuleGame::CleanUp()
{
	DestroyAllEntities();
	player = NULL; 
	rivals.clear(); // they were deleted with the rest of the entities
	cars.clear();
	ais.clear();
	track.Unload();
	night.Unload();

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
		{
			// A beep each time the number shown changes (3, 2, 1)
			int number = (int)(COUNTDOWN_SECONDS - state_timer.ReadSec()) + 1;
			if (number != last_beep && number > 0)
			{
				App->audio->PlayFx(fx_beep);
				last_beep = number;
			}

			if (state_timer.ReadSec() >= COUNTDOWN_SECONDS)
			{
				App->audio->PlayFx(fx_go);
				ChangeState(GameState::RACING);
			}
			break;
		}

		case GameState::RACING:
			for (int i = 0; i < (int)rivals.size(); ++i)
			{
				rivals[i]->SetInput(ais[i].GetInput(*rivals[i], track.waypoints, cars));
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
						App->audio->PlayFx(fx_finish);
						race_time = (float)race_timer.ReadSec();
						final_position = GetPlayerPosition();
						ChangeState(GameState::RESULT);
					}
					else
						App->audio->PlayFx(fx_lap);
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

	UpdateCarSounds();

	return UPDATE_CONTINUE;
}

// Runs after the physics debug draw: the world is done, now the HUD
update_status ModuleGame::PostUpdate()
{
	App->renderer->EndWorld();

	// Night over the world, under the HUD. Debug (F1) and the editor (F2) see everything lit
	if (!App->physics->IsDebug() && !editor.IsActive())
		night.Draw(App->renderer->camera, cars);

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
	{
		ResetRace();
		last_beep = 0;
	}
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

// 1 -> "1st", 2 -> "2nd", 3 -> "3rd", 4.. -> "4th"
static const char* Ordinal(int n)
{
	const char* suffix = "th";
	if (n == 1) suffix = "st";
	else if (n == 2) suffix = "nd";
	else if (n == 3) suffix = "rd";
	return TextFormat("%d%s", n, suffix);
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
		// "GO!" for a moment right after the countdown (state_timer restarted when RACING began)
		if (state_timer.ReadSec() < GO_SHOW_TIME)
			DrawText("GO!", 215, 420, 60, GREEN);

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
			DrawText(TextFormat("POS  %d/%d", GetPlayerPosition(), (int)rivals.size() + 1), 10, 152, 24, WHITE);
		}
		break;

	case GameState::RESULT:
		DrawText(final_position == 1 ? "YOU WIN!" : "FINISH!", 170, 330, 40, final_position == 1 ? GOLD : WHITE);
		DrawText(TextFormat("POSITION  %s", Ordinal(final_position)), 160, 390, 26, WHITE);
		DrawText(TextFormat("TOTAL  %s", FormatTime(race_time)), 160, 440, 26, WHITE);
		DrawText(TextFormat("BEST LAP  %s", FormatTime(best_lap)), 140, 475, 26, GOLD);
		DrawText("ENTER to restart", 165, 540, 22, LIGHTGRAY);
		break;
	}

	// Debug: where the song is (to check the loop points)
	if (App->physics->IsDebug())
		DrawText(TextFormat("MUSIC %.1f s", App->audio->GetMusicTime()), 10, 180, 20, YELLOW);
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

	// Crash: the player hits a wall or another car fast enough. The cooldown stops one hit
	// (several contacts in a row) from sounding many times
	bool player_hit = (bodyA->entity == player) &&
		(bodyB->entity->GetType() == EntityType::WALL || bodyB->entity->GetType() == EntityType::CAR);

	if (player_hit && crash_timer.ReadSec() > CRASH_COOLDOWN &&
		player->body->body->GetLinearVelocity().Length() > CRASH_MIN_SPEED)
	{
		App->audio->PlayFx(fx_crash);
		crash_timer.Start();
	}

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
		player->ResetTo(grid[PLAYER_SLOT].x, grid[PLAYER_SLOT].y, 0.0f); // facing up, behind the finish line

	for (int i = 0; i < (int)rivals.size(); ++i) {
		rivals[i]->ResetTo(grid[i].x, grid[i].y, 0.0f);
		ais[i] = AIController(((i % 3) - 1) * AI_LANE_WIDTH); // forget the last race (drift, steering, lane...)
	}

	last_lap = -1.0f;
	race_time = 0.0f;
	// best_lap is NOT reset: it is the best of the whole session
}

float ModuleGame::RaceScore(const Car* car) const
{
	int count = (int)track.waypoints.size();
	if (count < 2)
		return 0.0f;

	const RaceProgress& progress = car->progress;

	// Waypoints passed: full laps + the current one. After the last waypoint "next" goes back to 0,
	// but the lap is only counted at the finish line: in between, 0 means "count", not the start
	int next = progress.next_waypoint;
	if (progress.started && next == 0)
		next = count;
	float passed = progress.started ? (float)(progress.laps * count + next) : 0.0f;

	// Same waypoint: the one closer to it is ahead. Divided by 1000 so it never weighs more than one waypoint
	int x, y;
	car->body->GetPosition(x, y);
	Vector2 target = track.waypoints[progress.next_waypoint];
	float dx = target.x - x, dy = target.y - y;

	return passed - sqrtf(dx * dx + dy * dy) / 1000.0f;
}

int ModuleGame::GetPlayerPosition() const
{
	if (player == NULL)
		return 1;

	float mine = RaceScore(player);
	int position = 1;
	for (const Car* rival : rivals)
	{
		if (RaceScore(rival) > mine)
			++position;
	}
	return position;
}

void ModuleGame::UpdateCarSounds()
{
	bool racing = (state == GameState::COUNTDOWN || state == GameState::RACING) && !editor.IsActive();

	if (player == NULL || !racing)
	{
		App->audio->StopFx(fx_engine);
		App->audio->StopFx(fx_drift);
		nitro_pitch = 0.0f;
		return;
	}

	// Engine: always on, higher the faster we go. Speed / top speed = 0..1 (over 1 with nitro)
	float speed = player->body->body->GetLinearVelocity().Length();
	float revs = speed / CAR_TOP_SPEED;

	// Nitro: an extra kick in the pitch right away (the speed alone rises too slowly to hear it)
	float target = player->IsNitroOn() ? ENGINE_NITRO_PITCH : 0.0f;
	float t = fminf(ENGINE_PITCH_SMOOTH * fminf(GetFrameTime(), 0.25f), 1.0f);
	nitro_pitch += (target - nitro_pitch) * t;

	App->audio->SetFxPitch(fx_engine, ENGINE_PITCH_MIN + (ENGINE_PITCH_MAX - ENGINE_PITCH_MIN) * revs + nitro_pitch);
	App->audio->LoopFx(fx_engine);

	// Tire screech: only while drifting
	if (player->IsDrifting())
		App->audio->LoopFx(fx_drift);
	else
		App->audio->StopFx(fx_drift);
}