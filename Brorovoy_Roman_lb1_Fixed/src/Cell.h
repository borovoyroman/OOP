#ifndef CELL_H
#define CELL_H

class Robot;

enum class CellType {
	Floor,
	Swamp,
	Wall,
	Factory
};

class Cell {
public:
	explicit Cell(CellType type = CellType::Floor);

	CellType GetType() const;
	bool TrySetType(CellType newType);
	bool IsPassable() const;
	int GetMovementCost() const;

	Robot* GetOccupant() const;
	bool IsFree() const;
	bool TryPlaceOccupant(Robot& robot);
	void ClearOccupant();

private:
	bool IsPassableType(CellType type) const;

	CellType type_;
	Robot* occupant_;
};

#endif
