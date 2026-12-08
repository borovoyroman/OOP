#ifndef COMPUTER_CONTROLLER_H
#define COMPUTER_CONTROLLER_H

#include <optional>

#include "MovementController.h"
#include "Position.h"
#include "Robot.h"
#include "World.h"

class ComputerController {
public:
	ComputerController(World& world, MovementController& movementController);

	void TakeTurn(Robot& robot);

private:
	struct Path {
		Position firstStep;
		int cost;
	};

	std::optional<Position> FindBestStep(const Robot& robot) const;
	std::optional<Path> FindPath(const Position& start, const Position& goal) const;
	bool CanEnter(const Position& position, const Position& goal) const;

	World& world_;
	MovementController& movementController_;
};

#endif
