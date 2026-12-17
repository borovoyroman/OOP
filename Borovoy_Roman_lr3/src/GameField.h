#ifndef GAME_FIELD_H
#define GAME_FIELD_H

#include <cstddef>
#include <map>
#include <vector>

#include "Cell.h"
#include "Position.h"

class Robot;

class GameField {
public:
    static constexpr int kMinSize = 5;
    static constexpr int kMaxSize = 50;

    GameField(int width, int height);
    GameField(const GameField&) = delete;
    GameField& operator=(const GameField&) = delete;
    GameField(GameField&&) = default;
    GameField& operator=(GameField&&) = default;

    int GetWidth() const;
    int GetHeight() const;
    std::size_t GetCellCount() const;
    std::size_t GetCellIndex(const Position& position) const;
    bool IsInside(const Position& position) const;
    const Cell& GetCell(const Position& position) const;
    bool TrySetCellType(const Position& position, CellType type);

    bool TryPlaceRobot(Robot& robot, const Position& position);
    bool TryMoveRobot(Robot& robot, const Position& destination);
    void RemoveRobot(const Robot& robot);
    bool ContainsRobot(const Robot& robot) const;
    Position GetRobotPosition(const Robot& robot) const;

    void AddEffect(const Position& position, int kind, int amount) {
        GetMutableCell(position).AddEffect(kind, amount);
    }
private:
    Cell& GetMutableCell(const Position& position);

    int width_;
    int height_;
    std::vector<Cell> cells_;
    std::map<const Robot*, Position> robotPositions_;
};

#endif
