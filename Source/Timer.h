#pragma once

#include "Globals.h"
#include "Timer.h"

class Timer
{
public:

	// Constructor
	Timer();

	void Start();
	double ReadSec() const;
	// Freeze / unfreeze the count (paused time is not counted)
	void Pause();
	void Resume();

private:

    // Start time in seconds
	double started_at;   
	double paused_at = 0.0; // when it was paused
	bool paused = false;
};