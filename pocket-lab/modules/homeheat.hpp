#pragma once
namespace pocket::lesson {
struct Cup {
    int start, air, ticks, goal;
};
struct Cabin {
    int start, air, hours, minimum, coins;
};
struct Summer {
    int start, air, hours, sun, goal, daylight, cooling;
};
struct Winter {
    int start, day, night, hoursPerShift, lossPercent;
    double budget;
};
constexpr Cup cups[] = {{90, 20, 4, 68}, {80, 18, 8, 47}, {75, 26, 6, 60}, {0, 32, 9, 48},  {88, 12, 10, 61},
                        {0, 23, 15, 72}, {85, 10, 7, 38}, {0, 28, 12, 89}, {95, 5, 13, 54}, {0, 37, 18, 50}};
constexpr Cabin cabins[] = {{24, 4, 3, 17, 4},   {26, -5, 3, 17, 6},   {24, 1, 5, 15, 6},
                            {26, -8, 4, 18, 10}, {25, -12, 5, 15, 11}, {24, -15, 4, 15, 12},
                            {23, -9, 5, 15, 14}, {26, -18, 5, 16, 15}, {24, -21, 5, 14, 16},
                            {27, -24, 5, 16, 17}};
constexpr Summer summers[] = {{22, 25, 4, 3, 25, 20, 0}, {25, 18, 4, 2, 24, 100, 0},
                              {20, 22, 6, 4, 25, 40, 1}, {21, 30, 4, 2, 26, 20, 0},
                              {22, 18, 5, 5, 24, 60, 2}, {20, 27, 6, 4, 25, 20, 1},
                              {20, 15, 7, 5, 21, 80, 4}, {21, 32, 4, 4, 25, 40, 2},
                              {27, 19, 8, 6, 23, 80, 7}, {20, 31, 6, 5, 26, 60, 6}};
constexpr Winter winters[] = {{20, 4, 0, 3, 5, 4.5},    {22, 0, -5, 4, 5, 6},    {18, -3, -9, 3, 6, 9},
                              {21, 2, -12, 6, 6, 15},   {20, -8, -15, 4, 7, 16}, {19, -5, -17, 5, 8, 25},
                              {23, -9, -19, 6, 8, 30},  {18, -1, -20, 6, 9, 33}, {21, -10, -22, 7, 9, 42},
                              {20, -14, -26, 8, 10, 64}};
inline int ticks(const Lab &r) {
    int i = r.level;
    return array<int, 4>{cups[i].ticks, cabins[i].hours, summers[i].hours,
                         2 * winters[i].hoursPerShift}[r.mode];
}
inline bool ice(const Lab &r) {
    return r.mode == 0 && cups[r.level].start == 0;
}
inline int mass(const Lab &r) {
    return 100 + r.s[2] * 50;
}
inline bool twoRooms(const Lab &r) {
    return r.lab && r.mode == 3 && r.level >= 5;
}
struct RoomStart {
    int left, right, heaterLeft, heaterRight, door;
};
// Heater settings are half-kilowatt steps. The last two experiments let the
// initially cooler room overtake its neighbour and reverse the flow.
constexpr RoomStart roomStarts[] = {
    {24, 12, 4, 4, 0}, {10, 24, 3, 5, 1}, {18, 18, 9, 0, 1}, {24, 12, 1, 9, 1}, {8, 23, 12, 0, 1}};
inline RoomStart roomStart(const Lab &r) {
    return roomStarts[r.level - 5];
}
inline int rows(const Lab &r) {
    if (twoRooms(r))
        return 3;
    if (r.lab)
        return r.mode == 3 ? 2 : 3;
    if (r.mode == 3)
        return 2;
    if (r.mode == 2)
        return summers[r.level].cooling ? 3 : 2;
    return std::min(3, r.level + 1);
}
inline int limit(const Lab &r, int n) {
    if (twoRooms(r) && n == 2)
        return 1;
    if (r.mode == 0)
        return array<int, 3>{3, 1, 4}[n];
    if (r.mode == 1)
        return 4;
    if (r.mode == 2)
        return n == 2 ? 10 : 4;
    return 12;
}
inline void init(Lab &r) {
    r.cursor = 0;
    r.s.fill(0);
    if (!r.mode)
        r.s[2] = 2;
    r.s[3] = ticks(r);
    if (twoRooms(r)) {
        auto start = roomStart(r);
        r.s[0] = start.heaterLeft;
        r.s[1] = start.heaterRight;
        r.s[2] = start.door;
        r.s[3] = 2;
    }
}
inline bool valid(const Lab &r) {
    if (r.cursor < 0 || r.cursor >= rows(r))
        return false;
    Lab base = r;
    init(base);
    for (int i = 0; i < rows(r); ++i)
        if (r.s[i] < 0 || r.s[i] > limit(r, i))
            return false;
    if (r.s[3] < 0 || r.s[3] > ticks(r))
        return false;
    for (int i = rows(r); i < int(r.s.size()); ++i)
        if (i != 3 && r.s[i] != base.s[i])
            return false;
    return true;
}
inline Event key(Lab &r, Key k) {
    if (k == Up || k == Down) {
        if (rows(r) == 1)
            return Event::Blocked;
        r.cursor = wrap(r.cursor + delta(k), rows(r));
        return Event::Move;
    }
    if (k == Left || k == Right) {
        int &value = r.s[r.cursor];
        int next = value + delta(k);
        if (next < 0 || next > limit(r, r.cursor))
            return Event::Blocked;
        value = next;
        return Event::Turn;
    }
    if (k == A || k == L1 || k == R1) {
        r.s[3] = wrap(r.s[3] + delta(k), ticks(r) + 1);
        return Event::Move;
    }
    return Event::None;
}
inline string degrees(double n) {
    return num(n, 1) + " °C";
}
inline string timeLabel(const Lab &r, int n) {
    return r.mode ? to_string(n) + tr(" ч") : to_string(n * 5) + tr(" мин");
}
inline string label(const Lab &r, int i) {
    if (twoRooms(r))
        return array<string, 3>{tr("Слева"), tr("Справа"), tr("Дверь")}[i];
    if (!r.mode)
        return array<string, 3>{tr("Слои"), tr("Крышка"), tr("Масса")}[i];
    if (r.mode == 1)
        return array<string, 3>{tr("Стены"), tr("Окна"), tr("Крыша")}[i];
    if (r.mode == 2)
        return array<string, 3>{tr("Тень"), tr("Приток"), tr("Холод")}[i];
    return i ? tr("Ночью") : tr("Днём");
}
inline string setting(const Lab &r, int i) {
    if (twoRooms(r) && i == 2)
        return r.s[2] ? tr("открыта") : tr("закрыта");
    if (r.mode == 0) {
        if (i == 1)
            return r.s[1] ? tr("есть") : tr("нет");
        if (i == 2)
            return to_string(mass(r)) + tr(" г");
    }
    if (r.mode == 2 && i == 0)
        return to_string(20 * r.s[0]) + "%";
    if (r.mode == 3 || (r.mode == 2 && i == 2))
        return num(.5 * r.s[i]) + tr(" кВт");
    return to_string(r.s[i]);
}

struct Thermal {
    array<double, 19> t{}, right{};
    double loss = 0, power = 0, low = 0, high = 0;
    int cost = 0, daylight = 0;
    double energy = 0;
};
inline double doorway(const Lab &r) {
    return r.s[2] ? .25 : 0.;
}
inline double throughDoor(const Lab &r, const Thermal &p, int hour) {
    return doorway(r) * (p.t[hour] - p.right[hour]);
}
inline Thermal roomForecast(const Lab &r) {
    const auto c = winters[r.level];
    const auto start = roomStart(r);
    Thermal p;
    p.t[0] = start.left;
    p.right[0] = start.right;
    p.loss = .01 * c.lossPercent;
    int n = ticks(r);
    p.energy = .5 * n * (r.s[0] + r.s[1]);
    // Two equal thermal masses (1 kWh/K each), coupled by a door and losing
    // heat to the same ambient air. In the mean the internal flux cancels.
    // The half-difference relaxes with twice the door conductance. Integrate
    // both modes exactly over an hour of constant powers and weather.
    double mean = .5 * (start.left + start.right);
    double gap = .5 * (start.left - start.right);
    double meanPower = .25 * (r.s[0] + r.s[1]);
    double gapPower = .25 * (r.s[0] - r.s[1]);
    double decay = p.loss + 2 * doorway(r);
    double meanStep = -std::expm1(-p.loss) / p.loss;
    double gapStep = -std::expm1(-decay) / decay;
    for (int h = 1; h <= n; ++h) {
        int air = h <= c.hoursPerShift ? c.day : c.night;
        mean += meanStep * (meanPower + p.loss * (air - mean));
        gap += gapStep * (gapPower - decay * gap);
        p.t[h] = mean + gap;
        p.right[h] = mean - gap;
    }
    return p;
}
inline Thermal forecast(const Lab &r) {
    if (twoRooms(r))
        return roomForecast(r);
    Thermal p;
    int i = r.level;
    auto [walls, window, roof] = array<int, 3>{r.s[0], r.s[1], r.s[2]};
    int n = ticks(r);
    if (!r.mode) {
        auto c = cups[i];
        // Effective 0.5 W/K over 300 s, with insulation and a lid in series.
        double conductance = 150. * (r.s[1] ? .55 : 1.) / (1 + r.s[0]);
        p.loss = conductance / (4.2 * mass(r));
        p.t[0] = ice(r) ? 100 : c.start;
        for (int j = 1; j <= n; ++j) {
            if (ice(r)) {
                double melted = conductance * c.air / 334.;
                p.t[j] = std::max(0., p.t[j - 1] - 100 * melted / mass(r));
            } else
                p.t[j] = p.t[j - 1] + p.loss * (c.air - p.t[j - 1]);
        }
        return p;
    }
    // One well mixed zone with effective heat capacity 1 kWh per degree.
    int outside = 0;
    if (r.mode == 1) {
        auto c = cabins[i];
        p.t[0] = c.start;
        outside = c.air;
        p.loss = .12 / (1 + walls) + .04 / (1 + window) + .04 / (1 + roof);
        p.cost = 2 * walls + 2 * window + roof;
    } else if (r.mode == 2) {
        auto c = summers[i];
        p.t[0] = c.start;
        outside = c.air;
        p.daylight = 100 - 20 * r.s[0];
        p.loss = .04 + .08 * r.s[1];
        p.power = c.sun * p.daylight / 100. - .5 * r.s[2];
        p.energy = .5 * r.s[2] * n;
    } else {
        auto c = winters[i];
        p.t[0] = c.start;
        p.loss = c.lossPercent * .01;
        p.energy = .5 * c.hoursPerShift * (r.s[0] + r.s[1]);
    }
    p.low = p.high = p.t[0];
    for (int j = 1; j <= n; ++j) {
        if (r.mode == 3) {
            bool day = j <= winters[i].hoursPerShift;
            outside = day ? winters[i].day : winters[i].night;
            p.power = .5 * r.s[day ? 0 : 1];
        }
        p.t[j] = p.t[j - 1] + p.loss * (outside - p.t[j - 1]) + p.power;
        p.low = std::min(p.low, p.t[j]);
        p.high = std::max(p.high, p.t[j]);
    }
    return p;
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    const auto p = forecast(r);
    const int i = r.level;
    const int end = int(std::round(10 * p.t[ticks(r)]));
    if (!r.mode)
        return std::abs(end - 10 * cups[i].goal) <= 10;
    if (r.mode == 1)
        return end >= 10 * cabins[i].minimum && p.cost <= cabins[i].coins;
    if (r.mode == 2)
        return std::abs(end - 10 * summers[i].goal) <= 6 && p.daylight >= summers[i].daylight &&
               r.s[2] <= summers[i].cooling;
    return std::round(p.low * 10) >= 180 && std::round(p.high * 10) <= 230 && p.energy <= winters[i].budget;
}
inline string instructions(int m) {
    return array<string, 4>{
        tr("Меняй упаковку кружки. Линия показывает температуру чая или долю оставшегося "
        "льда. Стрелками выбери строку и сдвинь бегунок. A листает время."),
        tr("Дом остывает сам. Слой на стенах или окнах стоит 2 монеты, на крыше 1. Утепли "
        "дом в пределах сметы. A показывает каждый час на графике."),
        tr("Шторы убирают и свет, и тепло. Приток меняет воздух в комнате, охладитель "
        "отводит тепло. Подбери режим на весь срок. A листает часы."),
        tr("Две смены одной длины. Удержи температуру в зелёной полосе и уложись в запас энергии. "
        "A листает часы. В опытах 6–10 настрой обе печи и дверь на весь срок.")}[m];
}
inline Report report(const Lab &r) {
    Report a;
    auto p = forecast(r);
    int i = r.level;
    string when = timeLabel(r, ticks(r));
    double end = p.t[ticks(r)];
    a.controls = tr("↑↓ строка   ←→ настройка   A или L1 R1 время");
    if (twoRooms(r)) {
        int h = r.s[3];
        double diff = std::abs(p.t[h] - p.right[h]);
        double flux = std::abs(throughDoor(r, p, h));
        a.action = tr("Час");
        a.goal = tr("Печи и дверь действуют с начала опыта. Сравни линии.");
        a.readout = tr("За ") + timeLabel(r, h) + tr(" печи дали ") + num(.5 * h * (r.s[0] + r.s[1])) +
                    tr(" кВт·ч    Разница ") + degrees(diff);
        a.hint = tr("Оставь одну печь. Открой дверь и сравни линии.");
        a.theory = tr("Через открытую дверь тепло переходит из тёплой комнаты в холодную. "
                   "Чем ближе температуры, тем слабее поток. Обе комнаты ещё отдают тепло на улицу.");
        a.formula = tr("Поток в кВт = коэффициент × разница в °C");
        a.analysis = tr("Сейчас ") + num(doorway(r)) + " × " + num(diff, 1) + " ≈ " + num(flux, 1) +
                     tr(" кВт. Сколько тепла ушло из одной комнаты, столько пришло в другую. В каждой 1 кВт·ч "
                     "тепла даёт 1 °C. Перегородка изолирована.");
    } else if (!r.mode) {
        auto c = cups[i];
        string unit = ice(r) ? "%" : " °C";
        a.goal = tr("Через ") + when + " " + (ice(r) ? tr("оставь льда ") : tr("остуди чай до ")) + to_string(c.goal) +
                 " ± 1" + unit;
        a.readout = tr("Комната ") + degrees(c.air) + "    " + (ice(r) ? tr("Лёд ") : tr("Чай ")) + num(end, 1) + unit +
                    tr(" через ") + when;
        a.hint = end < c.goal ? tr("Укутай кружку плотнее или увеличь порцию.")
                              : tr("Убери утепление или уменьши порцию.");
        if (ice(r)) {
            a.theory = tr("Лёд при 0 °C забирает тепло из комнаты. Пока он тает, энергия уходит на плавление. "
                       "Крышка и обёртка замедляют приток тепла.");
            a.formula = tr("Теплота плавления ≈ 334 Дж × масса в граммах");
            int gone = int(std::round(mass(r) * (1 - end / 100)));
            a.analysis = tr("Растаяло около ") + to_string(gone) + tr(" г. Это ") + to_string(gone) + " × 334 ≈ " +
                         num(gone * .334, 1) +
                         tr(" кДж. Считаем до исчезновения льда при постоянной температуре комнаты.");
        } else {
            a.theory = tr("Чай отдаёт тепло воздуху. Чем горячее чай по сравнению с комнатой, тем быстрее он "
                       "остывает. Толстая обёртка уменьшает потери.");
            a.formula = tr("Остывание за 5 мин ≈ доля × (чай − воздух)");
            a.analysis = tr("Первый шаг даёт ") + num(p.loss, 3) + " × (" + to_string(c.start) + " − " +
                         to_string(c.air) + ") ≈ " + num(c.start - p.t[1], 1) +
                         tr(" °C. Берём одинаковую температуру во всей кружке и постоянную долю потерь.");
        }
    } else if (r.mode == 1) {
        auto c = cabins[i];
        a.goal = tr("Через ") + when + tr(" сохрани ≥ ") + degrees(c.minimum) + tr(" при смете ≤ ") + to_string(c.coins);
        a.readout = tr("Снаружи ") + degrees(c.air) + tr("    Дом ") + degrees(end) + tr("    Смета ") +
                    to_string(p.cost) + tr(" из ") + to_string(c.coins);
        a.hint = p.cost > c.coins ? tr("Сними дорогой слой там, где он мало помогает.")
                                  : tr("Сначала утепли стены. Проверь и крышу за 1 монету.");
        a.theory = tr("Тепло уходит сразу через стены, окна и крышу. Первый слой вдвое уменьшает потери своей "
                   "части дома. Каждый новый слой даёт всё меньшую прибавку.");
        a.formula = tr("Потери за час = доля × (дом − улица)");
        a.analysis = tr("За первый час уйдёт ") + num(100 * p.loss, 2) + tr("% разницы, около ") +
                     num(c.start - p.t[1], 1) +
                     tr(" °C. В модели весь дом одной температуры. Печь выключена, ветра нет.");
    } else if (r.mode == 2) {
        auto c = summers[i];
        a.goal = tr("Через ") + when + " " + to_string(c.goal) + tr(" ± 0,6 °C   Свет ≥ ") + to_string(c.daylight) +
                 tr("%   Холод ≤ ") + num(.5 * c.cooling) + tr(" кВт");
        a.readout = tr("Дом ") + degrees(end) + tr("    Свет ") + to_string(p.daylight) + tr("%    Солнце даёт ") +
                    num(c.sun * p.daylight * .01) + tr(" кВт");
        a.hint = tr("Если на улице теплее, приток может нагреть дом.");
        if (p.daylight < c.daylight)
            a.hint = tr("Открой шторы для света. Сверься с температурой улицы.");
        else if (r.s[2] > c.cooling)
            a.hint = tr("Уменьши холод и попробуй подобрать тень.");
        else if (end < c.goal)
            a.hint = tr("Впусти больше солнца или ослабь охлаждение.");
        a.theory = tr("Солнце греет через окно. Штора спасает от жары, но в комнате темнеет. Свежий воздух "
                   "уносит тепло только тогда, когда снаружи прохладнее.");
        a.formula = tr("Тепло за час = солнце + обмен с улицей − холод");
        a.analysis = tr("За первый час дом получит ") + num(c.sun * p.daylight * .01) + " + (" +
                     num(p.loss * (c.air - c.start)) + ") − " + num(.5 * r.s[2]) + " ≈ " +
                     num(p.t[1] - c.start) + tr(" кВт·ч. В модели 1 кВт·ч меняет температуру дома на 1 °C.");
    } else {
        auto c = winters[i];
        a.goal = tr("Держи 18–23 °C все ") + when + tr("   Энергия ≤ ") + num(c.budget) + tr(" кВт·ч");
        a.readout = tr("Дом ") + num(p.low, 1) + "…" + degrees(p.high) + tr("    Расход ") + num(p.energy) + tr(" из ") +
                    num(c.budget) + tr(" кВт·ч");
        a.hint = tr("Сократи нагрев днём или ночью для экономии.");
        if (p.low < 17.95)
            a.hint = tr("Подними мощность до первого провала под полосу.");
        else if (p.high >= 23.05)
            a.hint = tr("Уменьши нагрев в часы выхода за верх полосы.");
        a.theory = tr("Дом запасает тепло днём и отдаёт его ночью. В мороз разница температур больше, поэтому "
                   "потери растут. Проверь температуру в конце каждого часа.");
        a.formula = tr("Энергия = мощность × время");
        a.analysis = tr("За две смены (") + num(.5 * r.s[0]) + " + " + num(.5 * r.s[1]) + ") × " +
                     to_string(c.hoursPerShift) + " = " + num(p.energy) + tr(" кВт·ч. Дом теряет ") +
                     to_string(c.lossPercent) + tr("% разницы с улицей в час. Вся энергия печи идёт в тепло.");
    }
    return a;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &initial) {
    std::vector<Key> path;
    auto explore = [&](auto &self, Lab r, int row) -> bool {
        if (row == rows(r))
            return pass(r);
        if (row) {
            path.push_back(Down);
            key(r, Down);
        }
        auto start = path.size();
        for (int x = 0; x <= limit(r, row); ++x) {
            auto candidate = r;
            path.resize(start);
            while (candidate.s[row] != x) {
                Key k = candidate.s[row] < x ? Right : Left;
                key(candidate, k);
                path.push_back(k);
            }
            if (self(self, candidate, row + 1))
                return true;
        }
        return false;
    };
    if (!explore(explore, initial, 0))
        return {};
    return path;
}
#endif
} // namespace pocket::lesson
