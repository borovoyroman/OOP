#pragma once
#include "Status.h"
#include <algorithm>
#include <stdexcept>
class StatusBase : public Status {
public:
    explicit StatusBase(int amount) : amount_(amount) {
        if (amount <= 0 || amount > 1000000) throw std::invalid_argument("status amount");
    }
    bool OnApply(Robot&) override { return true; }
    int Amount() const override { return amount_; }
    void Merge(int amount) override {
        if(amount<=0 || amount>1000000) throw std::invalid_argument("status amount");
        amount_ = std::min(1000000, amount_ + amount);
    }
    bool BlocksMovement() const override { return false; }
    bool ConsumeAbility() override { return false; }
    int Absorb(int damage) override { return damage; }
    void Tick(Robot&) override {}
protected:
    int amount_;
};
