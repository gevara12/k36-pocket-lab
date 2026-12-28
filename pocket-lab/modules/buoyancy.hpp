#pragma once
namespace pocket::lesson {
struct Raft {
    int load, volume, empty, reserve;
};
constexpr Raft rafts[] = {{90, 100, 20, 0},  {170, 100, 20, 0}, {280, 100, 20, 0}, {390, 100, 20, 0},
                          {180, 80, 20, 15}, {240, 70, 10, 20}, {330, 90, 20, 70}, {410, 110, 20, 45},
                          {355, 85, 15, 75}, {550, 105, 25, 75}};
struct Dock {
    int water, area, hull, target;
};
// Density in kg/m³ and deck area in m². The hull has vertical sides one metre tall.
constexpr int waters[] = {1000, 1040, 1120, 1200};
constexpr Dock docks[] = {{0, 1, 200, 30},  {0, 1, 250, 50}, {0, 2, 300, 35}, {0, 3, 550, 30},
                          {1, 2, 332, 40},  {2, 1, 222, 60}, {3, 2, 320, 30}, {-1, 2, 471, 40},
                          {-1, 3, 655, 30}, {-1, 2, 695, 50}};
struct Dive {
    int volume, dry, water;
};
constexpr Dive subs[] = {{500, 400, 0}, {600, 375, 0}, {550, 200, 0}, {800, 375, 0}, {500, 420, 3},
                         {750, 450, 3}, {700, 125, 0}, {600, 90, 3},  {750, 100, 0}, {700, 160, 3}};
struct Salvage {
    int mass, volume, fixedSize, minimum;
};
constexpr Salvage rescues[] = {{210, 100, 80, 0}, {300, 180, 60, 0}, {350, 100, 100, 0}, {450, 150, 0, 0},
                               {540, 170, 0, 0},  {390, 140, 0, 0},  {470, 180, 0, 120}, {530, 150, 0, 240},
                               {560, 90, 0, 300}, {625, 180, 0, 410}};
// The last four rafts have two rows of floats with centrelines 8 m apart.
// In this ideal model each cargo box is a point load on a massless deck.
inline bool twin(const Lab &r) {
    return r.mode == 0 && r.level >= 6;
}
inline int construction(const Lab &r) {
    return r.lab ? r.s[twin(r) ? 3 : 2] : 0;
}
inline string material(const Lab &r) {
    return array<string, 4>{tr("Стандарт"), tr("Пластик"), tr("Сталь"), tr("Брус")}[construction(r)];
}
inline Raft raft(const Lab &r) {
    Raft p = rafts[r.level];
    if (construction(r)) {
        p.volume = 100;
        p.empty = array<int, 4>{0, 12, 27, 60}[construction(r)];
    }
    return p;
}
struct Trim {
    int leftMass, rightMass, leftArm, rightArm;
    explicit Trim(const Lab &r) {
        leftMass = array<int, 4>{110, 246, 71, 220}[r.level - 6];
        rightMass = raft(r).load - leftMass;
        leftArm = r.s[1] + 1;
        rightArm = r.s[2] + 1;
    }
    int moment() const { return leftMass * leftArm - rightMass * rightArm; }
    double supported(int total, int side) const { return total * .5 - side * moment() / 8.; }
};
inline int controlCount(const Lab &r) {
    if (twin(r))
        return r.lab ? 4 : 3;
    if (r.lab)
        return r.mode == 3 ? 4 : 3;
    if (r.mode == 0)
        return 1;
    if (r.mode == 1)
        return 1 + (r.level >= 7);
    if (r.mode == 2)
        return 1 + (r.level >= 6);
    return 1 + (r.level >= 3) + (r.level >= 6);
}
inline int choices(const Lab &r, int i) {
    if (twin(r))
        return 4;
    if (r.mode == 0)
        return i == 0 ? 8 : i == 1 ? 18 : 4;
    if (r.mode == 1)
        return i == 0 ? 21 : 4;
    if (r.mode == 2)
        return i == 0 ? 21 : i == 1 ? 11 : 4;
    if (i == 0)
        return 8;
    if (i == 1)
        return 6;
    return i == 2 ? 25 : 11;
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

struct Vessel {
    int density, mass, volume;
    int limit() const { return density * volume / 1000; }
    int spare() const { return limit() - mass; }
    double litres() const { return std::min(double(volume), 1000. * mass / density); }
    double draft() const { return 100. * litres() / volume; }
    int netForce() const { return spare() * 10; }
};
inline int pontoons(const Lab &r) {
    return (twin(r) ? 2 : 1) * (1 + r.s[0]);
}
inline int cargo(const Lab &r) {
    if (twin(r))
        return raft(r).load;
    if (r.mode == 0)
        return r.lab ? 50 * (1 + r.s[1]) : rafts[r.level].load;
    if (r.mode == 1)
        return 25 * r.s[0];
    if (r.mode == 2)
        return 25 * r.s[1];
    return 20 * r.s[2];
}
inline int canSize(const Lab &r) {
    return controlCount(r) > 1 ? 20 * (1 + r.s[1]) : rescues[r.level].fixedSize;
}
inline Vessel vessel(const Lab &r) {
    if (r.mode == 0) {
        auto p = raft(r);
        int n = pontoons(r);
        return {1000, cargo(r) + n * p.empty, n * p.volume};
    }
    if (r.mode == 1) {
        auto p = docks[r.level];
        int area = r.lab ? 1 + r.s[2] : p.area;
        int water = controlCount(r) > 1 ? r.s[1] : p.water;
        return {waters[water], p.hull + cargo(r), 1000 * area};
    }
    if (r.mode == 2) {
        auto p = subs[r.level];
        int density = r.lab ? waters[r.s[2]] : waters[p.water];
        int waterMass = density * 25 * r.s[0] / 1000;
        return {density, p.dry + waterMass + cargo(r), p.volume};
    }
    auto p = rescues[r.level];
    int weight = r.lab ? 300 + 50 * r.s[3] : p.mass;
    return {1000, weight + cargo(r) + 10 * pontoons(r), p.volume + pontoons(r) * canSize(r)};
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    auto u = vessel(r);
    if (r.mode == 0) {
        auto p = raft(r);
        if (twin(r) && Trim(r).moment() != 0)
            return false;
        int useful = (p.volume - p.empty) * (twin(r) ? 2 : 1);
        return u.spare() >= p.reserve && u.spare() - useful < p.reserve;
    }
    if (r.mode == 1)
        return 100 * u.mass == docks[r.level].target * u.limit();
    if (r.mode == 2)
        return u.spare() == 0;
    return cargo(r) >= rescues[r.level].minimum && u.netForce() >= 100 && u.netForce() <= 300;
}
inline string instructions(int mode) {
    if (mode == 0)
        return tr("Собери плот с минимумом понтонов. 1 л вытесненной воды держит 1 кг. С задачи 7 добавляй "
               "понтоны парами. Уравняй слева и справа массу груза, умноженную на плечо.");
    if (mode == 1)
        return tr("Осадка равна глубине дна баржи от поверхности воды. Меняй груз и плотность воды. Если баржа "
               "уходит под воду, сними часть груза.");
    if (mode == 2)
        return tr("Подлодка целиком под водой. Наполняй цистерну местной водой или добавляй гири. Добейся "
               "равенства массы подлодки и массы вытесненной воды.");
    return tr("Сундук и жёсткие поплавки под водой. Подбери число поплавков и объём одного. В последних задачах "
           "положи в сундук хотя бы указанный груз.");
}
inline string kg(int n) {
    return to_string(n) + tr(" кг");
}
inline string litres(int n) {
    return to_string(n) + tr(" л");
}
inline string force(int n) {
    return to_string(n) + tr(" Н");
}
inline string densityText(int d) {
    return num(d / 1000., 3) + tr(" кг/л");
}
inline Report report(const Lab &r) {
    auto u = vessel(r);
    Report p;
    p.controls = scaleHelp(choices(r, r.cursor));
    if (r.mode == 0) {
        auto f = raft(r);
        p.goal = tr("Вези ") + kg(cargo(r)) + tr(" на минимуме понтонов");
        if (f.reserve)
            p.goal += tr(" · запас ≥ ") + kg(f.reserve);
        p.readout =
            tr("Масса ") + kg(u.mass) + tr("   ·   предел ") + kg(u.limit()) + tr("   ·   запас ") + kg(u.spare());
        p.hint = u.spare() < f.reserve ? tr("Добавь понтон. Часть его объёма держит сам понтон.")
                                       : tr("Лишние понтоны оставь на берегу. Проверь запас.");
        p.theory = tr("Чем тяжелее плот, тем глубже он садится. Каждый литр пресной воды, который он может "
                   "вытеснить, держит 1 кг. Часть этой массы занимает сам понтон.");
        p.formula = tr("Запас = масса воды во всём объёме − масса плота");
        p.analysis = tr("Один понтон вытеснит до ") + num(f.volume * u.density / 1000.) +
                     tr(" кг воды. Вычтем его массу ") + kg(f.empty) + tr(". Для груза останется ") +
                     num(u.density * f.volume / 1000. - f.empty) + tr(" кг на понтон. Сейчас запас ") +
                     kg(u.spare()) + ".";
        p.knobs.push_back({tr("Понтоны"), to_string(pontoons(r)) + tr(" шт.")});
        if (twin(r)) {
            Trim t(r);
            int lm = t.leftMass * t.leftArm, rm = t.rightMass * t.rightArm;
            p.goal = tr("Ровный плот · минимум пар · запас ≥ ") + kg(f.reserve);
            p.knobs = {{tr("Пары"), to_string(pontoons(r) / 2)},
                       {tr("Плечо слева"), to_string(t.leftArm) + tr(" м")},
                       {tr("Плечо справа"), to_string(t.rightArm) + tr(" м")}};
            p.readout = tr("Слева ") + to_string(lm) + tr(" кг·м  ·  справа ") + to_string(rm) + tr(" кг·м  ·  запас ") +
                        kg(u.spare());
            if (t.moment())
                p.hint = tr("Тяжёлый ящик сдвинь к центру, лёгкий дальше от него.");
            p.theory = tr("Понтонов поровну с двух сторон. Для ровной палубы моменты должны совпадать. "
                       "Ускорение тяжести одинаково, поэтому достаточно сравнить массу, умноженную на плечо.");
            p.formula = to_string(t.leftMass) + " × " + to_string(t.leftArm) +
                        (lm > rm   ? "  >  "
                         : lm < rm ? "  <  "
                                   : "  =  ") +
                        to_string(t.rightMass) + " × " + to_string(t.rightArm);
            p.analysis = tr("Одна пара после вычета своей массы держит ") + kg(2 * (f.volume - f.empty)) +
                         tr(". Груз весит ") + kg(cargo(r)) +
                         tr(". Наклон показан условно. Массу палубы и волны не учитываем.");
        } else if (r.lab)
            p.knobs.push_back({tr("Груз"), kg(cargo(r))});
        if (r.lab) {
            p.knobs.push_back({tr("Понтон"), material(r)});
            p.hint = tr("Сравни пустые понтоны одинакового объёма. Пластик и сталь здесь полые, брус сплошной.");
        }
    } else if (r.mode == 1) {
        auto f = docks[r.level];
        p.goal = tr("Доведи осадку баржи до ") + to_string(f.target) + tr(" см");
        p.readout = tr("Масса ") + kg(u.mass) + tr("   ·   вода ") + densityText(u.density) + "   ·   ";
        p.readout += u.spare() < 0 ? tr("Баржа тонет") : tr("осадка ") + num(u.draft()) + tr(" см");
        p.hint = tr("Умножь площадь в м² на осадку в см. Это десятки литров.");
        p.theory = tr("Баржа с вертикальными бортами вытесняет воду по мере погружения. На плаву масса этой "
                   "воды равна массе баржи с грузом. В плотной воде осадка меньше.");
        p.formula = tr("Осадка = масса / (плотность воды × площадь дна)");
        p.analysis = tr("На каждый сантиметр осадки уходит ") + to_string(u.volume / 100) + tr(" л объёма. Это ") +
                     num(u.limit() / 100.) + tr(" кг воды. ") + kg(u.mass) + tr(" дают расчётную осадку ") +
                     num(100. * u.mass / u.limit()) + tr(" см при высоте борта 100 см.");
        p.knobs.push_back({tr("Груз"), kg(cargo(r))});
        if (controlCount(r) > 1)
            p.knobs.push_back({tr("Вода"), densityText(u.density)});
        if (r.lab)
            p.knobs.push_back({tr("Дно"), to_string(u.volume / 1000) + tr(" м²")});
    } else if (r.mode == 2) {
        auto f = subs[r.level];
        p.goal = tr("Удержи подлодку в толще воды без мотора");
        p.readout = tr("Масса ") + kg(u.mass) + tr("   ·   вытеснено ") + kg(u.limit()) + "   ·   ";
        p.readout += u.spare() > 0 ? tr("Вверх") : u.spare() < 0 ? tr("Вниз") : tr("Равновесие");
        p.hint =
            u.spare() < 0 ? tr("Масса слишком велика. Убавь балласт.") : tr("Добери недостающую массу балластом.");
        p.theory = tr("Под водой лодка вытесняет весь объём корпуса. Вода в цистерне добавляет массу при том же "
                   "внешнем объёме. Равенство сил позволяет зависнуть в покое.");
        p.formula = tr("Для равновесия масса лодки = плотность × объём");
        p.analysis = tr("Масса воды в цистерне ") + to_string(25 * r.s[0]) + " × " + num(u.density / 1000.) +
                     " = " + kg(25 * r.s[0] * u.density / 1000) + tr(". Вместе с корпусом ") + kg(f.dry) +
                     tr(" и гирями ") + kg(cargo(r)) + tr(" получаем ") + kg(u.mass) + tr(". Вытеснено воды на ") +
                     kg(u.limit()) + ".";
        p.knobs.push_back({tr("В цистерне"), litres(25 * r.s[0])});
        if (controlCount(r) > 1)
            p.knobs.push_back({tr("Гири"), kg(cargo(r))});
    } else {
        auto f = rescues[r.level];
        p.goal = tr("Подъём сундука · итоговая сила вверх 100–300 Н");
        if (f.minimum)
            p.goal = tr("Сила вверх 100–300 Н · груз ≥ ") + kg(f.minimum);
        p.readout = tr("Вытеснено ") + kg(u.limit()) + tr("   ·   масса ") + kg(u.mass) + tr("   ·   итог ") +
                    force(std::abs(u.netForce())) +
                    (u.spare() > 0   ? " ↑"
                     : u.spare() < 0 ? " ↓"
                                     : "");
        if (cargo(r) < f.minimum)
            p.hint = tr("Загрузи в сундук нужную массу и подбери поплавки.");
        else if (u.netForce() < 100)
            p.hint = tr("Добавь поплавки или увеличь объём каждого.");
        else
            p.hint = tr("Уменьши объём поплавков, чтобы ослабить рывок.");
        p.theory = tr("Поднимаем затонувший сундук жёсткими поплавками в пресной воде. Груз кладём внутрь. "
                   "Каждый литр вытесняет 1 кг воды, а сам поплавок весит 10 кг.");
        p.formula = tr("Сила вверх = (масса воды − общая масса) × 10 Н/кг");
        p.analysis = tr("Под водой вытесняем ") + to_string(f.volume) + " + " + to_string(pontoons(r)) + " × " +
                     to_string(canSize(r)) + " = " + litres(u.volume) + tr(". При 10 Н на килограмм итог (") +
                     to_string(u.limit()) + " − " + to_string(u.mass) + ") × 10 = " + force(u.netForce()) +
                     tr(". Минус означает движение вниз из покоя.");
        p.knobs.push_back({tr("Поплавки"), to_string(pontoons(r)) + tr(" шт.")});
        if (controlCount(r) > 1)
            p.knobs.push_back({tr("Объём одного"), litres(canSize(r))});
        if (controlCount(r) > 2)
            p.knobs.push_back({tr("В сундук"), kg(cargo(r))});
        if (r.lab)
            p.knobs.push_back({tr("Сундук"), kg(u.mass - cargo(r) - 10 * pontoons(r))});
    }
    if (r.lab && r.mode == 2)
        p.knobs.push_back({tr("Вода"), densityText(u.density)});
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
