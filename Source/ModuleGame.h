#pragma once

#include "Globals.h"
#include "Module.h"

#include "raylib.h"
#include <vector>
#include "Entities/Entity.h"

class PhysBody;

class ModuleGame : public Module
{
public:
	ModuleGame(Application* app, bool start_enabled = true);
	~ModuleGame();

	bool Start();
	update_status Update();
	bool CleanUp();

	void OnCollision(PhysBody* bodyA, PhysBody* bodyB) override;

	// Every entity goes through here: it listens to its collisions
	void AddEntity(PhysicEntity* entity);
	void DestroyEntity(PhysicEntity* entity);
	void DestroyAllEntities();

public:
	std::vector<PhysicEntity*> entities;
};