#pragma once
#include "Position.h"
#include <vector>

class GameField;
class Robot;

class AbilityContext {
public:
    AbilityContext(GameField& field, Robot& actor, const Position& target)
        : field_(field), actor_(actor), target_(target) {}

    Robot& Actor() const { return actor_; }
    Robot* TargetInRange(int radius) const;
    std::vector<Robot*> NearbyRobots(int radius) const;
    bool TryMoveActor(int radius) const;

private:
    GameField& field_;
    Robot& actor_;
    Position target_;
};
