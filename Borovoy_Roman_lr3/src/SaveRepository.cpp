#include "SaveRepository.h"
#include "AbilityFactory.h"
#include "StatusFactory.h"
#include "FixedLevels.h"
#include "RandomLevels.h"
#include <fstream>
#include <algorithm>
#include <filesystem>
#include <stdexcept>

int SaveRepository::Read(std::istream& in, int low, int high) const {
    int value;
    if (!(in >> value) || value < low || value > high) {
        throw std::runtime_error("invalid save value");
    }
    return value;
}

void SaveRepository::WriteRobot(std::ostream& out, const Robot& r) const {
    out << int(r.team_) << ' ' << r.rank_ << ' ' << r.attack_ << ' '
        << r.speed_ << ' ' << r.visionRadius_ << ' ' << r.energyRegeneration_ << ' '
        << r.actionEnergyCost_ << ' ' << r.remainingMovement_ << ' ';
    for (auto* v : {&r.health_, &r.energy_, &r.experience_}) {
        out << v->GetMaximum() << ' ' << v->GetCurrent() << ' ';
    }
    out << r.pendingUpgrades_ << ' ' << r.attackBoost_ << ' ' << r.abilities_.size() << ' ';
    for (const auto& a : r.abilities_) {
        out << a->Kind() << ' ' << a->Level() << ' ';
    }
    auto count = std::count_if(r.statuses_.begin(), r.statuses_.end(),
                              [](const auto& status) { return status->Amount() > 0; });
    out << count << ' ';
    for (const auto& status : r.statuses_) {
        if (status->Amount() > 0) {
            out << status->Kind() << ' ' << status->Amount() << ' ';
        }
    }
    for (int i = 0; i < 3; ++i) {
        out << (r.inventory_ ? r.inventory_->Count(i) : 0) << ' ';
    }
    out << '\n';
}

std::unique_ptr<Robot> SaveRepository::ReadRobot(std::istream& in, bool player) const {
    int team = Read(in, 0, 1);
    int rank = Read(in, 1, 1000000);
    Robot::Config cfg;
    cfg.attack = Read(in, 1, 100000000);
    cfg.speed = Read(in, 1, 1000);
    cfg.visionRadius = Read(in, 0, 50);
    cfg.energyRegeneration = Read(in, 0, 1000000);
    cfg.actionEnergyCost = Read(in, 1, 1000000);
    int movement = Read(in, 0, cfg.speed);
    cfg.maxHealth = Read(in, 1, 100000000);
    int hp = Read(in, 1, cfg.maxHealth);
    cfg.maxEnergy = Read(in, 1, 100000000);
    int energy = Read(in, 0, cfg.maxEnergy);
    cfg.experienceToRankUp = Read(in, 1, 100000000);
    int xp = Read(in, 0, cfg.experienceToRankUp - 1);
    if (player && team != 0) throw std::runtime_error("invalid player team");
    auto r = std::make_unique<Robot>(Team(team), cfg);
    r->rank_ = rank;
    r->remainingMovement_ = movement;
    r->health_ = BoundedValue(cfg.maxHealth, hp);
    r->energy_ = BoundedValue(cfg.maxEnergy, energy);
    r->experience_ = BoundedValue(cfg.experienceToRankUp, xp);
    if (player) r->EnablePlayer();
    r->pendingUpgrades_ = Read(in, 0, rank - 1);
    r->attackBoost_ = Read(in, 0, 3);
    ReadAbilities(in, *r);
    ReadStatuses(in, *r);
    for (int i = 0; i < 3; ++i) {
        int count = Read(in, 0, 1000000);
        if (!player && count) throw std::runtime_error("invalid inventory");
        if (player) r->inventory_->counts_[i] = count;
    }
    return r;
}

