#pragma once
#include <memory>
#include <stdexcept>
#include "Slow.h"
#include "Overload.h"
#include "Burn.h"
#include "Shield.h"
#include "Loot.h"
class StatusFactory {
public:
    std::unique_ptr<Status> Create(int kind, int amount) const {
        switch(kind) {
            case 0: return std::make_unique<Slow>(amount);
            case 1: return std::make_unique<Overload>(amount);
            case 2: return std::make_unique<Burn>(amount);
            case 3: return std::make_unique<Shield>(amount);
            case 4: return std::make_unique<Loot>(amount);
            default: throw std::invalid_argument("status kind");
        }
    }
};
