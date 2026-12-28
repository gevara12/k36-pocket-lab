#pragma once
namespace pocket::lesson {
struct Scale {
    int cargo, small, large, stock;
};
constexpr Scale scales[] = {{2, 1, 0, 0},  {5, 1, 0, 0},  {6, 2, 0, 0},  {15, 3, 0, 0}, {7, 1, 5, 2},
                            {11, 2, 5, 4}, {17, 3, 5, 4}, {23, 3, 7, 4}, {38, 4, 7, 6}, {43, 5, 9, 4}};
struct Beam {
    int ballast, cargo, span;
};
constexpr Beam beams[] = {{6, 3, 0}, {2, 4, 0},  {4, 6, 0},  {8, 2, 0}, {5, 3, 0},
                          {6, 4, 5}, {9, 6, 10}, {12, 9, 7}, {5, 4, 9}, {7, 5, 12}};
struct Lift {
    int kg, height, maxPull, stock;
};
constexpr Lift lifts[] = {{10, 2, 100, 2},  {12, 3, 60, 6},  {16, 2, 40, 8},   {24, 3, 120, 9},
                          {30, 2, 80, 10},  {45, 3, 80, 20}, {33, 4, 100, 18}, {48, 4, 90, 24},
                          {54, 5, 140, 22}, {72, 3, 140, 20}};
struct Order {
    int kg, height, coins;
};
constexpr Order orders[] = {{20, 3, 24},  {40, 2, 26},  {60, 4, 35},  {80, 3, 36},  {90, 5, 41},
                            {120, 3, 44}, {100, 4, 41}, {150, 2, 49}, {180, 3, 54}, {110, 4, 44}};
constexpr int strands[] = {1, 2, 4, 6};

inline int controlCount(const Lab &r) {
    if (r.mode == 0)
        return r.lab ? 3 : 1 + (r.level >= 4);
    if (r.mode == 1)
        return r.lab ? 4 : 1 + (r.level >= 2);
    if (r.mode == 2)
        return r.lab ? 3 : 1 + (r.level >= 3);
    return r.lab ? 4 : 3;
}
inline int choices(const Lab &r, int index) {
    if (r.mode == 0) {
        if (index == 0)
            return 10;
        return index == 1 ? 7 : 50;
    }
    if (r.mode == 1)
        return index < 2 ? 8 : 12;
    if (index == 0)
        return 24;
    if (index == 1)
        return 4;
    if (r.mode == 2)
        return 100;
    return index == 2 ? 6 : 20;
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
    if (r.mode == 0 && r.lab)
        r.s[2] = scales[r.level].cargo - 1;
    if (r.mode == 1) {
        r.s[0] = 1;
        if (controlCount(r) > 1)
            r.s[1] = 1;
        if (r.lab) {
            r.s[2] = beams[r.level].ballast - 1;
            r.s[3] = beams[r.level].cargo - 1;
        }
    }
    if (r.mode >= 2 && r.lab)
        r.s[controlCount(r) - 1] = r.mode == 2 ? lifts[r.level].kg - 1 : orders[r.level].kg / 10 - 1;
}
inline Event key(Lab &r, Key k) {
    if (arrow(k))
        return selectScale(r, k, controlCount(r), choices(r, r.cursor));
    if (k != A && k != L1 && k != R1)
        return Event::None;
    auto &value = r.s[r.cursor];
    value = wrap(value + delta(k), choices(r, r.cursor));
    return Event::Turn;
}
struct Balance {
    int left, right, a, b;
    int difference() const { return left * a - right * b; }
};
inline Scale weights(const Lab &r) {
    return r.lab ? Scale{1 + r.s[2], 1, 5, 0} : scales[r.level];
}
inline Balance balance(const Lab &r) {
    if (r.mode == 0) {
        auto w = weights(r);
        return {r.s[0] * w.small + r.s[1] * w.large, w.cargo, 1, 1};
    }
    auto b = beams[r.level];
    return {r.lab ? 1 + r.s[2] : b.ballast, r.lab ? 1 + r.s[3] : b.cargo, 1 + r.s[0],
            controlCount(r) > 1 ? 1 + r.s[1] : 2};
}
struct Hoist {
    int mass, target, n, cable, torque, limit, stock;
    int price() const { return 4 * n + torque; }
    int weight() const { return 10 * mass; }
    double pull() const { return double(weight()) / n; }
    int capacity() const { return torque ? 10 * torque : limit; }
    bool strong() const { return weight() <= capacity() * n; }
    double height() const { return double(cable) / n; }
};
inline Hoist hoist(const Lab &r) {
    auto l = lifts[r.level];
    auto o = orders[r.level];
    int n = r.mode == 2 && !r.lab && r.level < 3 ? strands[r.level] : strands[r.s[1]];
    if (r.mode == 2)
        return {r.lab ? (1 + r.s[2]) : l.kg, l.height, n, 1 + r.s[0], 0, l.maxPull, l.stock};
    return {r.lab ? 10 * (1 + r.s[3]) : o.kg, o.height, n, 1 + r.s[0], 5 * (1 + r.s[2]), o.coins, 24};
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    if (r.mode < 2) {
        auto b = balance(r);
        int span = beams[r.level].span;
        if (r.mode == 1 && span && b.a + b.b != span)
            return false;
        if (r.mode == 0 && r.s[1] > weights(r).stock)
            return false;
        return b.difference() == 0;
    }
    auto h = hoist(r);
    return h.strong() && h.cable == h.target * h.n && h.cable <= h.stock &&
           (r.mode == 2 || h.price() <= h.limit);
}
inline string instructions(int mode) {
    if (mode == 0)
        return tr("Установи гири слева. Смотри, куда тянет балку. Если она наклонилась вправо, слева не хватает "
               "массы. Учитывай запас крупных гирь.");
    if (mode == 1)
        return tr("Передвигай грузы по делениям. Плечо измеряй от оси башни. Размах равен расстоянию между "
               "подвесами. Совмести равновесие с нужным размахом.");
    if (mode == 2)
        return tr("Укажи, сколько троса выбрать. Если тяги мало, добавь несущие ветви. Каждая должна "
               "укоротиться на высоту подъёма. Сверь длину с запасом.");
    return tr("Выбери тягу лебёдки и число ветвей. Мотор стоит по монете за каждый Н·м крутящего момента, "
           "каждая ветвь по 4 монеты. Отмерь трос для подъёма.");
}
inline Report report(const Lab &r) {
    Report p;
    p.controls = scaleHelp(choices(r, r.cursor));
    if (r.mode == 0) {
        auto w = weights(r);
        auto b = balance(r);
        p.goal = tr("Уравновесь ящик массой ") + to_string(w.cargo) + tr(" кг");
        if (w.large && !r.lab)
            p.goal += tr(" · крупных гирь ≤ ") + to_string(w.stock);
        p.readout = tr("Слева ") + to_string(b.left) + tr(" кг   ·   справа ") + to_string(b.right) + tr(" кг");
        if (!r.lab && r.s[1] > w.stock)
            p.hint = tr("Крупных гирь мало на складе. Замени часть мелкими.");
        else if (b.difference() > 0)
            p.hint = tr("Левая чаша ниже. Сними часть гирь.");
        else
            p.hint = tr("Раздели недостающую массу на массу одной гири.");
        p.theory = tr("Обе чаши висят на одном расстоянии от оси. Чтобы балка легла ровно, на чашах нужны "
                   "равные массы. Сами чаши одинаковы.");
        p.formula = tr("Масса гирь = масса ящика");
        p.analysis = tr("Слева ") + to_string(r.s[0]) + " × " + to_string(w.small);
        if (w.large)
            p.analysis += " + " + to_string(r.s[1]) + " × " + to_string(w.large);
        p.analysis += " = " + to_string(b.left) + tr(" кг. ");
        if (b.difference() == 0)
            p.analysis += tr("Обе стороны уравновешены. При равных плечах достаточно сравнить массы на чашах.");
        else
            p.analysis += tr("Разница ") + to_string(std::abs(b.difference())) +
                          tr(" кг. Более тяжёлая чаша тянет свою сторону балки вниз до самого упора.");
        p.knobs.push_back({tr("Гири по ") + to_string(w.small) + tr(" кг"), to_string(r.s[0]) + tr(" шт.")});
        if (w.large)
            p.knobs.push_back({tr("Гири по ") + to_string(w.large) + tr(" кг"), to_string(r.s[1]) + tr(" шт.")});
        if (r.lab)
            p.knobs.push_back({tr("Ящик"), to_string(b.right) + tr(" кг")});
        return p;
    }
    if (r.mode == 1) {
        auto b = balance(r);
        int span = beams[r.level].span;
        p.goal = tr("Уравновесь стрелу крана");
        if (span)
            p.goal += tr(" · размах ") + to_string(span) + tr(" м");
        p.readout = tr("Моменты ") + to_string(10 * b.left * b.a) + tr(" и ") + to_string(10 * b.right * b.b) +
                    tr(" Н·м   ·   размах ") + to_string(b.a + b.b) + tr(" м");
        if (span && b.a + b.b != span)
            p.hint = tr("Сумма плеч должна равняться размаху. Сдвинь подвесы.");
        else
            p.hint = tr("Более тяжёлый груз придвинь ближе к оси башни.");
        p.theory = tr("Плечо показывает, как далеко груз висит от оси на ровной стреле. Чтобы уравновесить "
                   "лёгким грузом тяжёлый, увеличь плечо лёгкого.");
        p.formula = tr("Момент при горизонтальной стреле = вес × плечо");
        p.analysis = tr("Слева ") + to_string(10 * b.left) + " × " + to_string(b.a) + " = " +
                     to_string(10 * b.left * b.a) + tr(" Н·м. Справа ") + to_string(10 * b.right) + " × " +
                     to_string(b.b) + " = " + to_string(10 * b.right * b.b) +
                     tr(" Н·м. Принимаем вес груза в 1 кг за 10 Н. Стрелу считаем невесомой.");
        p.knobs.push_back({tr("Плечо слева"), to_string(b.a) + tr(" м")});
        if (controlCount(r) > 1)
            p.knobs.push_back({tr("Плечо справа"), to_string(b.b) + tr(" м")});
        if (r.lab) {
            p.knobs.push_back({tr("Противовес"), to_string(b.left) + tr(" кг")});
            p.knobs.push_back({tr("Ящик"), to_string(b.right) + tr(" кг")});
        }
        return p;
    }
    auto h = hoist(r);
    p.goal = tr("Подними ") + to_string(h.mass) + tr(" кг на ") + to_string(h.target) + tr(" м");
    p.readout = tr("Высота ") + num(h.strong() ? h.height() : 0.) + tr(" м   ·   нужно ") + num(h.pull()) + tr(" Н");
    p.knobs.push_back({tr("Выбрать трос"), to_string(h.cable) + tr(" м")});
    if (controlCount(r) > 1)
        p.knobs.push_back({tr("Ветви"), to_string(h.n)});
    if (r.mode == 2) {
        p.goal += tr(" · запас ") + to_string(h.stock) + tr(" м");
        p.readout += tr("   ·   тяга до ") + to_string(h.limit) + tr(" Н");
        p.theory = tr("Каждая опорная ветвь троса несёт одинаковую долю веса. Вчетверо меньше сила тяги — "
                   "вчетверо длиннее путь конца троса. Трения нет.");
        p.formula = tr("Тяга = вес / число ветвей · путь = высота × ветви");
        p.analysis = tr("Считаем вес груза в 1 кг равным 10 Н. Нужна тяга ") + to_string(h.weight()) + " / " +
                     to_string(h.n) + " ≈ " + num(h.pull()) + tr(" Н. Без трения для подъёма на ") +
                     to_string(h.target) + tr(" м выбери ") + to_string(h.target) + " × " + to_string(h.n) +
                     tr(" м троса.");
    } else {
        p.goal += tr(" · бюджет ") + to_string(h.limit) + tr(" монет");
        p.readout += tr("   ·   цена ") + to_string(h.price()) + tr(" монет");
        p.knobs.push_back({tr("Момент"), to_string(h.torque) + tr(" Н·м")});
        p.theory = tr("Барабан радиусом 0,1 м даёт 10 Н тяги на каждый Н·м момента. Больше ветвей позволяет "
                   "взять слабый мотор. За каждую ветвь платим 4 монеты.");
        p.formula = tr("Вес ≤ момент / радиус × число ветвей");
        p.analysis = tr("Без трения лебёдка поднимет груз весом до ") + to_string(h.capacity()) + " × " +
                     to_string(h.n) + " = " + to_string(h.capacity() * h.n) +
                     tr(" Н. Масса 1 кг даёт 10 Н. Цена ") + to_string(h.torque) + " + 4 × " + to_string(h.n) +
                     " = " + to_string(h.price()) + tr(" монет.");
    }
    if (r.lab)
        p.knobs.push_back({tr("Груз"), to_string(h.mass) + tr(" кг")});
    if (!h.strong())
        p.hint = r.mode == 2 ? tr("Увеличь число ветвей, чтобы хватило тяги.")
                             : tr("Усиль мотор или добавь ветви для подъёма.");
    else if (h.target * h.n > h.stock)
        p.hint = tr("Сократи число ветвей, чтобы хватило троса на подъём.");
    else if (r.mode == 3 && h.price() > h.limit)
        p.hint = tr("Сравни цену мотора и ветвей. Ищи дешёвую пару.");
    else
        p.hint = tr("Умножь высоту подъёма на число несущих ветвей.");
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
