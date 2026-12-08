#pragma once
#include "StatusBase.h"
class Burn final : public StatusBase {
public:
	using StatusBase::StatusBase;
	int Kind() const override { return 2; }
	std::unique_ptr<Status> Clone() const override { return std::make_unique<Burn>(*this); }
	void Tick(Robot& robot) override;
};
