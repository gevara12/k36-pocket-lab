#pragma once

namespace pocket::lesson {
// A board game with letter tiles. A pair is stored as the number of lowercase
// letters. The order of the two tiles only matters on the edge of the grid.
constexpr array<const char *, 3> colours{"Алый", "Розовый", "Белый"};
inline string pairName(int pair, bool spots = false) {
    constexpr const char *letters[] = {"AA", "Aa", "aa"};
    constexpr const char *dots[] = {"BB", "Bb", "bb"};
    return spots ? dots[pair] : letters[pair];
}
inline int tile(int pair, int side) {
    return pair == 2 || (pair == 1 && side == 1);
}
inline int flowerType(int pair, bool blend) {
    return pair == 2 ? 2 : blend ? pair : 0;
}
inline int gridCell(int rowParent, int columnParent, int index) {
    return tile(rowParent, index / 2) + tile(columnParent, index % 2);
}
inline array<int, 3> counts(int left, int top) {
    array<int, 3> cells{};
    for (int i = 0; i < 4; ++i)
        ++cells[gridCell(left, top, i)];
    return cells;
}
inline int visibleCount(int left, int top) {
    return 4 - counts(left, top)[2];
}

struct TilePair {
    int left, right;
};
struct Bouquet {
    int a, b, c;
    bool blend;
};
inline Bouquet bouquet(const Lab &r) {
    constexpr Bouquet sets[] = {{0, 2, 2, false}, {2, 0, 1, false}, {1, 2, 0, false}, {2, 1, 2, false},
                                {1, 1, 2, false}, {1, 0, 2, true},  {2, 1, 0, true},  {1, 2, 1, true},
                                {0, 1, 1, true},  {2, 2, 1, true}};
    return sets[r.level];
}
inline int bouquetPair(const Lab &r, int i) {
    auto b = bouquet(r);
    return i == 0 ? b.a : i == 1 ? b.b : b.c;
}
inline TilePair example(const Lab &r) {
    constexpr TilePair examples[] = {{0, 0}, {2, 2}, {0, 2}, {2, 0}, {0, 1},
                                     {1, 0}, {2, 1}, {1, 2}, {1, 1}, {1, 1}};
    return examples[r.level];
}
inline int columnTile(const Lab &r, int x) {
    return tile(example(r).right, r.level == 9 ? 1 - x : x);
}
inline int cellAnswer(const Lab &r, int i) {
    return tile(example(r).left, i / 2) + columnTile(r, i % 2);
}
inline TilePair ancestry(const Lab &r) {
    constexpr TilePair records[] = {{2, 2}, {0, 2}, {1, 2}, {0, 0}, {2, 1},
                                    {1, 1}, {1, 0}, {2, 0}, {0, 1}, {1, 2}};
    return records[r.level];
}
inline int childRequest(const Lab &r) {
    constexpr int child[] = {2, 1, 2, 0, 1, 2, 1, 0, 0, 0};
    return child[r.level];
}
inline int inheritedClue(const Lab &r) {
    // In the two red/red cases, one observed lowercase tile breaks symmetry.
    return r.level == 6 ? 0 : r.level == 8 ? 1 : -1;
}
inline array<int, 4> combined(int red, int dotted) {
    return {red * dotted, red * (4 - dotted), (4 - red) * dotted, (4 - red) * (4 - dotted)};
}
inline array<int, 4> targetCounts(const Lab &r) {
    constexpr TilePair targets[] = {{4, 4}, {4, 2}, {2, 4}, {0, 3}, {3, 0},
                                    {2, 2}, {3, 4}, {2, 3}, {3, 2}, {3, 3}};
    auto t = targets[r.level];
    return combined(t.left, t.right);
}
inline array<int, 4> actualCounts(const Lab &r) {
    auto &s = r.s;
    return combined(visibleCount(s[0], s[1]), visibleCount(s[2], s[3]));
}
inline int slots(const Lab &r) {
    return r.mode == 1 || r.mode == 3 ? 4 : 3;
}
inline int choices(const Lab &r, int i) {
    if (r.mode == 0)
        return bouquet(r).blend ? 4 : 3;
    if (r.mode == 1)
        return 4;
    return r.mode == 2 && i == 2 ? 6 : 3;
}
inline void init(Lab &r) {
    r.s.fill(0);
    r.cursor = 0;
    if (r.mode == 3) {
        r.s[0] = 2;
        r.s[1] = 2;
        r.s[2] = 2;
        r.s[3] = 2;
    }
}
inline bool valid(const Lab &r) {
    if (r.cursor < 0 || r.cursor >= slots(r))
        return false;
    for (int i = 0; i < slots(r); ++i)
        if (r.s[i] < 0 || r.s[i] >= choices(r, i))
            return false;
    for (int i = slots(r); i < 96; ++i)
        if (r.s[i])
            return false;
    return true;
}
inline Event key(Lab &r, Key k) {
    if (arrow(k)) {
        r.cursor = r.mode == 1 ? step(r.cursor, k, 2, 2) : wrap(r.cursor + delta(k), slots(r));
        return Event::Move;
    }
    if (k != A && k != L1 && k != R1)
        return Event::None;
    int &selected = r.s[r.cursor];
    selected = wrap(selected + delta(k), choices(r, r.cursor));
    return Event::Turn;
}
inline int answerColour(const Lab &r, int i) {
    int choice = r.s[i];
    if (!choice)
        return -1;
    if (bouquet(r).blend)
        return choice - 1;
    return choice == 1 ? 0 : 2;
}
inline bool supportsFamily(const Lab &r) {
    auto a = ancestry(r);
    auto &s = r.s;
    int known = inheritedClue(r);
    if (known >= 0 && !s[known])
        return false;
    return flowerType(a.left, false) == flowerType(s[0], false) &&
           flowerType(a.right, false) == flowerType(s[1], false) &&
           counts(s[0], s[1]) == counts(a.left, a.right);
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    if (r.mode == 0) {
        for (int i = 0; i < 3; ++i)
            if (answerColour(r, i) != flowerType(bouquetPair(r, i), bouquet(r).blend))
                return false;
        return true;
    }
    if (r.mode == 1) {
        for (int i = 0; i < 4; ++i)
            if (r.s[i] != 1 + cellAnswer(r, i))
                return false;
        return true;
    }
    if (r.mode == 2) {
        return supportsFamily(r) && r.s[2] == 1 + counts(r.s[0], r.s[1])[childRequest(r)];
    }
    return actualCounts(r) == targetCounts(r);
}
inline string instructions(int mode) {
    if (mode == 0)
        return tr("Рассмотри буквы у каждого цветка и выбери окраску. Если А сильнее, одной большой буквы "
               "хватает для алого цвета. При смешении Aa даёт розовый.");
    if (mode == 1)
        return tr("Стрелками ходи по решётке. Возьми букву слева и сверху, поставь их пару в клетку. Большую "
               "букву пиши первой. Заполни все четыре клетки и проверь ответ.");
    if (mode == 2)
        return tr("Восстанови пары букв у двух цветов по окраске и таблице потомков. Если есть подсказка про "
               "букву, учти её. Укажи число клеток нужного типа из четырёх.");
    return tr("Меняй буквы двух цветов. A даёт алый цвет, B даёт крапинки. Соедини каждую клетку первой решётки "
           "с каждой клеткой второй. Добейся цели во всех четырёх строках.");
}
inline string summary(const array<int, 3> &group) {
    return "AA × " + to_string(group[0]) + "    Aa × " + to_string(group[1]) + "    aa × " +
           to_string(group[2]);
}
inline Report report(const Lab &r) {
    Report q;
    auto &s = r.s;
    if (r.mode == 0) {
        bool blend = bouquet(r).blend;
        q.goal = tr("Раскрась букет   •   ") + pairName(bouquetPair(r, 0)) + "     " +
                 pairName(bouquetPair(r, 1)) + "     " + pairName(bouquetPair(r, 2));
        q.readout = blend ? tr("Смешение   •   AA алый    Aa розовый    aa белый")
                          : tr("А сильнее   •   AA и Aa алые    aa белый");
        q.theory = tr("В бумажном саду два аллеля записаны буквами. Их пара называется генотипом, видимый цвет "
                   "— признаком. Правило для смешанной пары зависит от сорта.");
        q.formula =
            blend ? tr("AA → алый     Aa → розовый     aa → белый") : tr("Есть A → алый     только aa → белый");
        q.hint = blend ? tr("Смешанную пару закрась розовым. Проверь все три цветка.")
                       : tr("Для алого хватает одной большой A. Проверь все цветки.");
        int active = bouquetPair(r, r.cursor);
        q.analysis = tr("У выбранного цветка ") + pairName(active) + tr(". Больших букв ") + to_string(2 - active) +
                     tr(". Правило сорта даёт цвет «") + tr(colours[flowerType(active, blend)]) +
                     tr("». В нашем саду цвет зависит только от этой пары.");
        for (int i = 0; i < 3; ++i) {
            int colour = answerColour(r, i);
            q.knobs.push_back({tr("Цветок ") + to_string(i + 1), colour < 0 ? "?" : tr(colours[colour])});
        }
        q.action = tr("Красить");
    } else if (r.mode == 1) {
        auto e = example(r);
        int filled = 0;
        for (int i = 0; i < 4; ++i)
            filled += s[i] != 0;
        q.goal = tr("Заполни решётку Пеннета");
        q.readout = pairName(e.left) + tr(" слева   ×   ") + (r.level == 9 ? "aA" : pairName(e.right)) +
                    tr(" сверху      •      Заполнено ") + to_string(filled) + tr(" из 4");
        q.theory = tr("Каждая сторона даёт одну из своих двух букв с равными шансами. Решётка соединяет буквы "
                   "попарно. Даже одинаковые буквы занимают отдельные строки или столбцы.");
        q.formula = tr("Доля типа = число его клеток ÷ 4");
        q.hint = tr("Сложи буквы слева и сверху в каждой клетке. Aa = aA.");
        auto c = counts(e.left, e.right);
        q.analysis =
            tr("У этой пары клеток Aa получается ") + to_string(c[1]) + tr(" из 4. Это ") + to_string(c[1] * 25) +
            tr("% всех вариантов. Четыре клетки показывают шансы. Маленькие букеты по составу бывают разными.");
        q.controls = tr("Стрелки • клетка    A или R1 • пара    L1 • назад");
    } else if (r.mode == 2) {
        auto a = ancestry(r);
        auto target = counts(a.left, a.right);
        q.goal = tr("Найди родителей и долю ") + pairName(childRequest(r)) + tr(" в решётке");
        q.readout = tr("Запись сада    •    ") + summary(target);
        q.theory = tr("У алого цветка возможны пары AA и Aa. У белого только aa. Сверяем все четыре клетки "
                   "решётки с записью сада. Запись показывает все равновероятные варианты.");
        q.formula = tr("Клетка aa возможна, если оба могут дать a");
        q.hint = supportsFamily(r) ? tr("Сосчитай нужные клетки в решётке и укажи долю.")
                                   : tr("Сверь оба цвета, подсказку и числа AA, Aa, aa с записью.");
        auto g = counts(s[0], s[1]);
        q.analysis = tr("Для пары ") + pairName(s[0]) + " × " + pairName(s[1]) + tr(" получается ") + summary(g) +
                     tr(". При совпадении с записью проверь цвета и подсказку о букве в паре.");
        q.knobs = {{tr("Родитель 1"), pairName(s[0])},
                   {tr("Родитель 2"), pairName(s[1])},
                   {pairName(childRequest(r)) + tr(" из 4"), s[2] ? to_string(s[2] - 1) + "/4" : "?"}};
    } else {
        int red = visibleCount(s[0], s[1]);
        int dotted = visibleCount(s[2], s[3]);
        q.goal = tr("Собери 16 сочетаний   •   Клумба ") + to_string(r.level + 1);
        q.readout = tr("Родитель 1    ") + pairName(s[0]) + pairName(s[2], true) + tr("     ×     Родитель 2    ") +
                    pairName(s[1]) + pairName(s[3], true);
        q.theory = tr("Окраска и крапинки выбираются независимо. Одной A достаточно для алого цвета, одной B "
                   "для крапинок. Каждая из четырёх клеток цвета сочетается с четырьмя клетками узора.");
        q.formula = tr("P(алый и в крапинку) = P(алый) × P(крапинки)");
        q.analysis = tr("Алых клеток ") + to_string(red) + tr(" из 4, с крапинками ") + to_string(dotted) +
                     tr(" из 4. Вместе ") + to_string(red) + " × " + to_string(dotted) + " = " +
                     to_string(red * dotted) +
                     tr(" из 16. Такое умножение работает при независимом выборе признаков.");
        q.hint = tr("Сложи две алые цели и раздели на 4. Так же найди узор.");
        q.knobs = {{tr("Цвет 1"), pairName(s[0])},
                   {tr("Цвет 2"), pairName(s[1])},
                   {tr("Узор 1"), pairName(s[2], true)},
                   {tr("Узор 2"), pairName(s[3], true)}};
    }
    return q;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &initial) {
    Lab r = initial;
    int combinations = 1;
    for (int i = 0; i < slots(r); ++i)
        combinations *= choices(r, i);
    for (int index = 0; index < combinations; ++index) {
        int code = index;
        for (int i = 0; i < slots(r); ++i) {
            r.s[i] = code % choices(r, i);
            code /= choices(r, i);
        }
        if (pass(r)) {
            std::vector<Key> keys;
            for (int i = 0; i < slots(r); ++i) {
                if (i)
                    keys.push_back(r.mode == 1 && i == 2 ? Down : Right);
                int pos = r.mode == 1 && i > 1 ? 5 - i : i;
                int steps = wrap(r.s[pos] - initial.s[pos], choices(r, pos));
                for (int j = 0; j < steps; ++j)
                    keys.push_back(A);
            }
            return keys;
        }
    }
    return {};
}
#endif
} // namespace pocket::lesson
