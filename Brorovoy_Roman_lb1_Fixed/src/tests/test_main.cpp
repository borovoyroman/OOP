#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "BoundedValue.h"
#include "ComputerController.h"
#include "Game.h"
#include "GameField.h"
#include "LevelBuilder.h"
#include "MovementController.h"
#include "Robot.h"
#include "RobotFactory.h"
#include "VisibilityMap.h"
#include "World.h"

class TestRunner {
public:
	TestRunner() : passedCount_(0), failedCount_(0) {}

	int RunAll() {
		TestBoundedValue();
		TestRobot();
		TestGameField();
		TestMovement();
		TestVisibility();
		TestFactory();
		TestComputerController();
		TestLevelBuilder();
		TestConsoleInterface();
		TestGame();
		std::cout << "\nИтого: пройдено " << passedCount_ << ", провалено " << failedCount_ << '\n';
		return failedCount_ == 0 ? 0 : 1;
	}

private:
	void Check(bool condition, const std::string& description) {
		if (condition) {
			++passedCount_;
			std::cout << "[PASS] " << description << '\n';
		} else {
			++failedCount_;
			std::cout << "[FAIL] " << description << '\n';
		}
	}

	template <typename ExceptionType, typename Action>
	void CheckThrows(Action action, const std::string& description) {
		bool hasThrown = false;
		try {
			action();
		} catch (const ExceptionType&) {
			hasThrown = true;
		}
		Check(hasThrown, description);
	}

	World BuildWorld(const std::vector<std::string>& layout) {
		LevelBuilder builder;
		return builder.Build(layout);
	}

	Robot::Config MakeConfig(int maxHealth, int attack, int maxEnergy, int speed) {
		Robot::Config config;
		config.maxHealth = maxHealth;
		config.attack = attack;
		config.maxEnergy = maxEnergy;
		config.speed = speed;
		return config;
	}

	void TestBoundedValue() {
		std::cout << "\n--- BoundedValue ---\n";
		BoundedValue value(10, 5);
		value.Increase(100);
		Check(value.GetCurrent() == 10 && value.IsFull(), "Increase не превышает максимум");
		value.Decrease(100);
		Check(value.GetCurrent() == 0 && value.IsEmpty(), "Decrease не опускает ниже нуля");
		value.Increase(7);
		value.SetMaximum(4);
		Check(value.GetMaximum() == 4 && value.GetCurrent() == 4, "SetMaximum обрезает текущее значение");
		CheckThrows<std::invalid_argument>([] { BoundedValue broken(10, 11); },
			"Текущее значение больше максимума -> исключение");
		CheckThrows<std::invalid_argument>([] { BoundedValue broken(-1); },
			"Отрицательный максимум -> исключение");
		CheckThrows<std::invalid_argument>([&value] { value.Increase(-1); },
			"Отрицательное увеличение -> исключение");
	}

