#include "Burn.h"
#include "Robot.h"
void Burn::Tick(Robot& robot) { if(amount_>0) { robot.TakeDamage(4); --amount_; } }
