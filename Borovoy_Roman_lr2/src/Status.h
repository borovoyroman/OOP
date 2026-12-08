#pragma once
#include <memory>
class Robot;
class Status {
public:
	virtual ~Status() = 0;
	virtual int Kind() const = 0;
	virtual bool OnApply(Robot& robot) = 0;
	virtual int Amount() const = 0;
	virtual void Merge(int amount) = 0;
	virtual bool BlocksMovement() const = 0;
	virtual bool ConsumeAbility() = 0;
	virtual int Absorb(int damage) = 0;
	virtual void Tick(Robot& robot) = 0;
	virtual std::unique_ptr<Status> Clone() const = 0;
};
inline Status::~Status() = default;
