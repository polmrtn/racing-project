#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModulePhysics.h"

#include <algorithm>

// Car images: [0] is the player, [1..5] are the rivals (same order as rival_colors)
static const char* car_sprites[CAR_SPRITE_COUNT] = {
	"Assets/cars/car1.png",
	"Assets/cars/car2.png",
	"Assets/cars/car3.png",
	"Assets/cars/car4.png",
	"Assets/cars/car5.png",
	"Assets/cars/car6.png"
};

// Rivals: placeholder colors (only used if their image is missing, matched to the images) and engine strength (a bit different so they spread out)
static const Color rival_colors[] = { GREEN, BLUE, ORANGE, PURPLE, GOLD };
static const float rival_engines[] = { 1.0f, 1.03f, 1.06f, 1.08f, 1.1f };
#define RIVAL_COUNT 5
#define PLAYER_SLOT RIVAL_COUNT // the player starts last: the rivals take the first slots

// Everything that changes from one track to another
struct TrackInfo
{
	const char* name;      // shown on the track select screen
	const char* image;
	const char* waypoints;
	const char* barriers;
	Vector2 grid[RIVAL_COUNT + 1]; // starting grid behind the finish line (2 columns, 3 rows): rivals first, the player last
};

static const TrackInfo track_list[TRACK_COUNT] = {
	{ "TRACK 1", "Assets/track/track_00.png", "Assets/track/track_00.txt", "Assets/track/track_00_barriers.txt",
		{ { 1300.0f, 4670.0f }, { 1360.0f, 4670.0f },
		  { 1300.0f, 4730.0f }, { 1360.0f, 4730.0f },
		  { 1300.0f, 4790.0f }, { 1360.0f, 4790.0f } } },
	{ "TRACK 2", "Assets/track/track_01.png", "Assets/track/track_01.txt", "Assets/track/track_01_barriers.txt",
		{ { 1295.0f, 4630.0f }, { 1355.0f, 4630.0f },
		  { 1287.0f, 4685.0f }, { 1347.0f, 4685.0f },
		  { 1275.0f, 4740.0f }, { 1335.0f, 4740.0f } } },
};

// Values the debug panel can change: name, where it lives, step per key press, limits, default
struct Tunable
{
	const char* name;
	float* value;
	float step, min, max, initial;
};
static Tunable tunables[] = {
	{ "GRIP",       &car_tuning.grip,       0.1f,  0.2f, 5.0f,  CAR_GRIP },
	{ "DRIFT GRIP", &car_tuning.drift_grip, 0.1f,  0.1f, 3.0f,  CAR_DRIFT_GRIP },
	{ "TURN RATE",  &car_tuning.turn_rate,  0.1f,  0.3f, 4.0f,  CAR_TURN_RATE },
	{ "TOP SPEED",  &car_tuning.top_speed,  0.25f, 2.0f, 10.0f, CAR_TOP_SPEED },
};
#define TUNABLE_COUNT 4

ModuleGame::ModuleGame(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	state = GameState::INTRO;
	player = NULL;
}

ModuleGame::~ModuleGame()
{
}

