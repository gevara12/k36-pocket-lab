#pragma once

namespace pocket::lesson {
enum Slot { forecast, switchDoor, batch, trials, hits, serial, first, second, third, dates };
constexpr array<int, 3> sizes{1, 100, 10000};

inline bool diceHit(int level, int a, int b) {
    int sum = a + b;
    switch (level) {
    case 0:
        return sum == 7;
    case 1:
        return a == b;
    case 2:
        return sum == 12;
    case 3:
        return sum <= 5;
    case 4:
        return sum >= 9;
    case 5:
        return sum % 2 == 0;
    case 6:
        return a > b;
    case 7:
        return std::abs(a - b) == 2;
    case 8:
        return sum % 3 == 0;
    default:
        return a * b > 12;
    }
}

struct Show {
    int doors, opened, fee;
};
inline Show show(const Lab &r) {
    constexpr Show games[] = {{3, 1, 0}, {4, 2, 0},  {4, 1, 20}, {5, 2, 5},  {5, 3, 65},
                              {6, 2, 4}, {6, 3, 15}, {7, 4, 10}, {7, 3, 16}, {8, 5, 29}};
    return games[r.level];
}
struct Calendar {
    int days, target;
};
inline Calendar calendar(const Lab &r) {
    constexpr Calendar games[] = {{7, 30},  {7, 75},   {12, 50},  {28, 60},  {30, 90},
                                  {60, 50}, {100, 75}, {365, 25}, {365, 50}, {365, 75}};
    return games[r.level];
}

struct Walk {
    int steps, low, high;
    bool accepts(int x) const { return x >= low && x <= high; }
    string destination() const {
        if (low == high)
            return "x = " + to_string(low);
        if (low == -steps)
            return "x ≤ " + to_string(high);
        if (high == steps)
            return "x ≥ " + to_string(low);
        return to_string(low) + " ≤ x ≤ " + to_string(high);
    }
};
inline Walk walk(const Lab &r) {
    constexpr Walk games[] = {{2, 0, 0},  {3, 3, 3}, {4, -4, -2}, {5, 1, 5},  {6, 2, 2},
                              {7, -3, 1}, {8, 0, 0}, {9, -9, -5}, {10, 2, 6}, {12, -2, 4}};
    return games[r.level];
}
inline int paths(int steps, int right) {
    int count = 1;
    for (int i = 1; i <= right; ++i)
        count = count * (steps - i + 1) / i;
    return count;
}

struct Odds {
    double wins, total;
    double percent() const { return 100 * wins / total; }
    int rounded() const { return int(std::round(percent())); }
};
inline Odds odds(const Lab &r) {
    int wins = 0;
    if (r.mode == 0) {
        for (int i = 1; i <= 6; ++i)
            for (int j = 1; j <= 6; ++j)
                wins += diceHit(r.level, i, j);
        return {double(wins), 36};
    }
    if (r.mode == 1) {
        auto g = show(r);
        if (!r.s[switchDoor])
            return {1, double(g.doors)};
        return {double(g.doors - 1), double(g.doors * (g.doors - g.opened - 1))};
    }
    if (r.mode == 2) {
        const int d = calendar(r).days;
        double distinct = 1;
        for (int i = 1; i < r.s[forecast]; ++i)
            distinct *= double(d - i) / d;
        return {1 - distinct, 1};
    }
    auto w = walk(r);
    for (int i = 0; i <= w.steps; ++i)
        if (w.accepts(2 * i - w.steps))
            wins += paths(w.steps, i);
    return {double(wins), double(1 << w.steps)};
}

inline int maxGuests(const Lab &r) {
    return std::min(40, calendar(r).days + 1);
}
inline string percent(double p) {
    return num(p, 2) + "%";
}
inline string distribution(const Lab &r) {
    auto p = odds(r);
    string ratio = r.mode == 2 ? "" : num(p.wins) + "/" + num(p.total) + " ≈ ";
    return ratio + percent(p.percent());
}

inline void init(Lab &r) {
    r.s.fill(0);
    r.cursor = 0;
    if (r.mode == 2)
        r.s[forecast] = 1;
}
inline int fields(const Lab &r) {
    return r.mode == 1 ? 4 : 3;
}
inline bool valid(const Lab &r) {
    auto &s = r.s;
    int max = r.mode == 2 ? maxGuests(r) : 100;
    if (r.cursor < 0 || r.cursor >= fields(r) || s[forecast] < int(r.mode == 2) || s[forecast] > max ||
        s[switchDoor] < 0 || s[switchDoor] > int(r.mode == 1) || s[batch] < 0 || s[batch] > 2 ||
        s[trials] < 0 || s[trials] > 1000000 || s[hits] < 0 || s[hits] > s[trials] || s[serial] < 0 ||
        s[serial] > 9999999)
        return false;
    if (!s[trials] && s[hits])
        return false;
    int end = !s[trials]    ? first
              : r.mode == 0 ? second + 1
              : r.mode == 1 ? third + 1
              : r.mode == 2 ? dates + s[forecast]
                            : first + 1;
    for (int i = end; i < 96; ++i)
        if (s[i])
            return false;
    if (r.mode == 2 && (s[first] || s[second] || s[third]))
        return false;
    if (!s[trials]) {
        return true;
    }
    if (r.mode == 0)
        return s[first] >= 1 && s[first] <= 6 && s[second] >= 1 && s[second] <= 6;
    if (r.mode == 1) {
        auto g = show(r);
        if (s[first] < 0 || s[first] >= g.doors || s[second] < 0 || s[second] >= g.doors || s[third] < 0 ||
            s[third] >= (1 << g.doors))
            return false;
        int mask = s[third];
        int opens = 0;
        for (int i = 0; i < g.doors; ++i)
            opens += (mask >> i) & 1;
        return opens == g.opened && !(mask & (1 | (1 << s[first]) | (1 << s[second]))) &&
               (s[second] != 0) == bool(s[switchDoor]);
    }
    if (r.mode == 2) {
        for (int i = 0; i < s[forecast]; ++i)
            if (s[dates + i] < 1 || s[dates + i] > calendar(r).days)
                return false;
        return true;
    }
    return s[first] >= 0 && s[first] < (1 << walk(r).steps);
}

// Keep the latest trial for the drawing and accumulate counts across batches.
inline bool trial(Lab &r, Random &random) {
    auto &s = r.s;
    if (r.mode == 0) {
        s[first] = random.next(6) + 1;
        s[second] = random.next(6) + 1;
        return diceHit(r.level, s[first], s[second]);
    }
    if (r.mode == 1) {
        auto g = show(r);
        s[first] = random.next(g.doors);
        array<int, 8> empty{};
        int n = 0;
        for (int i = 1; i < g.doors; ++i)
            if (i != s[first])
                empty[n++] = i;
        random.shuffle(empty, n);
        s[third] = 0;
        for (int i = 0; i < g.opened; ++i)
            s[third] |= 1 << empty[i];
        int choice = 0;
        if (s[switchDoor]) {
            int index = random.next(g.doors - 1 - g.opened);
            for (int i = 1; i < g.doors; ++i)
                if (!(s[third] & (1 << i)) && index-- == 0) {
                    choice = i;
                    break;
                }
        }
        s[second] = choice;
        return choice == s[first];
    }
    if (r.mode == 2) {
        array<bool, 365> taken{};
        bool match = false;
        for (int i = 0; i < s[forecast]; ++i) {
            int day = random.next(calendar(r).days);
            if (taken[day])
                match = true;
            taken[day] = true;
            s[dates + i] = day + 1;
        }
        return match;
    }
    auto w = walk(r);
    int x = 0;
    s[first] = 0;
    for (int i = 0; i < w.steps; ++i) {
        int right = random.next(2);
        s[first] |= right << i;
        x += 2 * right - 1;
    }
    return w.accepts(x);
}
inline void resetSample(Lab &r) {
    std::fill(r.s.begin() + first, r.s.end(), 0);
    r.s[trials] = r.s[hits] = 0;
}
inline Event key(Lab &r, Key k) {
    int n = fields(r);
    int dir = k == Left || k == Up || k == L1 ? -1 : 1;
    if ((k == Up || k == Down) && r.cursor == n - 3) {
        auto &value = r.s[forecast];
        int stride = r.mode == 2 ? 5 : 10;
        value = std::clamp(value + (k == Up ? stride : -stride), r.mode == 2 ? 1 : 0,
                           r.mode == 2 ? maxGuests(r) : 100);
        if (r.mode == 2)
            resetSample(r);
        return Event::Turn;
    }
    if (arrow(k)) {
        r.cursor = wrap(r.cursor + dir, n);
        return Event::Move;
    }
    if (k != A && k != L1 && k != R1)
        return Event::None;
    auto &s = r.s;
    if (r.cursor == n - 1) {
        int count = sizes[s[batch]];
        if (s[trials] + count > 1000000)
            resetSample(r);
        s[serial] = (s[serial] + 1) % 10000000;
        Random random(r.seed ^ (uint32_t(s[serial]) * 0x9e3779b9u));
        for (int i = 0; i < count; ++i)
            s[hits] += trial(r, random);
        s[trials] += count;
    } else if (r.cursor == n - 2) {
        s[batch] = wrap(s[batch] + dir, 3);
    } else if (r.mode == 1 && !r.cursor) {
        s[switchDoor] ^= 1;
        resetSample(r);
    } else if (r.mode == 2) {
        s[forecast] = 1 + wrap(s[forecast] - 1 + dir, maxGuests(r));
        resetSample(r);
    } else {
        s[forecast] = wrap(s[forecast] + dir, 101);
    }
    return Event::Turn;
}
inline bool pass(const Lab &r) {
    if (r.lab || !r.s[trials])
        return false;
    auto p = odds(r);
    if (r.mode == 2) {
        Lab fewer = r;
        --fewer.s[forecast];
        int target = calendar(r).target;
        return p.percent() >= target && odds(fewer).percent() < target;
    }
    if (r.mode == 1) {
        auto g = show(r);
        double net = p.percent() - g.fee * r.s[switchDoor];
        Lab other = r;
        other.s[switchDoor] ^= 1;
        if (net < odds(other).percent() - g.fee * other.s[switchDoor])
            return false;
    }
    return r.s[forecast] == p.rounded();
}
inline string instructions(int mode) {
    if (mode == 0)
        return tr("Оцени шанс до целого процента. Выбери размер серии и нажми A на кнопке пуска. В таблице "
               "строка и столбец задают грани двух костей. Золотые клетки подходят.");
    if (mode == 1)
        return tr("Ты у двери 1. Ведущий знает приз и случайно открывает пустые двери из других. Смена ведёт к "
               "случайной другой закрытой двери. Выбери выгодную тактику и предскажи шанс.");
    if (mode == 2)
        return tr("Найди самую маленькую группу, где шанс общей даты достигнет цели. Запусти серию. При "
               "изменении группы отсчёт начнётся заново. Цветом выделены все повторы в последней группе.");
    return tr("Монета задаёт каждый шаг. Сосчитай пути к отмеченным финишам и округли шанс до целого процента. "
           "Проверь прогноз в серии. Над делениями стоит число путей к каждой точке.");
}
inline Report report(const Lab &r) {
    Report out;
    auto &s = r.s;
    auto p = odds(r);
    if (r.mode == 0) {
        const char *events[] = {tr("сумма 7"),
                                          tr("дубль"),
                                          tr("сумма 12"),
                                          tr("сумма ≤ 5"),
                                          tr("сумма ≥ 9"),
                                          tr("чётная сумма"),
                                          tr("первая кость больше"),
                                          tr("разность ±2"),
                                          tr("сумма кратна 3"),
                                          tr("произведение > 12")};
        out.goal = tr("Оцени шанс до целого % и брось кости");
        out.readout = string(tr("Событие • ")) + events[r.level] + tr("     Пары равновероятны");
        out.theory = tr("У каждой кости шесть равновероятных граней. Цвет отличает первую кость от второй. Пара "
                     "2 и 5 и пара 5 и 2 занимают разные клетки.");
        out.formula = tr("Шанс = число удачных пар ÷ 36");
        out.analysis = tr("Подходит ") + num(p.wins) + tr(" из 36 пар. Шанс равен ") + percent(p.percent()) +
                       tr(". Частота в серии может отклоняться от расчёта, особенно при малом числе бросков.");
        out.hint = tr("Сосчитай золотые клетки, раздели на 36 и умножь на 100.");
    } else if (r.mode == 1) {
        auto g = show(r);
        out.goal = tr("Выбери выгодную тактику и оцени шанс до целого %");
        out.readout = tr("Приз 100   •   Смена стоит ") + to_string(g.fee) + tr("   •   Ведущий откроет ") +
                      to_string(g.opened);
        out.theory = tr("Приз спрятан наугад. Первая дверь сохраняет свой шанс. Если она пуста, то при смене "
                     "приз надо угадать среди остальных закрытых дверей. Плата взимается при каждой смене.");
        out.formula = tr("Шанс смены = (1 − 1/N) ÷ (N − 1 − открытые)");
        double stay = 100.0 / g.doors;
        double change = (100 - stay) / (g.doors - 1 - g.opened);
        out.analysis = tr("Средний выигрыш за игру без смены ") + num(stay) + tr(". Со сменой выходит ") +
                       num(change) + " − " + to_string(g.fee) + " ≈ " + num(change - g.fee) +
                       tr(". Сравни доход после платы. На короткой серии может повезти.");
        out.hint = tr("Сравни средний доход. Прогноз оценивает шанс взять приз.");
        out.knobs.push_back({tr("Тактика"), s[switchDoor] ? tr("Сменить") : tr("Остаться")});
    } else if (r.mode == 2) {
        auto c = calendar(r);
        out.goal = tr("Найди минимум гостей для шанса повтора ≥ ") + to_string(c.target) + "%";
        out.readout = tr("Дней в году ") + to_string(c.days) + tr("   •   Ищем хотя бы одну пару");
        out.theory = tr("В нашем календаре все дни одинаково вероятны. Каждый новый гость выбирает дату "
                     "независимо. Проще сначала найти шанс, что все дни рождения различны.");
        out.formula = tr("P(повтор) = 1 − 1 × (Д−1)/Д × … × (Д−n+1)/Д");
        out.analysis = tr("При числе гостей ") + to_string(s[forecast]) + tr(" шанс разных дат равен ") +
                       percent(100 - p.percent()) + tr(". Остаток ") + percent(p.percent()) +
                       tr(" даёт шанс повтора. Реальные дни рождения распределены неровно.");
        out.hint = p.percent() >= c.target ? tr("Проверь, хватает ли группы на одного меньше.")
                                           : tr("Прибавь гостей и посмотри на расчётный шанс.");
    } else {
        auto w = walk(r);
        out.goal = tr("Оцени шанс финиша в золотой зоне до целого %");
        out.readout = tr("Шагов ") + to_string(w.steps) + tr("   •   Старт в 0   •   Цель ") + w.destination();
        out.theory = tr("Один бросок монеты сдвигает на шаг влево или вправо. В каждую точку ведут пути из двух "
                     "соседних точек. Мы проверяем только место финиша.");
        out.formula = tr("Число путей = 2 в степени числа шагов");
        out.analysis = tr("В цель ведут ") + num(p.wins) + tr(" из ") + num(p.total) + tr(" путей. Шанс равен ") +
                       percent(p.percent()) +
                       tr(". В среднем сдвиг равен нулю, хотя отдельный путь может завести далеко.");
        out.hint = tr("Сложи числа над золотыми точками и раздели на все пути.");
    }
    if (!s[trials])
        out.hint = tr("Выбери размер серии, перейди на «Пуск» и нажми A.");
    if (r.mode == 2)
        out.knobs.push_back({tr("Гостей"), to_string(s[forecast])});
    else
        out.knobs.push_back({tr("Прогноз"), to_string(s[forecast]) + "%"});
    out.knobs.push_back({tr("Серия"), to_string(sizes[s[batch]])});
    out.knobs.push_back({tr("Пуск"), tr("Играть")});
    if (r.cursor == fields(r) - 3)
        out.controls = scaleHelp(r.mode == 2 ? 30 : 101);
    out.action = tr("Выбрать");
    return out;
}

#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &initial) {
    Lab r = initial;
    std::vector<Key> keys;
    auto press = [&](Key k) {
        key(r, k);
        keys.push_back(k);
    };
    if (r.mode == 1) {
        auto g = show(r);
        double stay = odds(r).percent();
        if ((100 - stay) / (g.doors - 1 - g.opened) - g.fee > stay)
            press(A);
        press(Right);
    }
    if (r.mode == 2) {
        while (r.s[forecast] + 5 <= maxGuests(r) && odds(r).percent() < calendar(r).target)
            press(Up);
        while (r.s[forecast] > 1 && odds(r).percent() >= calendar(r).target)
            press(L1);
        while (odds(r).percent() < calendar(r).target && r.s[forecast] < maxGuests(r))
            press(A);
    } else {
        int target = odds(r).rounded();
        while (r.s[forecast] + 10 <= target)
            press(Up);
        while (r.s[forecast] != target)
            press(R1);
    }
    press(Right);
    press(L1);
    press(Right);
    press(A);
    return keys;
}
#endif
} // namespace pocket::lesson
