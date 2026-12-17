#pragma once
#include "Session.h"
#include "Command.h"
#include "ComputerController.h"
#include "StatusFactory.h"
#include "GameEvent.h"
#include <random>
#include <string>
#include <utility>
#include <stdexcept>

template<class Levels> class Game {
public:
    Game(int mode, int difficulty, GameEvent::Sink sink = {})
        : state_(CreateInitial(mode, difficulty)), sink_(std::move(sink)) {
        state_.mode_ = mode;
        state_.difficulty_ = difficulty;
        SelectModifiers();
        Refresh(state_);
    }

    explicit Game(Session candidate, GameEvent::Sink sink = {})
        : state_(std::move(candidate)), sink_(std::move(sink)) {
        ValidateSession(state_);
        Refresh(state_);
    }

    const Session& State() const { return state_; }
    void Restore(Session candidate) {
        // Если проверка или пересчёт видимости завершатся ошибкой, текущая игра сохранится.
        ValidateSession(candidate);
        Refresh(candidate);
        state_ = std::move(candidate);
    }

    std::string Execute(const Command& command) {
        auto& player = state_.world_.GetPlayer();
        if (state_.outcome_ != GameOutcome::InProgress) return "Игра завершена";
        if (command.type == Command::Type::Quit) {
            state_.outcome_ = GameOutcome::Quit;
            return "Возврат в меню";
        }
        if (command.type == Command::Type::Mode) {
            state_.viewMode_ = (state_.viewMode_ + 1) % 4;
            return "Режим отображения изменён";
        }
        if (state_.NeedsInitialAbility()) return LearnInitial(command);

        int previousRank = player.GetRank();
        Action action = Perform(command);
        Emit(action.success ? GameEvent::Gameplay : GameEvent::GameError, action.message);
        if (player.GetRank() != previousRank) {
            Emit(GameEvent::Gameplay, "player rank up: " + std::to_string(player.GetRank()));
        }
        state_.world_.RemoveDeadRobots();
        if (!player.IsAlive()) {
            state_.outcome_ = GameOutcome::Defeat;
            Emit(GameEvent::Gameplay, "defeat");
        } else if (state_.world_.CountAliveEnemies() == 0) {
            if (levels_.Count() != 0 && state_.level_ >= levels_.Count()) {
                state_.outcome_ = GameOutcome::Victory;
                Emit(GameEvent::Gameplay, "victory");
            } else {
                NextLevel();
                return "Следующий уровень";
            }
        }
        Refresh(state_);
        if (action.success) return "Действие выполнено";
        return "Действие отклонено: " + action.feedback;
    }

private:
    struct Action {
        bool success;
        std::string message;
        std::string feedback;
    };
    Levels levels_;
    Session state_;
    GameEvent::Sink sink_;

    Session CreateInitial(int mode, int difficulty) const {
        if (mode < 0 || mode > 2 || difficulty < 0 || difficulty > 3) {
            throw std::invalid_argument("invalid game options");
        }
        return Session(levels_.Generate(1, difficulty));
    }
    void ValidateSession(const Session& candidate) const {
        if (!candidate.world_.HasPlayer() || !candidate.world_.GetPlayer().IsAlive() ||
            (levels_.Count() != 0 && candidate.level_ > levels_.Count())) {
            throw std::invalid_argument("invalid session");
        }
    }
    void SelectModifiers() {
        std::mt19937 random(std::random_device{}());
        while (CountModifiers() < state_.difficulty_) {
            state_.modifiers_ |= 1 << (random() % 4);
        }
    }
    int CountModifiers() const {
        int count = 0;
        for (int i = 0; i < 4; ++i) {
            if (state_.modifiers_ & (1 << i)) ++count;
        }
        return count;
    }
    void Emit(int type, const std::string& message) const {
        if (sink_) sink_(type, message);
    }
    std::string LearnInitial(const Command& command) {
        auto& player = state_.world_.GetPlayer();
        if (command.type == Command::Type::Learn && player.Learn(command.kind, true)) {
            Emit(GameEvent::Gameplay, "initial ability " + std::to_string(command.kind));
            return "Начальная способность изучена";
        }
        const std::string message = "Сначала выберите начальную способность (номер 0..3)";
        Emit(GameEvent::GameError, message);
        return message;
    }
    Action Perform(const Command& command) {
        switch (command.type) {
            case Command::Type::Move: return Move(command.direction);
            case Command::Type::Ability: return UseAbility(command.kind, command.target);
            case Command::Type::Learn: return Learn(command.kind);
            case Command::Type::Item:
                return {state_.world_.GetPlayer().UseItem(command.kind),
                        "use item " + std::to_string(command.kind), "предмет недоступен"};
            case Command::Type::EndTurn:
                FinishTurn();
                return {true, "turn finished", ""};
            default:
                return {false, "unknown command", "неизвестная команда"};
        }
    }
    Action Move(Direction direction) {
        auto& world = state_.world_;
        auto& player = world.GetPlayer();
        MovementController movement(world);
        auto origin = world.GetField().GetRobotPosition(player);
        auto dest = origin.Moved(direction);
        auto result = movement.TryStep(player, dest);
        std::string message = "player " + FormatPosition(origin) + " -> " + FormatPosition(dest);
        switch (result) {
            case ActionResult::Blocked:
                return {false, message + " blocked: obstacle or boundary", "клетка недоступна"};
            case ActionResult::NotEnoughMovement:
                return {false, message + " blocked: movement budget or slow",
                        "недостаточно очков движения или действует замедление"};
            case ActionResult::NotEnoughEnergy:
                return {false, message + " blocked: energy", "недостаточно энергии"};
            default:
                return {true, message + " result=" + std::to_string(int(result)), ""};
        }
    }
    static std::string FormatPosition(const Position& position) {
        return std::to_string(position.GetX()) + "," + std::to_string(position.GetY());
    }
    Action UseAbility(int kind, const Position& target) {
        std::string message = "player ability " + std::to_string(kind) +
                              " target " + FormatPosition(target);
        if ((state_.modifiers_ & 1) && state_.abilityUses_ != 0) {
            return {false, message + " blocked: modifier", "одна способность за ход"};
        }
        auto& world = state_.world_;
        bool success = world.GetPlayer().UseAbility(kind, world.GetField(), target);
        if (success) {
            ++state_.abilityUses_;
            return {true, message, ""};
        }
        return {false, message + " blocked: target, energy, overload or unknown ability",
                "проверьте цель, энергию, перегрузку и наличие способности"};
    }
    Action Learn(int kind) {
        auto& player = state_.world_.GetPlayer();
        std::string message = "learn/upgrade ability " + std::to_string(kind);
        if ((state_.modifiers_ & 8) && player.HasAbility(kind)) {
            return {false, message + " blocked: modifier", "улучшения запрещены"};
        }
        return {player.Learn(kind), message, "нет очков улучшения или неверный номер"};
    }
    void PlayComputerTurns() {
        auto& world = state_.world_;
        auto& player = world.GetPlayer();
        MovementController movement(world);
        ComputerController computer(world, movement, sink_);
        for (auto* robot : world.GetAliveRobots()) {
            if (robot != &player && robot->IsAlive() && player.IsAlive()) {
                robot->StartTurn();
                computer.TakeTurn(*robot);
            }
        }
    }
    void ApplyTurnModifier() {
        if (!(state_.modifiers_ & 2)) return;
        std::mt19937 random(std::random_device{}());
        int kind = random() % 4;
        state_.world_.GetPlayer().AddStatus(StatusFactory{}.Create(kind, kind == 3 ? 5 : 1));
        Emit(GameEvent::Gameplay, "difficulty status " + std::to_string(kind));
    }
    void FinishTurn() {
        auto& world = state_.world_;
        auto& player = world.GetPlayer();
        PlayComputerTurns();
        for (auto* robot : world.GetAliveRobots()) robot->EndTurn();
        world.RemoveDeadRobots();
        if (world.CountAliveEnemies() > 0 && player.IsAlive()) world.AdvanceFactories();
        if (player.IsAlive()) {
            player.StartTurn();
            ApplyTurnModifier();
        }
        ++state_.turn_;
        state_.abilityUses_ = 0;
    }
    void NextLevel() {
        auto& s = state_;
        Session next(levels_.Generate(s.level_ + 1, s.difficulty_));
        next.level_ = s.level_ + 1;
        next.mode_ = s.mode_;
        next.difficulty_ = s.difficulty_;
        next.modifiers_ = s.modifiers_;
        next.viewMode_ = s.viewMode_;
        auto robot = s.world_.ReleasePlayer();
        robot->PrepareNextLevel(s.modifiers_ & 4);
        next.world_.ReplacePlayer(std::move(robot));
        state_ = std::move(next);
        Refresh(state_);
        Emit(GameEvent::Gameplay, "next level " + std::to_string(state_.level_));
    }
    static void Refresh(Session& session) {
        auto& player = session.world_.GetPlayer();
        auto& field = session.world_.GetField();
        if (player.IsAlive()) {
            session.visibility_.Update(field, field.GetRobotPosition(player),
                                       player.GetVisionRadius());
        }
    }
};
