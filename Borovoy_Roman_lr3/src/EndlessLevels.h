#pragma once
#include "RandomLevels.h"

class EndlessLevels : public RandomMapGenerator {
public:
    int Count() const { return 0; }
};
