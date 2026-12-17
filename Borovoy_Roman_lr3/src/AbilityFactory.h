#pragma once
#include <memory>
#include <stdexcept>
#include "AreaStrike.h"
#include "RangedStrike.h"
#include "Repair.h"
#include "Teleport.h"
class AbilityFactory {
public:
    std::unique_ptr<Ability> Create(int kind, int level = 1) const {
        switch(kind) {
            case 0: return std::make_unique<AreaStrike>(level);
            case 1: return std::make_unique<RangedStrike>(level);
            case 2: return std::make_unique<Repair>(level);
            case 3: return std::make_unique<Teleport>(level);
            default: throw std::invalid_argument("ability kind");
        }
    }
};
