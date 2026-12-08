#ifndef CONSOLE_INTERFACE_H
#define CONSOLE_INTERFACE_H

#include <istream>
#include <ostream>
#include <string>

#include "Cell.h"
#include "GameOutcome.h"
#include "Position.h"
#include "Robot.h"
#include "VisibilityMap.h"
#include "World.h"

class ConsoleInterface {
public:
	struct Command {
		enum class Type {
			Move,
			EndTurn,
			Quit,
			Unknown, Ability, Learn, Item, Mode
		};

		Type type;
		Direction direction;
		int kind=0;
		Position target{};
	};

	ConsoleInterface(std::istream& input, std::ostream& output);

	Command ReadCommand();

	void Render(const World& world, const VisibilityMap& visibility, int turnNumber) const;
	void ShowHelp() const;
	void ShowPrompt() const;
	void ShowMessage(const std::string& message) const;
	void ShowActionResult(ActionResult result) const;
	void ShowOutcome(GameOutcome outcome) const;

	void CycleMode() { mode_=(mode_+1)%4; }
private:
	int mode_=0;
	char GetCellSymbol(const World& world, const VisibilityMap& visibility,
		const Position& position) const;
	char GetTerrainSymbol(CellType type) const;
	char GetRobotSymbol(const World& world, const Robot& robot) const;
	void RenderStatus(const Robot& player, int turnNumber) const;

	static constexpr char kHiddenSymbol = ' ';

	std::istream& input_;
	std::ostream& output_;
};

#endif
