#pragma once
#include "Game.h"
#include "FixedLevels.h"
#include "RandomLevels.h"
#include "EndlessLevels.h"
#include "SaveRepository.h"
#include <optional>
#include <utility>

template<class Input, class View, class Log> class Application {
public:
    Application(Input& input, View& view, Log& log)
        : input_(input), view_(view), log_(log) {}

    void Run() {
        if (input_.UsedDefaults()) {
            view_.ShowMessage("Некорректный controls.cfg: управление по умолчанию");
        }
        view_.ShowLogOptions();
        int mask;
        if (!input_.ReadNumber(mask, 0, 15)) return;
        log_.SetMask(mask);
        if (input_.UsedDefaults()) {
            WriteLog(GameEvent::ProgramError, "invalid controls configuration");
        }
        WriteLog(GameEvent::Program, "application start");
        std::optional<Session> saved;
        int mode = 0, difficulty = 0;
        while (true) {
            try {
                if (!saved) {
                    view_.ShowMenu();
                    int choice;
                    if (!input_.ReadNumber(choice, 0, 5)) {
                        if (input_.EndOfInput()) return;
                        continue;
                    }
                    if (choice == 0) {
                        WriteLog(GameEvent::Program, "application exit");
                        return;
                    }
                    if (choice == 5) {
                        view_.ShowLogOptions();
                        if (input_.ReadNumber(mask, 0, 15)) log_.SetMask(mask);
                        else if (input_.EndOfInput()) return;
                        continue;
                    }
                    if (choice == 4) {
                        saved.emplace(LoadSession());
                    } else {
                        mode = choice - 1;
                        view_.ShowDifficultyOptions();
                        if (!input_.ReadNumber(difficulty, 0, 3)) {
                            if (input_.EndOfInput()) return;
                            continue;
                        }
                        WriteLog(GameEvent::Program, "new game mode=" +
                                 std::to_string(mode) + " difficulty=" +
                                 std::to_string(difficulty));
                    }
                }
                if (saved) {
                    mode = saved->GetMode();
                    difficulty = saved->GetDifficulty();
                }
                saved = PlaySelected(mode, difficulty, std::move(saved));
            } catch (const std::exception& e) {
                ReportError(e);
                saved.reset();
            }
        }
    }

private:
    Input& input_;
    View& view_;
    Log& log_;
    SaveRepository repository_;
    bool logWarningShown_ = false;

    void WriteLog(int type, const std::string& message) {
        if (!log_.Write(type, message) && !logWarningShown_) {
            logWarningShown_ = true;
            view_.ShowMessage("Не удалось записать журнал. Проверьте доступ к файлам.");
        }
    }
    void ReportError(const std::exception& error) {
        WriteLog(GameEvent::ProgramError, error.what());
        view_.ShowMessage(error.what());
    }
    Session LoadSession() {
        WriteLog(GameEvent::Program, "load attempt");
        auto candidate = repository_.Load("save.txt");
        WriteLog(GameEvent::Program, "load success");
        return candidate;
    }
    void SaveSession(const Session& state) {
        WriteLog(GameEvent::Program, "save attempt");
        repository_.Save(state, "save.txt");
        WriteLog(GameEvent::Program, "save success");
        view_.ShowMessage("Сохранено");
    }
    std::optional<Session> PlaySelected(int mode, int difficulty,
                                         std::optional<Session> saved) {
        if (mode == 0) return Play<FixedLevels>(mode, difficulty, std::move(saved));
        if (mode == 1) return Play<DefaultRandomLevels>(mode, difficulty, std::move(saved));
        return Play<EndlessLevels>(mode, difficulty, std::move(saved));
    }
    template<class Levels>
    std::optional<Session> Play(int mode, int difficulty, std::optional<Session> saved) {
        auto sink = [this](int type, const std::string& message) { WriteLog(type, message); };
        Game<Levels> game = saved ? Game<Levels>(std::move(*saved), sink)
                                  : Game<Levels>(mode, difficulty, sink);
        WriteLog(GameEvent::Program, "session start");
        bool showControls = true;
        while (game.State().GetOutcome() == GameOutcome::InProgress) {
            const auto& state = game.State();
            if (showControls && !state.NeedsInitialAbility()) {
                view_.ShowMessage(input_.DescribeControls());
                showControls = false;
            }
            view_.RenderSession(state);
            view_.ShowPrompt();
            auto command = state.NeedsInitialAbility() ? input_.ReadInitialAbility()
                                                       : input_.Read();
            try {
                if (command.type == Command::Type::Save) {
                    SaveSession(game.State());
                } else if (command.type == Command::Type::Load) {
                    auto candidate = LoadSession();
                    // Для другого режима создаю Game с другим типом генератора.
                    if (candidate.GetMode() != mode) return std::move(candidate);
                    game.Restore(std::move(candidate));
                    view_.ShowMessage("Загружено");
                } else {
                    view_.ShowMessage(game.Execute(command));
                }
            } catch (const std::exception& e) {
                ReportError(e);
            }
        }
        view_.ShowOutcome(game.State().GetOutcome());
        WriteLog(GameEvent::Program, "session end / return to menu");
        return std::nullopt;
    }
};