	void TestRobot() {
		std::cout << "\n--- Robot ---\n";
		Robot::Config invalidConfig;
		invalidConfig.speed = 0;
		CheckThrows<std::invalid_argument>([&invalidConfig] { Robot broken(Team::Enemy, invalidConfig); },
			"Конфигурация с нулевой скоростью отвергается");

		Robot::Config negativeConfig;
		negativeConfig.maxHealth = -5;
		bool hasConfigMessage = false;
		try {
			Robot broken(Team::Enemy, negativeConfig);
		} catch (const std::invalid_argument& error) {
			hasConfigMessage = std::string(error.what()).find("конфигурация") != std::string::npos;
		}
		Check(hasConfigMessage, "Отрицательное здоровье в конфигурации даёт понятное сообщение");

		Robot attacker(Team::Player, MakeConfig(100, 12, 30, 4));
		Robot enemy(Team::Enemy, MakeConfig(30, 8, 20, 3));
		Robot friendRobot(Team::Player, MakeConfig(60, 8, 20, 3));
		Check(attacker.IsEnemyOf(enemy) && !attacker.IsEnemyOf(friendRobot),
			"Враг и союзник определяются по команде");

		ActionResult result = attacker.InteractWith(enemy);
		Check(result == ActionResult::Attacked && enemy.GetHealth().GetCurrent() == 18,
			"Взаимодействие с врагом наносит урон равный атаке");
		Check(attacker.GetEnergy().GetCurrent() == 20, "Атака тратит 10 энергии");

		friendRobot.TakeDamage(30);
		result = attacker.InteractWith(friendRobot);
		Check(result == ActionResult::Healed && friendRobot.GetHealth().GetCurrent() == 36,
			"Взаимодействие с союзником лечит (половина атаки)");

		attacker.InteractWith(enemy);
		Check(enemy.GetHealth().GetCurrent() == 6, "Второй удар оставляет врагу 6 здоровья");
		result = attacker.InteractWith(enemy);
		Check(result == ActionResult::NotEnoughEnergy, "Без энергии взаимодействие отклоняется");
		attacker.EndTurn();
		result = attacker.InteractWith(enemy);
		Check(result == ActionResult::Attacked && !enemy.IsAlive(), "После восстановления энергии враг уничтожен");
		Check(attacker.GetExperience().GetCurrent() == 10, "За убийство начислен опыт (10 * ранг жертвы)");

		Robot sample(Team::Player, MakeConfig(100, 12, 30, 4));
		sample.GainExperience(20);
		Check(sample.GetRank() == 2 && sample.GetHealth().GetMaximum() == 120 &&
			sample.GetAttack() == 15 && sample.GetEnergy().GetMaximum() == 35,
			"Получение 20 опыта повышает ранг и характеристики");
		Check(sample.GetExperience().GetMaximum() == 30 && sample.GetExperience().GetCurrent() == 0,
			"После повышения порог опыта растёт, шкала обнуляется");
		sample.GainExperience(100);
		Check(sample.GetRank() >= 4, "Большой прирост опыта даёт сразу несколько рангов");

		Robot walker(Team::Player, MakeConfig(100, 12, 30, 4));
		Check(walker.TrySpendMovement(3) && walker.GetRemainingMovement() == 1, "Очки движения тратятся");
		Check(!walker.TrySpendMovement(2) && walker.GetRemainingMovement() == 1,
			"Нельзя потратить больше очков движения, чем осталось");
		walker.StartTurn();
		Check(walker.GetRemainingMovement() == 4, "StartTurn восстанавливает очки движения");

		Robot corpse(Team::Enemy, MakeConfig(10, 8, 20, 3));
		corpse.TakeDamage(1000);
		corpse.Heal(5);
		Check(!corpse.IsAlive() && corpse.GetHealth().GetCurrent() == 0, "Здоровье не уходит ниже нуля, мёртвого не лечат");
	}

	void TestGameField() {
		std::cout << "\n--- GameField ---\n";
		CheckThrows<std::out_of_range>([] { GameField small(4, 10); }, "Ширина 4 (меньше минимума) отвергается");
		CheckThrows<std::out_of_range>([] { GameField large(10, 51); }, "Высота 51 (больше максимума) отвергается");
		GameField field(5, 5);
		Check(field.GetWidth() == 5 && field.GetHeight() == 5, "Допустимый размер 5x5 принят");

		field.TrySetCellType(Position(1, 1), CellType::Wall);
		Robot first(Team::Player, MakeConfig(10, 5, 10, 2));
		Robot second(Team::Enemy, MakeConfig(10, 5, 10, 2));
		Check(!field.TryPlaceRobot(first, Position(1, 1)), "Робота нельзя поставить на стену");
		Check(!field.TryPlaceRobot(first, Position(9, 9)), "Робота нельзя поставить за пределы поля");
		Check(field.TryPlaceRobot(first, Position(2, 2)), "Робот ставится на свободную клетку");
		Check(!field.TryPlaceRobot(second, Position(2, 2)), "Две роботы не могут занять одну клетку");
		Check(!field.TrySetCellType(Position(2, 2), CellType::Wall),
			"Клетку с роботом нельзя превратить в стену");

		Check(field.TryMoveRobot(first, Position(3, 2)) && field.GetRobotPosition(first) == Position(3, 2),
			"Робот перемещается, позиция обновляется");
		Check(field.GetCell(Position(2, 2)).IsFree(), "Старая клетка освобождается");
		field.RemoveRobot(first);
		Check(!field.ContainsRobot(first) && field.GetCell(Position(3, 2)).IsFree(),
			"RemoveRobot убирает робота с поля");
		CheckThrows<std::out_of_range>([&field] { field.GetCell(Position(-1, 0)); },
			"Обращение к клетке вне поля -> исключение");
	}

