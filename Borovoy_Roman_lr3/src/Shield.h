#pragma once
#include "StatusBase.h"
class Shield final : public StatusBase {
public:
    using StatusBase::StatusBase;
    int Kind() const override { return 3; }
    std::unique_ptr<Status> Clone() const override { return std::make_unique<Shield>(*this); }
    int Absorb(int damage) override {
        if (damage < 0) throw std::invalid_argument("damage");
        int blocked = std::min(damage, amount_);
        amount_ -= blocked;
        return damage - blocked;
    }
};
