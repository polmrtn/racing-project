#pragma once

#include "Module.h"
#include "Globals.h"
#include <vector>
#include "box2d/box2d.h"
class PhysicEntity;

// Gravity in m/s^2. Screen Y grows DOWNWARDS and we convert meters <-> pixels without flipping Y,
// so a POSITIVE Y gravity makes bodies fall down on screen. That is why the world receives -GRAVITY_Y.
// No gravity to the bottom of the screen
#define GRAVITY_X 0.0f
#define GRAVITY_Y 0.0f

// Top view: gravity points into the screen. Box2D never sees it.
// We only need it for the normal force: N = m * g
#define GRAVITY_Z 9.8f

// Fixed time step of world->Step()
#define PHYSICS_DT (1.0f / 60.0f)

// Units: Box2D works in meters (float), raylib draws in pixels (int)
#define PIXELS_PER_METER 50.0f // if touched change METER_PER_PIXEL too
#define METER_PER_PIXEL 0.02f  // this is 1 / PIXELS_PER_METER !

#define METERS_TO_PIXELS(m) ((int) floor(PIXELS_PER_METER * (m)))
#define PIXEL_TO_METERS(p)  ((float) METER_PER_PIXEL * (p))

// Small class to return to other modules to track position and rotation of physics bodies
class PhysBody
{
public:
	PhysBody() : body(NULL), listener(NULL), entity(NULL)
	{
	}

	// Position and angle to DRAW: between the last two physics steps (smooth at any frame rate).
	// The physics itself uses body->GetPosition()
	void GetPosition(int& x, int& y) const;
	void GetPosition(float& x, float& y) const;  // same, without rounding (sub-pixel)
	float GetRotation() const;

	// Remember the current transform as "before the step". Also after a teleport (SetTransform),
	// so the drawing does not slide across the map from the old place
	void SavePrevious();

	// How far we are between the last step and the next one (0..1). Set by ModulePhysics every frame
	static float blend;

public:
	b2Body* body;
	Module* listener;
	PhysicEntity* entity;

	b2Vec2 previous_position = { 0.0f, 0.0f };
	float previous_angle = 0.0f;
	bool has_previous = false; // false until the first step: draw the current transform
};

// Module --------------------------------------
class ModulePhysics : public Module, public b2ContactListener
{
public:
	ModulePhysics(Application* app, bool start_enabled = true);
	~ModulePhysics();

	bool Start();
	update_status PreUpdate();
	update_status PostUpdate();
	bool CleanUp();
	bool IsDebug() const { return debug; }

	// Dynamic circle (a cone, a ball...). density: mass = density * area
	PhysBody* CreateCircle(int x, int y, int radius, float density);

	// One static body with a circle per center (tree trunks): many small obstacles, a single body
	PhysBody* CreateStaticCircles(const std::vector<Vector2>& centers, const std::vector<float>& radii);

	// A car shaped like this can turn while pressed against a wall: no corner digs into it
	PhysBody* CreateCapsule(int x, int y, int half_width, int half_height);

	// Static wall along a line of points (world pixels). Two-sided: it blocks from both sides,
    // whatever the order of the points. closed = the last point joins the first
	PhysBody* CreateWall(const Vector2* points, int count, bool closed = false);

	// Invisible static body covering the road: a sensor box between each pair of waypoints
    // and a sensor circle on each waypoint (fills the gaps at the corners). Closed loop
	PhysBody* CreateRoad(const Vector2* waypoints, int count, float width);

	void DestroyBody(PhysBody* pbody);

	void BeginContact(b2Contact* contact) override;
	void EndContact(b2Contact* contact) override;

	// Paused: the world does not move (bodies keep their speed for when it resumes)
	void SetPaused(bool p) { paused = p; }

private:

	bool debug;
	bool paused = false;
	float accumulator = 0.0f; // time not simulated yet (fixed steps: the rest waits for the next frame)
	b2World* world;

	// Static body with no fixtures, needed to create joints like the mouse joint
	b2Body* ground;
	b2MouseJoint* mouse_joint;
};
