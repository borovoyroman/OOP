#include "GameField.h"
#include "Robot.h"

#include <stdexcept>
#include <string>

GameField::GameField(int width, int height) : width_(width), height_(height) {
	bool isWidthValid = width >= kMinSize && width <= kMaxSize;
	bool isHeightValid = height >= kMinSize && height <= kMaxSize;
	if (!isWidthValid || !isHeightValid) {
		throw std::out_of_range("Размер поля должен быть в диапазоне от " +
			std::to_string(kMinSize) + " до " + std::to_string(kMaxSize));
	}
	cells_.assign(GetCellCount(), Cell(CellType::Floor));
}

int GameField::GetWidth() const {
	return width_;
}

int GameField::GetHeight() const {
	return height_;
}

std::size_t GameField::GetCellCount() const {
	return static_cast<std::size_t>(width_) * height_;
}

std::size_t GameField::GetCellIndex(const Position& position) const {
	if (!IsInside(position)) {
		throw std::out_of_range("Клетка вне поля");
	}
	return static_cast<std::size_t>(position.GetY()) * width_ + position.GetX();
}

bool GameField::IsInside(const Position& position) const {
	return position.GetX() >= 0 && position.GetX() < width_ &&
		position.GetY() >= 0 && position.GetY() < height_;
}

const Cell& GameField::GetCell(const Position& position) const {
	return cells_[GetCellIndex(position)];
}

bool GameField::TrySetCellType(const Position& position, CellType type) {
	if (!IsInside(position)) {
		return false;
	}
	return GetMutableCell(position).TrySetType(type);
}

bool GameField::TryPlaceRobot(Robot& robot, const Position& position) {
	if (!robot.IsAlive() || ContainsRobot(robot) || !IsInside(position)) {
		return false;
	}
	if (!GetMutableCell(position).TryPlaceOccupant(robot)) {
		return false;
	}
	robotPositions_.emplace(&robot, position);
	return true;
}

bool GameField::TryMoveRobot(Robot& robot, const Position& destination) {
	if (!robot.IsAlive() || !ContainsRobot(robot) || !IsInside(destination)) {
		return false;
	}
	Position origin = robotPositions_.at(&robot);
	if (!GetMutableCell(destination).TryPlaceOccupant(robot)) {
		return false;
	}
	GetMutableCell(origin).ClearOccupant();
	robotPositions_.at(&robot) = destination;
	GetMutableCell(destination).ApplyEffects(robot);
	return true;
}

void GameField::RemoveRobot(const Robot& robot) {
	auto found = robotPositions_.find(&robot);
	if (found == robotPositions_.end()) {
		return;
	}
	GetMutableCell(found->second).ClearOccupant();
	robotPositions_.erase(found);
}

bool GameField::ContainsRobot(const Robot& robot) const {
	return robotPositions_.count(&robot) > 0;
}

Position GameField::GetRobotPosition(const Robot& robot) const {
	auto found = robotPositions_.find(&robot);
	if (found == robotPositions_.end()) {
		throw std::out_of_range("Робота нет на поле");
	}
	return found->second;
}

Cell& GameField::GetMutableCell(const Position& position) {
	return cells_[GetCellIndex(position)];
}
