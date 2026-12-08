#pragma once
#include "UpgradeableAbility.h"
#include <algorithm>
class Repair final : public UpgradeableAbility {
public:
	using UpgradeableAbility::UpgradeableAbility;
	int Kind() const override { return 2; }
	int Cost() const override { return 6; }
	bool Apply(World& world, Robot& actor, const Position& target) const override;
};
