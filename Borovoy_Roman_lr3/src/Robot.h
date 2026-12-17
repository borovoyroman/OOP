#ifndef ROBOT_H
#define ROBOT_H

#include <memory>
#include "BoundedValue.h"
#include "Ability.h"
#include "Status.h"
#include "Inventory.h"
#include <vector>
#include <optional>
class GameField;
class Position;

enum class Team {
    Player,
    Enemy
};

enum class ActionResult {
    Moved,
    Attacked,
    Healed,
    Blocked,
    NotEnoughMovement,
    NotEnoughEnergy
};

class Robot {
public:
    struct Config {
        int maxHealth = 30;
        int attack = 8;
        int maxEnergy = 20;
        int energyRegeneration = 10;
        int actionEnergyCost = 10;
        int experienceToRankUp = 20;
        int speed = 3;
        int visionRadius = 4;
    };

    Robot(Team team, const Config& config);

    Team GetTeam() const;
    bool IsEnemyOf(const Robot& other) const;
    int GetRank() const;
    int GetAttack() const;
    int GetSpeed() const;
    int GetVisionRadius() const;
    int GetRemainingMovement() const;
    const BoundedValue& GetHealth() const;
    const BoundedValue& GetEnergy() const;
    const BoundedValue& GetExperience() const;
    bool IsAlive() const;

    void TakeDamage(int amount);
    void Heal(int amount);
    bool TrySpendEnergy(int amount);
    void GainExperience(int amount);
    bool TrySpendMovement(int cost);

    ActionResult InteractWith(Robot& other);
    int GetExperienceReward() const;
    bool CanAct() const;
    void StartTurn();
    void EndTurn();

    void AddStatus(std::unique_ptr<Status> status);
    bool MovementBlocked() const;
    bool UseAbility(int kind, GameField& field, const Position& target);
    bool Learn(int kind, bool initial = false);
    bool HasAbility(int kind) const;
    void EnablePlayer();
    void PrepareNextLevel(bool keepStatuses);
    void SetEnemyRank(int rank);
    void AssignEnemyAbility(int kind);
    bool UseItem(int kind);
    void ReceiveRandomItem();
    int PendingUpgrades() const { return pendingUpgrades_; }
    const auto& Abilities() const { return abilities_; }
    const auto& Statuses() const { return statuses_; }
    bool IsPlayer() const { return inventory_.has_value(); }
    const Inventory& Items() const { return inventory_.value(); }
private:
    friend class SaveRepository;
    void RemoveExpired();
    Ability* FindAbility(int kind);
    bool AbilityBlocked();
    std::vector<std::unique_ptr<Ability>> abilities_;
    std::vector<std::unique_ptr<Status>> statuses_;
    std::optional<Inventory> inventory_;
    int pendingUpgrades_ = 0;
    int attackBoost_ = 0;
    void RankUp();
    int GetHealPower() const;

    static constexpr int kStatLimit = 100000000;
    static constexpr int kRankLimit = 1000000;
    static constexpr int kHealthPerRank = 20;
    static constexpr int kEnergyPerRank = 5;
    static constexpr int kAttackPerRank = 3;
    static constexpr int kExperienceGrowthPercent = 150;
    static constexpr int kExperiencePerVictimRank = 10;

    Team team_;
    int rank_;
    int attack_;
    int speed_;
    int visionRadius_;
    int energyRegeneration_;
    int actionEnergyCost_;
    int remainingMovement_;
    BoundedValue health_;
    BoundedValue energy_;
    BoundedValue experience_;
};

#endif
