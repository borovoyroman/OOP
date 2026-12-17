#pragma once

class AbilityContext;

class Ability {
public:
    virtual ~Ability() = 0;
    virtual int Kind() const = 0;
    virtual int Level() const = 0;
    virtual int Cost() const = 0;
    virtual void Upgrade() = 0;
    virtual bool Apply(const AbilityContext& context) const = 0;
};
inline Ability::~Ability() = default;
