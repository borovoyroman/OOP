#ifndef VISIBILITY_MAP_H
#define VISIBILITY_MAP_H

#include <optional>
#include <vector>

#include "Cell.h"
#include "GameField.h"
#include "Position.h"

class VisibilityMap {
public:
	explicit VisibilityMap(const GameField& field);

	void Update(const Position& viewerPosition, int radius);
	bool IsVisible(const Position& position) const;
	std::optional<CellType> GetRememberedType(
		const Position& position) const;

private:
	friend class SaveRepository;
	const GameField& field_;
	std::vector<bool> visibleNow_;
	std::vector<std::optional<CellType>> rememberedTypes_;
};

#endif
