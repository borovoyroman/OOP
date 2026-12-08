#include "ConsoleInterface.h"

#include <cctype>

ConsoleInterface::ConsoleInterface(std::istream& input, std::ostream& output)
	: input_(input), output_(output) {}

ConsoleInterface::Command ConsoleInterface::ReadCommand() {
	std::string line;
	if (!std::getline(input_, line)) {
		return Command{Command::Type::Quit, Direction::Up};
	}
	std::string token;
	for (char symbol : line) {
		if (!std::isspace(static_cast<unsigned char>(symbol))) {
			token += static_cast<char>(std::tolower(static_cast<unsigned char>(symbol)));
		}
	}
	if (token.size() != 1) {
		return Command{Command::Type::Unknown, Direction::Up};
	}
	switch (token[0]) {
		case 'w':
			return Command{Command::Type::Move, Direction::Up};
		case 's':
			return Command{Command::Type::Move, Direction::Down};
		case 'a':
			return Command{Command::Type::Move, Direction::Left};
		case 'd':
			return Command{Command::Type::Move, Direction::Right};
		case 'e':
			return Command{Command::Type::EndTurn, Direction::Up};
		case 'q':
			return Command{Command::Type::Quit, Direction::Up};
		default:
			return Command{Command::Type::Unknown, Direction::Up};
	}
}

void ConsoleInterface::Render(const World& world, const VisibilityMap& visibility,
	int turnNumber) const {
	const GameField& field = world.GetField();
	output_ << '\n';
	for (int y = 0; y < field.GetHeight(); ++y) {
		for (int x = 0; x < field.GetWidth(); ++x) {
			output_ << GetCellSymbol(world, visibility, Position(x, y)) << ' ';
		}
		output_ << '\n';
	}
	RenderStatus(world.GetPlayer(), turnNumber);
}

void ConsoleInterface::ShowHelp() const {
	output_ << "\n@ - вы, A - союзник, E - враг, F - завод, # - стена, ~ - болото, "
		"пробел - неизвестно\n";
	output_ << "Команды: w/a/s/d - шаг (в сторону врага - атака), e - закончить ход, q - выход\n";
}

void ConsoleInterface::ShowPrompt() const {
	output_ << "> " << std::flush;
}

void ConsoleInterface::ShowMessage(const std::string& message) const {
	output_ << message << '\n';
}

void ConsoleInterface::ShowActionResult(ActionResult result) const {
	switch (result) {
		case ActionResult::Moved:
			ShowMessage("Вы переместились.");
			return;
		case ActionResult::Attacked:
			ShowMessage("Вы атаковали врага!");
			return;
		case ActionResult::Healed:
			ShowMessage("Вы вылечили союзника.");
			return;
		case ActionResult::Blocked:
			ShowMessage("Туда пройти нельзя.");
			return;
		case ActionResult::NotEnoughMovement:
			ShowMessage("Не хватает очков движения (болото стоит 2 очка).");
			return;
		case ActionResult::NotEnoughEnergy:
			ShowMessage("Не хватает энергии на действие.");
			return;
	}
}

void ConsoleInterface::ShowOutcome(GameOutcome outcome) const {
	switch (outcome) {
		case GameOutcome::Victory:
			ShowMessage("\nПОБЕДА! Все вражеские роботы уничтожены.");
			return;
		case GameOutcome::Defeat:
			ShowMessage("\nПОРАЖЕНИЕ. Ваш робот уничтожен.");
			return;
		case GameOutcome::Quit:
			ShowMessage("\nВыход из игры.");
			return;
		case GameOutcome::InProgress:
			return;
	}
}

char ConsoleInterface::GetCellSymbol(const World& world, const VisibilityMap& visibility,
	const Position& position) const {
	const Cell& cell = world.GetField().GetCell(position);
	if (visibility.IsVisible(position)) {
		if (const Robot* robot = cell.GetOccupant()) {
			return GetRobotSymbol(world, *robot);
		}
		return GetTerrainSymbol(cell.GetType());
	}
	std::optional<CellType> remembered = visibility.GetRememberedType(position);
	if (remembered.has_value()) {
		return GetTerrainSymbol(*remembered);
	}
	return kHiddenSymbol;
}

char ConsoleInterface::GetTerrainSymbol(CellType type) const {
	switch (type) {
		case CellType::Floor:
			return '.';
		case CellType::Swamp:
			return '~';
		case CellType::Wall:
			return '#';
		case CellType::Factory:
			return 'F';
	}
	return '?';
}

char ConsoleInterface::GetRobotSymbol(const World& world, const Robot& robot) const {
	if (&robot == &world.GetPlayer()) {
		return '@';
	}
	return robot.GetTeam() == Team::Enemy ? 'E' : 'A';
}

void ConsoleInterface::RenderStatus(const Robot& player, int turnNumber) const {
	output_ << "Ход " << turnNumber
		<< " | Ранг " << player.GetRank()
		<< " | Здоровье " << player.GetHealth().GetCurrent() << '/' << player.GetHealth().GetMaximum()
		<< " | Энергия " << player.GetEnergy().GetCurrent() << '/' << player.GetEnergy().GetMaximum()
		<< " | Опыт " << player.GetExperience().GetCurrent() << '/' << player.GetExperience().GetMaximum()
		<< " | Атака " << player.GetAttack()
		<< " | Очки движения " << player.GetRemainingMovement() << '/' << player.GetSpeed()
		<< '\n';
}