// Load assets and build the scene
// Load assets and build the scene
bool ModuleGame::Start()
{
	SetExitKey(KEY_NULL); // Esc pauses the game instead of closing the window
	forest.Load();        // only the tree images: where they go depends on the track
	if (FileExists(CONE_IMAGE))
		cone_texture = LoadTexture(CONE_IMAGE);

	// Intro image only if the art is there (no warning in the log while it is missing)
	if (FileExists(INTRO_IMAGE))
	{
		Image image = LoadImage(INTRO_IMAGE);
		intro_background = GetImageColor(image, 0, 0); // the empty space around the image gets this color
		intro_texture = LoadTextureFromImage(image);
		UnloadImage(image);

		// Big image drawn smaller: mipmaps + trilinear filter so it stays smooth
		GenTextureMipmaps(&intro_texture);
		SetTextureFilter(intro_texture, TEXTURE_FILTER_TRILINEAR);
	}
	if (FileExists(INTRO_STAR_IMAGE))
	{
		star_texture = LoadTexture(INTRO_STAR_IMAGE);
		GenTextureMipmaps(&star_texture);
		SetTextureFilter(star_texture, TEXTURE_FILTER_TRILINEAR);
	}

	night.Init(SCREEN_WIDTH, SCREEN_HEIGHT);
	LoadTrack(0); // image, waypoints, barriers, walls, road, cones, lamps, forest

	// Small copies of every track image for the select screen (the full image is only loaded when racing on it)
	for (int i = 0; i < TRACK_COUNT; ++i)
	{
		if (!FileExists(track_list[i].image))
			continue;
		Image image = LoadImage(track_list[i].image);
		ImageResize(&image, TRACK_PREVIEW_WIDTH, TRACK_PREVIEW_HEIGHT);
		track_previews[i] = LoadTextureFromImage(image);
		UnloadImage(image);
	}

	App->renderer->SetBackgroundColor(Color{ 20, 45, 25, 255 }); //provisional, dark grass

	// Starting grid of the loaded track
	const Vector2* grid = track_list[current_track].grid;

	//  Player car, on the last slot of the grid
	player = new Car(App->physics->CreateCapsule((int)grid[PLAYER_SLOT].x, (int)grid[PLAYER_SLOT].y, CAR_HALF_WIDTH, CAR_HALF_HEIGHT));
	AddEntity(player);
	cars.push_back(player);

	// Car sprites (if a file is missing, that car stays a colored box)
	for (int i = 0; i < CAR_SPRITE_COUNT; ++i)
	{
		if (!FileExists(car_sprites[i]))
			continue;

		// The image can have empty transparent margins: crop them, so the car itself fills the body
		Image image = LoadImage(car_sprites[i]);
		ImageAlphaCrop(&image, 0.0f);
		car_textures[i] = LoadTextureFromImage(image);
		UnloadImage(image);

		// Big image drawn small: mipmaps + trilinear filter so it does not flicker when shrunk
		GenTextureMipmaps(&car_textures[i]);
		SetTextureFilter(car_textures[i], TEXTURE_FILTER_TRILINEAR);
	}
	if (car_textures[0].id != 0)
		player->SetSprite(car_textures[0]);

	// Rivals on the first slots
	for (int i = 0; i < RIVAL_COUNT; ++i)
	{
		Vector2 slot = grid[i];
		Car* rival = new Car(App->physics->CreateCapsule((int)slot.x, (int)slot.y, CAR_HALF_WIDTH, CAR_HALF_HEIGHT),
			rival_colors[i], rival_engines[i]);
		if (i + 1 < CAR_SPRITE_COUNT && car_textures[i + 1].id != 0)
			rival->SetSprite(car_textures[i + 1]);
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
	fx_lap = App->audio->LoadFx("Assets/audio/fx/lap.wav");
	fx_finish = App->audio->LoadFx("Assets/audio/fx/finish.wav");
	fx_go = App->audio->LoadFx("Assets/audio/fx/beep.wav");    // same beep...
	App->audio->SetFxPitch(fx_go, GO_PITCH);                    // ...higher: the start signal
	App->audio->PlayMusic(MUSIC_RACE, MUSIC_VOLUME);
	App->audio->SetMusicLoop(MUSIC_LOOP_START, MUSIC_LOOP_END);

	ChangeState(GameState::INTRO); // starts the state timer now: the fade begins when the game is ready

	return true;
}

// Unload assets
bool ModuleGame::CleanUp()
{
	DestroyAllEntities();
	player = NULL; 
	rivals.clear(); // they were deleted with the rest of the entities
	cars.clear();
	cones.clear(); // deleted with the rest of the entities
	ais.clear();
	track.Unload();
	forest.Unload();
	night.Unload();

	if (intro_texture.id != 0)
		UnloadTexture(intro_texture);
	if (star_texture.id != 0)
		UnloadTexture(star_texture);
	for (int i = 0; i < CAR_SPRITE_COUNT; ++i)
	{
		if (car_textures[i].id != 0)
			UnloadTexture(car_textures[i]);
		car_textures[i] = { 0 };
	}
	if (cone_texture.id != 0)
		UnloadTexture(cone_texture);
	for (int i = 0; i < TRACK_COUNT; ++i)
	{
		if (track_previews[i].id != 0)
			UnloadTexture(track_previews[i]);
		track_previews[i] = { 0 };
	}

	return true;
}

update_status ModuleGame::Update()
{
	// F2 editor: reads its keys and moves the camera itself while it is open
	editor.Update(App->renderer->camera);
	UpdateDebugPanel();

	// Track first: everything else is drawn on top of it
	track.Draw();

	// Skid marks: on the road, under the cars (also drawn while paused)
	tire_marks.Draw();

	// Lamp posts on the ground (their light comes with the night layer)
	night.DrawLampPosts();

	// Debug: the lanes the rivals follow (over the road, under the cars)
	if (App->physics->IsDebug())
	{
		for (int l = 0; l < 3; ++l)
			for (size_t i = 0; i < lanes[l].size(); ++i)
				DrawLineV(lanes[l][i], lanes[l][(i + 1) % lanes[l].size()], SKYBLUE);
	}

	// Pause: P or Esc while racing
	if (CanPause() && (IsKeyPressed(KEY_P) || IsKeyPressed(KEY_ESCAPE)))
		SetPaused(!paused);

	if (paused)
	{
		// Enter: give up the race and go back to the intro
		if (IsKeyPressed(KEY_ENTER))
		{
			SetPaused(false);
			ChangeState(GameState::INTRO);
		}

		// Frozen: only draw (Update would charge/spend nitro and steer the cars)
		for (PhysicEntity* entity : entities)
			entity->Draw();
		smoke.Draw(); // over the cars

		// Trees over the cars and the smoke (a car off the road goes under them)
		forest.Draw(App->renderer->camera);

		UpdateCarSounds();
		return UPDATE_CONTINUE;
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
		case GameState::INTRO:
			UpdateIntroStars();
			if (IsKeyPressed(KEY_ENTER))
				ChangeState(GameState::TRACK_SELECT);
			else if (IsKeyPressed(KEY_ESCAPE))
				return UPDATE_STOP; // quit the game (Application stops and runs every CleanUp)
			break;

		case GameState::TRACK_SELECT:
			// Left/right: the previous/next track (wraps around)
			if (IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A))
				selected_track = (selected_track + TRACK_COUNT - 1) % TRACK_COUNT;
			if (IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D))
				selected_track = (selected_track + 1) % TRACK_COUNT;

			if (IsKeyPressed(KEY_ENTER))
			{
				// A different track: rebuild the world around the cars, then put them on its grid
				if (selected_track != current_track)
				{
					UnloadTrack();
					LoadTrack(selected_track);
					ResetRace();
				}
				ChangeState(GameState::COUNTDOWN);
			}
			else if (IsKeyPressed(KEY_ESCAPE))
				ChangeState(GameState::INTRO);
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
			UpdateRivals();
			if (player != NULL)
			{
				player->SetInput(player_controller.GetInput());
				// Top speed: only once the race clock runs (from the finish line)
				if (player->progress.started)
					top_speed = fmaxf(top_speed, player->body->body->GetLinearVelocity().Length());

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
					lap_times.push_back(last_lap);
					if (best_laps[current_track] < 0.0f || last_lap < best_laps[current_track])
						best_laps[current_track] = last_lap;
					lap_timer.Start();

					if (player->progress.laps >= RACE_LAPS)
					{
						App->audio->PlayFx(fx_finish);
						race_time = (float)race_timer.ReadSec();
						final_position = GetPlayerPosition();
						ChangeState(GameState::FINISHING);
					}
					else
						App->audio->PlayFx(fx_lap);
				}
			}
			break;

		case GameState::FINISHING:
		{
			UpdateRivals(); // the others keep racing

			// Player: the autopilot only steers along the road. No engine, nitro, drift or brake:
			// the drag slows the car down smoothly
			CarInput input = player_autopilot.GetInput(*player, track.waypoints, cars);
			input.accelerate = false;
			input.nitro = false;
			input.handbrake = false;
			input.brake = false;
			player->SetInput(input);
			UpdateProgress(player); // keeps "next waypoint" up to date: the autopilot plans from it

			if (player->body->body->GetLinearVelocity().Length() < FINISH_STOP_SPEED)
				ChangeState(GameState::RESULT);
			break;
		}

		case GameState::RESULT:
			if (IsKeyPressed(KEY_ENTER))
				ChangeState(GameState::INTRO);
			break;
		}

		// The camera follows the player car
		if (player != NULL)
		{
			int x, y;
			player->body->GetPosition(x, y);
			// Nitro: a soft constant shake (feels faster)
			if (player->IsNitroOn())
				App->renderer->Shake(SHAKE_NITRO);
			App->renderer->FollowTarget((float)x, (float)y, player->GetHeading());
		}
	}

	tire_marks.Update(cars);
	smoke.Update(cars);

	for (PhysicEntity* entity : entities)
		entity->Update();

	// Drift smoke over the cars
	smoke.Draw();

	// Trees over the cars and the smoke (a car off the road goes under them)
	forest.Draw(App->renderer->camera);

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
		night.Draw(App->renderer->camera, cars, cones);


	DrawUI();
	editor.DrawScreen();

	return UPDATE_CONTINUE;
}


