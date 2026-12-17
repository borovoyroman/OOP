#include "ConsoleInterface.h"
#include "AbilityFactory.h"

ConsoleInterface::ConsoleInterface(std::ostream& output) : output_(output) {}

void ConsoleInterface::Render(const World& world, const VisibilityMap& visibility,
    int turnNumber) const {
    const GameField& field = world.GetField();
    output_ << '\n';
    if(field.GetWidth()>10) {
        output_ << "    ";
        for(int x=0;x<field.GetWidth();++x) output_ << (x%10==0?char('0'+x/10):' ') << ' ';
        output_ << '\n';
    }
    output_ << "    ";
    for (int x=0; x<field.GetWidth(); ++x) output_ << x%10 << ' ';
    output_ << '\n';
    for (int y = 0; y < field.GetHeight(); ++y) {
        output_ << (y<10?" ":"") << y << "  ";
        for (int x = 0; x < field.GetWidth(); ++x) {
            RenderCell(world, visibility, Position(x, y));
        }
        output_ << '\n';
    }
    RenderStatus(world.GetPlayer(), turnNumber);
    if (world.GetPlayer().IsAlive()) {
        auto pos = field.GetRobotPosition(world.GetPlayer());
        output_ << "Позиция: (" << pos.GetX() << ", " << pos.GetY() << ")\n";
    }
    output_ << "Режим: " << mode_ << " (0 обычный, 1 враги, 2 стены, 3 статусы)\n";
    RenderAbilities(world.GetPlayer());
    RenderLegend();
    RenderEffects(world, visibility);
}

void ConsoleInterface::ShowPrompt() const {
    output_ << "> " << std::flush;
}

void ConsoleInterface::ShowMessage(const std::string& message) const {
    output_ << message << '\n';
}

void ConsoleInterface::ShowActionResult(ActionResult result) const {
    switch (result) {
        case ActionResult::Moved:
            ShowMessage("Вы переместились.");
            return;
        case ActionResult::Attacked:
            ShowMessage("Вы атаковали врага!");
            return;
        case ActionResult::Healed:
            ShowMessage("Вы вылечили союзника.");
            return;
        case ActionResult::Blocked:
            ShowMessage("Туда пройти нельзя.");
            return;
        case ActionResult::NotEnoughMovement:
            ShowMessage("Не хватает очков движения (болото стоит 2 очка).");
            return;
        case ActionResult::NotEnoughEnergy:
            ShowMessage("Не хватает энергии на действие.");
            return;
    }
}

void ConsoleInterface::ShowOutcome(GameOutcome outcome) const {
    switch (outcome) {
        case GameOutcome::Victory:
            ShowMessage("\nПОБЕДА! Все вражеские роботы уничтожены.");
            return;
        case GameOutcome::Defeat:
            ShowMessage("\nПОРАЖЕНИЕ. Ваш робот уничтожен.");
            return;
        case GameOutcome::Quit:
            ShowMessage("\nВыход из игры.");
            return;
        case GameOutcome::InProgress:
            return;
    }
}

char ConsoleInterface::GetCellSymbol(const World& world, const VisibilityMap& visibility,
    const Position& position) const {
    const Cell& cell = world.GetField().GetCell(position);
    if (visibility.IsVisible(position)) {
        if (const Robot* robot = cell.GetOccupant()) {
            return GetRobotSymbol(world, *robot);
        }
        return GetTerrainSymbol(cell.GetType());
    }
    std::optional<CellType> remembered = visibility.GetRememberedType(position);
    if (remembered.has_value()) {
        return GetTerrainSymbol(*remembered);
    }
    return kHiddenSymbol;
}

char ConsoleInterface::GetTerrainSymbol(CellType type) const {
    switch (type) {
        case CellType::Floor:
            return '.';
        case CellType::Swamp:
            return '~';
        case CellType::Wall:
            return '#';
        case CellType::Factory:
            return 'F';
    }
    return '?';
}

char ConsoleInterface::GetRobotSymbol(const World& world, const Robot& robot) const {
    if (&robot == &world.GetPlayer()) {
        return '@';
    }
    return robot.GetTeam() == Team::Enemy ? 'E' : 'A';
}

