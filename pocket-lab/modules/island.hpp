#pragma once
namespace pocket::lesson {
// Stocks are grass cover in percent, expected animal counts, and water units.
struct Year {
    double grass, sheep, wolves, water;
};
struct Site {
    int rain, period, dry, duration, grass, sheep;
    int forage, herd;
    double pack;
};
constexpr Site meadows[] = {{7, 6, 0, 3, 18, 0, 34, 29, 0},  {9, 4, 0, 4, 25, 0, 60, 32, 0},
                            {12, 5, 1, 5, 22, 0, 68, 30, 0}, {11, 5, 1, 6, 15, 0, 58, 34, 0},
                            {8, 6, 1, 7, 10, 0, 48, 27, 0},  {14, 5, 2, 8, 15, 0, 69, 35, 0},
                            {10, 6, 2, 10, 8, 0, 54, 33, 0}, {12, 7, 3, 11, 12, 0, 72, 19, 0},
                            {9, 5, 2, 12, 9, 0, 49, 20, 0},  {11, 8, 3, 15, 8, 0, 66, 36, 0}};
constexpr Site pastures[] = {{20, 7, 0, 3, 88, 0, 68, 34, 0},  {17, 4, 0, 4, 78, 0, 61, 46, 0},
                             {18, 5, 1, 4, 82, 0, 68, 40, 0},  {19, 6, 1, 5, 68, 0, 60, 52, 0},
                             {15, 5, 1, 6, 74, 0, 58, 52, 0},  {18, 6, 2, 7, 81, 0, 54, 57, 0},
                             {16, 5, 2, 8, 72, 0, 53, 55, 0},  {15, 6, 2, 9, 78, 0, 50, 60, 0},
                             {19, 7, 3, 10, 84, 0, 48, 55, 0}, {17, 6, 2, 12, 76, 0, 27, 69, 0}};
constexpr Site hunts[] = {{20, 10, 1, 4, 70, 35, 65, 30, 3},   {18, 10, 1, 5, 80, 45, 62, 37, 4.5},
                          {19, 8, 1, 7, 75, 45, 54, 39, 4},    {16, 10, 1, 8, 76, 30, 64, 30, 3},
                          {17, 8, 2, 9, 90, 30, 57, 31, 3},    {14, 8, 1, 10, 85, 40, 66, 32, 3.9},
                          {16, 6, 2, 12, 75, 35, 52, 35, 3.7}, {17, 9, 3, 13, 68, 40, 60, 30, 3.5},
                          {16, 7, 2, 14, 88, 40, 55, 35, 4},   {17, 8, 3, 16, 82, 35, 58, 34, 3.6}};
constexpr Site centuries[] = {{19, 8, 1, 100, 80, 38, 60, 32, 3.2},  {18, 7, 1, 100, 75, 45, 55, 30, 3},
                              {16, 8, 2, 100, 76, 44, 46, 30, 2.9},  {15, 7, 2, 100, 84, 32, 44, 32, 2.8},
                              {14, 10, 3, 100, 85, 40, 32, 30, 2.6}, {15, 8, 3, 100, 76, 43, 34, 29, 2.5},
                              {14, 7, 2, 100, 70, 44, 37, 29, 2.7},  {16, 9, 4, 100, 82, 32, 33, 32, 2.4},
                              {13, 8, 2, 100, 78, 50, 31, 28, 2.5},  {15, 8, 4, 100, 80, 40, 16, 28, 1.2}};
inline Site site(const Lab &r) {
    return array<const Site *, 4>{meadows, pastures, hunts, centuries}[r.mode][r.level];
}
inline int rows(const Lab &r) {
    if (!r.mode || r.mode == 2)
        return r.lab || r.level >= 3 ? 2 : 1;
    if (r.mode == 1)
        return r.lab || r.level > 0 ? 2 : 1;
    return r.lab || r.level >= 3 ? 3 : 2;
}
inline int limit(const Lab &r, int j) {
    if (!r.mode)
        return j ? 5 : 10;
    if (r.mode == 1)
        return j ? 8 : 10;
    if (r.mode == 2)
        return j ? 8 : 9;
    return j == 2 ? 4 : 10;
}
inline void init(Lab &r) {
    r.s.fill(0);
    r.cursor = 0;
    if (r.mode == 1 && rows(r) == 1)
        r.s[1] = 4;
    if (r.mode == 2)
        r.s[1] = site(r).sheep / 5 - 1;
    r.s[3] = site(r).duration;
}
inline bool valid(const Lab &r) {
    if (r.cursor < 0 || r.cursor >= rows(r))
        return false;
    auto base = r;
    init(base);
    for (int j = 0; j < rows(r); ++j)
        if (r.s[j] < 0 || r.s[j] > limit(r, j))
            return false;
    if (r.s[3] < 0 || r.s[3] > site(r).duration)
        return false;
    for (int j = rows(r); j < int(r.s.size()); ++j)
        if (j != 3 && r.s[j] != base.s[j])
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
        if (value + delta(k) < 0 || value + delta(k) > limit(r, r.cursor))
            return Event::Blocked;
        value += delta(k);
        return Event::Turn;
    }
    if (k == A || k == L1 || k == R1) {
        int step = k != A && r.mode == 3 ? 10 : 1;
        r.s[3] = wrap(r.s[3] + delta(k) * step, site(r).duration + 1);
        return Event::Move;
    }
    return Event::None;
}
inline int quota(const Lab &r) {
    if (!r.mode)
        return 2 * r.s[0];
    if (r.mode == 1)
        return 4 + 2 * r.s[1];
    return r.mode == 2 ? 14 : 4 + 2 * r.s[0];
}
inline string label(const Lab &r, int j) {
    if (!r.mode)
        return j ? tr("Посев") : tr("Полив");
    if (r.mode == 1)
        return j ? tr("Полив") : tr("Овцы");
    if (r.mode == 2)
        return j ? tr("Овцы") : tr("Волки");
    return array<string, 3>{tr("Полив"), tr("Волки"), tr("Плотины")}[j];
}
inline string setting(const Lab &r, int j) {
    if (!r.mode && j)
        return "+" + to_string(r.s[1] * 5) + "%";
    if (r.mode == 3 && j == 2)
        return to_string(r.s[2]);
    if ((r.mode == 1 && !j) || (r.mode == 2 && j))
        return to_string(5 + 5 * r.s[j]);
    if (r.mode >= 2 && j == r.mode - 2)
        return to_string(r.s[j]);
    return to_string(quota(r)) + tr(" ед.");
}
inline bool drought(const Site &c, int year) {
    return year > 0 && year % c.period < c.dry;
}
inline Year initialStock(const Lab &r) {
    auto c = site(r);
    double seed = r.mode ? 0 : r.s[1];
    double sheep = r.mode == 1 ? 5 * (1 + r.s[0]) : r.mode == 2 ? 5 * (1 + r.s[1]) : c.sheep;
    return {c.grass + 5 * seed, sheep, r.mode >= 2 ? double(r.s[r.mode - 2]) : 0., 60 - 6 * seed};
}
struct Budget {
    double rain, used, growth, eaten, hunted;
};
inline double viable(double amount) {
    return amount < 1 ? 0 : amount;
}
inline Year advance(Year stock, const Site &c, int year, int allowance, int dams, Budget &f) {
    // A dam captures runoff and slows evaporation but floods part of the pasture.
    f.rain = c.rain * (drought(c, year) ? .20 : 1.);
    double available = std::min(100., stock.water + f.rain * (1 + .055 * dams));
    f.used = std::min(available, double(allowance));
    double water = (available - f.used) * (.85 + .03 * dams);
    double capacity = 100. - 4 * dams;
    double moisture = std::min(1., (f.used + .4 * f.rain) / 19.);
    double grass = std::min(capacity, stock.grass);
    f.growth = grass * (.94 * moisture * (1 - grass / capacity) - .08);
    grass += f.growth;
    // Food consumption saturates. Crowding increases mortality in each population.
    double sheep = stock.sheep, wolves = stock.wolves;
    f.eaten = std::min(grass, sheep * .53 * grass / (grass + 22));
    f.hunted = std::min(sheep * .6, wolves * 3.5 * sheep / (sheep + 42 + .7 * wolves));
    double herd = .74 * sheep + 1.26 * f.eaten - f.hunted - .0029 * sheep * sheep;
    double pack = .66 * wolves + .23 * f.hunted - .006 * wolves * wolves;
    return {viable(grass - f.eaten), viable(herd), viable(pack), water};
}
struct History {
    array<Year, 101> data{};
    array<Budget, 101> flux{};
    Year low{100, 100, 100, 100};
};
inline History simulate(const Lab &r) {
    auto c = site(r);
    History h;
    h.data[0] = initialStock(r);
    for (int j = 1; j <= c.duration; ++j) {
        auto y = advance(h.data[j - 1], c, j, quota(r), r.mode == 3 ? r.s[2] : 0, h.flux[j]);
        h.data[j] = y;
        h.low.grass = std::min(h.low.grass, y.grass);
        h.low.sheep = std::min(h.low.sheep, y.sheep);
        h.low.wolves = std::min(h.low.wolves, y.wolves);
        h.low.water = std::min(h.low.water, y.water);
    }
    return h;
}
inline Year judge(const Lab &r, const History &h) {
    auto end = h.data[site(r).duration];
    if (!r.mode)
        return end;
    if (r.mode == 1)
        end.grass = h.low.grass;
    if (r.mode == 2)
        end.sheep = h.low.sheep;
    if (r.mode == 3)
        return h.low;
    return end;
}
inline double measured(double x) {
    return std::round(10 * x) / 10;
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    auto c = site(r);
    auto score = judge(r, simulate(r));
    if (measured(score.grass) < c.forage)
        return false;
    if (!r.mode)
        return measured(score.water) >= c.herd;
    if (measured(score.sheep) < c.herd)
        return false;
    return r.mode == 1 || measured(score.wolves) >= c.pack;
}
inline string instructions(int m) {
    return array<string, 4>{
        tr("Начни с 60 единиц воды. Посев добавляет 5 пунктов травы за 6 единиц воды. Задай ежегодный полив. "
        "Голубая линия показывает воду, зелёная — траву. A листает годы."),
        tr("Выбери начальное стадо и полив. Сохрани нужную долю травы в конце каждого года. Овец считаем в "
        "конце срока. A показывает отдельный год на графике."),
        tr("Сколько волков и овец выпустить? Каждый год после зимы проверяем минимум овец. Траву и волков "
        "оцениваем в конце срока. Красная линия показывает волков в масштабе × 10."),
        tr("Сохрани три показателя каждый год целого века. Плотины запасают воду и занимают часть луга. A "
        "листает по году, L1 и R1 по десять лет. На графике волки × 10.")}[m];
}
inline Report report(const Lab &r) {
    Report a;
    auto c = site(r);
    auto h = simulate(r);
    auto z = judge(r, h);
    auto first = h.flux[1];
    string years = to_string(c.duration);
    string grass = num(z.grass, 1) + "%";
    string herd = num(z.sheep, 1);
    string pack = num(z.wolves, 1);
    a.controls = r.mode == 3 ? tr("↑↓ строка   ←→ план   A год   L1 R1 по 10 лет")
                             : tr("↑↓ строка   ←→ план   A год   L1 R1 годы");
    if (!r.mode) {
        a.goal =
            tr("К концу года №") + years + tr(" трава ≥ ") + to_string(c.forage) + tr("%   вода ≥ ") + to_string(c.herd);
        a.readout = tr("В конце    Трава ") + grass + tr("    Вода ") + num(z.water, 1) + tr(" ед.");
        a.hint = z.water < c.herd ? tr("Убавь полив, чтобы сберечь воду к концу срока.")
                                  : tr("Добавь полив или посей траву, проверь остаток воды.");
        a.theory = tr("Трава растёт быстрее во влажной земле. Лишняя вода испаряется, а когда луг полон, рост "
                   "замедляется. В засуху приходит пятая часть обычных осадков.");
        a.formula = tr("Запас = (вода + приток − полив) × 0,85");
        a.analysis = tr("В первый год (") + num(h.data[0].water) + " + " + num(first.rain) + " − " +
                     num(first.used) + ") × 0,85 ≈ " + num(h.data[1].water, 1) +
                     tr(" ед. Бак вмещает 100. Испаряется 15% остатка. Приток задан, погода повторяется.");
    } else if (r.mode == 1) {
        a.goal = tr("Год ") + years + tr("   Трава всегда ≥ ") + to_string(c.forage) + tr("%   В конце овец ≥ ") +
                 to_string(c.herd);
        a.readout = tr("Минимум травы ") + grass + tr("    В конце овец ") + herd;
        a.hint = z.grass < c.forage ? tr("Сократи стадо или усили полив в сухие годы.")
                                    : tr("Добавь овец в начале или увеличь запас травы.");
        a.theory = tr("Овцы едят траву. На богатом лугу стадо растёт. При нехватке травы овцы голодают, и стадо "
                   "уменьшается. Порой луг восстанавливается слишком поздно.");
        a.formula = tr("Трава через год = начало + рост − съеденная трава");
        a.analysis = tr("В первый год ") + num(h.data[0].grass) + " + (" + num(first.growth, 1) + ") − " +
                     num(first.eaten, 1) + " ≈ " + num(h.data[1].grass, 1) +
                     tr("% луга. Поголовье усреднено. В модели корм только на лугу, запасов сена нет.");
    } else if (r.mode == 2) {
        a.goal = tr("Овец всегда ≥ ") + to_string(c.herd) + tr("   В конце волков ≥ ") + num(c.pack) + tr("   Трава ≥ ") +
                 to_string(c.forage) + "%";
        a.readout = tr("Овец минимум ") + herd + tr("    В конце волков ") + pack + tr("    Трава ") + grass;
        if (z.sheep < c.herd)
            a.hint = tr("Сократи стаю или добавь овец. Проверь запас травы.");
        else if (z.grass < c.forage)
            a.hint = tr("Дай лугу отрасти. Уменьши стадо или добавь волков.");
        else
            a.hint = tr("Малой стае нужна добыча. Проверь и размер стаи.");
        a.theory = tr("Волки ловят овец и помогают лугу восстановиться. Слишком много хищников истощат стадо. "
                   "Тогда самим волкам не хватит еды.");
        a.formula = tr("Прирост стаи = 0,23 × добыча − потери");
        a.analysis = tr("Первый год даёт волкам около ") + num(first.hunted, 1) + tr(" овец. Вклад в стаю 0,23 × ") +
                     num(first.hunted, 1) + " ≈ " + num(.23 * first.hunted, 1) +
                     tr(". Числа средние. Считаем вид исчезнувшим при числе меньше 1.");
    } else {
        a.goal = tr("100 лет   Трава ≥ ") + to_string(c.forage) + tr("%   Овцы ≥ ") + to_string(c.herd) +
                 tr("   Волки ≥ ") + num(c.pack);
        a.readout = tr("Минимумы    Трава ") + grass + tr("    Овцы ") + herd + tr("    Волки ") + pack;
        if (z.wolves < 1)
            a.hint = tr("Сократи стаю и проверь корм на время долгой засухи.");
        else if (z.grass < c.forage)
            a.hint = tr("Если бак пустеет, добавь плотину или убавь полив.");
        else if (z.sheep < c.herd)
            a.hint = tr("Снизь напор хищников. Проверь, не исчезнет ли луг.");
        else
            a.hint = tr("Добавь воды лугу. Проследи за волками после засухи.");
        a.theory = tr("Плотина ловит сток и замедляет испарение, но затапливает часть луга. Засухи повторяются. "
                   "Смотри на худший год каждого вида за весь век.");
        a.formula = tr("Предел травы = 100% − 4% × число плотин");
        a.analysis =
            tr("Предел луга 100 − 4 × ") + to_string(r.s[2]) + " = " + to_string(100 - 4 * r.s[2]) +
            tr("%. За год уходит ") + to_string(15 - 3 * r.s[2]) +
            tr("% воды после полива. Виды с числом ниже 1 исчезают. Переселения и случайных бедствий нет.");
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
