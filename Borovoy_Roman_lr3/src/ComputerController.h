#ifndef COMPUTER_CONTROLLER_H
#define COMPUTER_CONTROLLER_H

#include <optional>
#include "GameEvent.h"

#include "MovementController.h"
#include "Position.h"
#include "Robot.h"
#include "World.h"

class ComputerController {
public:
	ComputerController(World& world, MovementController& movementController, GameEvent::Sink sink={});

	void TakeTurn(Robot& robot);

private:
	struct Path {
		Position firstStep;
		int cost;
	};

	std::optional<Position> FindBestStep(const Robot& robot) const;
	std::optional<Path> FindPath(const Position& start, const Position& goal) const;
	bool CanEnter(const Position& position, const Position& goal) const;

	void Report(const std::string& message) const { if(sink_) sink_(GameEvent::Gameplay,message); }
	GameEvent::Sink sink_;
	World& world_;
	MovementController& movementController_;
};

#endif
