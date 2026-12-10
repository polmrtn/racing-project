#pragma once

// Where a car is in the race. The car must reach every waypoint in order:
// cutting across the grass and skipping one does not count
struct RaceProgress
{
	bool started = false;   // crossed the start line once (the race began for this car)
	int laps = 0;           // laps completed
	int next_waypoint = 0;  // index of the waypoint it must reach next (0 = the finish line)
};

// A waypoint counts as reached inside this distance (px). Wide enough to pass on any line of the road
#define WAYPOINT_REACH_RADIUS 100.0f
#define WAYPOINT_SKIP_DISTANCE 250.0f // px of road ahead where any waypoint counts (missing one by going wide is fine)