void ConsoleInterface::RenderStatus(const Robot& player, int turnNumber) const {
    output_ << "Ход " << turnNumber
        << " | Ранг " << player.GetRank()
        << " | Здоровье " << player.GetHealth().GetCurrent()
        << '/' << player.GetHealth().GetMaximum()
        << " | Энергия " << player.GetEnergy().GetCurrent()
        << '/' << player.GetEnergy().GetMaximum()
        << " | Опыт " << player.GetExperience().GetCurrent()
        << '/' << player.GetExperience().GetMaximum()
        << " | Атака " << player.GetAttack()
        << " | Очки движения " << player.GetRemainingMovement() << '/' << player.GetSpeed()
        << '\n';
}

namespace {
const char* AbilityName(int kind) {
    switch (kind) {
        case 0: return "Удар вокруг";
        case 1: return "Дальний удар";
        case 2: return "Лечение";
        case 3: return "Телепортация";
        default: return "Неизвестная способность";
    }
}
const char* StatusName(int kind) {
    switch (kind) {
        case 0: return "Замедление";
        case 1: return "Перегрузка";
        case 2: return "Горение";
        case 3: return "Щит";
        case 4: return "Случайный предмет";
        default: return "Неизвестный статус";
    }
}
std::string StatusDescription(int kind, int amount) {
    switch (kind) {
        case 0: return "движение запрещено, осталось ходов: " + std::to_string(amount);
        case 1: return "блокирует следующую способность";
        case 2: return "4 урона за ход, осталось ходов: " + std::to_string(amount);
        case 3: return "поглощает урон, прочность: " + std::to_string(amount);
        case 4: return "выдаёт предмет игроку";
        default: return "";
    }
}
std::string AbilityDescription(int kind, int level, int attack) {
    switch (kind) {
        case 0: return "радиус " + std::to_string(level) + ", урон " +
                       std::to_string(attack) + ", перегрузка";
        case 1: return "дальность 3, урон " + std::to_string(attack + 4 * level) + ", горение";
        case 2: return "здоровье +" + std::to_string(10 * level) + ", избыток становится щитом";
        case 3: return "дальность 5, свободная клетка";
        default: return "";
    }
}
}

void ConsoleInterface::ShowInitialAbilities(const Robot& player) const {
    output_ << "\nВыберите начальную способность\n";
    for (int kind = 0; kind < 4; ++kind) {
        auto ability = AbilityFactory{}.Create(kind);
        output_ << "  [" << kind << "] " << AbilityName(kind)
                << " | " << ability->Cost() << " энергии за применение\n"
                << "      " << AbilityDescription(kind, ability->Level(), player.GetAttack())
                << '\n';
    }
    output_ << "Введите цифру от 0 до 3 и нажмите Enter. Например, 2 для лечения.\n";
}

