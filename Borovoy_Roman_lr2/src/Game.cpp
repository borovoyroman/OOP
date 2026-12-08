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
	console_.ShowMessage("l 0 area, l 1 ranged, l 2 repair, l 3 teleport: choose initial ability. b KIND [X Y], i KIND, v mode");
	while(world_.GetPlayer().Abilities().empty()) {
		auto command=console_.ReadCommand();
		if(command.type==ConsoleInterface::Command::Type::Quit) return GameOutcome::Quit;
		if(command.type==ConsoleInterface::Command::Type::Learn) world_.GetPlayer().Learn(command.kind,true);
	}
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

	while (player.IsAlive() && world_.CountAliveEnemies() > 0) {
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
			case ConsoleInterface::Command::Type::Ability:
				console_.ShowMessage(player.UseAbility(command.kind,world_,command.target)?"Ability used":"Ability blocked");
				world_.RemoveDeadRobots(); RefreshScreen(); break;
			case ConsoleInterface::Command::Type::Learn:
				console_.ShowMessage(player.Learn(command.kind)?"Ability learned/upgraded":"Unavailable"); RefreshScreen(); break;
			case ConsoleInterface::Command::Type::Item:
				console_.ShowMessage(player.UseItem(command.kind)?"Item used":"Unavailable"); RefreshScreen(); break;
			case ConsoleInterface::Command::Type::Mode:
				console_.CycleMode(); RefreshScreen(); break;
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
	world_.RemoveDeadRobots();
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
