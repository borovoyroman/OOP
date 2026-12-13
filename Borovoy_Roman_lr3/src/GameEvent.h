#pragma once
#include <functional>
#include <string>
class GameEvent {
public:
	using Sink=std::function<void(int,const std::string&)>;
	static constexpr int Program=0, Gameplay=1, ProgramError=2, GameError=3;
};