void ModuleGame::ChangeState(GameState new_state)
{
	state = new_state;
	state_timer.Start();
	LOG("Game state: %d", (int)state);

	// Back to the intro: the race starts clean (cars on the grid) and the song from the start
	if (state == GameState::INTRO)
	{
		ResetRace();
		App->audio->RestartMusic();
		ResetIntroStars();
	}

	if (state == GameState::COUNTDOWN)
		last_beep = 0;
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

// Random float between min and max
static float RandomRange(float min, float max)
{
	return min + (max - min) * (float)GetRandomValue(0, 10000) / 10000.0f;
}

// Text centered horizontally on the screen
static void DrawTextCentered(const char* text, int y, int size, Color color)
{
	DrawText(text, (SCREEN_WIDTH - MeasureText(text, size)) / 2, y, size, color);
}

// Opening screen: fades in from black. The image if there is one, else the game name and the team
void ModuleGame::DrawIntro() const
{
	// Black over everything (the world is still drawn behind)
	DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, BLACK);

	// Fade in: 0 at first, 1 after INTRO_FADE_TIME
	float alpha = fminf((float)state_timer.ReadSec() / INTRO_FADE_TIME, 1.0f);

	if (intro_texture.id != 0)
	{
		// The image can have any size: scaled to fit the screen (whole, not stretched), at the top and centered.
		// The rest of the screen gets the image's background color: "PRESS ENTER" is drawn there
		DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(intro_background, alpha));

		Rectangle source = { 0.0f, 0.0f, (float)intro_texture.width, (float)intro_texture.height - 1.0f }; // without the last row: the export left a light line there
		DrawTexturePro(intro_texture, source, GetIntroImageRect(), { 0.0f, 0.0f }, 0.0f, Fade(WHITE, alpha));

		// Twinkling stars: they light up, then fade out slowly
		if (star_texture.id != 0)
		{
			Rectangle star_source = { 0.0f, 0.0f, (float)star_texture.width, (float)star_texture.height };
			for (const IntroStar& star : intro_stars)
			{
				if (star.delay > 0.0f)
					continue; // hidden, waiting to appear

				float star_alpha;
				if (star.age < INTRO_STAR_APPEAR_TIME)
					star_alpha = star.age / INTRO_STAR_APPEAR_TIME; // lighting up
				else
					star_alpha = 1.0f - (star.age - INTRO_STAR_APPEAR_TIME) / star.fade_time; // fading out
				star_alpha = fmaxf(0.0f, fminf(star_alpha, 1.0f));
				float star_height = star.size * star_source.height / star_source.width; // keeps the image's proportions
				Rectangle star_dest = { star.position.x, star.position.y, star.size, star_height };
				Vector2 origin = { star.size / 2.0f, star_height / 2.0f }; // position is the center
				DrawTexturePro(star_texture, star_source, star_dest, origin, 0.0f, Fade(WHITE, star_alpha * alpha));
			}
		}
	}
	else
	{
		DrawTextCentered(TITLE, 330, 40, Fade(WHITE, alpha));
		DrawTextCentered("a game by", 420, 20, Fade(LIGHTGRAY, alpha));
		DrawTextCentered("Pol Martin", 450, 24, Fade(WHITE, alpha));
		DrawTextCentered("Mikolaj Szeliga", 480, 24, Fade(WHITE, alpha));
		DrawTextCentered("Filip Patyk", 510, 24, Fade(WHITE, alpha));
	}

	// "PRESS ENTER" once the fade is over, blinking (on half a second, off half a second)
	if (alpha >= 1.0f && fmodf((float)state_timer.ReadSec(), 1.0f) < 0.5f)
		DrawTextCentered("PRESS ENTER TO PLAY!", 800, 24, LIGHTGRAY);

	if (alpha >= 1.0f)
		DrawTextCentered("ESC to quit", 840, 18, GRAY);
}

