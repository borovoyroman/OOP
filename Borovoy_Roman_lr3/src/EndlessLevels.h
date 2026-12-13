#pragma once
#include "RandomLevels.h"
class EndlessLevels : public RandomLevels {
public:
	int Count() const { return 0; }
};
