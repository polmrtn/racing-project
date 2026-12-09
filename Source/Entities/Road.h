#pragma once

#include "Entities/Entity.h"

// The road as one sensor body: cars on it drive normally, off it they are on the grass
class Road : public PhysicEntity
{
public:
	Road(PhysBody* body) : PhysicEntity(body, EntityType::ROAD) {}
};