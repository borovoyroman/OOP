#include "Repair.h"
#include "AbilityContext.h"
#include "Robot.h"
#include "Shield.h"
#include <memory>

bool Repair::Apply(const AbilityContext& context) const {
    auto& actor = context.Actor();
    int amount = 10 * level_;
    int missing = actor.GetHealth().GetMaximum() - actor.GetHealth().GetCurrent();
    actor.Heal(amount);
    if (amount > missing) actor.AddStatus(std::make_unique<Shield>(amount - missing));
    return true;
}
