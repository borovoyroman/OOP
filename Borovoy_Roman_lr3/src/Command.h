#pragma once
#include "Position.h"
class Command {
public:
	enum class Type { Move, EndTurn, Quit, Unknown, Ability, Learn, Item, Mode, Save, Load };
	Type type=Type::Unknown;
	Direction direction=Direction::Up;
	int kind=0;
	Position target{};
};