	void TestMovement() {
		std::cout << "\n--- MovementController ---\n";
		World world = BuildWorld({
			"#######",
			"#P.~.E#",
			"#..#..#",
			"#A....#",
			"#######",
		});
		MovementController movement(world);
		Robot& player = world.GetPlayer();
		GameField& field = world.GetField();

		Check(movement.TryStep(player, Position(2, 1)) == ActionResult::Moved,
			"Шаг по обычной клетке выполнен");
		Check(player.GetRemainingMovement() == 3, "Обычная клетка стоит 1 очко движения");
		Check(movement.TryStep(player, Position(3, 1)) == ActionResult::Moved &&
			player.GetRemainingMovement() == 1, "Болото стоит 2 очка движения");
		Check(movement.TryStep(player, Position(4, 1)) == ActionResult::Moved &&
			player.GetRemainingMovement() == 0, "Шаг на последнее очко движения");
		Check(movement.TryStep(player, Position(4, 2)) == ActionResult::NotEnoughMovement,
			"Без очков движения шаг не выполняется");
		player.StartTurn();
		Check(movement.TryStep(player, Position(3, 2)) == ActionResult::Blocked,
			"Шаг в стену отклонён");
		Check(movement.TryStep(player, Position(2, 1)) == ActionResult::Blocked,
			"Шаг не на соседнюю клетку отклонён");

		Check(movement.TryStep(player, Position(5, 1)) == ActionResult::Attacked,
			"Шаг на клетку с врагом - атака");
		Check(field.GetRobotPosition(player) == Position(4, 1), "При атаке робот остаётся на месте");
		movement.TryStep(player, Position(5, 1));
		movement.TryStep(player, Position(5, 1));
		Check(field.GetCell(Position(5, 1)).IsFree(), "Уничтоженный враг освобождает клетку сразу");
		Check(world.CountAliveEnemies() == 0, "Живых врагов не осталось");
	}

	void TestVisibility() {
		std::cout << "\n--- VisibilityMap ---\n";
		World world = BuildWorld({
			"##########",
			"#P..#....#",
			"#....~...#",
			"#........#",
			"#........#",
			"##########",
		});
		const GameField& field = world.GetField();
		VisibilityMap visibility(field);
		Check(!visibility.IsVisible(Position(1, 1)), "До первого обновления ничего не видно");
		visibility.Update(Position(1, 1), 2);
		Check(visibility.IsVisible(Position(3, 1)) && !visibility.IsVisible(Position(5, 1)),
			"Видны только клетки в радиусе");
		Check(visibility.GetRememberedType(Position(0, 0)) == CellType::Wall,
			"Увиденная стена запомнена");
		Check(!visibility.GetRememberedType(Position(2, 2)).has_value(),
			"Обычный пол не запоминается");
		visibility.Update(Position(8, 4), 1);
		Check(!visibility.IsVisible(Position(0, 0)) && visibility.GetRememberedType(Position(0, 0)) == CellType::Wall,
			"Стена вне зоны видимости остаётся известной");
		Check(!visibility.GetRememberedType(Position(5, 2)).has_value(),
			"Болото вне радиуса, которое не видели, неизвестно");
	}