// Track miniature in the middle, its name with arrows, and the best lap done on it
void ModuleGame::DrawTrackSelect() const
{
	// Dark layer over the world (the cars on the grid are still behind it)
	DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.85f));

	DrawTextCentered("SELECT TRACK", 50, 36, WHITE);

	// Miniature, centered, with a thin frame
	int x = (SCREEN_WIDTH - TRACK_PREVIEW_WIDTH) / 2;
	int y = 120;
	if (track_previews[selected_track].id != 0)
		DrawTexture(track_previews[selected_track], x, y, WHITE);
	DrawRectangleLines(x - 2, y - 2, TRACK_PREVIEW_WIDTH + 4, TRACK_PREVIEW_HEIGHT + 4, LIGHTGRAY);

	// Name between arrows: left/right changes it
	DrawTextCentered(TextFormat("<   %s   >", track_list[selected_track].name), 750, 30, WHITE);

	float best = best_laps[selected_track];
	DrawTextCentered(TextFormat("BEST  %s", FormatTime(best)), 800, 20, GOLD);

	// Blinking, like on the intro
	if (fmodf((float)state_timer.ReadSec(), 1.0f) < 0.5f)
		DrawTextCentered("ENTER to race", 860, 22, LIGHTGRAY);
	DrawTextCentered("ESC back", 895, 18, GRAY);
}

