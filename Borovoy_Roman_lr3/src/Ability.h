#pragma once
#include <memory>
class World;
class Robot;
class Position;
class Ability {
public:
	virtual ~Ability() = 0;
	virtual int Kind() const = 0;
	virtual int Level() const = 0;
	virtual int Cost() const = 0;
	virtual void Upgrade() = 0;
	virtual bool Apply(World& world, Robot& actor, const Position& target) const = 0;
};
inline Ability::~Ability() = default;
