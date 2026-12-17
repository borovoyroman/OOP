#include "LevelBuilder.h"

#include <cstddef>
#include <algorithm>
#include <random>
#include <memory>
#include <stdexcept>

LevelBuilder::LevelBuilder() : factoryTurnsBetweenSpawns_(6) {
    playerConfig_.maxHealth = 100;
    playerConfig_.attack = 12;
    playerConfig_.maxEnergy = 30;
    playerConfig_.energyRegeneration = 15;
    playerConfig_.speed = 4;

    allyConfig_.maxHealth = 60;
    allyConfig_.attack = 8;
}

World LevelBuilder::Build(const std::vector<std::string>& layout, int difficulty,
                          bool randomEffects) const {
    ValidateLayout(layout);
    World world(static_cast<int>(layout[0].size()), static_cast<int>(layout.size()));
    for (std::size_t y = 0; y < layout.size(); ++y) {
        for (std::size_t x = 0; x < layout[y].size(); ++x) {
            ApplySymbol(world, layout[y][x], Position(static_cast<int>(x), static_cast<int>(y)));
        }
    }
    if (!world.HasPlayer()) {
        throw std::invalid_argument("На карте нет робота игрока (символ P)");
    }
    if (randomEffects) AddRandomEffects(world, difficulty);
    SetEnemyRanks(world, difficulty);
    return world;
}

void LevelBuilder::ValidateLayout(const std::vector<std::string>& layout) const {
    if (layout.empty()) {
        throw std::invalid_argument("Карта пуста");
    }
    for (const std::string& row : layout) {
        if (row.size() != layout[0].size()) {
            throw std::invalid_argument("Все строки карты должны быть одной длины");
        }
    }
}

void LevelBuilder::ApplySymbol(World& world, char symbol, const Position& position) const {
    switch (symbol) {
        case '.':
            return;
        case 'S':
            world.GetField().AddEffect(position,0,1); return;
        case 'B':
            world.GetField().AddEffect(position,2,3); return;
        case 'O':
            world.GetField().AddEffect(position,1,1); return;
        case 'H':
            world.GetField().AddEffect(position,3,10); return;
        case 'I':
            world.GetField().AddEffect(position,4,1); return;
        case 'T':
            world.GetField().AddEffect(position,0,1);
            world.GetField().AddEffect(position,3,10); return;
        case '#':
            RequireSuccess(world.GetField().TrySetCellType(position, CellType::Wall),
                           symbol, position);
            return;
        case '~':
            RequireSuccess(world.GetField().TrySetCellType(position, CellType::Swamp),
                           symbol, position);
            return;
        case 'P':
            RequireSuccess(world.TrySetPlayer(
                std::make_unique<Robot>(Team::Player, playerConfig_), position), symbol, position);
            return;
        case 'A':
            RequireSuccess(world.TryAddComputerRobot(
                std::make_unique<Robot>(Team::Player, allyConfig_), position), symbol, position);
            return;
        case 'E':
            RequireSuccess(world.TryAddComputerRobot(
                std::make_unique<Robot>(Team::Enemy, enemyConfig_), position), symbol, position);
            return;
        case 'F':
            RequireSuccess(world.TryAddFactory(
                RobotFactory(position, factoryTurnsBetweenSpawns_, enemyConfig_)),
                           symbol, position);
            return;
        default:
            RequireSuccess(false, symbol, position);
    }
}

void LevelBuilder::RequireSuccess(bool isSuccess, char symbol, const Position& position) const {
    if (!isSuccess) {
        throw std::invalid_argument(std::string("Не удалось разместить '") + symbol +
            "' в клетке (" + std::to_string(position.GetX()) + ", " +
            std::to_string(position.GetY()) + ")");
    }
}

void LevelBuilder::AddRandomEffects(World& world, int difficulty) const {
    std::mt19937 random(std::random_device{}());
    auto& field = world.GetField();
    const int twoEffects = std::min(35, 5 + difficulty * 2);
    const int atLeastOne = std::min(85, 25 + difficulty * 4);
    for (int y = 0; y < field.GetHeight(); ++y) {
        for (int x = 0; x < field.GetWidth(); ++x) {
            Position position(x, y);
            if (!field.GetCell(position).IsFree()) continue;
            int roll = random() % 100;
            int count = roll < twoEffects ? 2 : roll < atLeastOne ? 1 : 0;
            for (int i = 0; i < count; ++i) {
                int kind = random() % 5;
                field.AddEffect(position, kind, kind == 3 ? 10 : kind == 2 ? 3 : 1);
            }
        }
    }
}

void LevelBuilder::SetEnemyRanks(World& world, int difficulty) const {
    for (auto* robot : world.GetAliveRobots()) {
        if (robot->GetTeam() == Team::Enemy) {
            robot->SetEnemyRank(std::min(1000000, 1 + difficulty));
        }
    }
}
