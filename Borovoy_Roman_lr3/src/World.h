#ifndef WORLD_H
#define WORLD_H

#include <memory>
#include <stdexcept>
#include <vector>

#include "GameField.h"
#include "Position.h"
#include "Robot.h"
#include "RobotFactory.h"

class World {
public:
    World(int width, int height);

    GameField& GetField();
    const GameField& GetField() const;

    bool TrySetPlayer(std::unique_ptr<Robot> player, const Position& position);

    bool TryAddComputerRobot(std::unique_ptr<Robot> robot, const Position& position);

    bool TryAddFactory(RobotFactory factory);

    bool HasPlayer() const;
    std::unique_ptr<Robot> ReleasePlayer();
    void ReplacePlayer(std::unique_ptr<Robot> robot);
    Robot& GetPlayer();
    const Robot& GetPlayer() const;

    std::vector<Robot*> GetAliveRobots() const;

    int CountAliveEnemies() const;

    void RemoveDeadRobots();

    void AdvanceFactories();

private:
    friend class SaveRepository;
    bool TryAddRestoredRobot(std::unique_ptr<Robot> robot, const Position& position);
    GameField field_;
    std::unique_ptr<Robot> player_;
    std::vector<std::unique_ptr<Robot>> computerRobots_;
    std::vector<RobotFactory> factories_;
};

#endif
