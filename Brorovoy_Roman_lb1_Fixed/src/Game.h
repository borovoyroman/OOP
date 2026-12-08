#ifndef GAME_H
#define GAME_H

#include <istream>
#include <ostream>

#include "ComputerController.h"
#include "ConsoleInterface.h"
#include "GameOutcome.h"
#include "MovementController.h"
#include "VisibilityMap.h"
#include "World.h"

class Game {
public:
	Game(World world, std::istream& input, std::ostream& output);

	Game(const Game&) = delete;
	Game& operator=(const Game&) = delete;

	GameOutcome Run();

private:
	void RunPlayerTurn();
	void RunComputerTurn();
	void FinishTurn();
	bool IsGameOver();
	void RefreshScreen();

	World world_;
	VisibilityMap visibility_;
	ConsoleInterface console_;
	MovementController movementController_;
	ComputerController computerController_;
	GameOutcome outcome_;
	int turnNumber_;
};

#endif