	void TestFactory() {
		std::cout << "\n--- RobotFactory и World ---\n";
		CheckThrows<std::invalid_argument>([] { RobotFactory broken(Position(1, 1), 0, Robot::Config()); },
			"Нулевой интервал завода отвергается");

		World world = BuildWorld({
			"##########",
			"#P.......#",
			"#........#",
			"#...F....#",
			"#........#",
			"##########",
		});
		const GameField& field = world.GetField();
		Check(field.GetCell(Position(4, 3)).GetType() == CellType::Factory &&
			field.GetCell(Position(5, 4)).GetType() == CellType::Factory,
			"Завод занимает 4 клетки");
		Check(!field.GetCell(Position(4, 3)).IsPassable(), "Клетки завода непроходимы");

		int before = static_cast<int>(world.GetAliveRobots().size());
		for (int turn = 0; turn < 5; ++turn) {
			world.AdvanceFactories();
		}
		Check(static_cast<int>(world.GetAliveRobots().size()) == before, "За 5 ходов (интервал 6) враг не создан");
		world.AdvanceFactories();
		Check(world.CountAliveEnemies() == 1, "На 6 ходу создан один враг");
		Position spawned;
		for (Robot* robot : world.GetAliveRobots()) {
			if (robot->GetTeam() == Team::Enemy) {
				spawned = field.GetRobotPosition(*robot);
			}
		}
		bool isAdjacent = spawned.GetX() >= 3 && spawned.GetX() <= 6 && spawned.GetY() >= 2 && spawned.GetY() <= 5;
		Check(isAdjacent, "Враг появился рядом с заводом");
		for (int turn = 0; turn < 6; ++turn) {
			world.AdvanceFactories();
		}
		Check(world.CountAliveEnemies() == 2, "Через следующие 6 ходов создан второй враг");

		World walled = BuildWorld({
			"#######",
			"#P....#",
			"#.....#",
			"#.....#",
			"#.....#",
			"#######",
		});
		Check(!walled.TryAddFactory(RobotFactory(Position(5, 3), 3, Robot::Config())),
			"Завод, выходящий за поле, не размещается");
		Check(!walled.TryAddFactory(RobotFactory(Position(0, 0), 3, Robot::Config())),
			"Завод на стенах не размещается");
		Check(!walled.GetField().TrySetCellType(Position(1, 1), CellType::Wall),
			"Клетку с роботом нельзя превратить в стену");
		Check(walled.TryAddFactory(RobotFactory(Position(3, 3), 3, Robot::Config())) &&
			!walled.GetField().TrySetCellType(Position(3, 3), CellType::Wall),
			"Клетку завода нельзя перекрасить в другой тип");
	}

