#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModulePhysics.h"

#include <algorithm>


// Start of the race: just below the finish line, on the bottom right straight (track pixels)
#define START_X 1330
#define START_Y 4720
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
	editor.Init(&track, TRACK_WAYPOINTS, TRACK_BARRIERS);
	CreateWalls();

	App->renderer->SetBackgroundColor(Color{ 20, 45, 25, 255 }); //provisional, dark grass
	
	// Player car, at the start of the road (temporary position until we have the track)
	player = new Car(App->physics->CreateRectangle(START_X, START_Y, CAR_HALF_WIDTH, CAR_HALF_HEIGHT));
	AddEntity(player);

	return true;
}

// Unload assets
bool ModuleGame::CleanUp()
{
	DestroyAllEntities();
	player = NULL; 
	track.Unload();

	return true;
}

update_status ModuleGame::Update()
{
	// F2 editor: reads its keys and moves the camera itself while it is open
	editor.Update(App->renderer->camera);

	// Track first: everything else is drawn on top of it
	track.Draw();

	if (editor.IsActive())
	{
		// Game paused: no orders, the car rolls to a stop by drag
		if (player != NULL)
			player->SetInput(CarInput());
	}
	else
	{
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
			if (player != NULL)
				player->SetInput(player_controller.GetInput());
			if (IsKeyPressed(KEY_E))
				ChangeState(GameState::RESULT);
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
		DrawText("RACING (E to finish)", 140, 20, 24, WHITE);
		DrawNitroBar();
		break;

	case GameState::RESULT:
		DrawText("FINISH! ENTER to restart", 105, 450, 26, BLACK);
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

