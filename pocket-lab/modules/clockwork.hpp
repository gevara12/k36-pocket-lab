#pragma once
namespace pocket::lesson {
// For gears, dimensions are tooth counts. For belt drives they are diameters in millimetres.
struct Pair {
    int rpm, drive, target;
};
constexpr Pair pairs[] = {{30, 12, 15}, {24, 24, 24}, {12, 24, 18}, {18, 24, 12}, {30, 16, 20},
                          {20, 20, 25}, {24, 20, 15}, {18, 24, 24}, {36, 28, 42}, {28, 20, 49}};
struct Train {
    int rpm, drive, driven, target, direction, minimum;
};
constexpr Train trains[] = {{12, 16, 16, 12, 1, 0}, {20, 12, 24, 10, -1, 1}, {16, 24, 16, 24, 1, 2},
                            {30, 12, 0, 15, -1, 0}, {12, 24, 0, 18, 1, 0},   {24, 16, 0, 12, 1, 0},
                            {20, 20, 0, 25, -1, 1}, {18, 28, 0, 21, 1, 2},   {24, 28, 0, 21, -1, 2},
                            {32, 20, 0, 40, 1, 2}};
constexpr Train belts[] = {{15, 20, 20, 15, -1, 0}, {12, 16, 32, 6, -1, 0}, {24, 24, 0, 18, 1, 0},
                           {16, 24, 0, 24, -1, 0},  {21, 16, 0, 12, 1, 0},  {30, 20, 0, 25, -1, 0},
                           {24, 0, 0, 30, 1, 0},    {28, 0, 0, 16, -1, 0},  {24, 0, 0, 42, 1, 0},
                           {32, 0, 0, 28, -1, 0}};
struct Compound {
    int rpm, first, last, target, middleMax;
};
constexpr Compound compounds[] = {
    {24, 12, 24, 6, 0}, {12, 24, 12, 36, 0}, {20, 16, 24, 10, 0}, {30, 24, 20, 24, 0}, {24, 16, 0, 8, 0},
    {30, 20, 0, 45, 0}, {36, 24, 0, 9, 24},  {16, 24, 0, 28, 20}, {42, 16, 0, 14, 24}, {30, 28, 0, 35, 30}};

inline int controlCount(const Lab &r) {
    if (r.mode == 0)
        return r.lab ? 3 : 1 + (r.level >= 4);
    if (r.mode == 1)
        return r.lab ? 4 : 1 + (r.level >= 3);
    if (r.mode == 2)
        return r.lab ? 4 : 1 + (r.level >= 2) + (r.level >= 6);
    return r.lab ? 5 : 2 + (r.level >= 4);
}
inline int choices(const Lab &r, int i) {
    if (r.mode == 1 && i == 0)
        return 4;
    if (r.mode == 2 && i == 0)
        return 2;
    if (r.lab && i == controlCount(r) - 1)
        return 12;
    return 7;
}
inline bool valid(const Lab &r) {
    int count = controlCount(r);
    if (r.cursor < 0 || r.cursor >= count)
        return false;
    for (int i = 0; i < int(r.s.size()); ++i) {
        if (i >= count && r.s[i] != 0)
            return false;
        if (r.s[i] < 0 || r.s[i] >= choices(r, i))
            return false;
    }
    return true;
}
inline void init(Lab &r) {
    r.s.fill(0);
    r.cursor = 0;
}
inline Event key(Lab &r, Key k) {
    if (arrow(k)) {
        r.cursor = wrap(r.cursor + delta(k), controlCount(r));
        return Event::Move;
    }
    if (k != A && k != L1 && k != R1)
        return Event::None;
    auto &value = r.s[r.cursor];
    value = wrap(value + delta(k), choices(r, r.cursor));
    return Event::Turn;
}

struct Transmission {
    int rpm, a, b, c, d;
    int turns, target, sign;
    int idlers = 0, minWheels = 0, middleMax = 0;
    bool crossed = false;
    double middle() const { return double(rpm * a) / b; }
    double speed() const { return double(rpm * a * c) / (b * d); }
    // For an ideal drive with unit input torque, angular speed and torque
    // trade off inversely. Show the magnitude, separately from rotation sign.
    double outputTorque() const { return double(b * d) / (a * c); }
    bool exact() const { return rpm * a * c == target * b * d; }
};
inline int sizeOf(const Lab &r, int i) {
    return 12 + 4 * r.s[i];
}
inline Transmission setup(const Lab &r) {
    int drive = r.lab ? 3 * (1 + r.s[controlCount(r) - 1]) : 0;
    int count = controlCount(r);
    if (r.mode == 0) {
        auto p = pairs[r.level];
        return {
            r.lab ? drive : p.rpm, count > 1 ? sizeOf(r, 1) : p.drive, sizeOf(r, 0), 1, 1, -1, p.target, -1};
    }
    if (r.mode == 1) {
        auto p = trains[r.level];
        Transmission t{r.lab ? drive : p.rpm,
                       r.lab ? sizeOf(r, 2) : p.drive,
                       count > 1 ? sizeOf(r, 1) : p.driven,
                       1,
                       1,
                       r.s[0] % 2 ? 1 : -1,
                       p.target,
                       p.direction};
        t.idlers = r.s[0];
        t.minWheels = p.minimum;
        return t;
    }
    if (r.mode == 2) {
        auto p = belts[r.level];
        Transmission t{r.lab ? drive : p.rpm,
                       count > 2 ? sizeOf(r, 2) : p.drive,
                       count > 1 ? sizeOf(r, 1) : p.driven,
                       1,
                       1,
                       r.s[0] ? -1 : 1,
                       p.target,
                       p.direction};
        t.crossed = r.s[0] != 0;
        return t;
    }
    auto p = compounds[r.level];
    Transmission t{r.lab ? drive : p.rpm,
                   r.lab ? sizeOf(r, 3) : p.first,
                   sizeOf(r, 0),
                   sizeOf(r, 1),
                   count > 2 ? sizeOf(r, 2) : p.last,
                   1,
                   p.target,
                   1};
    t.middleMax = p.middleMax;
    return t;
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    auto t = setup(r);
    return t.exact() && t.turns == t.sign && t.idlers >= t.minWheels &&
           (!t.middleMax || t.rpm * t.a <= t.middleMax * t.b);
}
inline string instructions(int mode) {
    if (mode == 0)
        return tr("Мотор крутит входное колесо. Число в центре показывает зубья. Настрой обороты выхода. "
               "Сравни, сколько зубьев проходит за минуту у каждого колеса.");
    if (mode == 1)
        return tr("Отсчитай от мотора смены направления. Одна пара зубчатых колёс даёт одну смену. Вставки "
               "соединяют удалённые оси и меняют направление.");
    if (mode == 2)
        return tr("Подбери ремень и размеры шкивов. Числа на шкивах показывают диаметр в миллиметрах. "
               "Перекрёстный ремень меняет направление, прямой сохраняет.");
    return tr("Собери два зацепления. Колёса Б и В сидят на одной оси и вращаются вместе. Сравни обороты этой "
           "оси с пределом, затем настрой последнюю пару.");
}
inline string direction(int sign) {
    return sign > 0 ? tr("по часовой") : tr("против часовой");
}
inline string rpmText(double rpm) {
    return num(rpm) + tr(" об/мин");
}
inline Report report(const Lab &r) {
    Report p;
    auto t = setup(r);
    int count = controlCount(r);
    p.goal = tr("Выход ") + rpmText(t.target);
    p.readout = tr("Вход ") + rpmText(t.rpm) + tr("   ·   выход ") + rpmText(t.speed());
    if (r.mode == 1 || r.mode == 2) {
        p.goal += " " + direction(t.sign);
        if (t.minWheels)
            p.goal += tr(" · вставок ≥ ") + to_string(t.minWheels);
        p.readout += " " + direction(t.turns);
    }
    if (t.middleMax)
        p.goal += tr(" · на оси БВ до ") + to_string(t.middleMax) + tr(" об/мин");
    if (r.mode == 0) {
        p.theory = tr("В месте контакта проходит поровну зубьев обоих колёс. Если у выходного колеса зубьев "
                   "вдвое больше, оно делает вдвое меньше оборотов.");
        p.formula = tr("Обороты выхода = обороты входа × зубья А / зубья Б");
        p.analysis = tr("Вход подаёт ") + to_string(t.rpm) + " × " + to_string(t.a) + " = " +
                     to_string(t.rpm * t.a) + tr(" зубьев за минуту. Делим на ") + to_string(t.b) +
                     tr(" зубьев второго колеса и получаем около ") + rpmText(t.speed()) + ".";
        p.knobs.push_back({tr("Выход Б"), to_string(t.b) + tr(" зуб.")});
        if (count > 1)
            p.knobs.push_back({tr("Вход А"), to_string(t.a) + tr(" зуб.")});
    } else if (r.mode == 1) {
        p.theory = tr("Соседние колёса вращаются в разные стороны. Вставка меняет направление выхода на "
                   "обратное. Она передаёт столько же зубьев в минуту, сколько принимает.");
        p.formula = tr("Чётное число зацеплений сохраняет направление");
        p.analysis = tr("Зацеплений ") + to_string(1 + t.idlers) + tr(". Выход крутится ") + direction(t.turns) +
                     tr(" стрелки. Обороты зависят от крайних колёс. Получаем ") + to_string(t.rpm) + " × " +
                     to_string(t.a) + " / " + to_string(t.b) + " ≈ " + rpmText(t.speed()) + ".";
        p.knobs.push_back({tr("Вставки"), to_string(t.idlers)});
        if (count > 1)
            p.knobs.push_back({tr("Выход"), to_string(t.b) + tr(" зуб.")});
        if (r.lab)
            p.knobs.push_back({tr("Вход"), to_string(t.a) + tr(" зуб.")});
    } else if (r.mode == 2) {
        p.theory = tr("Ремень идёт без скольжения. За оборот большого шкива проходит больше ремня. Крест меняет "
                   "направление вращения, отношение скоростей задают диаметры.");
        p.formula = tr("Обороты выхода = обороты входа × D входа / D выхода");
        p.analysis = tr("Диаметры ") + to_string(t.a) + tr(" и ") + to_string(t.b) + tr(" мм. На выходе ") +
                     to_string(t.rpm) + " × " + to_string(t.a) + " / " + to_string(t.b) + " ≈ " +
                     rpmText(t.speed()) + tr(". При смене укладки ремня число оборотов сохраняется.");
        p.knobs.push_back({tr("Ремень"), t.crossed ? tr("Крестом") : tr("Прямой")});
        if (count > 1)
            p.knobs.push_back({tr("Выход"), to_string(t.b) + tr(" мм")});
        if (count > 2)
            p.knobs.push_back({tr("Вход"), to_string(t.a) + tr(" мм")});
    } else {
        p.theory = tr("Б и В закреплены на одном валу. Медленнее вращение — больше крутящий момент при той же "
                   "мощности. На входе 1 Н·м. Трение и потери не учитываем.");
        p.formula = tr("Обороты Г = обороты А × (А / Б) × (В / Г)");
        p.analysis = tr("На оси БВ ") + rpmText(t.middle()) + tr(". Выход даёт ") + to_string(t.rpm) + " × " +
                     to_string(t.a) + " / " + to_string(t.b) + " × " + to_string(t.c) + " / " +
                     to_string(t.d) + " ≈ " + rpmText(t.speed()) +
                     tr(". Момент растёт в обратной пропорции. На выходе ") + num(t.outputTorque(), 3) + tr(" Н·м.");
        p.readout = tr("Вход ") + to_string(t.rpm) + tr("   ·   ось БВ ") + num(t.middle()) + tr("   ·   выход ") +
                    rpmText(t.speed());
        p.knobs = {{tr("Б"), to_string(t.b) + tr(" зуб.")}, {pick("C","В","C"), to_string(t.c) + tr(" зуб.")}};
        if (count > 2)
            p.knobs.push_back({tr("Г"), to_string(t.d) + tr(" зуб.")});
        if (r.lab)
            p.knobs.push_back({tr("А"), to_string(t.a) + tr(" зуб.")});
    }
    if (r.lab)
        p.knobs.push_back({tr("Мотор"), rpmText(t.rpm)});
    if (r.lab)
        p.readout =
            tr("Выход ") + rpmText(t.speed()) + tr("   ·   Момент 1 Н·м  →  ") + num(t.outputTorque(), 3) + tr(" Н·м");
    if (t.idlers < t.minWheels)
        p.hint = tr("Поставь больше вставок, чтобы дотянуться до выхода.");
    else if (t.turns != t.sign)
        p.hint = r.mode == 1 ? tr("Измени число вставок на одну для смены направления.")
                             : tr("Смени укладку ремня для обратного вращения.");
    else if (t.middleMax && t.middle() > t.middleMax)
        p.hint = tr("Увеличь Б, чтобы замедлить средний вал.");
    else if (r.mode == 3)
        p.hint = tr("Раздели цель на обороты оси БВ. Подбери отношение В / Г.");
    else if (r.mode == 2)
        p.hint = tr("Меньше диаметр выхода — быстрее его вращение.");
    else
        p.hint = tr("Меньше зубьев на выходе — быстрее вращение.");
    return p;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &initial) {
    Lab probe = initial;
    std::vector<Key> keys;
    auto seek = [&](auto &self, int index) -> bool {
        if (index == controlCount(initial))
            return pass(probe);
        Lab saved = probe;
        int start = keys.size();
        while (probe.cursor != index) {
            key(probe, Right);
            keys.push_back(Right);
        }
        for (int value = 0; value < choices(initial, index); ++value) {
            if (self(self, index + 1))
                return true;
            key(probe, A);
            keys.push_back(A);
        }
        probe = saved;
        keys.resize(start);
        return false;
    };
    seek(seek, 0);
    return keys;
}
#endif
} // namespace pocket::lesson
