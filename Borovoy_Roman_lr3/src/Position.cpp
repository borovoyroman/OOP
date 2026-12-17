#include "Position.h"

#include <cstdlib>
#include <stdexcept>
#include <tuple>

Position::Position() : x_(0), y_(0) {}

Position::Position(int x, int y) : x_(x), y_(y) {}

int Position::GetX() const {
	return x_;
}

int Position::GetY() const {
	return y_;
}

Position Position::Moved(Direction direction) const {
	switch (direction) {
		case Direction::Up:
			return Position(x_, y_ - 1);
		case Direction::Down:
			return Position(x_, y_ + 1);
		case Direction::Left:
			return Position(x_ - 1, y_);
		case Direction::Right:
			return Position(x_ + 1, y_);
	}

	throw std::logic_error("Неизвестное направление");
}

std::array<Position, 4> Position::GetNeighbors() const {
	return {{
		Moved(Direction::Up),
		Moved(Direction::Down),
		Moved(Direction::Left),
		Moved(Direction::Right)
	}};
}

int Position::ManhattanDistanceTo(const Position& other) const {
	return std::abs(x_ - other.x_) + std::abs(y_ - other.y_);
}

int Position::SquaredDistanceTo(const Position& other) const {
	int deltaX = x_ - other.x_;
	int deltaY = y_ - other.y_;

	return deltaX * deltaX + deltaY * deltaY;
}

bool Position::operator==(const Position& other) const {
	return x_ == other.x_ && y_ == other.y_;
}

bool Position::operator!=(const Position& other) const {
	return !(*this == other);
}

bool Position::operator<(const Position& other) const {
	return std::tie(x_, y_) < std::tie(other.x_, other.y_);
}
