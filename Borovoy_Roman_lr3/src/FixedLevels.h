#pragma once
#include "LevelBuilder.h"
#include <fstream>

class FixedLevels {
public:
    int Count() const { return 2; }
    World Generate(int level, int difficulty) const {
        std::ifstream file("levels/level" + std::to_string(level) + ".txt");
        if (!file) throw std::runtime_error("level file missing");
        std::vector<std::string> rows;
        std::string row;
        while (std::getline(file, row)) {
            if (!row.empty() && row.back() == '\r') row.pop_back();
            rows.push_back(row);
        }
        return LevelBuilder{}.Build(rows, difficulty, false);
    }
};
