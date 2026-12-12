#pragma once

class PhysBody;

// What each entity is: OnCollision decides by type
enum class EntityType
{
	WALL,         // map limits and guardrails: the car bounces
	ROAD,         // road sensor: on it the car drives normally, off it the car slows down
	CAR,
	FINISH_LINE
};

// Base class for everything in the scene that has a physics body
class PhysicEntity
{
protected:
	PhysicEntity(PhysBody* _body, EntityType _type) : body(_body), type(_type) {}

public:
	virtual ~PhysicEntity() = default;

	// Logic and draw, every frame
	virtual void Update() {}
	// Draws without updating (pause). Entities with nothing to draw leave it empty
	virtual void Draw() const {}
	// Something touched this entity (called from OnCollision)
	virtual void OnHit(PhysicEntity* other) {}

	EntityType GetType() const { return type; }

public:
	PhysBody* body;

private:
	EntityType type;
};