#pragma once
#include "StatusBase.h"
class Loot final : public StatusBase {
public:
	using StatusBase::StatusBase;
	int Kind() const override { return 4; }
	std::unique_ptr<Status> Clone() const override { return std::make_unique<Loot>(*this); }
	bool OnApply(Robot& robot) override;
	void Tick(Robot&) override { amount_ = 0; }
};