	void TestComputerController() {
		std::cout << "\n--- ComputerController ---\n";
		World world = BuildWorld({
			"#########",
			"#P..#..E#",
			"#...#...#",
			"#.......#",
			"#########",
		});
		MovementController movement(world);
		ComputerController computer(world, movement);
		const GameField& field = world.GetField();
		Robot* enemy = nullptr;
		for (Robot* robot : world.GetAliveRobots()) {
			if (robot->GetTeam() == Team::Enemy) {
				enemy = robot;
			}
		}
		Position before = field.GetRobotPosition(*enemy);
		enemy->StartTurn();
		computer.TakeTurn(*enemy);
		Position after = field.GetRobotPosition(*enemy);
		Check(after != before && enemy->GetRemainingMovement() == 0,
			"Враг за ход тратит все очки движения, двигаясь к игроку");
		for (int turn = 0; turn < 6 && world.GetPlayer().IsAlive() &&
			field.GetRobotPosition(*enemy).ManhattanDistanceTo(field.GetRobotPosition(world.GetPlayer())) > 1; ++turn) {
			enemy->StartTurn();
			computer.TakeTurn(*enemy);
			enemy->EndTurn();
		}
		Check(field.GetRobotPosition(*enemy).ManhattanDistanceTo(field.GetRobotPosition(world.GetPlayer())) <= 1,
			"Враг дошёл до игрока");
		int healthBefore = world.GetPlayer().GetHealth().GetCurrent();
		enemy->StartTurn();
		computer.TakeTurn(*enemy);
		Check(world.GetPlayer().GetHealth().GetCurrent() < healthBefore, "Враг атакует игрока");

		World sealed = BuildWorld({
			"#########",
			"#E.#A#.P#",
			"#..###..#",
			"#.......#",
			"#########",
		});
		MovementController sealedMovement(sealed);
		ComputerController sealedComputer(sealed, sealedMovement);
		Robot* sealedEnemy = nullptr;
		for (Robot* robot : sealed.GetAliveRobots()) {
			if (robot->GetTeam() == Team::Enemy) {
				sealedEnemy = robot;
			}
		}
		Position sealedBefore = sealed.GetField().GetRobotPosition(*sealedEnemy);
		sealedEnemy->StartTurn();
		sealedComputer.TakeTurn(*sealedEnemy);
		Check(sealed.GetField().GetRobotPosition(*sealedEnemy) != sealedBefore,
			"Враг идёт к достижимой цели, если ближайшая замурована");

		World swampy = BuildWorld({
			"#######",
			"#E~~~P#",
			"#.....#",
			"#.....#",
			"#######",
		});
		MovementController swampyMovement(swampy);
		ComputerController swampyComputer(swampy, swampyMovement);
		Robot* swampyEnemy = nullptr;
		for (Robot* robot : swampy.GetAliveRobots()) {
			if (robot->GetTeam() == Team::Enemy) {
				swampyEnemy = robot;
			}
		}
		swampyEnemy->StartTurn();
		swampyComputer.TakeTurn(*swampyEnemy);
		Check(swampy.GetField().GetRobotPosition(*swampyEnemy) == Position(3, 2),
			"Враг обходит болото, если путь по полу дешевле");
	}

	void TestLevelBuilder() {
		std::cout << "\n--- LevelBuilder ---\n";
		LevelBuilder builder;
		CheckThrows<std::invalid_argument>([&builder] { builder.Build({}); }, "Пустая карта отвергается");
		CheckThrows<std::invalid_argument>([&builder] {
			builder.Build({"#####", "#P..#", "####", "#...#", "#####"});
		}, "Строки разной длины отвергаются");
		CheckThrows<std::invalid_argument>([&builder] {
			builder.Build({"#####", "#...#", "#...#", "#...#", "#####"});
		}, "Карта без игрока отвергается");
		CheckThrows<std::invalid_argument>([&builder] {
			builder.Build({"#####", "#P?.#", "#...#", "#...#", "#####"});
		}, "Неизвестный символ отвергается");
		CheckThrows<std::invalid_argument>([&builder] {
			builder.Build({"#####", "#PP.#", "#...#", "#...#", "#####"});
		}, "Два игрока отвергаются");
		CheckThrows<std::out_of_range>([&builder] {
			builder.Build({"####", "#P.#", "#..#", "####"});
		}, "Слишком маленькая карта отвергается");
		CheckThrows<std::invalid_argument>([&builder] {
			builder.Build({"#######", "#P....#", "#.F...#", "#.#...#", "#######"});
		}, "Стена внутри завода отвергается");
		World world = builder.Build({"#####", "#P.E#", "#.A.#", "#...#", "#####"});
		Check(world.HasPlayer() && world.CountAliveEnemies() == 1 && world.GetAliveRobots().size() == 3,
			"Корректная карта собирается: игрок, союзник и враг");
	}

