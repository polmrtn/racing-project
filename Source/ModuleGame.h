#pragma once

#include "Globals.h"
#include "Module.h"

#include "raylib.h"
#include <vector>

class PhysBody;

// Base class for everything in the scene that has a physics body
class PhysicEntity
{
protected:
	PhysicEntity(PhysBody* _body) : body(_body) {}

public:
	virtual ~PhysicEntity() = default;

	// Logic and draw of the entity, every frame
	virtual void Update() = 0;

public:
	PhysBody* body;
};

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