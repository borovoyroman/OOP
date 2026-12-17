#include "RangedStrike.h"
#include "AbilityContext.h"
#include "Robot.h"
#include "Burn.h"
#include <memory>

bool RangedStrike::Apply(const AbilityContext& context) const {
    auto* robot = context.TargetInRange(3);
    if (!robot) return false;
    auto& actor = context.Actor();
    robot->TakeDamage(actor.GetAttack() + 4 * level_);
    if (robot->IsAlive()) robot->AddStatus(std::make_unique<Burn>(3));
    else if (actor.IsEnemyOf(*robot)) actor.GainExperience(robot->GetExperienceReward());
    return true;
}
