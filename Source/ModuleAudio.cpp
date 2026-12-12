#include "Globals.h"
#include "Application.h"
#include "ModuleAudio.h"

ModuleAudio::ModuleAudio(Application* app, bool start_enabled) : Module(app, start_enabled)
{
}

ModuleAudio::~ModuleAudio()
{
}

bool ModuleAudio::Init()
{
	LOG("Loading raylib audio system");
	InitAudioDevice();
	return true;
}

// raylib streams the music in small pieces: it has to be fed every frame or it stops
update_status ModuleAudio::Update()
{
	if (!music_loaded)
		return UPDATE_CONTINUE;

	UpdateMusicStream(music);

	// Right after a jump, raylib's played time is wrong for a moment (near 0 it wraps to the end
	// of the song), and it would jump again every frame. Wait until it settles
	if (seek_settle > 0.0f)
	{
		seek_settle -= GetFrameTime();
		return UPDATE_CONTINUE;
	}

	// Custom loop: jump back before the song fades out
	if (loop_end > 0.0f && GetMusicTimePlayed(music) >= loop_end)
	{
		SeekMusicStream(music, loop_start);
		seek_settle = MUSIC_SEEK_SETTLE;
	}

	return UPDATE_CONTINUE;
}

bool ModuleAudio::CleanUp()
{
	LOG("Freeing sound FX, music and the audio device");

	for (int i = 0; i < fx_count; ++i)
		UnloadSound(fx[i]);
	fx_count = 0;

	StopMusic();
	CloseAudioDevice();

	return true;
}

bool ModuleAudio::PlayMusic(const char* path, float volume)
{
	if (!IsEnabled())
		return false;

	StopMusic(); // unload the old one first (no leak)

	music = LoadMusicStream(path);
	if (!IsMusicReady(music))
	{
		LOG("Cannot load music: %s", path);
		return false;
	}

	music_loaded = true;
	music.looping = true;
	SetMusicVolume(music, volume);
	PlayMusicStream(music);
	loop_start = 0.0f;
	loop_end = 0.0f;
	LOG("Playing music %s", path);
	return true;
}

void ModuleAudio::StopMusic()
{
	if (!music_loaded)
		return;

	StopMusicStream(music);
	UnloadMusicStream(music);
	music_loaded = false;
}

int ModuleAudio::LoadFx(const char* path)
{
	if (!IsEnabled())
		return NO_FX;

	if (fx_count >= MAX_SOUNDS)
	{
		LOG("Cannot load sound %s: MAX_SOUNDS reached", path);
		return NO_FX;
	}

	Sound sound = LoadSound(path);
	if (!IsSoundReady(sound))
	{
		LOG("Cannot load sound: %s", path);
		return NO_FX;
	}

	// The id is the slot it goes in: the first sound is 0
	int id = fx_count;
	fx[id] = sound;
	++fx_count;
	return id;
}

bool ModuleAudio::IsValid(int id) const
{
	return IsEnabled() && id >= 0 && id < fx_count;
}

void ModuleAudio::PlayFx(int id)
{
	if (IsValid(id))
		PlaySound(fx[id]);
}

// raylib sounds do not loop by themselves: start it again whenever it has ended
void ModuleAudio::LoopFx(int id)
{
	if (IsValid(id) && !IsSoundPlaying(fx[id]))
		PlaySound(fx[id]);
}

void ModuleAudio::StopFx(int id)
{
	if (IsValid(id))
		StopSound(fx[id]);
}

void ModuleAudio::SetFxPitch(int id, float pitch)
{
	if (IsValid(id))
		SetSoundPitch(fx[id], pitch);
}

void ModuleAudio::SetFxVolume(int id, float volume)
{
	if (IsValid(id))
		SetSoundVolume(fx[id], volume);
}

void ModuleAudio::SetMusicLoop(float start, float end)
{
	loop_start = start;
	loop_end = end;
}

float ModuleAudio::GetMusicTime() const
{
	return music_loaded ? GetMusicTimePlayed(music) : 0.0f;
}

void ModuleAudio::SetMusicLevel(float volume)
{
	if (music_loaded)
		SetMusicVolume(music, volume);
}

void ModuleAudio::RestartMusic()
{
	if (!music_loaded)
		return;

	StopMusicStream(music);   // stop also rewinds to the start
	PlayMusicStream(music);
	seek_settle = MUSIC_SEEK_SETTLE; // raylib's played time is wrong for a moment after a restart too
}