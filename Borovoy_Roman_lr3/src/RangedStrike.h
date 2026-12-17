#pragma once
#include "UpgradeableAbility.h"
#include <algorithm>
class RangedStrike final : public UpgradeableAbility {
public:
    using UpgradeableAbility::UpgradeableAbility;
    int Kind() const override { return 1; }
    int Cost() const override { return 8; }
    bool Apply(const AbilityContext& context) const override;
};
