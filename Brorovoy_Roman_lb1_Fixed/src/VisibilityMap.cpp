#include "VisibilityMap.h"

VisibilityMap::VisibilityMap(const GameField& field)
	: field_(field),
		visibleNow_(field.GetCellCount(), false),
		rememberedTypes_(field.GetCellCount()) {}

void VisibilityMap::Update(
	const Position& viewerPosition, int radius) {
	visibleNow_.assign(visibleNow_.size(), false);

	int squaredRadius = radius * radius;

	for (int y = 0; y < field_.GetHeight(); ++y) {
		for (int x = 0; x < field_.GetWidth(); ++x) {
			Position position(x, y);

			if (viewerPosition.SquaredDistanceTo(position) > squaredRadius) {
				continue;
			}

			visibleNow_[field_.GetCellIndex(position)] = true;

			CellType type = field_.GetCell(position).GetType();

			if (type != CellType::Floor) {
				rememberedTypes_[field_.GetCellIndex(position)] = type;
			}
		}
	}
}

bool VisibilityMap::IsVisible(const Position& position) const {
	return field_.IsInside(position)
		&& visibleNow_[field_.GetCellIndex(position)];
}

std::optional<CellType> VisibilityMap::GetRememberedType(
	const Position& position) const {
	if (!field_.IsInside(position)) {
		return std::nullopt;
	}

	return rememberedTypes_[field_.GetCellIndex(position)];
}
