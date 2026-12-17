#pragma once
#include "Command.h"
#include <istream>
#include <map>
#include <string>
class CommandInput {
public:
    explicit CommandInput(std::istream& input, const std::string& path);
    Command Read();
    Command ReadInitialAbility();
    bool ReadNumber(int& value, int low, int high);
    bool EndOfInput() const { return !input_; }
    std::string DescribeControls() const;
    bool UsedDefaults() const { return fallback_; }
private:
    Command Parse(const std::string& line) const;
    std::istream& input_;
    std::map<char,std::string> keys_;
    bool fallback_=false;
};
