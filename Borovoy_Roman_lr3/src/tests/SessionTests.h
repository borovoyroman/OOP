#pragma once
#include "TestRunner.h"
#include "Game.h"
#include "FixedLevels.h"
#include "RandomLevels.h"
#include "EndlessLevels.h"
#include "SaveRepository.h"
#include "CommandInput.h"
#include "Logger.h"
#include "ConfiguredView.h"
#include <filesystem>
#include <fstream>
#include <sstream>
class SessionTests {
public:
    explicit SessionTests(TestRunner& runner):runner_(runner) {}
    void Run() {
        TestControl();
        TestStrategies();
        TestTransition();
        TestSave();
        TestDifficultyAndLogs();
    }
private:
    TestRunner& runner_;
    std::string File(const std::string& path) const {
        std::ifstream in(path);
        return std::string(std::istreambuf_iterator<char>(in), {});
    }
    void Write(const std::string& path, const std::string& value) const {
        std::ofstream out(path);
        out << value;
    }
    void TestControl() {
        std::string path="test_controls.cfg";
        Write(path, "w up\na left\ns down\nd right\ne end\nq menu\n"
                    "b ability\nl learn\ni item\nv mode\nk save\no load\n");
        std::istringstream input("d\nb 3 2 4\nw extra\n");
        CommandInput valid(input,path);
        runner_.Check(!valid.UsedDefaults() && valid.Read().direction==Direction::Right,
            "valid key configuration");
        auto cmd=valid.Read();
        runner_.Check(cmd.type==Command::Type::Ability && cmd.kind==3 && cmd.target==Position(2,4),
            "input converts key plus coordinates to command");
        runner_.Check(valid.Read().type==Command::Type::Unknown,"extra tokens rejected");
        std::istringstream choices("0\n1\n 2 \n3\n2 1\nl 0\nq\n2\n");
        CommandInput menu(choices, path);
        for (int kind = 0; kind < 4; ++kind) {
            auto choice = menu.ReadInitialAbility();
            runner_.Check(choice.type == Command::Type::Learn && choice.kind == kind,
                          "select initial ability " + std::to_string(kind) + " by number");
        }
        runner_.Check(menu.ReadInitialAbility().type == Command::Type::Unknown,
                      "reject multiple ability numbers");
        runner_.Check(menu.ReadInitialAbility().type == Command::Type::Learn &&
                      menu.ReadInitialAbility().type == Command::Type::Quit,
                      "configured learn and menu keys still work at initial selection");
        runner_.Check(menu.Read().type == Command::Type::Unknown,
                      "bare number does not spend upgrade points during play");
        Write(path,"w up\na left\n");
        std::istringstream missing("d\n");
        CommandInput fallback(missing,path);
        runner_.Check(fallback.UsedDefaults() && fallback.Read().direction==Direction::Right,
            "incomplete controls fall back");
        Write(path,"w up\nw left\n");
        std::istringstream dup("");
        CommandInput duplicate(dup,path);
        runner_.Check(duplicate.UsedDefaults(),"duplicate key rejected");
        Write(path,"w up\na up\n");
        CommandInput duplicateCommand(dup,path);
        runner_.Check(duplicateCommand.UsedDefaults(),"duplicate command rejected");
        std::filesystem::remove(path);
        CommandInput absent(dup,path);
        runner_.Check(absent.UsedDefaults(),"missing controls fallback");
    }
    void TestStrategies() {
        auto first=FixedLevels{}.Generate(1,0); auto second=FixedLevels{}.Generate(2,0);
        runner_.Check(FixedLevels{}.Count()==2 && first.CountAliveEnemies()==1
            && second.CountAliveEnemies()==2,"fixed maps read from two files");
        auto random1=RandomLevels<>{}.Generate(1,0), random3=RandomLevels<>{}.Generate(3,0);
        bool ranks=true;
        for(auto* r:random3.GetAliveRobots()) if(r->GetTeam()==Team::Enemy) ranks=ranks
            && r->GetRank()==3;
        runner_.Check(RandomLevels<>{}.Count()==3
            && random3.CountAliveEnemies()>random1.CountAliveEnemies() && ranks,
            "random levels grow in rank and number");
        auto endless=EndlessLevels{}.Generate(12,0);
        bool endlessRank=true;
        for(auto* r:endless.GetAliveRobots()) if(r->GetTeam()==Team::Enemy) endlessRank=endlessRank
            && r->GetRank()==12;
        runner_.Check(EndlessLevels{}.Count()==0 && endlessRank,
            "endless strategy has no configured count and scales");
    }
    void TestTransition() {
        auto world=LevelBuilder{}.Build({"#######","#PE...#","#.....#","#.....#","#######"},0,
            false);
        auto& player = world.GetPlayer();
        player.Learn(0, true);
        player.GainExperience(20);
        player.Learn(0);
        player.GainExperience(5);
        player.TakeDamage(15);
        player.AddStatus(StatusFactory{}.Create(3, 2));
        auto* enemy=world.GetField().GetCell(Position(2,1)).GetOccupant();
        enemy->TakeDamage(enemy->GetHealth().GetCurrent()-1);
        int hp=player.GetHealth().GetCurrent(), xp=player.GetExperience().GetCurrent(),
            rank=player.GetRank();
        Game<FixedLevels> game(Session(std::move(world)));
        game.Execute({Command::Type::Ability, Direction::Up, 0});
        const auto& s = game.State();
        const auto& after = s.GetWorld().GetPlayer();
        runner_.Check(s.GetLevel()==2 && after.GetRank()==rank && after.GetHealth().GetCurrent()==hp
            && after.GetExperience().GetCurrent()==xp+10,
            "next level preserves rank, health and earned XP");
        runner_.Check(after.Abilities()[0]->Level()==2 && after.GetEnergy().IsFull()
            && after.Statuses().empty(),
            "next level preserves upgrade, resets energy and clears statuses");
        Game<FixedLevels> quit(0, 0);
        quit.Execute({Command::Type::Quit});
        runner_.Check(quit.State().GetOutcome()==GameOutcome::Quit,
            "menu command changes outcome to Quit");
    }
    void TestSave() {
        Game<FixedLevels> game(0,0);
        game.Execute({Command::Type::Learn, Direction::Up, 3});
        game.Execute({Command::Type::Ability, Direction::Up, 3, Position(4, 1)});
        game.Execute({Command::Type::Mode});
        SaveRepository repository;
        const std::string one="test_save.txt", two="test_save_copy.txt";
        repository.Save(game.State(),one);
        auto restored=repository.Load(one);
        Game<FixedLevels> loaded(std::move(restored));
        repository.Save(loaded.State(),two);
        runner_.Check(File(one)==File(two),
            "save-load-save roundtrip preserves every serialized field");
        const auto& saved=loaded.State();
        auto position = saved.GetWorld().GetField().GetRobotPosition(saved.GetWorld().GetPlayer());
        runner_.Check(position == Position(4, 1) && saved.GetViewMode() == 1,
                      "saved position and display mode restored");
        std::string previous=File(two);
        Write(one,"ROBOTS3 2\n0 1 1 0 0 0 0 99 5\n");
        runner_.Throws([&]{loaded.Restore(repository.Load(one));},"invalid dimensions reject save");
        repository.Save(loaded.State(),two);
        runner_.Check(File(two)==previous,"failed load leaves active game byte-for-byte unchanged");
        Write(one, previous + "garbage");
        runner_.Throws([&] { repository.Load(one); }, "trailing invalid tokens reject save");
        Write(one, previous.substr(0, previous.size() / 2));
        runner_.Throws([&] { repository.Load(one); }, "truncated save rejects load");
        std::filesystem::remove(one);
        runner_.Throws([&] { repository.Load(one); }, "missing save rejects load");
        std::filesystem::remove(two);
        auto factoryWorld=LevelBuilder{}.Build({"########","#P.....#","#...F..#","#......#",
            "#..E...#","########"},0,false);
        factoryWorld.AdvanceFactories();
        Game<FixedLevels> factoryGame(Session(std::move(factoryWorld)));
        repository.Save(factoryGame.State(),one);
        Game<FixedLevels> factoryLoaded(repository.Load(one));
        repository.Save(factoryLoaded.State(),two);
        runner_.Check(File(one)==File(two),
            "factory footprint, interval and timer survive roundtrip");
        std::filesystem::remove(one);
        std::filesystem::remove(two);
    }
    void TestDifficultyAndLogs() {
        Game<RandomLevels<>> game(1,3);
        int mask=game.State().GetModifiers(), count=0;
        for(int i=0;i<4;++i) if(mask&(1<<i)) ++count;
        runner_.Check(count==3,"difficulty 3 selects three distinct modifiers");
        bool rank=true;
        for(auto* r:game.State().GetWorld().GetAliveRobots()) if(r->GetTeam()==Team::Enemy)
            rank=rank && r->GetRank()==4;
        runner_.Check(rank,"difficulty increases initial enemy rank");
        auto current=std::filesystem::current_path();
        auto dir=current/"test_logs_temp";
        if (!std::filesystem::create_directory(dir)) {
            throw std::runtime_error("test directory already exists");
        }
        std::filesystem::current_path(dir);
        Logger<SplitFileLog> split(5);
        split.Write(0,"program");
        split.Write(1,"ignored");
        split.Write(2,"program error");
        split.Write(3,"ignored");
        runner_.Check(File("info.log").find("PROGRAM program")!=std::string::npos
            && File("errors.log").find("PROGRAM_ERROR program error")!=std::string::npos
            && File("info.log").find("ignored")==std::string::npos,
            "split logger filters categories");
        Logger<SingleFileLog> single(15);
        single.Write(0,"a");
        single.Write(3,"b");
        runner_.Check(File("game.log").find("GAME_ERROR b")!=std::string::npos,
            "single logger writes errors and information together");
        std::string old=File("game.log");
        Logger<SingleFileLog>(0).Write(0,"disabled");
        runner_.Check(File("game.log")==old,"logging disabled at mask zero");
        std::filesystem::current_path(current);
        std::filesystem::remove_all(dir);
        std::ostringstream output;
        ConfiguredView view(output);
        view.SetMode(3);
        view.Render(game.State().GetWorld(),game.State().GetVisibility(),game.State().GetTurn());
        runner_.Check(output.str().find("\033[")!=std::string::npos,
            "configured renderer outputs ANSI color");
    }
};