	void TestConsoleInterface() {
		std::cout << "\n--- ConsoleInterface ---\n";
		std::istringstream input("w\n  S \nwest\nwa\n\nE\nq\n");
		std::ostringstream output;
		ConsoleInterface console(input, output);
		ConsoleInterface::Command command = console.ReadCommand();
		Check(command.type == ConsoleInterface::Command::Type::Move && command.direction == Direction::Up,
			"Команда w - шаг вверх");
		command = console.ReadCommand();
		Check(command.type == ConsoleInterface::Command::Type::Move && command.direction == Direction::Down,
			"Пробелы и регистр не мешают разбору команды");
		command = console.ReadCommand();
		Check(command.type == ConsoleInterface::Command::Type::Unknown, "Слово west не считается шагом");
		command = console.ReadCommand();
		Check(command.type == ConsoleInterface::Command::Type::Unknown, "Несколько команд в одной строке отвергаются");
		command = console.ReadCommand();
		Check(command.type == ConsoleInterface::Command::Type::Unknown, "Пустая строка - неизвестная команда");
		command = console.ReadCommand();
		Check(command.type == ConsoleInterface::Command::Type::EndTurn, "Команда e завершает ход");
		command = console.ReadCommand();
		Check(command.type == ConsoleInterface::Command::Type::Quit, "Команда q - выход");
	}

	void TestGame() {
		std::cout << "\n--- Game ---\n";
		{
			std::istringstream input("d\nd\nd\nd\ne\nd\nd\nd\ne\nd\nd\nd\ne\nd\nd\nd\ne\nd\nd\nd\ne\nq\n");
			std::ostringstream output;
			Game game(BuildWorld({"#######", "#PEE..#", "#.....#", "#.....#", "#######"}), input, output);
			GameOutcome outcome = game.Run();
			Check(outcome == GameOutcome::Victory && output.str().find("ПОБЕДА") != std::string::npos,
				"Уничтожение всех врагов приводит к победе");
			Check(output.str().find("Ранг 2") != std::string::npos, "В ходе игры игрок повысил ранг");
		}
		{
			std::istringstream input("e\ne\ne\ne\ne\ne\ne\ne\ne\ne\ne\ne\ne\ne\ne\n");
			std::ostringstream output;
			Game game(BuildWorld({"#######", "#PEEEE#", "#EEEEE#", "#EEEEE#", "#######"}), input, output);
			GameOutcome outcome = game.Run();
			Check(outcome == GameOutcome::Defeat && output.str().find("ПОРАЖЕНИЕ") != std::string::npos,
				"Гибель робота игрока приводит к поражению");
		}
		{
			std::istringstream input("d\nd\ne\nq\n");
			std::ostringstream output;
			Game game(BuildWorld({"#######", "#P...E#", "#.....#", "#.....#", "#######"}), input, output);
			game.Run();
			std::string text = output.str();
			std::size_t first = text.find("Команды:");
			Check(first != std::string::npos && text.find("Команды:", first + 1) == std::string::npos,
				"Справка по командам выводится один раз");
		}
		{
			std::istringstream input("q\n");
			std::ostringstream output;
			Game game(BuildWorld({"#######", "#P...E#", "#.....#", "#.....#", "#######"}), input, output);
			Check(game.Run() == GameOutcome::Quit, "Команда q завершает игру");
		}
		{
			std::istringstream input("x\n\nq\n");
			std::ostringstream output;
			Game game(BuildWorld({"#######", "#P...E#", "#.....#", "#.....#", "#######"}), input, output);
			game.Run();
			Check(output.str().find("Неизвестная команда") != std::string::npos,
				"Неизвестная команда не ломает игру");
		}
		{
			std::istringstream input("");
			std::ostringstream output;
			Game game(BuildWorld({"#######", "#P...E#", "#.....#", "#.....#", "#######"}), input, output);
			Check(game.Run() == GameOutcome::Quit, "Конец ввода трактуется как выход");
		}
	}

	int passedCount_;
	int failedCount_;
};

int main() {
	TestRunner runner;
	return runner.RunAll();
}
