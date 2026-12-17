#include "Cell.h"

#include "StatusFactory.h"
#include "Robot.h"
#include <random>
#include <stdexcept>

Cell::Cell(CellType type)
    : type_(type), occupant_(nullptr) {}

CellType Cell::GetType() const {
    return type_;
}

bool Cell::TrySetType(CellType newType) {
    if (type_ == CellType::Factory) {
        return false;
    }
    if (occupant_ != nullptr && !IsPassableType(newType)) {
        return false;
    }
    type_ = newType;
    if (!IsPassable()) effects_.clear();
    return true;
}

bool Cell::IsPassable() const {
    return IsPassableType(type_);
}

int Cell::GetMovementCost() const {
    switch (type_) {
        case CellType::Floor:
            return 1;
        case CellType::Swamp:
            return 2;
        case CellType::Wall:
        case CellType::Factory:
            break;
    }
    throw std::logic_error(
        "У непроходимой клетки нет стоимости перемещения");
}

Robot* Cell::GetOccupant() const {
    return occupant_;
}

bool Cell::IsFree() const {
    return IsPassable() && occupant_ == nullptr;
}

bool Cell::TryPlaceOccupant(Robot& robot) {
    if (!IsFree()) {
        return false;
    }
    occupant_ = &robot;
    return true;
}

void Cell::ClearOccupant() {
    occupant_ = nullptr;
}

bool Cell::IsPassableType(CellType type) const {
    return type == CellType::Floor || type == CellType::Swamp;
}

void Cell::AddEffect(int kind,int amount) {
    if(!IsPassable() || effects_.size()>=2) throw std::invalid_argument("cell effects");
    StatusFactory{}.Create(kind,amount);
    effects_.emplace_back(kind,amount);
}
void Cell::ApplyEffects(Robot& robot) {
    if(effects_.empty()) return;
    for(auto [kind,amount]:effects_) robot.AddStatus(StatusFactory{}.Create(kind,amount));
    static std::mt19937 random(std::random_device{}());
    effects_.erase(effects_.begin()+random()%effects_.size());
}
