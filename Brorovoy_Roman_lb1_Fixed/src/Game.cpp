#include "Game.h"

#include <utility>

Game::Game(World world, std::istream& input, std::ostream& output)
	: world_(std::move(world)),
		visibility_(world_.GetField()),
		console_(input, output),
		movementController_(world_),
		computerController_(world_, movementController_),
		outcome_(GameOutcome::InProgress),
		turnNumber_(0) {}

GameOutcome Game::Run() {
	console_.ShowHelp();
	while (!IsGameOver()) {
		++turnNumber_;
		RunPlayerTurn();
		if (IsGameOver()) {
			break;
		}
		RunComputerTurn();
		FinishTurn();
	}
	RefreshScreen();
	console_.ShowOutcome(outcome_);
	return outcome_;
}

void Game::RunPlayerTurn() {
	Robot& player = world_.GetPlayer();
	player.StartTurn();
	RefreshScreen();

	while (player.CanAct() && world_.CountAliveEnemies() > 0) {
		console_.ShowPrompt();
		ConsoleInterface::Command command = console_.ReadCommand();
		switch (command.type) {
			case ConsoleInterface::Command::Type::Quit:
				outcome_ = GameOutcome::Quit;
				return;
			case ConsoleInterface::Command::Type::EndTurn:
				return;
			case ConsoleInterface::Command::Type::Unknown:
				console_.ShowMessage("Неизвестная команда.");
				break;
			case ConsoleInterface::Command::Type::Move: {
				Position destination =
					world_.GetField().GetRobotPosition(player).Moved(command.direction);
				ActionResult result = movementController_.TryStep(player, destination);
				world_.RemoveDeadRobots();
				RefreshScreen();
				console_.ShowActionResult(result);
				break;
			}
		}
	}
}

void Game::RunComputerTurn() {
	const Robot& player = world_.GetPlayer();
	for (Robot* robot : world_.GetAliveRobots()) {
		if (robot == &player || !robot->IsAlive()) {
			continue;
		}
		robot->StartTurn();
		computerController_.TakeTurn(*robot);
	}
	world_.RemoveDeadRobots();
}

void Game::FinishTurn() {
	for (Robot* robot : world_.GetAliveRobots()) {
		robot->EndTurn();
	}
	world_.AdvanceFactories();
}

bool Game::IsGameOver() {
	if (outcome_ == GameOutcome::InProgress) {
		if (!world_.GetPlayer().IsAlive()) {
			outcome_ = GameOutcome::Defeat;
		} else if (world_.CountAliveEnemies() == 0) {
			outcome_ = GameOutcome::Victory;
		}
	}
	return outcome_ != GameOutcome::InProgress;
}

void Game::RefreshScreen() {
	const Robot& player = world_.GetPlayer();
	if (player.IsAlive()) {
		visibility_.Update(world_.GetField().GetRobotPosition(player), player.GetVisionRadius());
	}
	console_.Render(world_, visibility_, turnNumber_);
}
