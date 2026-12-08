#include "Teleport.h"
#include "World.h"
bool Teleport::Apply(World& world, Robot& actor, const Position& target) const {
	auto& field=world.GetField();
	if(actor.MovementBlocked() || !field.IsInside(target) || field.GetRobotPosition(actor).ManhattanDistanceTo(target)>5 || !field.GetCell(target).IsFree()) return false;
	return field.TryMoveRobot(actor,target);
}
