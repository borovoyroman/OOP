#include "AbilityContext.h"
#include "GameField.h"
#include "Robot.h"
#include <algorithm>

Robot* AbilityContext::TargetInRange(int radius) const {
    if (!field_.IsInside(target_)) return nullptr;
    const auto origin = field_.GetRobotPosition(actor_);
    if (origin.ManhattanDistanceTo(target_) > radius) return nullptr;
    auto* robot = field_.GetCell(target_).GetOccupant();
    if (!robot || robot == &actor_ || !robot->IsAlive()) return nullptr;
    return robot;
}

std::vector<Robot*> AbilityContext::NearbyRobots(int radius) const {
    std::vector<Robot*> robots;
    const auto origin = field_.GetRobotPosition(actor_);
    const int minX = std::max(0, origin.GetX() - radius);
    const int maxX = std::min(field_.GetWidth() - 1, origin.GetX() + radius);
    const int minY = std::max(0, origin.GetY() - radius);
    const int maxY = std::min(field_.GetHeight() - 1, origin.GetY() + radius);
    for (int y = minY; y <= maxY; ++y) {
        for (int x = minX; x <= maxX; ++x) {
            Position pos(x, y);
            if (origin.ManhattanDistanceTo(pos) > radius) continue;
            auto* robot = field_.GetCell(pos).GetOccupant();
            if (robot && robot != &actor_ && robot->IsAlive()) robots.push_back(robot);
        }
    }
    return robots;
}

bool AbilityContext::TryMoveActor(int radius) const {
    if (actor_.MovementBlocked() || !field_.IsInside(target_)) return false;
    if (field_.GetRobotPosition(actor_).ManhattanDistanceTo(target_) > radius) return false;
    if (!field_.GetCell(target_).IsFree()) return false;
    return field_.TryMoveRobot(actor_, target_);
}
