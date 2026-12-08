#ifndef ROBOT_H
#define ROBOT_H

#include "BoundedValue.h"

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

private:
	static const Config& ValidateConfig(const Config& config);
	void RankUp();
	int GetHealPower() const;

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
