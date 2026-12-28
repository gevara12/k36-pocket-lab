#pragma once
#include "common.hpp"
// Educational model only. All loads are ideal, in phase at a given RMS voltage.
// Cards are abstract task budgets, never device ratings or installation advice.
// Background physics: OpenStax University Physics, vol. 2, section 15.4.
namespace pocket {
namespace flat {
constexpr int projects = 12, freeId = 12, locations = 6, lines = 8, nodes = 18, periods = 4;
constexpr int volts = 230;
constexpr int cards[] = {0, 1, 2, 3, 4, 5, 6, 8, 10, 12, 15, 18, 22, 26, 30, 35, 40, 45, 50, 60, 70, 80};
constexpr int nCards = int(std::size(cards));
constexpr const char *rooms[] = {"Гостиная", "Спальня", "Детская", "Кухня", "Прихожая", "Ванная"};
constexpr const char *times[] = {"Утро", "День", "Вечер", "Ночь"};
constexpr const char *families[] = {"Свет", "Розетки", "Кухня", "Ванная"};
struct Load {
    const char *name;
    int watts, mask;
};
constexpr Load loads[nodes] = {{"Люстра", 90, 13},   {"Телевизор", 180, 13}, {"Конвектор", 1380, 5},
                               {"Свет", 55, 13},     {"Бра", 80, 12},        {"Утюг", 1725, 3},
                               {"Плафон", 60, 7},    {"Компьютер", 460, 6},  {"Принтер", 230, 2},
                               {"Подсветка", 75, 7}, {"Чайник", 1840, 5},    {"Духовка", 2070, 6},
                               {"Свет", 35, 15},     {"Роутер", 23, 15},     {"Пылесос", 1150, 2},
                               {"Свет", 45, 13},     {"Стирка", 1610, 10},   {"Нагреватель", 1380, 9}};
struct Job {
    const char *title;
    const char *goal;
    array<int, locations> count;
    array<int, 4> groups;
    int scenarios;
    bool budget;
    int size() const { return std::accumulate(groups.begin(), groups.end(), 0); }
    bool exists(int i) const { return i >= 0 && i < nodes && i % 3 < count[i / 3]; }
    int role(int i) const {
        if (i % 3 == 0 && groups[0])
            return 0;
        if (i / 3 == 3 && groups[2])
            return 2;
        if (i / 3 == 5 && groups[3])
            return 3;
        return 1;
    }
    int first(int type) const { return std::accumulate(groups.begin(), groups.begin() + type, 0); }
    int family(int g) const {
        for (int i = 0; i < 4; ++i)
            if (g < first(i) + groups[i])
                return i;
        return 1;
    }
    int firstRoom() const {
        for (int i = 0; i < locations; ++i)
            if (count[i])
                return i;
        return 0;
    }
};
constexpr Job jobs[] = {
    {"Один светильник",
     "Подключи люстру. Подбери лимит линии и ввода.",
     {1, 0, 0, 0, 0, 0},
     {1, 0, 0, 0},
     1,
     false},
    {"Две ветви", "Раздели свет и розетки гостиной.", {3, 0, 0, 0, 0, 0}, {1, 1, 0, 0}, 1, false},
    {"Вторая комната",
     "Соедини приборы двух комнат с общим щитком.",
     {2, 2, 0, 0, 0, 0},
     {1, 1, 0, 0},
     1,
     false},
    {"Утро и день", "Проверь две смены. Не суммируй их пики.", {3, 3, 0, 0, 0, 0}, {1, 2, 0, 0}, 2, false},
    {"За письменным столом",
     "Запитай три комнаты. Следи за вечерним пиком.",
     {2, 2, 3, 0, 0, 0},
     {1, 2, 0, 0},
     3,
     false},
    {"Кухонная линия",
     "Выдели кухню и разведи её приборы по линиям.",
     {2, 0, 0, 3, 0, 0},
     {1, 1, 2, 0},
     3,
     false},
    {"Ночной режим", "Раздели свет на две группы. Проверь ночь.", {3, 3, 2, 0, 2, 0}, {2, 2, 0, 0}, 4, false},
    {"Стирка", "Для приборов ванной используй отдельную группу.", {2, 2, 0, 0, 3, 3}, {1, 2, 0, 1}, 4, false},
    {"Дежурный свет",
     "Разнеси свет гостиной и спальни. Уложись в смету.",
     {3, 3, 3, 0, 3, 0},
     {2, 3, 0, 0},
     4,
     true},
    {"Большая кухня", "Собери щиток с двумя кухонными линиями.", {3, 3, 3, 3, 2, 0}, {2, 3, 2, 0}, 4, true},
    {"Семейный вечер",
     "Проверь четыре смены и отдельную линию ванной.",
     {2, 3, 3, 3, 2, 2},
     {2, 2, 2, 1},
     4,
     true},
    {"Три комнаты под ключ",
     "18 нагрузок, 8 линий, четыре смены и смета.",
     {3, 3, 3, 3, 3, 3},
     {2, 3, 2, 1},
     4,
     true},
    {"Свободный проект",
     "Меняй мощности и расписания. Наблюдай за щитком.",
     {3, 3, 3, 3, 3, 3},
     {2, 3, 2, 1},
     4,
     false}};
constexpr int tier(int watts) {
    for (int i = 0; i < nCards; i++)
        if (cards[i] * volts >= watts)
            return i;
    return nCards;
}
inline string label(int n) {
    return n < 0 ? "—" : tr("Л") + to_string(n + 1);
}
inline string power(int w) {
    return to_string(w) + tr(" Вт");
}
inline string amps(int w) {
    const int rem = w % volts;
    return num(double(w) / volts, (rem == 1 || rem == volts - 1) ? 3 : 2) + tr(" А");
}
inline string card(int index) {
    return index == 0 ? tr("выкл") : index == nCards ? tr("сверх") : " " + to_string(cards[index]) + tr(" А");
}
struct Design {
    // Zero represents an unplugged load. Line indices in the model are zero based.
    array<int, nodes> wiring{};
    array<int, lines + 1> limit{};
    array<int, nodes> adjust{}, shift{};
    int moves = 0;
    bool done = false;
    int best = 0;
    void change() { moves = std::min(moves + 1, 9999999); }
    int watts(int i) const {
        constexpr int scale[] = {100, 125, 150, 50, 75};
        return (loads[i].watts * scale[adjust[i]] + 50) / 100;
    }
    int schedule(int i) const { return shift[i] ? shift[i] : loads[i].mask; }
    int line(int i) const { return wiring[i] - 1; }
    int totalCost(const Job &j) const {
        int cost = 0;
        for (int g = 0; g < j.size(); ++g)
            cost += cards[limit[g]];
        return cost;
    }
    template <class C> void archive(C &c) {
        c(wiring);
        c(limit);
        c(adjust);
        c(shift);
        c(moves);
        c(done);
        c(best);
    }
    bool valid(int level) const {
        const auto &j = jobs[level];
        if (moves < 0 || moves > 9999999 || best < 0 || best > 9999999 || done != (best != 0))
            return false;
        for (int i = 0; i < nodes; i++) {
            if (wiring[i] < 0 || wiring[i] > j.size() || (!j.exists(i) && wiring[i]))
                return false;
            if (adjust[i] < 0 || adjust[i] > 4 || shift[i] < 0 || shift[i] > 15)
                return false;
            if (level != freeId && (adjust[i] || shift[i]))
                return false;
        }
        for (int n : limit)
            if (n < 0 || n >= nCards)
                return false;
        return true;
    }
};
struct Demand {
    int count = 0;
    array<int, periods> value{};
    int peak() const { return *std::max_element(value.begin(), value.end()); }
    int when() const { return int(std::max_element(value.begin(), value.end()) - value.begin()); }
    int need() const { return tier(peak()); }
};
using Board = array<Demand, lines + 1>;
inline bool inUse(const Job &j, const Design &d, int i, int t) {
    return j.scenarios == 1 || (d.schedule(i) & (1 << t));
}
inline Board calculate(const Job &j, const Design &d) {
    Board b{};
    for (int i = 0; i < nodes; ++i)
        if (j.exists(i) && d.line(i) >= 0) {
            for (int g : {d.line(i), lines}) {
                b[g].count++;
                for (int t = 0; t < j.scenarios; ++t)
                    if (inUse(j, d, i, t))
                        b[g].value[t] += d.watts(i);
            }
        }
    return b;
}
// Resolve open branches first, then test the single common feeder. Keep
// requested maxima separately so an open limit cannot hide a design error.
struct Supply {
    int feeder = 0;
    bool powered = false;
    array<bool, lines> closed{};
    Supply(const Job &j, const Design &d, const Board &b, int t, int trip = -1) {
        for (int g = 0; g < j.size(); ++g) {
            int w = b[g].value[t];
            closed[g] = g != trip && d.limit[g] > 0 && w <= cards[d.limit[g]] * volts;
            if (closed[g])
                feeder += w;
        }
        powered = trip != lines && d.limit[lines] > 0 && feeder <= cards[d.limit[lines]] * volts;
    }
    bool active(int g) const { return powered && g >= 0 && g < lines && closed[g]; }
};
// A feasible reference layout defines the game's price ceiling. Validation is
// independent of it, so alternative routings with lower or equal cost work too.
inline Design example(int level) {
    Design d;
    const auto &j = jobs[level];
    int number[4] = {};
    for (int i = 0; i < nodes; ++i)
        if (j.exists(i)) {
            int type = j.role(i);
            d.wiring[i] = 1 + j.first(type) + number[type]++ % j.groups[type];
        }
    auto b = calculate(j, d);
    for (int g = 0; g <= lines; g++)
        d.limit[g] = b[g].need();
    return d;
}
inline int budget(int level) {
    return example(level).totalCost(jobs[level]);
}
inline int ceiling(const Job &j, int g) {
    if (g == lines)
        return 80;
    return array<int, 4>{5, 18, 12, 15}[j.family(g)];
}
struct Issue {
    string title, detail;
    int node = -1, group = -1, time = -1;
    bool ok() const { return title.empty(); }
};
inline Issue audit(int level, const Design &d) {
    const auto &j = jobs[level];
    const auto b = calculate(j, d);
    for (int i = 0; i < nodes; i++)
        if (j.exists(i)) {
            int g = d.line(i);
            string detail = string(tr(rooms[i / 3])) + " · " + tr(loads[i].name) + " · " + tr(families[j.role(i)]);
            if (g < 0)
                return {tr("Нужна линия"), detail, i};
            if (level != freeId && j.family(g) != j.role(i))
                return {tr("Не та группа"), detail, i};
        }
    if (j.groups[0] == 2 && j.exists(3) && d.line(0) == d.line(3) && level != freeId)
        return {tr("Нужен резерв"), tr("Разведи свет гостиной и спальни по разным линиям."), 3};
    for (int n = 0; n <= j.size(); n++) {
        int g = n == j.size() ? lines : n;
        const auto &load = b[g];
        int wanted = load.need();
        string name = g == lines ? tr("Ввод") : label(g) + " · " + tr(families[j.family(g)]);
        if (!load.count && level != freeId)
            return {tr("Пустая линия"), name + tr(" · Распредели приборы по всем линиям."), -1, g};
        if (level != freeId && load.peak() > ceiling(j, g) * volts)
            return {tr("Перегрузка линии"), name + tr(" · Перенеси часть нагрузки на другую линию."), -1, g,
                    load.when()};
        string detail = name + " · " + power(load.peak()) + tr(" / 230 В ≈ ") + amps(load.peak());
        if (d.limit[g] < wanted)
            return {tr("Лимит слишком мал"), detail, -1, g, load.when()};
        if (d.limit[g] > wanted)
            return {tr("Нужен минимальный лимит"), detail, -1, g, load.when()};
    }
    if (j.budget && d.totalCost(j) > budget(level))
        return {tr("Превышена смета"), tr("Разнеси одновременные нагрузки. Пики линий стоят жетонов."), -1, 0};
    return {};
}
} // namespace flat

struct Portfolio {
    int last = 0;
    array<flat::Design, flat::projects + 1> plans{};
    template <class C> void archive(C &c) {
        c(last);
        for (auto &p : plans)
            p.archive(c);
    }
    bool valid(int) const {
        if (last < 0 || last >= flat::projects)
            return false;
        for (int i = 0; i <= flat::projects; ++i)
            if (!plans[i].valid(i))
                return false;
        return true;
    }
};

// UI state is separate from the saved electrical model. An interruption cannot
// turn a temporary load test into a permanent disconnected circuit.
struct Studio {
    enum PageId { Jobs, Plan, Room, Shield, Diagram, Review, Guide, Rest, Reset, Complete };
    PageId page = Jobs, previous = Jobs, source = Plan;
    int level = 0, room = 0, item = 0, row = 0, zoom = 0, time = 0, help = 0, trip = -1, opt = 0,
        editField = 0;
    bool editing = false;
    int index() const { return room * 3 + item; }
    const flat::Job &job() const { return flat::jobs[level]; }
    bool freePlay() const { return level == flat::freeId; }
    int bus() const { return row == 0 ? flat::lines : row - 1; }
    void navigate(Key k) {
        int p = room;
        for (int i = 0; i < 3; ++i) {
            p = step(p, k, 3, 2);
            if (job().count[p]) {
                room = p;
                item = 0;
                break;
            }
        }
    }
    void load(Portfolio &book, int choice) {
        *this = Studio{};
        level = choice;
        if (!freePlay())
            book.last = choice;
        else if (!book.plans[level].moves) {
            book.plans[level] = flat::example(level);
            book.plans[level].change();
        }
        room = job().firstRoom();
        page = Plan;
    }
    Event press(Portfolio &book, Key k) {
        const auto &j = job();
        auto &d = book.plans[level];
        if (page == Guide) {
            if (k == Right || k == Left)
                help = wrap(help + delta(k), 4);
            else if (k == A || k == B || k == Select || k == Start)
                page = previous;
            return Event::Move;
        }
        if (k == Select && page != Rest && page != Reset) {
            previous = page;
            page = Guide;
            help = 0;
            return Event::Move;
        }
        if (page == Jobs) {
            if (arrow(k))
                level = step(level, k, 3, 4);
            else if (k == A || k == Start || k == X) {
                load(book, k == X ? flat::freeId : level);
                return Event::Pick;
            } else if (k == B)
                return Event::Back;
            return Event::Move;
        }
        if (page == Complete) {
            if (k == B || k == Start || k == A) {
                if (k == A && level < flat::projects - 1) {
                    load(book, level + 1);
                    return Event::Pick;
                }
                page = Jobs;
                level = book.last;
            } else if (k == X) {
                page = Diagram;
                trip = -1;
            }
            return Event::Move;
        }
        if (page == Rest || page == Reset) {
            if (k == B || k == Start) {
                page = previous;
                return Event::Move;
            }
            if (page == Reset) {
                if (k == Y) {
                    int best = d.best;
                    bool done = d.done;
                    d = freePlay() ? flat::example(level) : flat::Design{};
                    d.done = done;
                    d.best = best;
                    if (freePlay())
                        d.change();
                    load(book, level);
                    return Event::Pick;
                }
                return Event::None;
            }
            if (arrow(k))
                opt = wrap(opt + delta(k), 3);
            if (k == A) {
                if (!opt)
                    page = previous;
                if (opt == 1)
                    page = Reset;
                if (opt == 2) {
                    level = book.last;
                    page = Jobs;
                    trip = -1;
                }
            }
            return Event::Move;
        }
        if (k == Start) {
            previous = page;
            page = Rest;
            opt = 0;
            return Event::Move;
        }
        if (page == Review) {
            if (k == A) {
                auto issue = flat::audit(level, d);
                if (issue.node >= 0) {
                    room = issue.node / 3;
                    item = issue.node % 3;
                    editing = true;
                    editField = 0;
                    page = Room;
                } else {
                    row = issue.group + 1;
                    if (issue.group == flat::lines)
                        row = 0;
                    if (issue.time >= 0)
                        time = issue.time;
                    page = Shield;
                }
            } else if (k == B || k == Y)
                page = source;
            return Event::Move;
        }
        if (k == Y) {
            trip = -1;
            auto issue = flat::audit(level, d);
            if (!issue.ok()) {
                source = page;
                page = Review;
                return Event::Miss;
            }
            if (!freePlay()) {
                d.done = true;
                if (!d.best || d.moves < d.best)
                    d.best = std::max(d.moves, 1);
            }
            page = Complete;
            return Event::Win;
        }
        if (page == Plan) {
            if (arrow(k))
                navigate(k);
            if (k == L1 || k == R1)
                zoom = std::clamp(zoom + delta(k), 0, 2);
            if (k == A) {
                page = Room;
                editing = false;
                item = 0;
            }
            if (k == X) {
                page = Shield;
                row = 0;
            }
            if (k == B) {
                page = Jobs;
                level = book.last;
            }
            return Event::Move;
        }
        if (page == Room) {
            if (k == B) {
                if (editing)
                    editing = false;
                else
                    page = Plan;
                return Event::Move;
            }
            if (k == X) {
                row = d.wiring[index()];
                page = Shield;
                return Event::Move;
            }
            if (!editing) {
                if (arrow(k))
                    navigate(k);
                if (k == A) {
                    editing = true;
                    editField = 0;
                }
                if (k == L1 || k == R1)
                    time = wrap(time + delta(k), j.scenarios);
                return Event::Move;
            }
            if (k == Up || k == Down) {
                item = wrap(item + delta(k), j.count[room]);
                return Event::Move;
            }
            if (freePlay() && (k == L1 || k == R1)) {
                editField = wrap(editField + delta(k), 3);
                return Event::Move;
            }
            if (k == Left || k == Right || k == A || k == L1 || k == R1) {
                int idx = index();
                if (!editField)
                    d.wiring[idx] = wrap(d.wiring[idx] + delta(k), j.size() + 1);
                else if (editField == 1)
                    d.adjust[idx] = wrap(d.adjust[idx] + delta(k), 5);
                else
                    d.shift[idx] = wrap(d.shift[idx] + delta(k), 16);
                d.change();
                return Event::Turn;
            }
        }
        if (page == Shield || page == Diagram) {
            if (k == Up || k == Down)
                row = wrap(row + delta(k), j.size() + 1);
            if (k == L1 || k == R1)
                time = wrap(time + delta(k), j.scenarios);
            if (k == B) {
                page = page == Diagram ? Shield : Plan;
                trip = -1;
                return Event::Move;
            }
            if (k == X) {
                page = page == Diagram ? Shield : Diagram;
                trip = -1;
                return Event::Move;
            }
            if (page == Diagram) {
                if (k == Left || k == Right)
                    zoom = std::clamp(zoom + delta(k), 0, 2);
                if (k == A)
                    trip = trip == bus() ? -1 : bus();
            } else if (k == A || k == Right || k == Left) {
                int g = bus();
                int last = freePlay() ? flat::nCards - 1 : flat::tier(flat::ceiling(j, g) * flat::volts);
                d.limit[g] = wrap(d.limit[g] + delta(k), last + 1);
                d.change();
                return Event::Turn;
            }
            return Event::Move;
        }
        return Event::None;
    }
};
} // namespace pocket
