#pragma once
#include "World.h"
#include "VisibilityMap.h"
#include "GameOutcome.h"
#include <utility>
class Session {
public:
    explicit Session(World world) : world_(std::move(world)), visibility_(world_.GetField()) {}
    Session(const Session&)=delete;
    Session& operator=(const Session&) = delete;
    Session(Session&&) = default;
    Session& operator=(Session&&) = default;
    const World& GetWorld() const { return world_; }
    const VisibilityMap& GetVisibility() const { return visibility_; }
    bool NeedsInitialAbility() const { return world_.GetPlayer().Abilities().empty(); }
    int GetLevel() const { return level_; }
    int GetTurn() const { return turn_; }
    int GetDifficulty() const { return difficulty_; }
    int GetModifiers() const { return modifiers_; }
    int GetAbilityUses() const { return abilityUses_; }
    int GetMode() const { return mode_; }
    int GetViewMode() const { return viewMode_; }
    GameOutcome GetOutcome() const { return outcome_; }
private:
    template<class Levels> friend class Game;
    friend class SaveRepository;
    World world_;
    VisibilityMap visibility_;
    int level_=1, turn_=1, difficulty_=0, modifiers_=0, abilityUses_=0, mode_=0, viewMode_=0;
    GameOutcome outcome_=GameOutcome::InProgress;
};
