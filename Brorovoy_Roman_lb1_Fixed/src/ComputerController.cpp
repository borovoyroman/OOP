#include "ComputerController.h"

#include <functional>
#include <map>
#include <queue>
#include <utility>
#include <vector>

ComputerController::ComputerController(World& world, MovementController& movementController)
	: world_(world), movementController_(movementController) {}

void ComputerController::TakeTurn(Robot& robot) {
	while (robot.CanAct()) {
		std::optional<Position> nextStep = FindBestStep(robot);
		if (!nextStep.has_value()) {
			return;
		}
		ActionResult result = movementController_.TryStep(robot, *nextStep);
		if (result != ActionResult::Moved && result != ActionResult::Attacked) {
			return;
		}
	}
}

std::optional<Position> ComputerController::FindBestStep(const Robot& robot) const {
	const GameField& field = world_.GetField();
	Position origin = field.GetRobotPosition(robot);

	std::optional<Path> best;
	for (Robot* candidate : world_.GetAliveRobots()) {
		if (!robot.IsEnemyOf(*candidate)) {
			continue;
		}
		std::optional<Path> path = FindPath(origin, field.GetRobotPosition(*candidate));
		if (path.has_value() && (!best.has_value() || path->cost < best->cost)) {
			best = path;
		}
	}
	if (!best.has_value()) {
		return std::nullopt;
	}
	return best->firstStep;
}

std::optional<ComputerController::Path> ComputerController::FindPath(
	const Position& start, const Position& goal) const {
	if (start == goal) {
		return std::nullopt;
	}

	using QueueItem = std::pair<int, Position>;
	std::priority_queue<QueueItem, std::vector<QueueItem>, std::greater<QueueItem>> frontier;
	std::map<Position, int> costs;
	std::map<Position, Position> cameFrom;
	costs[start] = 0;
	cameFrom.emplace(start, start);
	frontier.push({0, start});

	const GameField& field = world_.GetField();
	while (!frontier.empty()) {
		QueueItem item = frontier.top();
		frontier.pop();
		const Position& current = item.second;
		if (item.first > costs.at(current)) {
			continue;
		}
		if (current == goal) {
			break;
		}
		for (const Position& neighbor : current.GetNeighbors()) {
			if (!CanEnter(neighbor, goal)) {
				continue;
			}
			int newCost = item.first + field.GetCell(neighbor).GetMovementCost();
			auto known = costs.find(neighbor);
			if (known != costs.end() && known->second <= newCost) {
				continue;
			}
			costs[neighbor] = newCost;
			cameFrom[neighbor] = current;
			frontier.push({newCost, neighbor});
		}
	}

	if (costs.count(goal) == 0) {
		return std::nullopt;
	}
	Position step = goal;
	while (cameFrom.at(step) != start) {
		step = cameFrom.at(step);
	}
	return Path{step, costs.at(goal)};
}

bool ComputerController::CanEnter(const Position& position, const Position& goal) const {
	const GameField& field = world_.GetField();
	if (!field.IsInside(position)) {
		return false;
	}
	if (position == goal) {
		return field.GetCell(position).IsPassable();
	}
	return field.GetCell(position).IsFree();
}
