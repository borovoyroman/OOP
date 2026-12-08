#ifndef CELL_H
#define CELL_H

#include <vector>
#include <utility>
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

	const auto& Effects() const { return effects_; }
	void AddEffect(int kind, int amount);
	void ApplyEffects(Robot& robot);
private:
	std::vector<std::pair<int,int>> effects_;
	bool IsPassableType(CellType type) const;

	CellType type_;
	Robot* occupant_;
};

#endif
