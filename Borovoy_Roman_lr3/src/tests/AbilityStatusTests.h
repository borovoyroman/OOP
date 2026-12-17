#pragma once
#include "TestRunner.h"
#include "World.h"
#include "MovementController.h"
#include "StatusFactory.h"
#include "LevelBuilder.h"
#include "AbilityFactory.h"
class AbilityStatusTests {
public:
    explicit AbilityStatusTests(TestRunner& runner) : runner_(runner) {}
    void Run() {
        TestStatus();
        TestAbilities();
        TestCellsAndInventory();
        TestGeneration();
    }
private:
    TestRunner& runner_;
    Robot::Config Config() const {
        Robot::Config config;
        config.maxHealth=100;
        config.maxEnergy=100;
        config.energyRegeneration=100;
        return config;
    }
    World Arena() const {
        World world(8,8);
        world.TrySetPlayer(std::make_unique<Robot>(Team::Player,Config()),Position(1,1));
        world.TryAddComputerRobot(std::make_unique<Robot>(Team::Enemy,Config()),Position(2,1));
        world.TryAddComputerRobot(std::make_unique<Robot>(Team::Player,Config()),Position(1,2));
        world.TryAddComputerRobot(std::make_unique<Robot>(Team::Enemy,Config()),Position(4,1));
        world.GetField().TrySetCellType(Position(3,3),CellType::Wall);
        return world;
    }
    Robot& At(World& world,int x,int y) const { return *world.GetField().GetCell(Position(x,
        y)).GetOccupant(); }
    int StatusAmount(const Robot& robot,int kind) const {
        for(const auto& status:robot.Statuses()) if(status->Kind()==kind) return status->Amount();
        return 0;
    }
    void TestStatus() {
        auto world=Arena();
        auto& player=world.GetPlayer();
        StatusFactory factory;
        player.AddStatus(factory.Create(0,1));
        player.AddStatus(factory.Create(0,1));
        runner_.Check(player.MovementBlocked() && StatusAmount(player,0)==2,"slow stacks duration");
        MovementController movement(world);
        runner_.Check(movement.TryStep(player,Position(0,1))==ActionResult::NotEnoughMovement,
            "slow prevents step");
        player.EndTurn();
        runner_.Check(player.MovementBlocked(),"slow remains for second turn");
        player.EndTurn();
        runner_.Check(!player.MovementBlocked(),"slow expires");
        player.AddStatus(factory.Create(3,5));
        player.AddStatus(factory.Create(3,5));
        player.TakeDamage(7);
        runner_.Check(player.GetHealth().GetCurrent()==100 && StatusAmount(player,3)==3,
            "shield stacks and absorbs partial damage");
        player.TakeDamage(5);
        runner_.Check(player.GetHealth().GetCurrent()==98 && StatusAmount(player,3)==0,
            "shield overflow reaches health");
        player.AddStatus(factory.Create(2,2));
        player.AddStatus(factory.Create(2,1));
        player.EndTurn();
        player.EndTurn();
        runner_.Check(player.GetHealth().GetCurrent()==90 && StatusAmount(player,2)==1,
            "burn durations add and deal damage");
        player.EndTurn();
        runner_.Check(player.GetHealth().GetCurrent()==86 && StatusAmount(player,2)==0,
            "burn expires after third tick");
        player.Learn(2,true);
        player.AddStatus(factory.Create(1,1));
        player.AddStatus(factory.Create(1,1));
        int before=player.GetEnergy().GetCurrent();
        runner_.Check(!player.UseAbility(2,world.GetField(),Position{})
            && player.GetEnergy().GetCurrent()==before && StatusAmount(player,1)==0,
            "overload consumes one attempt without energy cost");
        runner_.Check(player.UseAbility(2,world.GetField(),Position{}),
            "second attempt succeeds after stacked overload");
    }
    void TestAbilities() {
        auto world=Arena();
        auto& player=world.GetPlayer();
        auto& near=At(world,2,1);
        auto& ally=At(world,1,2);
        auto& far=At(world,4,1);
        runner_.Check(player.Learn(0,true) && !player.Learn(1,true),
            "choose exactly one initial ability");
        runner_.Check(player.UseAbility(0,world.GetField(),Position{})
            && near.GetHealth().GetCurrent()==92 && ally.GetHealth().GetCurrent()==92
            && far.GetHealth().GetCurrent()==100,
            "area hits all adjacent other robots, not distant ones");
        runner_.Check(StatusAmount(near,1)==1 && StatusAmount(ally,1)==1,"area applies overload");
        runner_.Check(player.UseAbility(0,world.GetField(),Position{})
            && player.GetEnergy().GetCurrent()==84,"multiple abilities in a turn spend energy");
        player.GainExperience(20);
        runner_.Check(player.GetRank()==2 && player.PendingUpgrades()==1,"rank up grants a choice");
        runner_.Check(player.Learn(1) && !player.Learn(2),"one new ability per rank");
        int energy=player.GetEnergy().GetCurrent();
        runner_.Check(!player.UseAbility(1,world.GetField(),Position(7,7)) && !player.UseAbility(1,
            world.GetField(),Position(2147483647,0)) && player.GetEnergy().GetCurrent()==energy,
            "invalid ranged target does not spend energy");
        runner_.Check(player.UseAbility(1,world.GetField(),Position(4,
            1)) && far.GetHealth().GetCurrent()==85 && StatusAmount(far,2)==3,
            "range 3, damage and burn");
        player.GainExperience(30);
        runner_.Check(player.Learn(1) && player.Abilities()[1]->Level()==2,
            "ranged damage upgrades");
        player.GainExperience(45);
        runner_.Check(player.Learn(2),"learn repair");
        player.EndTurn(); runner_.Check(player.UseAbility(2,world.GetField(),
            Position{}) && StatusAmount(player,3)==10,"repair excess becomes shield");
        player.TakeDamage(30);
        player.GainExperience(67);
        runner_.Check(player.Learn(2),"repair upgrade");
        int health=player.GetHealth().GetCurrent(); player.UseAbility(2,world.GetField(),
            Position{});
        runner_.Check(player.GetHealth().GetCurrent()==health+20,"upgraded repair heals 20");
        player.GainExperience(100);
        runner_.Check(player.Learn(3),"learn teleport");
        player.EndTurn();
        energy=player.GetEnergy().GetCurrent();
        runner_.Check(!player.UseAbility(3,world.GetField(),Position(3,3)) && !player.UseAbility(3,
            world.GetField(),Position(2,1)) && !player.UseAbility(3,world.GetField(),Position(7,
            7)) && player.GetEnergy().GetCurrent()==energy,
            "teleport rejects wall, occupied cell and distance >5");
        runner_.Check(player.UseAbility(3,world.GetField(),Position(3,
            2)) && world.GetField().GetRobotPosition(player)==Position(3,2),
            "teleport succeeds inside radius 5");
        player.GainExperience(150);
        int cost=player.Abilities()[3]->Cost();
        runner_.Check(player.Learn(3) && player.Abilities()[3]->Cost()==cost-1,
            "teleport upgrade reduces energy cost");
        player.GainExperience(225);
        runner_.Check(player.Learn(0) && player.Abilities()[0]->Level()==2,"area radius upgraded");
        player.EndTurn(); health=far.GetHealth().GetCurrent(); player.UseAbility(0,world.GetField(),
            Position{});
        runner_.Check(far.GetHealth().GetCurrent()<health,
            "upgraded area hits at Manhattan distance 2");
        player.TrySpendEnergy(player.GetEnergy().GetCurrent()); runner_.Check(!player.UseAbility(2,
            world.GetField(),Position{}),"insufficient energy prevents ability");
        runner_.Check(near.Abilities().size()==1 && (near.Abilities()[0]->Kind()==2
            || near.Abilities()[0]->Kind()==3),"enemy has repair or teleport");
    }
    void TestCellsAndInventory() {
        auto world=Arena();
        auto& player=world.GetPlayer();
        auto& enemy=At(world,2,1);
        world.GetField().AddEffect(Position(3,1),0,1);
        world.GetField().AddEffect(Position(3,1),3,5);
        runner_.Throws([&]{world.GetField().AddEffect(Position(3,1),1,1);
            },"cell cannot contain third effect");
        runner_.Throws([&]{world.GetField().AddEffect(Position(3,3),0,1);
            },"wall cannot contain effects");
        runner_.Check(world.GetField().TryMoveRobot(player,Position(3,
            1)) && player.MovementBlocked() && StatusAmount(player,
            3)==5 && world.GetField().GetCell(Position(3,1)).Effects().size()==1,
            "entering applies both and removes one random effect");
        player.EndTurn();
        world.GetField().AddEffect(Position(3,2),4,1);
        world.GetField().TryMoveRobot(player,Position(3,2));
        int items=0;
        for(int i=0;i<3;++i) items+=player.Items().Count(i);
        runner_.Check(items==1 && world.GetField().GetCell(Position(3,2)).Effects().empty(),
            "loot adds exactly one player item");
        int selected=0;
        while(selected<2 && player.Items().Count(selected)==0) ++selected;
        runner_.Check(player.UseItem(selected) && !player.UseItem(selected),
            "consumed inventory item cannot be reused");
        enemy.AddStatus(StatusFactory{}.Create(4,1)); runner_.Check(!enemy.IsPlayer()
            && !enemy.UseItem(0),"enemy has no inventory");
    }
    void TestGeneration() {
        LevelBuilder builder;
        std::vector<std::string> rows(20,std::string(20,'.'));
        rows[1][1]='P';
        rows[2][2]='E';
        bool valid=true;
        int zero=0,one=0,two=0;
        for(int k=0;k<8;++k) {
            auto world=builder.Build(rows);
            for(int y=0;y<20;++y) for(int x=0;x<20;++x) {
                auto count=world.GetField().GetCell(Position(x,y)).Effects().size();
                valid=valid && count<=2;
                if(count==0) ++zero;
                else if(count==1) ++one;
                else if(count==2) ++two;
            }
        }
        runner_.Check(valid && zero>one && one>two && two>0,
            "generated effect cells: zero more frequent than one, "
            "one more frequent than two (sample)");
    }
};
