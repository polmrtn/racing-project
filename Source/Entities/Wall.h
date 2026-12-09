#pragma once

#include "Entities/Entity.h"

// Guardrail or map limit: a static body the cars bounce off. Nothing to update or draw
// (the guardrails are painted in the track image)
class Wall : public PhysicEntity
{
public:
	Wall(PhysBody* body) : PhysicEntity(body, EntityType::WALL) {}
};