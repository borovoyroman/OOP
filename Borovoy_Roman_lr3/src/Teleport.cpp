#include "Teleport.h"
#include "AbilityContext.h"

bool Teleport::Apply(const AbilityContext& context) const {
    return context.TryMoveActor(5);
}
