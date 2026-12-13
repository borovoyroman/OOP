#ifndef ROBOT_FACTORY_H
#define ROBOT_FACTORY_H

#include <memory>
#include <optional>
#include <vector>

#include "GameField.h"
#include "Position.h"
#include "Robot.h"

class RobotFactory {
public:
	static constexpr int kSize = 2;

	RobotFactory(const Position& topLeft, int turnsBetweenSpawns,
				const Robot::Config& enemyConfig);

	std::vector<Position> GetOccupiedPositions() const;
	void AdvanceTurn();
	bool IsReadyToProduce() const;
	std::optional<Position> FindSpawnPosition(const GameField& field) const;
	std::unique_ptr<Robot> Produce();

private:
	friend class SaveRepository;
	bool IsInsideFactory(const Position& position) const;

	Position topLeft_;
	int turnsBetweenSpawns_;
	int turnsSinceLastSpawn_;
	Robot::Config enemyConfig_;
};

#endif
