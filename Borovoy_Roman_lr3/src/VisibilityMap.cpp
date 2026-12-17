#include "VisibilityMap.h"
#include <stdexcept>

VisibilityMap::VisibilityMap(const GameField& field)
    : width_(field.GetWidth()), height_(field.GetHeight()),
        visibleNow_(field.GetCellCount(), false),
        rememberedTypes_(field.GetCellCount()) {}

void VisibilityMap::Update(
    const GameField& field, const Position& viewerPosition, int radius) {
    if (field.GetWidth() != width_ || field.GetHeight() != height_) {
        throw std::invalid_argument("visibility dimensions mismatch");
    }
    visibleNow_.assign(visibleNow_.size(), false);

    int squaredRadius = radius * radius;

    for (int y = 0; y < height_; ++y) {
        for (int x = 0; x < width_; ++x) {
            Position position(x, y);

            if (viewerPosition.SquaredDistanceTo(position) > squaredRadius) {
                continue;
            }

            visibleNow_[Index(position)] = true;

            CellType type = field.GetCell(position).GetType();

            if (type != CellType::Floor) {
                rememberedTypes_[Index(position)] = type;
            }
        }
    }
}

bool VisibilityMap::IsVisible(const Position& position) const {
    return IsInside(position)
        && visibleNow_[Index(position)];
}

std::optional<CellType> VisibilityMap::GetRememberedType(
    const Position& position) const {
    if (!IsInside(position)) {
        return std::nullopt;
    }

    return rememberedTypes_[Index(position)];
}

bool VisibilityMap::IsInside(const Position& position) const {
    return position.GetX() >= 0 && position.GetX() < width_ &&
           position.GetY() >= 0 && position.GetY() < height_;
}
std::size_t VisibilityMap::Index(const Position& position) const {
    return static_cast<std::size_t>(position.GetY()) * width_ + position.GetX();
}