// The intro image scaled to fit the screen (whole, not stretched), at the top and centered
Rectangle ModuleGame::GetIntroImageRect() const
{
	float width = (float)intro_texture.width;
	float height = (float)intro_texture.height - 1.0f; // without the last row (see DrawIntro)
	float scale = fminf(SCREEN_WIDTH / width, SCREEN_HEIGHT / height);
	return { (SCREEN_WIDTH - width * scale) / 2.0f, 0.0f, width * scale, height * scale };
}

// All hidden, each one waiting a different time: they start appearing one by one
void ModuleGame::ResetIntroStars()
{
	for (IntroStar& star : intro_stars)
		star.delay = RandomRange(0.0f, INTRO_STAR_DELAY_MAX);
}

void ModuleGame::UpdateIntroStars()
{
	float dt = fminf(GetFrameTime(), 0.25f);

	for (IntroStar& star : intro_stars)
	{
		if (star.delay > 0.0f)
		{
			// Hidden: when the wait is over, it appears somewhere new
			star.delay -= dt;
			if (star.delay <= 0.0f)
				SpawnIntroStar(star);
		}
		else
		{
			// Visible: fading out. Once gone, it waits a bit hidden
			star.age += dt;
			if (star.age >= INTRO_STAR_APPEAR_TIME + star.fade_time)
				star.delay = RandomRange(INTRO_STAR_DELAY_MIN, INTRO_STAR_DELAY_MAX);
		}
	}
}

