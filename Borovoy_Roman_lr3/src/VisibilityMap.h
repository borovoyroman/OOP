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

    void Update(const GameField& field, const Position& viewerPosition, int radius);
    bool IsVisible(const Position& position) const;
    std::optional<CellType> GetRememberedType(
        const Position& position) const;

private:
    friend class SaveRepository;
    // Храню размеры поля, поскольку после перемещения Session адрес поля меняется.
    int width_;
    int height_;
    bool IsInside(const Position& position) const;
    std::size_t Index(const Position& position) const;
    std::vector<bool> visibleNow_;
    std::vector<std::optional<CellType>> rememberedTypes_;
};

#endif