void SaveRepository::ReadAbilities(std::istream& in, Robot& r) const {
    int n = Read(in, 0, 4);
    bool player = r.IsPlayer();
    bool enemy = r.GetTeam() == Team::Enemy;
    if (!player && n != (enemy ? 1 : 0)) {
        throw std::runtime_error("invalid ability count");
    }
    bool seen[4] = {};
    for (int i = 0; i < n; ++i) {
        int kind = Read(in, 0, 3);
        int level = Read(in, 1, 1000);
        if (seen[kind] || (!player && (!enemy || kind < 2 || level != 1))) {
            throw std::runtime_error("invalid ability");
        }
        seen[kind] = true;
        r.abilities_.push_back(AbilityFactory{}.Create(kind, level));
    }
}
void SaveRepository::ReadStatuses(std::istream& in, Robot& r) const {
    int n = Read(in, 0, 4);
    bool seen[4] = {};
    for (int i = 0; i < n; ++i) {
        int kind = Read(in, 0, 3);
        int amount = Read(in, 1, 1000000);
        if (seen[kind] || (kind == 1 && amount != 1)) {
            throw std::runtime_error("invalid status");
        }
        seen[kind] = true;
        r.AddStatus(StatusFactory{}.Create(kind, amount));
    }
}

void SaveRepository::WriteCells(std::ostream& out, const Session& s) const {
    const auto& field = s.GetWorld().GetField();
    for (int y = 0; y < field.GetHeight(); ++y) {
        for (int x = 0; x < field.GetWidth(); ++x) {
            Position pos(x, y);
            const auto& cell = field.GetCell(pos);
            auto memory = s.GetVisibility().GetRememberedType(pos);
            out << int(cell.GetType()) << ' ' << (memory ? int(*memory) : -1) << ' '
                << cell.Effects().size() << ' ';
            for (auto [kind, amount] : cell.Effects()) out << kind << ' ' << amount << ' ';
            out << '\n';
        }
    }
}
void SaveRepository::WriteRobots(std::ostream& out, const World& world) const {
    const auto& field = world.GetField();
    auto robots = world.GetAliveRobots();
    out << robots.size() << '\n';
    for (const auto* robot : robots) {
        auto pos = field.GetRobotPosition(*robot);
        out << pos.GetX() << ' ' << pos.GetY() << ' ';
        WriteRobot(out, *robot);
    }
}
void SaveRepository::WriteFactories(std::ostream& out, const World& world) const {
    out << world.factories_.size() << '\n';
    for (const auto& factory : world.factories_) {
        const auto& c = factory.enemyConfig_;
        out << factory.topLeft_.GetX() << ' ' << factory.topLeft_.GetY() << ' '
            << factory.turnsBetweenSpawns_ << ' ' << factory.turnsSinceLastSpawn_ << ' '
            << c.maxHealth << ' ' << c.attack << ' ' << c.maxEnergy << ' '
            << c.energyRegeneration << ' ' << c.actionEnergyCost << ' '
            << c.experienceToRankUp << ' ' << c.speed << ' ' << c.visionRadius << '\n';
    }
}

void SaveRepository::Save(const Session& s, const std::string& path) const {
    const auto& world = s.GetWorld();
    if (s.GetOutcome() != GameOutcome::InProgress || !world.GetPlayer().IsAlive() ||
        world.CountAliveEnemies() == 0) {
        throw std::runtime_error("no active game to save");
    }
    std::ofstream out(path + ".tmp");
    if (!out) throw std::runtime_error("cannot write save");
    const auto& field = world.GetField();
    out << "ROBOTS3 2\n" << s.mode_ << ' ' << s.level_ << ' ' << s.turn_ << ' '
        << s.difficulty_ << ' ' << s.modifiers_ << ' ' << s.abilityUses_ << ' '
        << s.viewMode_ << ' ' << field.GetWidth() << ' ' << field.GetHeight() << '\n';
    WriteCells(out, s);
    WriteRobots(out, world);
    WriteFactories(out, world);
    out.close();
    if (!out) throw std::runtime_error("write failed");
    std::filesystem::rename(path + ".tmp", path);
}

