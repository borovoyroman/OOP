#include "ConsoleInterface.h"

#include <cctype>
#include <sstream>

ConsoleInterface::ConsoleInterface(std::istream& input, std::ostream& output)
	: input_(input), output_(output) {}

ConsoleInterface::Command ConsoleInterface::ReadCommand() {
	std::string line;
	if (!std::getline(input_, line)) {
		return Command{Command::Type::Quit, Direction::Up};
	}
	std::istringstream parser(line);
	char key; int kind,x=0,y=0;
	if(parser>>key && (key=='b'||key=='l'||key=='i')) {
		if(!(parser>>kind)) return {Command::Type::Unknown,Direction::Up};
		if(key=='b' && (kind==1||kind==3) && !(parser>>x>>y)) return {Command::Type::Unknown,Direction::Up};
		return {key=='b'?Command::Type::Ability:key=='l'?Command::Type::Learn:Command::Type::Item,Direction::Up,kind,Position(x,y)};
	}
	if(line=="v") return {Command::Type::Mode,Direction::Up};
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
	if(field.GetWidth()>10) {
		output_ << "    ";
		for(int x=0;x<field.GetWidth();++x) output_ << (x%10==0?char('0'+x/10):' ') << ' ';
		output_ << '\n';
	}
	output_ << "    ";
	for (int x=0; x<field.GetWidth(); ++x) output_ << x%10 << ' ';
	output_ << '\n';
	for (int y = 0; y < field.GetHeight(); ++y) {
		output_ << (y<10?" ":"") << y << "  ";
		for (int x = 0; x < field.GetWidth(); ++x) {
			Position pos(x,y); char symbol=GetCellSymbol(world,visibility,pos);
			bool highlight=(mode_==1 && symbol=='E') || (mode_==2 && (symbol=='#'||symbol=='F')) || (mode_==3 && visibility.IsVisible(pos) && !field.GetCell(pos).Effects().empty());
			if(highlight) output_ << "\033[33m";
			output_ << symbol << ' ';
			if(highlight) output_ << "\033[0m";
		}
		output_ << '\n';
	}
	RenderStatus(world.GetPlayer(), turnNumber);
	if (world.GetPlayer().IsAlive()) { auto pos=field.GetRobotPosition(world.GetPlayer()); output_ << "Позиция: (" << pos.GetX() << ", " << pos.GetY() << ")\n"; }
	output_ << "Режим: " << mode_ << " (0 обычный, 1 враги, 2 стены, 3 статусы)\n";
	output_ << "Abilities: "; for(const auto& a:world.GetPlayer().Abilities()) output_<<a->Kind()<<"(lvl "<<a->Level()<<", cost "<<a->Cost()<<") ";
	output_ << " upgrades: "<<world.GetPlayer().PendingUpgrades()<<" | statuses: "; for(const auto& s:world.GetPlayer().Statuses()) if(s->Amount()>0) output_<<s->Kind()<<":"<<s->Amount()<<" ";
	output_ << " | items: "; for(int i=0;i<3;++i) output_<<i<<":"<<world.GetPlayer().Items().Count(i)<<" "; output_<<'\n';
}

void ConsoleInterface::ShowHelp() const {
	output_ << "\n@ - вы, A - союзник, E - враг, F - завод, # - стена, ~ - болото, "
		"пробел - неизвестно\n";
	output_ << "Команды по умолчанию: w/a/s/d - шаг, e - закончить ход, q - выход\n";
	output_ << "l N - изучить/улучшить; b N [X Y] - способность; i N - предмет; v - режим\n";
	output_ << "Способности: 0 удар вокруг, 1 дальний удар, 2 лечение, 3 телепорт\n";
	output_ << "Статусы: 0 замедление, 1 перегрузка, 2 горение, 3 щит\n";
	output_ << "Предметы: 0 здоровье, 1 энергия, 2 усиление атаки\n";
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
