#include "AreaStrike.h"
#include "World.h"
#include "Overload.h"
bool AreaStrike::Apply(World& world, Robot& actor, const Position&) const {
	auto origin = world.GetField().GetRobotPosition(actor);
	for(auto* robot : world.GetAliveRobots()) {
		if(robot == &actor || origin.ManhattanDistanceTo(world.GetField().GetRobotPosition(*robot)) > level_) continue;
		robot->TakeDamage(actor.GetAttack());
		if(robot->IsAlive()) robot->AddStatus(std::make_unique<Overload>(1));
		else if(actor.IsEnemyOf(*robot)) actor.GainExperience(robot->GetExperienceReward());
	}
	return true;
}
