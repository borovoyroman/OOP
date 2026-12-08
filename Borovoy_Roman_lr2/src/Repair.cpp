#include "Repair.h"
#include "World.h"
#include "Shield.h"
bool Repair::Apply(World&, Robot& actor, const Position&) const {
	int amount=10*level_, excess=amount-(actor.GetHealth().GetMaximum()-actor.GetHealth().GetCurrent());
	actor.Heal(amount);
	if(excess>0) actor.AddStatus(std::make_unique<Shield>(excess));
	return true;
}
