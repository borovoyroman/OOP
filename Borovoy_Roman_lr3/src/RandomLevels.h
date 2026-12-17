#pragma once
#include "LevelBuilder.h"
#include <random>
#include <algorithm>

class RandomMapGenerator {
public:
    World Generate(int level, int difficulty) const {
        std::mt19937 random(std::random_device{}());
        auto rows = CreateTerrain(random);
        rows[1][1] = 'P';
        PlaceEnemies(rows, std::min(12, 2 + level), random);
        return LevelBuilder{}.Build(rows, std::min(999999, level - 1 + difficulty));
    }
private:
    static constexpr int width_ = 16;
    static constexpr int height_ = 12;
    std::vector<std::string> CreateTerrain(std::mt19937& random) const {
        std::vector<std::string> rows(height_, std::string(width_, '.'));
        for (int y = 0; y < height_; ++y) {
            for (int x = 0; x < width_; ++x) {
                if (y == 0 || x == 0 || y == height_ - 1 || x == width_ - 1) {
                    rows[y][x] = '#';
                } else if (random() % 7 == 0) rows[y][x] = '~';
            }
        }
        return rows;
    }
    void PlaceEnemies(std::vector<std::string>& rows, int count,
                      std::mt19937& random) const {
        while (count > 0) {
            int x = 5 + random() % (width_ - 6);
            int y = 1 + random() % (height_ - 2);
            if (rows[y][x] == 'E') continue;
            rows[y][x] = 'E';
            --count;
        }
    }
};

template<int LevelCount = 3> class RandomLevels : public RandomMapGenerator {
    static_assert(LevelCount > 0, "positive level count required");
public:
    int Count() const { return LevelCount; }
};
using DefaultRandomLevels = RandomLevels<3>;