std::vector<Position> SaveRepository::ReadCells(std::istream& in, Session& s) const {
    auto& field = s.world_.GetField();
    std::vector<Position> factoryCells;
    for (int y = 0; y < field.GetHeight(); ++y) {
        for (int x = 0; x < field.GetWidth(); ++x) {
            Position pos(x, y);
            int type = Read(in, 0, 3);
            int memory = Read(in, -1, 3);
            int count = Read(in, 0, 2);
            if (type == 3) factoryCells.push_back(pos);
            else if (!field.TrySetCellType(pos, CellType(type))) {
                throw std::runtime_error("invalid terrain");
            }
            if (memory >= 0) {
                if (memory != type) throw std::runtime_error("invalid visibility");
                s.visibility_.rememberedTypes_[field.GetCellIndex(pos)] = CellType(memory);
            }
            if (type >= 2 && count) throw std::runtime_error("invalid cell effects");
            for (int i = 0; i < count; ++i) {
                int kind = Read(in, 0, 4);
                int amount = Read(in, 1, 1000000);
                field.AddEffect(pos, kind, amount);
            }
        }
    }
    return factoryCells;
}
void SaveRepository::ReadRobots(std::istream& in, World& world) const {
    const auto& field = world.GetField();
    int n = Read(in, 1, static_cast<int>(field.GetCellCount()));
    for (int i = 0; i < n; ++i) {
        int x = Read(in, 0, field.GetWidth() - 1);
        int y = Read(in, 0, field.GetHeight() - 1);
        auto robot = ReadRobot(in, i == 0);
        Position pos(x, y);
        // При загрузке сохраняю способности врага из файла без повторного случайного выбора.
        bool ok = i == 0 ? world.TrySetPlayer(std::move(robot), pos)
                         : world.TryAddRestoredRobot(std::move(robot), pos);
        if (!ok) throw std::runtime_error("invalid robot position");
    }
}
void SaveRepository::ReadFactories(std::istream& in, World& world,
                                   std::vector<Position>& factoryCells) const {
    const auto& field = world.GetField();
    int n = Read(in, 0, static_cast<int>(field.GetCellCount()) / 4);
    for (int i = 0; i < n; ++i) {
        int x = Read(in, 0, field.GetWidth() - 2);
        int y = Read(in, 0, field.GetHeight() - 2);
        int period = Read(in, 1, 1000000);
        int timer = Read(in, 0, period);
        Robot::Config c;
        c.maxHealth = Read(in, 1, 100000000);
        c.attack = Read(in, 1, 100000000);
        c.maxEnergy = Read(in, 1, 100000000);
        c.energyRegeneration = Read(in, 0, 1000000);
        c.actionEnergyCost = Read(in, 1, 1000000);
        c.experienceToRankUp = Read(in, 1, 100000000);
        c.speed = Read(in, 1, 1000);
        c.visionRadius = Read(in, 0, 50);
        RobotFactory factory(Position(x, y), period, c);
        factory.turnsSinceLastSpawn_ = timer;
        for (auto pos : factory.GetOccupiedPositions()) {
            auto it = std::find(factoryCells.begin(), factoryCells.end(), pos);
            if (it == factoryCells.end()) throw std::runtime_error("factory footprint");
            factoryCells.erase(it);
        }
        if (!world.TryAddFactory(std::move(factory))) throw std::runtime_error("invalid factory");
    }
}

Session SaveRepository::Load(const std::string& path) const {
    std::ifstream in(path);
    std::string magic;
    if (!(in >> magic) || magic != "ROBOTS3" || Read(in, 2, 2) != 2) {
        throw std::runtime_error("missing or invalid save header");
    }
    int mode = Read(in, 0, 2);
    int level = Read(in, 1, 1000000);
    int turn = Read(in, 1, 100000000);
    int difficulty = Read(in, 0, 3);
    int modifiers = Read(in, 0, 15);
    int uses = Read(in, 0, 1000000);
    int viewMode = Read(in, 0, 3);
    int width = Read(in, 5, 50);
    int height = Read(in, 5, 50);
    int modifierCount = 0;
    for (int i = 0; i < 4; ++i) if (modifiers & (1 << i)) ++modifierCount;
    if (modifierCount != difficulty || ((modifiers & 1) && uses > 1)) {
        throw std::runtime_error("invalid difficulty settings");
    }
    if ((mode == 0 && level > FixedLevels{}.Count()) ||
        (mode == 1 && level > DefaultRandomLevels{}.Count())) {
        throw std::runtime_error("invalid level");
    }
    Session s(World(width, height));
    s.mode_ = mode;
    s.level_ = level;
    s.turn_ = turn;
    s.difficulty_ = difficulty;
    s.modifiers_ = modifiers;
    s.abilityUses_ = uses;
    s.viewMode_ = viewMode;
    auto factoryCells = ReadCells(in, s);
    ReadRobots(in, s.world_);
    ReadFactories(in, s.world_, factoryCells);
    std::string extra;
    if (!factoryCells.empty() || in >> extra || in.bad() || s.world_.CountAliveEnemies() == 0) {
        throw std::runtime_error("invalid end of save");
    }
    return s;
}
