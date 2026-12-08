#include "Loot.h"
#include "Robot.h"
bool Loot::OnApply(Robot& robot) {
	robot.ReceiveRandomItem();
	return false;
}