void ModuleGame::SpawnIntroStar(IntroStar& star) const
{
	// A random point of the sky, not over the title and the names, and not too close to the visible stars.
	// The best of a few tries: the one farthest from the other stars
	Rectangle image = GetIntroImageRect();
	float margin = INTRO_STAR_SIZE_MAX / 2.0f; // the whole star stays on screen

	Vector2 best = { SCREEN_WIDTH / 2.0f, margin };
	float best_distance = -1.0f;
	for (int tries = 0; tries < 30; ++tries)
	{
		float u = RandomRange(0.0f, 1.0f); // 0..1 across the intro image
		float v = RandomRange(0.0f, INTRO_STAR_SKY_BOTTOM);
		if (u > INTRO_TEXT_LEFT && u < INTRO_TEXT_RIGHT && v > INTRO_TEXT_TOP && v < INTRO_TEXT_BOTTOM)
			continue; // over the texts

		Vector2 p = { image.x + u * image.width, image.y + v * image.height };
		p.x = fmaxf(margin, fminf(p.x, SCREEN_WIDTH - margin));
		p.y = fmaxf(margin, fminf(p.y, SCREEN_HEIGHT - margin));

		// Distance to the closest visible star
		float closest = 1e9f;
		for (const IntroStar& other : intro_stars)
			if (&other != &star && other.delay <= 0.0f)
				closest = fminf(closest, sqrtf((p.x - other.position.x) * (p.x - other.position.x) + (p.y - other.position.y) * (p.y - other.position.y)));

		if (closest > best_distance)
		{
			best = p;
			best_distance = closest;
		}
		if (closest >= INTRO_STAR_MIN_DISTANCE)
			break; // far enough: take it
	}

	star.position = best;
	star.size = RandomRange(INTRO_STAR_SIZE_MIN, INTRO_STAR_SIZE_MAX);
	star.fade_time = RandomRange(INTRO_STAR_FADE_MIN, INTRO_STAR_FADE_MAX);
	star.age = 0.0f;
	star.delay = 0.0f;
}

// Time, position, nitro... (screen coordinates, does not move with the camera)
void ModuleGame::DrawUI() const
{
	switch (state)
	{
	case GameState::INTRO:
		DrawIntro();
		break;

	case GameState::TRACK_SELECT:
		DrawTrackSelect();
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
			DrawText(TextFormat("BEST  %s", FormatTime(best_laps[current_track])), 10, 128, 20, GOLD);
			DrawText(TextFormat("POS  %d/%d", GetPlayerPosition(), (int)rivals.size() + 1), 10, 152, 24, WHITE);
		}
		break;

	case GameState::FINISHING:
		DrawText("FINISH!", 190, 420, 40, WHITE);
		break;

	case GameState::RESULT:
	{
		DrawText(final_position == 1 ? "YOU WIN!" : "FINISH!", 170, 300, 40, final_position == 1 ? GOLD : WHITE);
		DrawText(TextFormat("POSITION  %s", Ordinal(final_position)), 160, 360, 26, WHITE);
		DrawText(TextFormat("TOTAL  %s", FormatTime(race_time)), 160, 400, 26, WHITE);

		// Each lap; the fastest of this race in gold
		int fastest = 0;
		for (int i = 1; i < (int)lap_times.size(); ++i)
			if (lap_times[i] < lap_times[fastest])
				fastest = i;

		for (int i = 0; i < (int)lap_times.size(); ++i)
			DrawText(TextFormat("LAP %d  %s", i + 1, FormatTime(lap_times[i])), 180, 450 + i * 30, 24,
				i == fastest ? GOLD : LIGHTGRAY);

		// Below the laps (as many rows as laps were driven)
		int y = 450 + (int)lap_times.size() * 30 + 15;
		DrawText(TextFormat("TOP SPEED  %d km/h", (int)(top_speed * KMH_PER_MS)), 140, y, 24, WHITE);
		DrawText("ENTER to continue", 160, y + 60, 22, LIGHTGRAY);
		break;
	}
	}

	// Pause screen over the race HUD
	if (paused)
	{
		DrawRectangle(0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, Fade(BLACK, 0.6f));
		DrawTextCentered("PAUSED", 400, 50, WHITE);
		DrawTextCentered("P / ESC to resume", 480, 22, LIGHTGRAY);
		DrawTextCentered("ENTER to quit", 515, 22, LIGHTGRAY);
	}

	DrawDebugPanel();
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
		// The harder the hit, the stronger the shake
		float hit = player->body->body->GetLinearVelocity().Length() / CAR_TOP_SPEED;
		App->renderer->Shake(SHAKE_CRASH * hit);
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

	// Tree trunks: they stop the cars like a wall (the canopy above is only drawn)
	std::vector<Vector2> trunk_centers;
	std::vector<float> trunk_radii;
	forest.GetTrunks(track.GetWidth(), track.GetHeight(), trunk_centers, trunk_radii);
	if (!trunk_centers.empty())
		AddEntity(new Wall(App->physics->CreateStaticCircles(trunk_centers, trunk_radii)));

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
	const Vector2* grid = track_list[current_track].grid;

	if (player != NULL)
		player->ResetTo(grid[PLAYER_SLOT].x, grid[PLAYER_SLOT].y, 0.0f); // facing up, behind the finish line

	for (int i = 0; i < (int)rivals.size(); ++i) {
		rivals[i]->ResetTo(grid[i].x, grid[i].y, 0.0f);
		ais[i] = AIController(((i % 3) - 1) * AI_LANE_WIDTH); // forget the last race (drift, steering, lane...)
	}

	player_autopilot = AIController(); // forget the last race's autopilot (steering, drift...)
	last_lap = -1.0f;
	lap_times.clear();
	top_speed = 0.0f;
	race_time = 0.0f;
	// best_lap is NOT reset: it is the best of the whole session

	tire_marks.Clear(); // a new race starts with a clean road
	smoke.Clear();
	for (Cone* cone : cones)
		cone->ResetToHome(); // knocked cones back in place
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
	bool racing = (state == GameState::COUNTDOWN || state == GameState::RACING || state == GameState::FINISHING)
		&& !editor.IsActive() && !paused;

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

