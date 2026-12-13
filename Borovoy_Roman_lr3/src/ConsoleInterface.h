#ifndef CONSOLE_INTERFACE_H
#define CONSOLE_INTERFACE_H

#include <istream>
#include <map>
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

	explicit ConsoleInterface(std::ostream& output);


	void Render(const World& world, const VisibilityMap& visibility, int turnNumber) const;
	void ShowHelp() const;
	void ShowPrompt() const;
	void ShowMessage(const std::string& message) const;
	void ShowActionResult(ActionResult result) const;
	void ShowOutcome(GameOutcome outcome) const;

	void SetStyle(const std::map<std::pair<int,char>,std::pair<char,int>>& style) { style_=style; }
	void SetMode(int mode) { if(mode>=0 && mode<4) mode_=mode; }
	void CycleMode() { mode_=(mode_+1)%4; }
private:
	int mode_=0;
	std::map<std::pair<int,char>,std::pair<char,int>> style_;
	char GetCellSymbol(const World& world, const VisibilityMap& visibility,
		const Position& position) const;
	char GetTerrainSymbol(CellType type) const;
	char GetRobotSymbol(const World& world, const Robot& robot) const;
	void RenderStatus(const Robot& player, int turnNumber) const;

	static constexpr char kHiddenSymbol = ' ';

	std::ostream& output_;
};

#endif
