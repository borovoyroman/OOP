#include "Robot.h"
#include "AbilityFactory.h"
#include "AbilityContext.h"
#include <random>

#include <algorithm>
#include <stdexcept>

Robot::Robot(Team team, const Config& config) try
    : team_(team),
        rank_(1),
        attack_(config.attack),
        speed_(config.speed),
        visionRadius_(config.visionRadius),
        energyRegeneration_(config.energyRegeneration),
        actionEnergyCost_(config.actionEnergyCost),
        remainingMovement_(config.speed),
        health_(config.maxHealth),
        energy_(config.maxEnergy),
        experience_(config.experienceToRankUp, 0) {
    if (config.maxHealth <= 0 || attack_ <= 0 || config.maxEnergy <= 0 ||
        energyRegeneration_ < 0 || actionEnergyCost_ <= 0 ||
        config.experienceToRankUp <= 0 || speed_ <= 0 || visionRadius_ < 0 ||
        config.maxHealth > kStatLimit || config.maxEnergy > kStatLimit ||
        attack_ > kStatLimit || config.experienceToRankUp > kStatLimit ||
        energyRegeneration_ > kStatLimit || actionEnergyCost_ > kStatLimit ||
        speed_ > 1000 || visionRadius_ > 50 ||
        (team_ != Team::Player && team_ != Team::Enemy)) {
        throw std::invalid_argument("Недопустимая конфигурация робота");
    }
} catch (const std::invalid_argument&) {
    throw std::invalid_argument("Недопустимая конфигурация робота");
}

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
    return attack_ + (attackBoost_ > 0 ? 5 : 0);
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
    if(amount < 0) throw std::invalid_argument("damage");
    for(auto& status : statuses_) amount = status->Absorb(amount);
    health_.Decrease(amount);
}

void Robot::Heal(int amount) {
    if (IsAlive()) {
        health_.Increase(amount);
    }
}

bool Robot::TrySpendEnergy(int amount) {
    return energy_.TrySpend(amount);
}

bool Robot::TrySpendMovement(int cost) {
    if (MovementBlocked() || cost < 0 || cost > remainingMovement_) {
        return false;
    }
    remainingMovement_ -= cost;
    return true;
}

void Robot::GainExperience(int amount) {
    if (amount < 0) {
        throw std::invalid_argument("Опыт нельзя уменьшить");
    }
    while (amount > 0 && rank_ < kRankLimit) {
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
        other.TakeDamage(GetAttack());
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
    for(auto& status : statuses_) if(status->Amount()>0) status->Tick(*this);
    RemoveExpired();
    if(attackBoost_>0) --attackBoost_;
}

void Robot::RankUp() {
    if (rank_ >= kRankLimit) return;
    ++rank_;
    if(IsPlayer()) ++pendingUpgrades_;
    attack_ = std::min(kStatLimit, attack_ + kAttackPerRank);

    health_.SetMaximum(std::min(kStatLimit, health_.GetMaximum() + kHealthPerRank));
    health_.Increase(kHealthPerRank);
    energy_.SetMaximum(std::min(kStatLimit, energy_.GetMaximum() + kEnergyPerRank));
    energy_.Increase(kEnergyPerRank);

    int nextRequirement = static_cast<int>(std::min<long long>(kStatLimit,
        static_cast<long long>(experience_.GetMaximum()) * kExperienceGrowthPercent / 100));
    experience_ = BoundedValue(std::max(1, nextRequirement), 0);
}

int Robot::GetHealPower() const {
    return std::max(1, attack_ / 2);
}

void Robot::RemoveExpired() {
    auto end = std::remove_if(statuses_.begin(), statuses_.end(),
                              [](const auto& s) { return s->Amount() <= 0; });
    statuses_.erase(end, statuses_.end());
}
void Robot::AddStatus(std::unique_ptr<Status> status) {
    if (!status || !IsAlive() || !status->OnApply(*this)) return;
    RemoveExpired();
    for (auto& existing : statuses_) {
        if (existing->Kind() == status->Kind()) {
            existing->Merge(status->Amount());
            return;
        }
    }
    statuses_.push_back(std::move(status));
}
bool Robot::MovementBlocked() const {
    return std::any_of(statuses_.begin(), statuses_.end(),
                       [](const auto& status) { return status->BlocksMovement(); });
}
void Robot::EnablePlayer() {
    if (!inventory_) inventory_.emplace();
}
void Robot::AssignEnemyAbility(int kind) {
    if (team_ == Team::Enemy && abilities_.empty() && (kind == 2 || kind == 3)) {
        abilities_.push_back(AbilityFactory{}.Create(kind));
    }
}
Ability* Robot::FindAbility(int kind) {
    auto found = std::find_if(abilities_.begin(), abilities_.end(),
                              [kind](const auto& a) { return a->Kind() == kind; });
    return found == abilities_.end() ? nullptr : found->get();
}
bool Robot::Learn(int kind, bool initial) {
    if (!IsPlayer() || kind < 0 || kind > 3 ||
        (initial ? !abilities_.empty() : pendingUpgrades_ <= 0)) return false;
    if (auto* ability = FindAbility(kind)) {
        if (ability->Level() >= 1000) return false;
        ability->Upgrade();
        --pendingUpgrades_;
        return true;
    }
    abilities_.push_back(AbilityFactory{}.Create(kind));
    if (!initial) --pendingUpgrades_;
    return true;
}
bool Robot::AbilityBlocked() {
    for (auto& status : statuses_) {
        if (status->Amount() > 0 && status->ConsumeAbility()) {
            RemoveExpired();
            return true;
        }
    }
    return false;
}
bool Robot::UseAbility(int kind, GameField& field, const Position& target) {
    if (!IsAlive()) return false;
    auto* ability = FindAbility(kind);
    if (!ability || AbilityBlocked() || energy_.GetCurrent() < ability->Cost()) return false;
    AbilityContext context(field, *this, target);
    if (!ability->Apply(context)) return false;
    TrySpendEnergy(ability->Cost());
    return true;
}
bool Robot::UseItem(int kind) {
    if (!IsPlayer() || !IsAlive() || !inventory_->Take(kind)) return false;
    if (kind == 0) Heal(25);
    else if (kind == 1) energy_.Increase(15);
    else attackBoost_ = 3;
    return true;
}

void Robot::ReceiveRandomItem() {
    if (!IsPlayer()) return;
    static std::mt19937 random(std::random_device{}());
    std::uniform_int_distribution<int> kind(0, 2);
    inventory_->Add(kind(random));
}

bool Robot::HasAbility(int kind) const {
    return std::any_of(abilities_.begin(), abilities_.end(),
                       [kind](const auto& a) { return a->Kind() == kind; });
}

void Robot::PrepareNextLevel(bool keepStatuses) {
    energy_ = BoundedValue(energy_.GetMaximum());
    if (!keepStatuses) statuses_.clear();
    StartTurn();
}
void Robot::SetEnemyRank(int rank) {
    while (rank_ < rank && rank_ < kRankLimit) RankUp();
}
