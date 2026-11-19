#pragma once

#include "Entities/Car.h"

// Turns the keyboard into orders for a car. The AI will have its own controller
class PlayerController
{
public:
	CarInput GetInput() const;
};