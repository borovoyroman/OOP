#include "RobotFactory.h"

#include <stdexcept>

RobotFactory::RobotFactory(
	const Position& topLeft,
	int turnsBetweenSpawns,
	const Robot::Config& enemyConfig)
	: topLeft_(topLeft),
		turnsBetweenSpawns_(turnsBetweenSpawns),
		turnsSinceLastSpawn_(0),
		enemyConfig_(enemyConfig) {
	if (turnsBetweenSpawns <= 0) {
		throw std::invalid_argument(
			"Интервал создания роботов должен быть положительным");
	}
}

std::vector<Position> RobotFactory::GetOccupiedPositions() const {
	std::vector<Position> positions;

	for (int offsetY = 0; offsetY < kSize; ++offsetY) {
		for (int offsetX = 0; offsetX < kSize; ++offsetX) {
			positions.push_back(Position(
				topLeft_.GetX() + offsetX,
				topLeft_.GetY() + offsetY));
		}
	}

	return positions;
}

void RobotFactory::AdvanceTurn() {
	if (turnsSinceLastSpawn_ < turnsBetweenSpawns_) {
		++turnsSinceLastSpawn_;
	}
}

bool RobotFactory::IsReadyToProduce() const {
	return turnsSinceLastSpawn_ >= turnsBetweenSpawns_;
}

std::optional<Position> RobotFactory::FindSpawnPosition(
	const GameField& field) const {
	for (int y = topLeft_.GetY() - 1;
		y <= topLeft_.GetY() + kSize; ++y) {
		for (int x = topLeft_.GetX() - 1;
			x <= topLeft_.GetX() + kSize; ++x) {
			Position candidate(x, y);

			if (IsInsideFactory(candidate) || !field.IsInside(candidate)) {
				continue;
			}

			if (field.GetCell(candidate).IsFree()) {
				return candidate;
			}
		}
	}

	return std::nullopt;
}

std::unique_ptr<Robot> RobotFactory::Produce() {
	if (!IsReadyToProduce()) {
		throw std::logic_error(
			"Завод ещё не готов создавать робота");
	}

	turnsSinceLastSpawn_ = 0;
	return std::make_unique<Robot>(Team::Enemy, enemyConfig_);
}

bool RobotFactory::IsInsideFactory(const Position& position) const {
	return position.GetX() >= topLeft_.GetX()
		&& position.GetX() < topLeft_.GetX() + kSize
		&& position.GetY() >= topLeft_.GetY()
		&& position.GetY() < topLeft_.GetY() + kSize;
}
