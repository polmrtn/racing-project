#pragma once

#include "Module.h"
#include "raylib.h"

#define MAX_SOUNDS 16
#define NO_FX -1     // what LoadFx returns when a sound could not be loaded: every call ignores it
#define MUSIC_SEEK_SETTLE 0.5f // s after a loop jump when the music time is not trusted (raylib's buffers refill)

class ModuleAudio : public Module
{
public:

	ModuleAudio(Application* app, bool start_enabled = true);
	~ModuleAudio();

	bool Init();
	update_status Update();
	bool CleanUp();

	// Music: one at a time, in a loop. Playing a new one unloads the old one
	bool PlayMusic(const char* path, float volume = 1.0f);
	void StopMusic();

	// Loads a sound in memory. Returns its id (save it in a variable), or NO_FX if it failed
	int LoadFx(const char* path);

	// Plays a sound once (from the start)
	void PlayFx(int id);

	// Keeps a sound playing: call it every frame while it should sound (engine, tire screech)
	void LoopFx(int id);
	void StopFx(int id);

	// 1 = normal. Pitch > 1 = higher and faster (engine revving)
	void SetFxPitch(int id, float pitch);
	void SetFxVolume(int id, float volume);

	// Music loop points (seconds): on reaching "end" it jumps back to "start".
	// Skips a fade-out at the end of a song. end = 0: plain loop of the whole file
	void SetMusicLoop(float start, float end);

	// Seconds of the current song played (0 if no music)
	float GetMusicTime() const;
	void SetMusicLevel(float volume);

	// Current song from the beginning
	void RestartMusic();

private:

	bool IsValid(int id) const;

	Music music = { 0 };
	bool music_loaded = false;
	Sound fx[MAX_SOUNDS];
	int fx_count = 0;

	float loop_start = 0.0f;
	float loop_end = 0.0f;
	float seek_settle = 0.0f;  // time left until the music time can be trusted again after a jump
};