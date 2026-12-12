// ----------------------------------------------------
// j1Timer.cpp
// Fast timer with milisecons precision
// ----------------------------------------------------

#include "Timer.h"

#include "raylib.h"

Timer::Timer()
{
	Start();
}

void Timer::Start()
{
	started_at = GetTime();
	paused = false;
}

double Timer::ReadSec() const
{
	// Paused: the time stays where it was when it stopped
	return (paused ? paused_at : GetTime()) - started_at;
}

void Timer::Pause()
{
	if (paused)
		return;
	paused_at = GetTime();
	paused = true;
}

// Move the start forward by the paused time: as if the pause never happened
void Timer::Resume()
{
	if (!paused)
		return;
	started_at += GetTime() - paused_at;
	paused = false;
}