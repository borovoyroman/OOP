#ifndef LEVEL_BUILDER_H
#define LEVEL_BUILDER_H

#include <string>
#include <vector>

#include "Position.h"
#include "Robot.h"
#include "World.h"

class LevelBuilder {
public:
    LevelBuilder();

    World Build(const std::vector<std::string>& layout, int difficulty = 0,
                bool randomEffects = true) const;

private:
    void AddRandomEffects(World& world, int difficulty) const;
    void SetEnemyRanks(World& world, int difficulty) const;
    void ValidateLayout(const std::vector<std::string>& layout) const;
    void ApplySymbol(World& world, char symbol, const Position& position) const;
    void RequireSuccess(bool isSuccess, char symbol, const Position& position) const;

    Robot::Config playerConfig_;
    Robot::Config allyConfig_;
    Robot::Config enemyConfig_;
    int factoryTurnsBetweenSpawns_;
};

#endif
