#pragma once
namespace pocket::lesson {
struct Tower {
    int water, tap, pressure, floor;
};
constexpr Tower towers[] = {{0, 0, 30, 0},  {0, 0, 60, 0},  {0, 0, 110, 0}, {0, 3, 50, 0}, {0, 6, 70, 0},
                            {15, 0, 80, 0}, {13, 0, 90, 0}, {0, 0, 40, 5},  {0, 0, 70, 9}, {0, 0, 90, 10}};
struct Mix {
    int leftArea, leftDepth, rightArea, mark, total;
};
constexpr Mix mixes[] = {{1, 2, 1, 3, 0},  {1, 9, 1, 7, 0},  {2, 2, 1, 4, 0}, {3, 8, 2, 6, 0},
                         {1, 2, 0, 6, 0},  {2, 7, 0, 4, 0},  {3, 1, 0, 5, 0}, {2, 8, 0, 6, 24},
                         {4, 7, 0, 4, 32}, {3, 10, 0, 6, 36}};
// Each resistance gives the pressure drop (kPa) per litre per minute.
struct Pipes {
    int resistance[4], target, maxOpen;
};
constexpr Pipes lines[] = {{{2, 3, 5, 6}, 15, 4},   {{3, 6, 15, 30}, 7, 4},  {{2, 3, 10, 15}, 18, 4},
                           {{10, 3, 2, 5}, 19, 4},  {{15, 6, 10, 3}, 24, 4}, {{3, 15, 30, 5}, 27, 4},
                           {{5, 3, 10, 30}, 52, 2}, {{2, 6, 10, 15}, 68, 2}, {{30, 6, 15, 3}, 48, 2},
                           {{3, 5, 6, 15}, 63, 3}};
struct Jack {
    int small, big, fixedStroke, force, lift;
};
constexpr Jack presses[] = {{4, 24, 12, 240, 2}, {6, 24, 12, 320, 3}, {8, 24, 12, 300, 4}, {4, 36, 0, 540, 2},
                            {8, 48, 0, 480, 3},  {10, 60, 0, 720, 4}, {0, 24, 0, 360, 5},  {0, 36, 0, 630, 4},
                            {0, 48, 0, 960, 3},  {0, 60, 0, 1440, 4}};
inline int controlCount(const Lab &r) {
    if (r.mode == 0)
        return r.lab || r.level >= 7 ? 2 : 1;
    if (r.mode == 1)
        return r.lab ? 4 : 1 + (r.level >= 4);
    if (r.mode == 2)
        return 4 + (r.lab || r.level >= 4);
    return r.lab ? 4 : 1 + (r.level >= 3) + (r.level >= 6);
}
inline int choices(const Lab &r, int i) {
    if (r.mode == 0)
        return i == 0 && (r.lab || !towers[r.level].water) ? 20 : 11;
    if (r.mode == 1)
        return i % 2 ? 4 : 11;
    if (r.mode == 2)
        return i == 4 ? 4 : 2;
    if (i < 2)
        return 12;
    return i == 2 ? 6 : 4;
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
    if (arrow(k))
        return selectScale(r, k, controlCount(r), choices(r, r.cursor));
    if (k != A && k != L1 && k != R1)
        return Event::None;
    auto &value = r.s[r.cursor];
    value = wrap(value + delta(k), choices(r, r.cursor));
    return Event::Turn;
}

struct Head {
    int surface, tap;
    int pressure() const { return 10 * std::max(0, surface - tap); }
};
inline Head head(const Lab &r) {
    auto f = towers[r.level];
    if (f.water && !r.lab)
        return {f.water, r.s[0]};
    return {1 + r.s[0], controlCount(r) > 1 ? r.s[1] : f.tap};
}
struct Tanks {
    int a, b, left, right;
    int total() const { return a * left + b * right; }
    double result() const { return double(total()) / (a + b); }
    double transfer() const { return a * (left - result()); }
};
inline Tanks tanks(const Lab &r) {
    auto f = mixes[r.level];
    return {r.lab ? 1 + r.s[3] : f.leftArea, controlCount(r) > 1 ? 1 + r.s[1] : f.rightArea,
            r.lab ? r.s[2] : f.leftDepth, r.s[0]};
}
inline int pressure(const Lab &r) {
    return 30 * (1 + r.s[4]);
}
inline int branch(const Lab &r, int i) {
    return r.s[i] * pressure(r) / lines[r.level].resistance[i];
}
inline int flow(const Lab &r) {
    int q = 0;
    for (int i = 0; i < 4; ++i)
        q += branch(r, i);
    return q;
}
inline int opened(const Lab &r) {
    return r.s[0] + r.s[1] + r.s[2] + r.s[3];
}
struct Press {
    int small, big, input, travel;
    double output() const { return double(input * big) / small; }
    double rise() const { return double(travel * small) / big; }
};
inline Press press(const Lab &r) {
    auto f = presses[r.level];
    int count = controlCount(r);
    return {count > 2 ? 2 * (1 + r.s[2]) : f.small, r.lab ? 24 + 12 * r.s[3] : f.big, 20 * (1 + r.s[0]),
            count > 1 ? 2 * (1 + r.s[1]) : f.fixedStroke};
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    if (r.mode == 0) {
        auto h = head(r);
        auto f = towers[r.level];
        return h.pressure() == f.pressure && h.tap >= f.floor;
    }
    if (r.mode == 1) {
        auto t = tanks(r);
        auto f = mixes[r.level];
        return t.total() == f.mark * (t.a + t.b) && (!f.total || t.total() == f.total);
    }
    if (r.mode == 2)
        return flow(r) == lines[r.level].target && opened(r) <= lines[r.level].maxOpen;
    auto p = press(r);
    auto f = presses[r.level];
    return p.big * p.input == p.small * f.force && p.small * p.travel == p.big * f.lift;
}
inline string instructions(int mode) {
    if (mode == 0)
        return tr("Меняй уровень воды в башне и высоту закрытого крана. За каждый метр ниже поверхности "
               "давление воды в кране возрастает на 10 кПа. Шкала начинается от земли.");
    if (mode == 1)
        return tr("Задай начальные уровни и площади дна. Кран между баками откроется сам. Дождись выравнивания "
               "уровней или смотри расчёт внизу. Один кубический дециметр равен литру.");
    if (mode == 2)
        return tr("Стрелками выбери вентиль или насос. Кнопка A открывает и закрывает ветвь или меняет напор. "
               "Число R показывает, сколько кПа нужно для потока 1 л/мин.");
    return tr("Малый поршень давит вниз, большой движется вверх. Установи силу и ход. Подбери площадь поршня "
           "там, где это доступно. Показан один рабочий ход в замедленном повторе.");
}
inline string meters(int n) {
    return to_string(n) + tr(" м");
}
inline string kPa(int n) {
    return to_string(n) + tr(" кПа");
}
inline string area(int n) {
    return to_string(n) + tr(" дм²");
}
inline string pistonArea(int n) {
    return to_string(n) + tr(" см²");
}
inline string flowText(int n) {
    return to_string(n) + tr(" л/мин");
}
inline Report report(const Lab &r) {
    Report p;
    p.controls = scaleHelp(choices(r, r.cursor));
    auto add = [&](const string &name, const string &value) { p.knobs.push_back({name, value}); };
    if (r.mode == 0) {
        auto f = towers[r.level];
        auto h = head(r);
        p.goal = tr("Установи давление у крана ") + kPa(f.pressure);
        if (f.floor)
            p.goal += tr(" · кран ≥ ") + meters(f.floor);
        p.readout = tr("Уровень ") + meters(h.surface) + tr("   ·   кран ") + meters(h.tap) + tr("   ·   давление ") +
                    kPa(h.pressure());
        p.theory = tr("В открытом баке поверхность воды под атмосферным давлением. У закрытого крана манометр "
                   "показывает добавку от столба воды. Вес литра воды принимаем за 10 Н.");
        p.formula = tr("Давление сверх атмосферного = 10 кПа × глубина в м");
        int depth = std::max(0, h.surface - h.tap);
        p.analysis = tr("Перепад высот ") + to_string(h.surface) + " − " + to_string(h.tap) + " = " +
                     meters(h.surface - h.tap) + ". ";
        if (h.surface < h.tap)
            p.analysis += tr("Кран выше поверхности воды. Вода до него не доходит, манометр в опорожнённой "
                          "трубе показывает 0 кПа.");
        else
            p.analysis += tr("У крана получаем ") + to_string(depth) + " × 10 = " + kPa(h.pressure()) +
                          tr(". Форма бака и изгиб трубы на результат не влияют.");
        p.hint = h.tap < f.floor ? tr("Подними кран до нужной высоты и настрой башню.")
                                 : tr("Раздели нужное давление на 10 и найди перепад высот.");
        if (r.lab || !f.water)
            add(tr("Уровень воды"), meters(h.surface));
        if (r.lab || f.water || r.level >= 7)
            add(tr("Высота крана"), meters(h.tap));
    } else if (r.mode == 1) {
        auto f = mixes[r.level];
        auto t = tanks(r);
        p.goal = tr("После открытия крана получи уровень ") + to_string(f.mark) + tr(" дм");
        if (f.total)
            p.goal += tr(" · всего ") + to_string(f.total) + tr(" л");
        p.readout = tr("Всего ") + to_string(t.total()) + tr(" л   ·   общий уровень ") + num(t.result()) + tr(" дм");
        p.theory = tr("Вода течёт из бака с более высоким уровнем, пока поверхности не сравняются. Оба бака "
                   "открыты. Учитываем всю воду в баках, объём трубки считаем малым.");
        p.formula = tr("Общий уровень = весь объём / сумма площадей дна");
        p.analysis = tr("Бак А содержит ") + to_string(t.a) + " × " + to_string(t.left) + " = " +
                     to_string(t.a * t.left) + tr(" л. В баке Б ") + to_string(t.b) + " × " + to_string(t.right) +
                     " = " + to_string(t.b * t.right) + tr(" л. Общий уровень ") + to_string(t.total()) + " / (" +
                     to_string(t.a) + " + " + to_string(t.b) + ") ≈ " + num(t.result()) + tr(" дм. Перетечёт ") +
                     num(std::abs(t.transfer())) + tr(" л.");
        p.hint = f.total ? tr("Раздели нужный объём на уровень. Это сумма площадей.")
                         : tr("Нужный объём равен уровню, умноженному на сумму площадей.");
        add(tr("Уровень Б"), to_string(t.right) + tr(" дм"));
        if (controlCount(r) > 1)
            add(tr("Дно Б"), area(t.b));
        if (r.lab) {
            add(tr("Уровень А"), to_string(t.left) + tr(" дм"));
            add(tr("Дно А"), area(t.a));
        }
    } else if (r.mode == 2) {
        auto f = lines[r.level];
        p.goal = tr("Подай ровно ") + flowText(f.target);
        if (f.maxOpen < 4)
            p.goal += tr(" · открыто ветвей ≤ ") + to_string(f.maxOpen);
        p.readout = tr("Насос ") + kPa(pressure(r)) + tr("   ·   открыто ") + to_string(opened(r)) + tr("   ·   поток ") +
                    flowText(flow(r));
        p.theory = tr("В каждой открытой ветви один перепад давления. В этой модели расход растёт прямо с "
                   "давлением. Насос держит его постоянным при любом наборе открытых ветвей.");
        p.formula = tr("Расход ветви = перепад давления / сопротивление R");
        int i = r.cursor % 4;
        p.analysis = tr("Для открытой ветви с R = ") + to_string(f.resistance[i]) + tr(" получим ") +
                     to_string(pressure(r)) + " / " + to_string(f.resistance[i]) + " = " +
                     flowText(pressure(r) / f.resistance[i]) + tr(". Сумма четырёх расходов сейчас ") +
                     to_string(branch(r, 0)) + " + " + to_string(branch(r, 1)) + " + " +
                     to_string(branch(r, 2)) + " + " + to_string(branch(r, 3)) + " = " + flowText(flow(r)) +
                     ".";
        if (opened(r) > f.maxOpen)
            p.hint = tr("Закрой лишние ветви и подбери давление насоса.");
        else if (flow(r) < f.target)
            p.hint = tr("Больше воды проходит через ветвь с меньшим R.");
        else
            p.hint = tr("Закрой часть ветвей. Сложи расходы оставшихся.");
        p.action = r.cursor == 4 ? tr("Настроить") : r.s[r.cursor] ? tr("Закрыть") : tr("Открыть");
        p.controls = tr("↑↓ выбор    A и R1 изменить    L1 назад");
    } else {
        auto f = presses[r.level];
        auto q = press(r);
        p.goal = tr("На выходе нужны ") + to_string(f.force) + tr(" Н и ход ") + to_string(f.lift) + tr(" см");
        p.readout = tr("Давление ") + num(10. * q.input / q.small) + tr(" кПа   ·   выход ") + num(q.output()) +
                    tr(" Н   ·   ход ") + num(q.rise()) + tr(" см");
        p.theory = tr("Давление передаётся через жидкость к большому поршню. Его площадь даёт выигрыш в силе. "
                   "Потери и вес поршней опускаем. Вытесненные объёмы одинаковы.");
        p.formula = tr("Сила / площадь одинакова · ход × площадь постоянен");
        p.analysis = tr("Отношение площадей ") + to_string(q.big) + " / " + to_string(q.small) + " = " +
                     num(double(q.big) / q.small) + tr(". Сила ") + to_string(q.input) + " × " +
                     to_string(q.big) + " / " + to_string(q.small) + " = " + num(q.output()) + tr(" Н. Ход ") +
                     to_string(q.travel) + " × " + to_string(q.small) + " / " + to_string(q.big) + " = " +
                     num(q.rise()) + tr(" см. Сжатием жидкости пренебрегаем.");
        p.hint = q.output() != f.force ? tr("Раздели нужную силу на отношение площадей.")
                                       : tr("Умножь нужный подъём на отношение площадей поршней.");
        add(tr("Сила вниз"), to_string(q.input) + tr(" Н"));
        if (controlCount(r) > 1)
            add(tr("Ход вниз"), to_string(q.travel) + tr(" см"));
        if (controlCount(r) > 2)
            add(tr("Малый"), pistonArea(q.small));
        if (r.lab)
            add(tr("Большой"), pistonArea(q.big));
    }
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
