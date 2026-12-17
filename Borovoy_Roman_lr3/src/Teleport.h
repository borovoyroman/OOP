#pragma once
#include "UpgradeableAbility.h"
#include <algorithm>
class Teleport final : public UpgradeableAbility {
public:
    using UpgradeableAbility::UpgradeableAbility;
    int Kind() const override { return 3; }
    int Cost() const override { return std::max(1, 11-level_); }
    bool Apply(const AbilityContext& context) const override;
};
