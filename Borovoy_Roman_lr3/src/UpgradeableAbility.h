#pragma once
#include "Ability.h"
#include <stdexcept>
class UpgradeableAbility : public Ability {
public:
    explicit UpgradeableAbility(int level = 1) : level_(level) {
        if (level < 1 || level > 1000) throw std::invalid_argument("ability level");
    }
    int Level() const override { return level_; }
    void Upgrade() override { if(level_ < 1000) ++level_; }
protected:
    int level_;
};
