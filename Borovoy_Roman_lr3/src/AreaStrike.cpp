#include "AreaStrike.h"
#include "AbilityContext.h"
#include "Robot.h"
#include "Overload.h"
#include <memory>

bool AreaStrike::Apply(const AbilityContext& context) const {
    auto& actor = context.Actor();
    const int damage = actor.GetAttack();
    for (auto* robot : context.NearbyRobots(level_)) {
        robot->TakeDamage(damage);
        if (robot->IsAlive()) robot->AddStatus(std::make_unique<Overload>(1));
        else if (actor.IsEnemyOf(*robot)) actor.GainExperience(robot->GetExperienceReward());
    }
    return true;
}
