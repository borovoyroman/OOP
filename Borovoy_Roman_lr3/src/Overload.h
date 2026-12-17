#pragma once
#include "StatusBase.h"
class Overload final : public StatusBase {
public:
    using StatusBase::StatusBase;
    int Kind() const override { return 1; }
    std::unique_ptr<Status> Clone() const override { return std::make_unique<Overload>(*this); }
    void Merge(int) override {}
    bool ConsumeAbility() override {
        if (amount_ == 0) return false;
        amount_ = 0;
        return true;
    }
};