void ConsoleInterface::ShowMenu() const {
    ShowMessage("\n1 - фиксированные уровни | 2 - случайные | 3 - бесконечные");
    ShowMessage("4 - загрузить | 5 - логирование | 0 - выход");
}
void ConsoleInterface::ShowLogOptions() const {
    ShowMessage("Маска логирования 0..15: 1 - программа, 2 - игра,");
    ShowMessage("4 - ошибки программы, 8 - ошибки игры; 0 - нет, 15 - все.");
}
void ConsoleInterface::ShowDifficultyOptions() const {
    ShowMessage("Сложность 0..3 (число случайных модификаторов):");
}
void ConsoleInterface::RenderSession(const Session& session) {
    SetMode(session.GetViewMode());
    output_ << "\nУровень " << session.GetLevel()
            << " | Сложность " << session.GetDifficulty() << '\n';
    output_ << "Модификаторы:";
    int mask = session.GetModifiers();
    if (!mask) output_ << " нет";
    if (mask & 1) output_ << " [одна способность за ход]";
    if (mask & 2) output_ << " [случайный статус]";
    if (mask & 4) output_ << " [статусы сохраняются]";
    if (mask & 8) output_ << " [без улучшения способностей]";
    output_ << '\n';
    if (session.NeedsInitialAbility()) {
        ShowInitialAbilities(session.GetWorld().GetPlayer());
        return;
    }
    Render(session.GetWorld(), session.GetVisibility(), session.GetTurn());
}
void ConsoleInterface::RenderAbilities(const Robot& player) const {
    output_ << "Способности (номер для команды):\n";
    for (const auto& a : player.Abilities()) {
        output_ << "  " << a->Kind() << ". " << AbilityName(a->Kind())
                << " | ур. " << a->Level() << " | энергия " << a->Cost()
                << " | " << AbilityDescription(a->Kind(), a->Level(), player.GetAttack()) << '\n';
    }
    output_ << "Очки улучшения: " << player.PendingUpgrades() << "\nСтатусы:\n";
    bool active = false;
    for (const auto& s : player.Statuses()) {
        if (s->Amount() <= 0) continue;
        active = true;
        output_ << "  " << StatusName(s->Kind()) << " - "
                << StatusDescription(s->Kind(), s->Amount()) << '\n';
    }
    if (!active) output_ << "  Нет\n";
    output_ << "Предметы: 0 Аптечка (+25 HP): " << player.Items().Count(0)
            << " | 1 Батарея (+15 энергии): " << player.Items().Count(1)
            << " | 2 Усилитель (+5 атаки): " << player.Items().Count(2) << '\n';
}
void ConsoleInterface::RenderLegend() const {
    const char* names[] = {"вы", "враг", "союзник", "завод", "стена", "болото", "пол", "эффект"};
    const std::string keys = "@EAF#~.!";
    output_ << "Обозначения: ";
    for (std::size_t i = 0; i < keys.size(); ++i) {
        if (keys[i] == '!' && mode_ != 3) continue;
        auto found = style_.find({mode_, keys[i]});
        output_ << (found == style_.end() ? keys[i] : found->second.first)
                << " - " << names[i] << "; ";
    }
    output_ << "пробел - неизвестно\n";
}
void ConsoleInterface::RenderEffects(const World& world, const VisibilityMap& visibility) const {
    if (mode_ != 3) return;
    const auto& field = world.GetField();
    output_ << "Видимые клетки со статусами (X, Y):\n";
    bool any = false;
    for (int y = 0; y < field.GetHeight(); ++y) {
        for (int x = 0; x < field.GetWidth(); ++x) {
            Position pos(x,y);
            if (!visibility.IsVisible(pos)) continue;
            const auto& effects = field.GetCell(pos).Effects();
            if (effects.empty()) continue;
            any = true;
            output_ << "  (" << x << ", " << y << "): ";
            for (const auto& [kind, amount] : effects) {
                output_ << StatusName(kind) << " (" << StatusDescription(kind, amount) << "); ";
            }
            output_ << '\n';
        }
    }
    if (!any) output_ << "  Нет\n";
}
void ConsoleInterface::RenderCell(const World& world, const VisibilityMap& visibility,
                                  const Position& pos) const {
    char symbol = GetCellSymbol(world, visibility, pos);
    bool highlight = (mode_ == 1 && symbol == 'E') ||
                     (mode_ == 2 && (symbol == '#' || symbol == 'F')) ||
                     (mode_ == 3 && visibility.IsVisible(pos) &&
                      !world.GetField().GetCell(pos).Effects().empty());
    char key = (mode_ == 3 && highlight && (symbol == '.' || symbol == '~')) ? '!' : symbol;
    auto styled = style_.find({mode_, key});
    // На занятой клетке показываю статус цветом, чтобы символ робота оставался виден.
    auto color = styled;
    if (mode_ == 3 && highlight) {
        auto effectStyle = style_.find({mode_, '!'});
        if (effectStyle != style_.end()) color = effectStyle;
    }
    if (color != style_.end()) output_ << "\033[" << color->second.second << "m";
    else if (highlight) output_ << "\033[33m";
    output_ << (styled == style_.end() ? key : styled->second.first) << ' ';
    if (highlight || color != style_.end()) output_ << "\033[0m";
}
