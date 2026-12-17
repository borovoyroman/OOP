#include "World.h"

#include <algorithm>
#include <random>
#include <optional>
#include <stdexcept>

World::World(int width, int height) : field_(width, height) {}

GameField& World::GetField() {
    return field_;
}

const GameField& World::GetField() const {
    return field_;
}

bool World::TrySetPlayer(std::unique_ptr<Robot> player, const Position& position) {
    if (player_ != nullptr || player == nullptr || !player->IsAlive() ||
        player->GetTeam() != Team::Player) {
        return false;
    }
    if (!field_.TryPlaceRobot(*player, position)) {
        return false;
    }
    player->EnablePlayer();
    player_ = std::move(player);
    return true;
}

bool World::TryAddComputerRobot(std::unique_ptr<Robot> robot, const Position& position) {
    if (!robot || !robot->IsAlive() || !field_.IsInside(position) ||
        !field_.GetCell(position).IsFree() || field_.ContainsRobot(*robot)) return false;
    static std::mt19937 random(std::random_device{}());
    robot->AssignEnemyAbility(2 + random() % 2);
    return TryAddRestoredRobot(std::move(robot), position);
}

bool World::TryAddRestoredRobot(std::unique_ptr<Robot> robot, const Position& position) {
    if (robot == nullptr || !robot->IsAlive() || !field_.TryPlaceRobot(*robot, position)) {
        return false;
    }
    computerRobots_.push_back(std::move(robot));
    return true;
}

bool World::TryAddFactory(RobotFactory factory) {
    std::vector<Position> occupiedPositions = factory.GetOccupiedPositions();
    for (const Position& position : occupiedPositions) {
        if (!field_.IsInside(position) || !field_.GetCell(position).IsFree()) {
            return false;
        }
    }
    for (const Position& position : occupiedPositions) {
        field_.TrySetCellType(position, CellType::Factory);
    }
    factories_.push_back(std::move(factory));
    return true;
}

bool World::HasPlayer() const {
    return player_ != nullptr;
}

Robot& World::GetPlayer() {
    if (player_ == nullptr) {
        throw std::logic_error("Робот игрока не создан");
    }
    return *player_;
}

const Robot& World::GetPlayer() const {
    if (player_ == nullptr) {
        throw std::logic_error("Робот игрока не создан");
    }
    return *player_;
}

std::vector<Robot*> World::GetAliveRobots() const {
    std::vector<Robot*> aliveRobots;
    if (player_ != nullptr && player_->IsAlive()) {
        aliveRobots.push_back(player_.get());
    }
    for (const std::unique_ptr<Robot>& robot : computerRobots_) {
        if (robot->IsAlive()) {
            aliveRobots.push_back(robot.get());
        }
    }
    return aliveRobots;
}

int World::CountAliveEnemies() const {
    int enemyCount = 0;
    for (const Robot* robot : GetAliveRobots()) {
        if (robot->GetTeam() == Team::Enemy) {
            ++enemyCount;
        }
    }
    return enemyCount;
}

void World::RemoveDeadRobots() {
    for (const std::unique_ptr<Robot>& robot : computerRobots_) {
        if (!robot->IsAlive()) {
            field_.RemoveRobot(*robot);
        }
    }
    computerRobots_.erase(
        std::remove_if(computerRobots_.begin(), computerRobots_.end(),
            [](const std::unique_ptr<Robot>& robot) { return !robot->IsAlive(); }),
        computerRobots_.end());
    if (player_ != nullptr && !player_->IsAlive()) {
        field_.RemoveRobot(*player_);
    }
}

void World::AdvanceFactories() {
    for (RobotFactory& factory : factories_) {
        factory.AdvanceTurn();
        if (!factory.IsReadyToProduce()) {
            continue;
        }
        std::optional<Position> spawnPosition = factory.FindSpawnPosition(field_);
        if (!spawnPosition.has_value()) {
            continue;
        }
        TryAddComputerRobot(factory.Produce(), *spawnPosition);
    }
}

std::unique_ptr<Robot> World::ReleasePlayer() {
    if (!player_) throw std::logic_error("missing player");
    field_.RemoveRobot(*player_);
    return std::move(player_);
}
void World::ReplacePlayer(std::unique_ptr<Robot> robot) {
    auto position = field_.GetRobotPosition(GetPlayer());
    ReleasePlayer();
    if (!TrySetPlayer(std::move(robot), position)) {
        throw std::logic_error("player placement");
    }
}
