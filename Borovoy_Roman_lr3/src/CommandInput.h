#pragma once
#include "Command.h"
#include <istream>
#include <map>
#include <string>
class CommandInput {
public:
	explicit CommandInput(std::istream& input, const std::string& path);
	Command Read();
	bool UsedDefaults() const { return fallback_; }
private:
	std::istream& input_;
	std::map<char,std::string> keys_;
	bool fallback_=false;
};