void ModuleGame::UpdateRivals()
{
	for (int i = 0; i < (int)rivals.size(); ++i)
	{
		rivals[i]->SetInput(ais[i].GetInput(*rivals[i], track.waypoints, cars));
		UpdateProgress(rivals[i]);
	}
}

bool ModuleGame::CanPause() const
{
	return (state == GameState::COUNTDOWN || state == GameState::RACING || state == GameState::FINISHING)
		&& !editor.IsActive();
}

void ModuleGame::SetPaused(bool p)
{
	paused = p;
	App->physics->SetPaused(p);

	if (p)
	{
		state_timer.Pause();   // countdown and "GO!"
		lap_timer.Pause();
		race_timer.Pause();
		App->audio->SetMusicLevel(MUSIC_VOLUME * PAUSE_MUSIC_FACTOR);
	}
	else
	{
		state_timer.Resume();
		lap_timer.Resume();
		race_timer.Resume();
		App->audio->SetMusicLevel(MUSIC_VOLUME);
	}
}

void ModuleGame::UpdateDebugPanel()
{
	if (!App->physics->IsDebug())
		return;

	// 1..4: choose
	for (int i = 0; i < TUNABLE_COUNT; ++i)
		if (IsKeyPressed(KEY_ONE + i))
			debug_selected = i;

	// Q / E: down / up, inside its limits
	Tunable& t = tunables[debug_selected];
	if (IsKeyPressed(KEY_Q))
		*t.value = fmaxf(t.min, *t.value - t.step);
	if (IsKeyPressed(KEY_E))
		*t.value = fminf(t.max, *t.value + t.step);

	// 0: everything back to the defines
	if (IsKeyPressed(KEY_ZERO))
		for (Tunable& tunable : tunables)
			*tunable.value = tunable.initial;
}

void ModuleGame::DrawDebugPanel() const
{
	if (!App->physics->IsDebug() || player == NULL)
		return;

	const int x = 290, w = 240;
	int y = 50;
	DrawRectangle(x - 8, y - 8, w, 330, Fade(BLACK, 0.7f));

	// What happens now
	float speed = player->body->body->GetLinearVelocity().Length();
	DrawText(TextFormat("FPS  %d", GetFPS()), x, y, 18, GREEN);                                y += 24;
	DrawText(TextFormat("SPEED  %.2f m/s  (%d km/h)", speed, (int)(speed * KMH_PER_MS)), x, y, 16, WHITE); y += 20;
	DrawText(TextFormat("GRASS  %s", player->IsOnGrass() ? "yes" : "no"), x, y, 16, WHITE);  y += 20;
	DrawText(TextFormat("DRIFT  %s", player->IsDrifting() ? "yes" : "no"), x, y, 16, WHITE); y += 20;
	DrawText(TextFormat("NITRO  %d%%", (int)(player->GetNitro() * 100.0f)), x, y, 16, WHITE); y += 30;

	// What can be changed (the selected one in yellow)
	for (int i = 0; i < TUNABLE_COUNT; ++i)
	{
		Color color = (i == debug_selected) ? YELLOW : LIGHTGRAY;
		DrawText(TextFormat("%d %s  %.2f", i + 1, tunables[i].name, *tunables[i].value), x, y, 18, color);
		y += 24;
	}

	y += 10;
	DrawText("1-4 select   Q/E change", x, y, 14, GRAY); y += 18;
	DrawText("0 reset all", x, y, 14, GRAY);
}

