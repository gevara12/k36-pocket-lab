#pragma once
namespace pocket::lesson {
struct Fog {
    int start, finalTemp;
    double goal;
    bool droplets;
};
struct Front {
    int mean, span;
    double speed;
};
struct Pass {
    int shoreTemp;
    double rain;
    bool east;
};
struct Coast {
    int sun, soil;
    double speed;
    int temperature;
};
constexpr Fog clouds[] = {{20, 18, 90, false}, {24, 20, .1, true}, {26, 20, 85, false}, {28, 20, 3.1, true},
                          {30, 20, 88, false}, {30, 12, 9, true},  {18, 4, 5.9, true},  {32, 18, 3.2, true},
                          {26, 8, 12.4, true}, {34, 14, 4.8, true}};
constexpr Front fronts[] = {{1002, 10, 2},    {998, 10, -2},    {1006, 10, 4},    {1004, 20, -3},
                            {1010, 30, 2},    {1008, 40, -1.5}, {1003, 30, 2.33}, {1005, 50, -1.4},
                            {1007, 40, 1.25}, {1006, 60, -1.33}};
constexpr Pass passes[] = {{25, 2.4, false}, {18, 2.1, true},  {22, 2.9, false}, {24, 3.1, true},
                           {28, 3.2, false}, {30, 4.9, false}, {18, 5.1, true},  {26, 5.9, false},
                           {29, 6.8, true},  {31, 8.4, true}};
constexpr Coast coasts[] = {{4, 1, 3.3, 25}, {4, 1, -1.1, 19}, {3, 2, 2, 22},  {3, 1, -3.1, 14},
                            {5, 2, .2, 22},  {5, 2, 3.4, 28},  {5, 2, -2, 19}, {4, 2, 2.3, 24},
                            {5, 1, 2.5, 26}, {6, 3, 2.7, 29}};
inline int rows(const Lab &r) {
    if (r.mode == 0)
        return r.lab || r.level > 1 ? 2 : 1;
    if (r.mode == 1)
        return r.lab || r.level > 4 ? 3 : 2;
    if (r.mode == 2)
        return r.lab || r.level > 1 ? 3 : 2;
    if (r.lab)
        return 3;
    return r.level < 2 ? 1 : r.level < 5 ? 2 : 3;
}
inline int limit(const Lab &r, int i) {
    if (r.mode == 0)
        return i ? 16 : 10;
    if (r.mode == 1)
        return i == 2 ? 5 : 10;
    if (r.mode == 2)
        return array<int, 3>{7, 1, 15}[i];
    return array<int, 3>{23, 5, 2}[i];
}
inline void init(Lab &r) {
    r.s.fill(0);
    r.cursor = 0;
    if (!r.mode)
        r.s[1] = 12;
    if (r.mode == 1) {
        r.s[0] = r.s[1] = 2;
        if (rows(r) < 3)
            r.s[2] = fronts[r.level].span / 10 - 1;
    }
    if (r.mode == 2)
        r.s[2] = r.level ? 12 : 9;
    if (r.mode == 3) {
        r.s[0] = 6;
        r.s[1] = coasts[r.level].sun - 1;
        r.s[2] = coasts[r.level].soil - 1;
        if (rows(r) > 1)
            r.s[1] = 0;
        if (rows(r) > 2)
            r.s[2] = 0;
    }
}
inline bool valid(const Lab &r) {
    if (r.cursor < 0 || r.cursor >= rows(r))
        return false;
    auto base = r;
    init(base);
    for (int i = 0; i < rows(r); ++i)
        if (r.s[i] < 0 || r.s[i] > limit(r, i))
            return false;
    for (int i = rows(r); i < int(r.s.size()); ++i)
        if (r.s[i] != base.s[i])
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
    if (k == A || k == L1 || k == R1 || k == Left || k == Right) {
        int &value = r.s[r.cursor];
        int next = value + delta(k);
        if ((k == Left || k == Right) && (r.mode != 3 || r.cursor != 0) &&
            (next < 0 || next > limit(r, r.cursor)))
            return Event::Blocked;
        value = wrap(next, limit(r, r.cursor) + 1);
        return Event::Turn;
    }
    return Event::None;
}
inline string label(const Lab &r, int j) {
    if (!r.mode)
        return j ? tr("Влага") : tr("Остудить");
    if (r.mode == 1)
        return array<string, 3>{tr("Запад"), tr("Восток"), tr("Путь")}[j];
    if (r.mode == 2)
        return array<string, 3>{tr("Высота"), tr("Ветер"), tr("Влага")}[j];
    return array<string, 3>{tr("Час"), tr("Солнце"), tr("Почва")}[j];
}
inline string setting(const Lab &r, int j) {
    if (!r.mode)
        return j ? to_string(20 + 5 * r.s[1]) + "%" : tr("на ") + to_string(2 * r.s[0]) + " °C";
    if (r.mode == 1)
        return j == 2 ? to_string(10 + 10 * r.s[2]) + tr(" км") : to_string(996 + 2 * r.s[j]) + tr(" гПа");
    if (r.mode == 2) {
        if (!j)
            return num(.5 + .5 * r.s[0]) + tr(" км");
        if (j == 1)
            return r.s[1] ? "←" : "→";
        return to_string(20 + 5 * r.s[2]) + "%";
    }
    if (!j)
        return to_string(r.s[0]) + tr(" ч");
    if (j == 1)
        return to_string(1 + r.s[1]) + tr(" из 6");
    return array<string, 3>{tr("песок"), tr("луг"), tr("болото")}[r.s[2]];
}
// Saturation over liquid water. Vapour pressure in hPa, density in grams per cubic metre.
inline double saturation(double t) {
    return 6.112 * std::exp(17.62 * t / (243.12 + t));
}
inline double capacity(double t) {
    return 216.7 * saturation(t) / (273.15 + t);
}
struct Air {
    double t, initial, vapor, water, humidity, dew;
};
inline Air jar(const Lab &r) {
    auto c = clouds[r.level];
    double t = c.start - 2 * r.s[0];
    double initial = capacity(c.start) * (20 + 5 * r.s[1]) / 100.;
    double vapor = std::min(initial, capacity(t));
    double lo = -50, hi = c.start;
    for (int j = 0; j < 18; ++j) {
        double mid = .5 * (lo + hi);
        if (capacity(mid) > initial)
            hi = mid;
        else
            lo = mid;
    }
    return {t, initial, vapor, initial - vapor, 100 * vapor / capacity(t), hi};
}
struct Wind {
    int west, east, km;
    double speed;
};
inline Wind pressure(const Lab &r) {
    int west = 996 + 2 * r.s[0], east = 996 + 2 * r.s[1], km = 10 * (r.s[2] + 1);
    // Uniform pressure gradient, air initially still, 1.2 kg per cubic metre.
    return {west, east, km, (west - east) * 100. * 60. / (km * 1000. * 1.2)};
}
struct Slope {
    double initial, remaining, summit, valley, base;
    double rain() const { return initial - remaining; }
};
inline double mixing(double vapor, double pressure) {
    return 622 * vapor / (pressure - vapor);
}
inline Slope ridge(const Lab &r) {
    int n = 5 * (1 + r.s[0]);
    double t = passes[r.level].shoreTemp;
    double q = mixing(saturation(t) * (.20 + .05 * r.s[2]), 1000.);
    double initial = q, base = 0;
    // Ascend in 100 m dry steps, then balance latent heat and condensation.
    for (int j = 1; j <= n; ++j) {
        t -= 1.;
        double p = 1000. * std::exp(-j * .1 / 8.);
        auto saturated = [&](double temp) { return mixing(saturation(temp), p); };
        if (q <= saturated(t))
            continue;
        if (!base)
            base = .1 * j;
        double lo = t, hi = t + 2;
        for (int k = 0; k < 20; ++k) {
            double mid = .5 * (lo + hi);
            if (saturated(mid) + (mid - t) / 2.5 > q)
                hi = mid;
            else
                lo = mid;
        }
        q -= (lo - t) / 2.5;
        t = lo;
    }
    return {initial, q, t, t + n, base};
}
struct Shore {
    double land = 18, sea = 18;
    double speed() const { return .75 * (land - sea); }
};
inline Shore breeze(const Lab &r) {
    Shore a;
    // Repeat daily forcing to remove the arbitrary starting temperatures.
    for (int j = 0; j < 24 * 10 + r.s[0] - 6; ++j) {
        double sun = (1 + r.s[1]) * std::max(0., std::sin(3.141592653589793 * ((j % 24) + .5) / 12.));
        a.land += (sun - .9 - .16 * (a.land - 18)) / (1 + r.s[2]);
        a.sea += (sun - .9 - .16 * (a.sea - 18)) / 12.;
    }
    return a;
}
inline double tenth(double x) {
    return std::round(10 * x) / 10;
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    int i = r.level;
    if (!r.mode) {
        auto c = clouds[i];
        auto a = jar(r);
        if (a.t != c.finalTemp)
            return false;
        return c.droplets ? tenth(a.water) == c.goal : std::round(a.humidity) == c.goal && a.water == 0;
    }
    if (r.mode == 1) {
        auto c = fronts[i];
        auto w = pressure(r);
        return int(std::round(w.speed * 100)) == int(std::round(c.speed * 100)) &&
               (i < 2 || w.east + w.west == 2 * c.mean) && w.km >= c.span;
    }
    if (r.mode == 2)
        return r.s[1] == int(passes[i].east) && tenth(ridge(r).rain()) == passes[i].rain;
    auto c = coasts[i];
    auto b = breeze(r);
    return tenth(b.speed()) == c.speed && (i < 2 || std::round(b.land) == c.temperature);
}
inline string windText(double speed, int digits = 1) {
    return string(speed < 0 ? "← " : speed > 0 ? "→ " : "") + num(std::abs(speed), digits) + tr(" м/с");
}
inline string instructions(int m) {
    return array<string, 4>{
        tr("Охлаждай воздух в закрытом сосуде. При насыщении лишний пар станет каплями. Влага задаёт начальную "
        "влажность. Измени её, если вторая шкала открыта."),
        tr("Запад слева, восток справа. Настрой давление в обеих точках. Сравни скорость после минуты разгона. "
        "Если путь меняется, проверь его длину и среднее давление."),
        tr("Воздух идёт через хребет и оставляет воду на склоне подъёма. Меняй высоту, ветер и влажность у "
        "подножия. Количество осадков дано на килограмм сухого воздуха."),
        tr("Море слева, берег справа. Выбери время наблюдения. Солнце греет с 6 до 18 ч. Песок прогревается "
        "быстрее луга и болота. Следи за направлением нижней стрелки.")}[m];
}
inline Report report(const Lab &r) {
    Report a;
    int i = r.level;
    a.controls = tr("↑↓ строка    ←→ настройка    A шаг    L1 назад");
    if (!r.mode) {
        auto c = clouds[i];
        auto b = jar(r);
        a.goal =
            tr("Получи ") + to_string(c.finalTemp) + tr(" °C и ") +
            (c.droplets ? tr("капли ") + num(c.goal) + tr(" г в 1 м³") : tr("влажность ") + num(c.goal) + tr("% без капель"));
        a.readout = tr("Воздух ") + num(b.t) + tr(" °C    Влажность ") + num(b.humidity, 0) + tr("%    Капли ") +
                    num(b.water, 1) + tr(" г");
        if (b.t != c.finalTemp)
            a.hint = b.t > c.finalTemp ? tr("Остуди воздух сильнее до нужной температуры.")
                                       : tr("Уменьши охлаждение до нужной температуры.");
        else if (c.droplets ? b.water < c.goal : b.humidity < c.goal)
            a.hint = tr("Добавь пара в начале опыта.");
        else
            a.hint = tr("Уменьши начальную влажность.");
        a.theory = tr("При охлаждении всё меньше воды может оставаться паром. При влажности 100% пар насыщен. "
                   "Дальше образуются капельки, из которых состоит туман.");
        a.formula = tr("Вода в каплях = весь запас − оставшийся пар");
        a.analysis = tr("В 1 м³ из ") + num(b.initial, 1) + tr(" г воды осталось паром ") + num(b.vapor, 1) +
                     tr(" г. В каплях около ") + num(b.water, 1) +
                     tr(" г. Охлаждаем при постоянном объёме, теплоту конденсации отводим.");
    } else if (r.mode == 1) {
        auto c = fronts[i];
        auto b = pressure(r);
        a.goal = tr("За 1 мин ") + windText(c.speed, 2);
        if (i >= 2)
            a.goal += tr("   Среднее ") + to_string(c.mean) + tr(" гПа");
        if (i >= 5)
            a.goal += "   ≥ " + to_string(c.span) + tr(" км");
        a.readout =
            tr("Поток ") + windText(b.speed, 2) + tr("    Среднее ") + to_string((b.west + b.east) / 2) + tr(" гПа");
        if (b.km < c.span)
            a.hint = tr("Раздвинь станции до нужного расстояния.");
        else if (b.speed * c.speed <= 0)
            a.hint = tr("Подними давление со стороны хвоста стрелки.");
        else if (std::abs(b.speed - c.speed) > .005)
            a.hint = std::abs(b.speed) > std::abs(c.speed) ? tr("Сблизь давления или раздвинь станции.")
                                                           : tr("Увеличь разницу давлений.");
        else
            a.hint = tr("Для сдвига среднего меняй оба давления поровну.");
        a.theory = tr("Из покоя воздух разгоняется от высокого давления к низкому. Чем ближе станции при той же "
                   "разнице, тем сильнее толчок на каждый метр.");
        a.formula = tr("Скорость ≈ Δ давления × время / (плотность × путь)");
        a.analysis = tr("По модулю ") + to_string(std::abs(b.west - b.east) * 100) + tr(" Па × 60 с / (1,2 × ") +
                     to_string(b.km * 1000) + ") ≈ " + num(std::abs(b.speed)) +
                     tr(" м/с. Плотность 1,2 кг/м³. Считаем первую минуту без трения и вращения Земли.");
    } else if (r.mode == 2) {
        auto c = passes[i];
        auto s = ridge(r);
        a.goal = tr("Дождь ") + num(c.rain, 1) + tr(" г/кг на ") + (c.east ? tr("восточном") : tr("западном")) + tr(" склоне");
        a.readout = tr("Осадки ") + num(s.rain(), 1) + tr(" г/кг    Вершина ") + num(s.summit, 1) +
                    tr(" °C    За горой ") + num(s.valley, 1) + " °C";
        if (r.s[1] != int(c.east))
            a.hint = tr("Направь ветер так, чтобы воздух шёл вверх у цели.");
        else
            a.hint = s.rain() < c.rain ? tr("Подними хребет или добавь влаги на входе.")
                                       : tr("Уменьши подъём или начальную влажность.");
        a.theory = tr("На подъёме воздух расширяется и остывает. Пар превращается в капли и выделяет тепло. За "
                   "перевалом более сухой воздух сжимается и нагревается.");
        a.formula = tr("Осадки = пар у подножия − пар на вершине");
        a.analysis =
            tr("На 1 кг сухого воздуха ") + num(s.initial, 1) + " − " + num(s.remaining, 1) + " ≈ " +
            num(s.rain(), 1) +
            tr(" г осадков. В модели вся вода сразу выпадает. На спуске температура растёт на 1 °C за 100 м.");
    } else {
        auto c = coasts[i];
        auto b = breeze(r);
        a.goal = tr("Бриз ") + windText(c.speed);
        if (i >= 2)
            a.goal += tr("   Суша ≈ ") + to_string(c.temperature) + " °C";
        a.readout = tr("Море ") + num(b.sea, 1) + tr(" °C    Суша ") + num(b.land, 1) + tr(" °C    Бриз ") +
                    windText(tenth(b.speed()));
        if (c.speed * b.speed() <= 0)
            a.hint = c.speed > 0 ? tr("Поймай час, когда земля теплее моря.") : tr("Ищи час после остывания суши.");
        else
            a.hint = tr("Меняй час. Сильнее разница температур — сильнее бриз.");
        a.theory = tr("Днём суша быстро нагревается и тёплый воздух поднимается. С моря приходит прохлада. "
                   "Ночью земля остывает быстрее воды, и бриз разворачивается.");
        a.formula = tr("Бриз у земли ≈ 0,75 × (суша − море)");
        a.analysis = pick("At ","В ","在 ") + to_string(r.s[0]) + tr(" ч получаем 0,75 × (") + num(b.land) + " − " + num(b.sea) +
                     ") ≈ " + num(b.speed(), 1) +
                     tr(" м/с. Коэффициент учебный. Вода запасает больше тепла. Общего ветра нет.");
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
