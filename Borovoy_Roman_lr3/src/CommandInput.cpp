#include "CommandInput.h"
#include <fstream>
#include <sstream>
#include <set>

CommandInput::CommandInput(std::istream& input, const std::string& path)
    : input_(input) {
    const std::map<char, std::string> defaults = {
        {'w', "up"}, {'a', "left"}, {'s', "down"}, {'d', "right"},
        {'e', "end"}, {'q', "menu"}, {'b', "ability"}, {'l', "learn"},
        {'i', "item"}, {'v', "mode"}, {'k', "save"}, {'o', "load"}
    };
    std::set<std::string> required, seen;
    for (const auto& entry : defaults) required.insert(entry.second);
    std::ifstream file(path);
    std::string line;
    bool valid = bool(file);
    while (std::getline(file, line)) {
        std::istringstream parser(line);
        std::string key, name, extra;
        if (!(parser >> key >> name) || parser >> extra || key.size() != 1 ||
            !required.count(name) || !seen.insert(name).second ||
            !keys_.emplace(key[0], name).second) {
            valid = false;
            break;
        }
    }
    if (!valid || seen != required) {
        keys_ = defaults;
        fallback_ = true;
    }
}

Command CommandInput::Read() {
    std::string line;
    if (!std::getline(input_, line)) return {Command::Type::Quit};
    return Parse(line);
}

Command CommandInput::ReadInitialAbility() {
    std::string line;
    if (!std::getline(input_, line)) return {Command::Type::Quit};
    std::istringstream parser(line);
    char digit;
    if (parser >> digit && digit >= '0' && digit <= '3' && (parser >> std::ws).eof()) {
        return {Command::Type::Learn, Direction::Up, digit - '0'};
    }
    return Parse(line);
}

Command CommandInput::Parse(const std::string& line) const {
    std::istringstream parser(line);
    char key;
    if (!(parser >> key) || !keys_.count(key)) return {};
    const auto& name = keys_.at(key);
    Command result;
    std::string extra;
    const std::map<std::string, Direction> directions = {
        {"up", Direction::Up}, {"down", Direction::Down},
        {"left", Direction::Left}, {"right", Direction::Right}
    };
    const auto direction = directions.find(name);
    if (direction != directions.end()) {
        result.type = Command::Type::Move;
        result.direction = direction->second;
    } else if (name == "end") result.type = Command::Type::EndTurn;
    else if (name == "menu") result.type = Command::Type::Quit;
    else if (name == "mode") result.type = Command::Type::Mode;
    else if (name == "save") result.type = Command::Type::Save;
    else if (name == "load") result.type = Command::Type::Load;
    else {
        if (name == "ability") result.type = Command::Type::Ability;
        else if (name == "learn") result.type = Command::Type::Learn;
        else result.type = Command::Type::Item;
        if (!(parser >> result.kind)) return {};
        if (name == "ability" && (result.kind == 1 || result.kind == 3)) {
            int x, y;
            if (!(parser >> x >> y)) return {};
            result.target = Position(x, y);
        }
    }
    if (parser >> extra) return {};
    return result;
}

bool CommandInput::ReadNumber(int& value, int low, int high) {
    std::string line, extra;
    if (!std::getline(input_, line)) return false;
    std::istringstream parser(line);
    return (parser >> value) && !(parser >> extra) && value >= low && value <= high;
}

std::string CommandInput::DescribeControls() const {
    const std::map<std::string, std::string> labels = {
        {"up", "вверх"}, {"down", "вниз"}, {"left", "влево"}, {"right", "вправо"},
        {"end", "конец хода"}, {"menu", "меню"}, {"mode", "вид"},
        {"save", "сохранить"}, {"load", "загрузить"}, {"ability", "способность N [X Y]"},
        {"learn", "изучить или улучшить N"}, {"item", "предмет N"}
    };
    std::ostringstream out;
    out << "Текущее управление:\n";
    for (const auto& entry : keys_) {
        out << entry.first << " - " << labels.at(entry.second) << "\n";
    }
    return out.str();
}
