#ifndef MOVEMENT_CONTROLLER_H
#define MOVEMENT_CONTROLLER_H

#include "Position.h"
#include "Robot.h"
#include "World.h"

class MovementController {
public:
	explicit MovementController(World& world);

	ActionResult TryStep(Robot& robot, const Position& destination);

private:
	ActionResult Interact(Robot& actor, Robot& target);

	World& world_;
};

#endif
