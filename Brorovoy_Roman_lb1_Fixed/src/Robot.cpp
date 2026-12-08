#include "Robot.h"

#include <algorithm>
#include <stdexcept>

const Robot::Config& Robot::ValidateConfig(const Robot::Config& config) {
	bool isValid = config.maxHealth > 0 && config.attack > 0 && config.maxEnergy > 0 &&
		config.energyRegeneration >= 0 && config.actionEnergyCost > 0 &&
		config.experienceToRankUp > 0 && config.speed > 0 &&
		config.visionRadius >= 0;
	if (!isValid) {
		throw std::invalid_argument("Недопустимая конфигурация робота");
	}
	return config;
}

Robot::Robot(Team team, const Config& config)
	: team_(team),
		rank_(1),
		attack_(ValidateConfig(config).attack),
		speed_(config.speed),
		visionRadius_(config.visionRadius),
		energyRegeneration_(config.energyRegeneration),
		actionEnergyCost_(config.actionEnergyCost),
		remainingMovement_(config.speed),
		health_(config.maxHealth),
		energy_(config.maxEnergy),
		experience_(config.experienceToRankUp, 0) {}

Team Robot::GetTeam() const {
	return team_;
}

bool Robot::IsEnemyOf(const Robot& other) const {
	return team_ != other.team_;
}

int Robot::GetRank() const {
	return rank_;
}

int Robot::GetAttack() const {
	return attack_;
}

int Robot::GetSpeed() const {
	return speed_;
}

int Robot::GetVisionRadius() const {
	return visionRadius_;
}

int Robot::GetRemainingMovement() const {
	return remainingMovement_;
}

const BoundedValue& Robot::GetHealth() const {
	return health_;
}

const BoundedValue& Robot::GetEnergy() const {
	return energy_;
}

const BoundedValue& Robot::GetExperience() const {
	return experience_;
}

bool Robot::IsAlive() const {
	return !health_.IsEmpty();
}

void Robot::TakeDamage(int amount) {
	health_.Decrease(amount);
}

void Robot::Heal(int amount) {
	if (IsAlive()) {
		health_.Increase(amount);
	}
}

bool Robot::TrySpendEnergy(int amount) {
	if (energy_.GetCurrent() < amount) {
		return false;
	}
	energy_.Decrease(amount);
	return true;
}

bool Robot::TrySpendMovement(int cost) {
	if (cost > remainingMovement_) {
		return false;
	}
	remainingMovement_ -= cost;
	return true;
}

void Robot::GainExperience(int amount) {
	if (amount < 0) {
		throw std::invalid_argument("Опыт нельзя уменьшить");
	}
	while (amount > 0) {
		int missingExperience = experience_.GetMaximum() - experience_.GetCurrent();
		if (amount < missingExperience) {
			experience_.Increase(amount);
			return;
		}
		amount -= missingExperience;
		RankUp();
	}
}

ActionResult Robot::InteractWith(Robot& other) {
	if (&other == this || !IsAlive() || !other.IsAlive()) {
		return ActionResult::Blocked;
	}
	if (!TrySpendEnergy(actionEnergyCost_)) {
		return ActionResult::NotEnoughEnergy;
	}
	if (IsEnemyOf(other)) {
		other.TakeDamage(attack_);
		if (!other.IsAlive()) {
			GainExperience(other.GetExperienceReward());
		}
		return ActionResult::Attacked;
	}
	other.Heal(GetHealPower());
	return ActionResult::Healed;
}

int Robot::GetExperienceReward() const {
	return rank_ * kExperiencePerVictimRank;
}

bool Robot::CanAct() const {
	return IsAlive() && (remainingMovement_ > 0 || energy_.GetCurrent() >= actionEnergyCost_);
}

void Robot::StartTurn() {
	remainingMovement_ = speed_;
}

void Robot::EndTurn() {
	energy_.Increase(energyRegeneration_);
}

void Robot::RankUp() {
	++rank_;
	attack_ += kAttackPerRank;

	health_.SetMaximum(health_.GetMaximum() + kHealthPerRank);
	health_.Increase(kHealthPerRank);
	energy_.SetMaximum(energy_.GetMaximum() + kEnergyPerRank);
	energy_.Increase(kEnergyPerRank);

	int nextRequirement = experience_.GetMaximum() * kExperienceGrowthPercent / 100;
	experience_ = BoundedValue(std::max(1, nextRequirement), 0);
}

int Robot::GetHealPower() const {
	return std::max(1, attack_ / 2);
}
