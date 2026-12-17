#pragma once
#include "Application.h"
#include "Logger.h"
#include "ConfiguredView.h"
#include "TestRunner.h"
#include <array>
#include <filesystem>
#include <sstream>
#include <type_traits>

class ScriptInput {
public:
    bool UsedDefaults() const { return false; }
    bool EndOfInput() const { return numberIndex_ == numbers_.size(); }
    std::string DescribeControls() const { return "scripted commands"; }
    bool ReadNumber(int& value, int low, int high) {
        if (EndOfInput()) return false;
        value = numbers_[numberIndex_++];
        return value >= low && value <= high;
    }
    Command ReadInitialAbility() { return {Command::Type::Learn, Direction::Up, 2}; }
    Command Read() { return {Command::Type::Quit}; }
private:
    std::array<int, 4> numbers_{0, 1, 0, 0};
    std::size_t numberIndex_ = 0;
};

class RecordingView {
public:
    void ShowMenu() {}
    void ShowLogOptions() {}
    void ShowDifficultyOptions() {}
    void ShowPrompt() {}
    void ShowMessage(const std::string&) {}
    void ShowOutcome(GameOutcome result) { outcome = result; }
    void RenderSession(const Session& state) {
        ++frames;
        learned = learned || state.GetWorld().GetPlayer().HasAbility(2);
    }
    int frames = 0;
    bool learned = false;
    GameOutcome outcome = GameOutcome::InProgress;
};
class MemoryLog {
public:
    void SetMask(int value) { mask = value; }
    bool Write(int, const std::string&) { ++events; return true; }
    int mask = -1;
    int events = 0;
};

class ArchitectureTests {
public:
    explicit ArchitectureTests(TestRunner& runner) : runner_(runner) {}
    void Run() {
        static_assert(std::is_move_constructible_v<Session>);
        static_assert(!std::is_copy_constructible_v<Session>);
        static_assert(std::is_move_assignable_v<Session>);
        runner_.Check(RandomLevels<5>{}.Count() == 5 && EndlessLevels{}.Count() == 0,
                      "random level count is a template parameter");
        TestAdapters();
        TestInitialChoice();
        TestValueSession();
        TestLogPolicies();
        TestReadableView();
    }
private:
    TestRunner& runner_;
    void TestAdapters() {
        ScriptInput input;
        RecordingView view;
        MemoryLog log;
        Application<ScriptInput, RecordingView, MemoryLog> app(input, view, log);
        app.Run();
        runner_.Check(view.frames == 2 && view.learned && view.outcome == GameOutcome::Quit,
                      "application accepts independent input and view without console streams");
        runner_.Check(log.mask == 0 && log.events > 0,
                      "application accepts a new logger class without a boolean parameter");
    }
    void TestInitialChoice() {
        std::istringstream commands("0\n1\n0\n9\n2\nb 2\nq\n0\n");
        CommandInput input(commands, "");
        std::ostringstream screen;
        ConsoleInterface view(screen);
        MemoryLog log;
        Application app(input, view, log);
        app.Run();
        const auto text = screen.str();
        const std::string prompt = "Выберите начальную способность";
        auto first = text.find(prompt);
        auto retry = text.find(prompt, first + 1);
        runner_.Check(first != std::string::npos && retry != std::string::npos &&
                      text.find(prompt, retry + 1) == std::string::npos,
                      "ability menu retries invalid input and closes after selection");
        runner_.Check(text.find("нажмите Enter") != std::string::npos &&
                      text.find("[2] Лечение") < text.find("нажмите Enter") &&
                      text.find("2. Лечение") != std::string::npos &&
                      text.find("прочность: 10") != std::string::npos,
                      "choosing 2 teaches repair and allows using it on the first turn");
    }
    void TestValueSession() {
        Session first(FixedLevels{}.Generate(1, 0));
        auto* player = &first.GetWorld().GetPlayer();
        Game<FixedLevels> game(std::move(first));
        const auto& field = game.State().GetWorld().GetField();
        auto pos = field.GetRobotPosition(*player);
        runner_.Check(&game.State().GetWorld().GetPlayer() == player &&
                      field.GetCell(pos).GetOccupant() == player &&
                      game.State().GetVisibility().IsVisible(pos),
                      "moving session preserves robot addresses and recalculates visibility");
        Session second(LevelBuilder{}.Build({"########", "#P.....#", "#..E...#",
                                             "#......#", "########"}, 0, false));
        game.Restore(std::move(second));
        const auto& restored = game.State();
        runner_.Check(restored.GetWorld().GetField().GetWidth() == 8 &&
                      restored.GetVisibility().IsVisible(Position(1, 1)) &&
                      !restored.GetVisibility().IsVisible(Position(100, 100)),
                      "restoring a different-sized session preserves visibility bounds");
        runner_.Throws([&] { game.Restore(Session(World(5, 5))); },
                       "invalid candidate cannot replace the active session");
        runner_.Check(game.State().GetWorld().GetField().GetWidth() == 8,
                      "active session stays unchanged after rejected restore");
    }
    void TestLogPolicies() {
        auto current = std::filesystem::current_path();
        auto dir = current / "test_log_policies_temp";
        if (!std::filesystem::create_directory(dir)) {
            throw std::runtime_error("test directory already exists");
        }
        std::filesystem::current_path(dir);
        Logger<NoFileLog> disabled(15);
        bool ok = disabled.Write(GameEvent::Gameplay, "not written");
        runner_.Check(ok && std::filesystem::is_empty(dir),
                      "third logging policy does not create files even at mask 15");
        std::filesystem::create_directory("game.log");
        Logger<SingleFileLog> log(15);
        runner_.Check(!log.Write(GameEvent::Program, "cannot open"),
                      "log write failure is reported to caller");
        std::filesystem::current_path(current);
        std::filesystem::remove_all(dir);
    }
    void TestReadableView() {
        auto world = LevelBuilder{}.Build({"#######", "#PSH..#", "#..E..#",
                                           "#.....#", "#######"}, 0, false);
        auto& player = world.GetPlayer();
        player.Learn(2, true);
        player.UseAbility(2, world.GetField(), Position{});
        Game<FixedLevels> game(Session(std::move(world)));
        game.Execute({Command::Type::Mode});
        game.Execute({Command::Type::Mode});
        game.Execute({Command::Type::Mode});
        std::ostringstream out;
        ConfiguredView view(out);
        view.RenderSession(game.State());
        auto text = out.str();
        runner_.Check(text.find("Лечение") != std::string::npos &&
                      text.find("Щит") != std::string::npos &&
                      text.find("прочность: 10") != std::string::npos,
                      "view displays readable ability and status names");
        runner_.Check(text.find("(2, 1): Замедление") != std::string::npos &&
                      text.find("(3, 1): Щит") != std::string::npos,
                      "status display identifies visible effect cells by coordinates and name");
    }
};
