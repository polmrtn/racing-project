#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModulePhysics.h"

#include <algorithm>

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
	LOG("Loading game scene");
	// Player car, at the start of the road (temporary position until we have the track)
	player = new Car(App->physics->CreateRectangle(SCREEN_WIDTH / 2, 0, CAR_HALF_WIDTH, CAR_HALF_HEIGHT));
	AddEntity(player);

	return true;
}

// Unload assets
bool ModuleGame::CleanUp()
{
	LOG("Unloading game scene");

	DestroyAllEntities();
	player = NULL; 

	return true;
}

update_status ModuleGame::Update()
{
	// Temporary floor grid: without a track, it shows that the car moves
	for (int i = -50; i <= 50; ++i)
	{
		DrawLine(i * 100, -5000, i * 100, 5000, LIGHTGRAY);
		DrawLine(-5000, i * 100, 5000, i * 100, LIGHTGRAY);
	}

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
		{
			CarInput input;
			input.accelerate = true;
			player->SetInput(input);
		}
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
		App->renderer->FollowTarget((float)x, (float)y);
	}

	for (PhysicEntity* entity : entities)
		entity->Update();

	return UPDATE_CONTINUE;
}

// Runs after the physics debug draw: the world is done, now the HUD
update_status ModuleGame::PostUpdate()
{
	App->renderer->EndWorld();
	DrawUI();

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
		DrawText("RACING (E to finish)", 140, 20, 24, BLACK);
		break;

	case GameState::RESULT:
		DrawText("FINISH! ENTER to restart", 105, 450, 26, BLACK);
		break;
	}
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