void ModuleGame::PlaceCones()
{
	const std::vector<Vector2>& w = track.waypoints;
	int count = (int)w.size();
	if (count < 3)
		return;

	// How much the road bends at each waypoint (radians, + right, - left)
	std::vector<float> bend(count);
	for (int i = 0; i < count; ++i)
	{
		Vector2 a = w[(i - 1 + count) % count], b = w[i], c = w[(i + 1) % count];
		Vector2 u = { b.x - a.x, b.y - a.y }, v = { c.x - b.x, c.y - b.y };
		bend[i] = atan2f(u.x * v.y - u.y * v.x, u.x * v.x + u.y * v.y);
	}

	// Start from a straight bit, so no curve is cut in two by the end of the list
	int start = 0;
	while (start < count && fabsf(bend[start]) > 1.5f * DEG2RAD)
		++start;

	// Walk the track: each run of waypoints bending the same way is one curve
	int k = 0;
	while (k < count)
	{
		int i = (start + k) % count;
		int side = (bend[i] > 1.5f * DEG2RAD) ? 1 : (bend[i] < -1.5f * DEG2RAD) ? -1 : 0;
		if (side == 0)
		{
			++k;
			continue;
		}

		std::vector<int> curve;
		float total = 0.0f;
		while (k < count)
		{
			int j = (start + k) % count;
			int s = (bend[j] > 1.5f * DEG2RAD) ? 1 : (bend[j] < -1.5f * DEG2RAD) ? -1 : 0;
			if (s != side)
				break;
			curve.push_back(j);
			total += fabsf(bend[j]);
			++k;
		}

		if (total < CONE_MIN_TURN)
			continue;

		// Where along the curve: the apex (middle), or start/middle/end on hairpins
		std::vector<float> spots = (total >= CONE_HAIRPIN) ? std::vector<float>{ 0.2f, 0.5f, 0.8f } : std::vector<float>{ 0.5f };
		for (float spot : spots)
		{
			int j = curve[(int)(spot * (curve.size() - 1))];
			Vector2 prev = w[(j - 1 + count) % count], next = w[(j + 1) % count];
			float dx = next.x - prev.x, dy = next.y - prev.y;
			float length = fmaxf(sqrtf(dx * dx + dy * dy), 0.001f);

			// Inside of the curve: to the right when it bends right. Right of the direction = (-dy, dx)
			Vector2 home = { w[j].x - dy / length * CONE_OFFSET * side, w[j].y + dx / length * CONE_OFFSET * side };

			Cone* cone = new Cone(App->physics->CreateCircle((int)home.x, (int)home.y, CONE_RADIUS, CONE_DENSITY),
				cone_texture, home);
			cones.push_back(cone);
			AddEntity(cone);
		}
	}
}

void ModuleGame::LoadTrack(int index)
{
	current_track = index;
	const TrackInfo& info = track_list[index];

	track.Load(info.image, info.waypoints, info.barriers);
	forest.Place(track.waypoints, ROAD_WIDTH, track.GetWidth(), track.GetHeight());
	night.PlaceLamps(track.waypoints, ROAD_WIDTH);
	night.PlaceBarrierLights(track.barriers);
	lanes[0] = track.BuildLane(-AI_LANE_WIDTH);
	lanes[1] = track.BuildLane(0.0f);
	lanes[2] = track.BuildLane(AI_LANE_WIDTH);
	editor.Init(&track, info.waypoints, info.barriers); // F2 saves to this track's files

	CreateWalls(); // also the tree trunks: after forest.Place
	CreateRoad();
	PlaceCones();
}

void ModuleGame::UnloadTrack()
{
	// Every entity that is not a car. First collected: DestroyEntity changes the list we would be walking
	std::vector<PhysicEntity*> track_entities;
	for (PhysicEntity* entity : entities)
	{
		if (entity->GetType() != EntityType::CAR)
			track_entities.push_back(entity);
	}
	for (PhysicEntity* entity : track_entities)
		DestroyEntity(entity);

	cones.clear(); // they were deleted above
	track.Unload();
}