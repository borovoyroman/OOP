#include "RangedStrike.h"
#include "World.h"
#include "Burn.h"
bool RangedStrike::Apply(World& world, Robot& actor, const Position& target) const {
	auto& field = world.GetField();
	if(!field.IsInside(target) || field.GetRobotPosition(actor).ManhattanDistanceTo(target)>3) return false;
	auto* robot=field.GetCell(target).GetOccupant();
	if(!robot || robot==&actor || !robot->IsAlive()) return false;
	robot->TakeDamage(actor.GetAttack()+4*level_);
	if(robot->IsAlive()) robot->AddStatus(std::make_unique<Burn>(3));
	else if(actor.IsEnemyOf(*robot)) actor.GainExperience(robot->GetExperienceReward());
	return true;
}
