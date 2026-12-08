#pragma once
#include "StatusBase.h"
class Slow final : public StatusBase {
public:
	using StatusBase::StatusBase;
	int Kind() const override { return 0; }
	std::unique_ptr<Status> Clone() const override { return std::make_unique<Slow>(*this); }
	bool BlocksMovement() const override { return amount_ > 0; }
	void Tick(Robot&) override { if(amount_>0) --amount_; }
};
