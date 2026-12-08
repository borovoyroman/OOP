#ifndef POSITION_H
#define POSITION_H

#include <array>

enum class Direction {
	Up,
	Down,
	Left,
	Right
};

class Position {
public:
	Position();
	Position(int x, int y);

	int GetX() const;
	int GetY() const;

	Position Moved(Direction direction) const;
	std::array<Position, 4> GetNeighbors() const;

	int ManhattanDistanceTo(const Position& other) const;
	int SquaredDistanceTo(const Position& other) const;

	bool operator==(const Position& other) const;
	bool operator!=(const Position& other) const;
	bool operator<(const Position& other) const;

private:
	int x_;
	int y_;
};

#endif
