#pragma once

#include "Entities/Car.h"

// Turns the keyboard into orders for a car (the rivals get theirs from AIController)
class PlayerController
{
public:
	CarInput GetInput() const;
};