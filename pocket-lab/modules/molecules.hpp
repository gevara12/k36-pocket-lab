#pragma once

namespace pocket::lesson {
// Token counts use the same order in every chapter.
enum Atom { H, O, C, N };
using Counts = array<int, 4>;
constexpr array<const char *, 4> symbols{"H", "O", "C", "N"};
constexpr array<const char *, 4> atomNames{"Водород", "Кислород", "Углерод", "Азот"};
constexpr Counts valence{1, 2, 4, 3};

struct Bead {
    int type, x, y;
    int parent = 0;
    int order = 1;
};
struct Model {
    const char *name;
    const char *formula;
    int n;
    array<Bead, 11> atoms;
};
// Coordinates are a flat drawing. Every bead after the first has one parent.
constexpr Model models[] = {
    {"Вода", "H₂O", 3, {{{O, 0, -27}, {H, -75, 32}, {H, 75, 32}}}},
    {"Углекислый газ", "CO₂", 3, {{{C, 0, 0}, {O, -92, 0, 0, 2}, {O, 92, 0, 0, 2}}}},
    {"Аммиак", "NH₃", 4, {{{N, 0, -14}, {H, -92, -44}, {H, 0, 58}, {H, 92, -44}}}},
    {"Метан", "CH₄", 5, {{{C, 0, 0}, {H, -88, 0}, {H, 88, 0}, {H, 0, -67}, {H, 0, 67}}}},
    {"Этен",
     "C₂H₄",
     6,
     {{{C, -43, 0}, {C, 43, 0, 0, 2}, {H, -114, -47}, {H, -114, 47}, {H, 114, -47, 1}, {H, 114, 47, 1}}}},
    {"Этан",
     "C₂H₆",
     8,
     {{{C, -47, 0},
       {C, 47, 0},
       {H, -120, 0},
       {H, -47, 65},
       {H, -47, -65},
       {H, 120, 0, 1},
       {H, 47, -65, 1},
       {H, 47, 65, 1}}}},
    {"Метанол",
     "CH₄O",
     6,
     {{{C, -40, 0}, {O, 44, 0}, {H, -111, 0}, {H, -40, 65}, {H, -40, -65}, {H, 110, 50, 1}}}},
    {"Пропан",
     "C₃H₈",
     11,
     {{{C, -80, 0},
       {C, 0, 0},
       {C, 80, 0, 1},
       {H, -139, 0},
       {H, -80, 65},
       {H, -80, -65},
       {H, 0, -65, 1},
       {H, 0, 65, 1},
       {H, 139, 0, 2},
       {H, 80, 65, 2},
       {H, 80, -65, 2}}}},
    {"Этанол",
     "C₂H₆O",
     9,
     {{{C, -83, 0},
       {C, 0, 0},
       {O, 83, 0, 1},
       {H, -143, 0},
       {H, -83, 65},
       {H, -83, -65},
       {H, 0, -65, 1},
       {H, 0, 65, 1},
       {H, 142, 42, 2}}}},
    {"Уксусная кислота",
     "C₂H₄O₂",
     8,
     {{{C, -83, 0},
       {C, 0, 0},
       {O, 0, -68, 1, 2},
       {O, 83, 0, 1},
       {H, -145, 0},
       {H, -83, 65},
       {H, -83, -65},
       {H, 142, 42, 3}}}},
    {"Кислород", "O₂", 2, {{{O, -48, 0}, {O, 48, 0, 0, 2}}}},
    {"Азот", "N₂", 2, {{{N, -48, 0}, {N, 48, 0, 0, 3}}}},
    {"Водород", "H₂", 2, {{{H, -48, 0}, {H, 48, 0}}}},
};
inline const Model &sample(const Lab &r) {
    constexpr int order[] = {12, 10, 11, 0, 1, 2, 3, 4, 6, 9};
    return models[r.mode ? order[r.level] : r.level];
}
inline Counts recipe(const Model &model) {
    Counts total{};
    for (int i = 0; i < model.n; ++i)
        ++total[model.atoms[i].type];
    return total;
}
inline int linksAt(const Lab &r, int i) {
    auto &m = sample(r);
    int sum = i ? r.s[i - 1] : 0;
    for (int j = 1; j < m.n; ++j)
        if (m.atoms[j].parent == i)
            sum += r.s[j - 1];
    return sum;
}
inline int balancedSites(const Lab &r) {
    auto &m = sample(r);
    int n = 0;
    for (int i = 0; i < m.n; ++i)
        n += linksAt(r, i) == valence[m.atoms[i].type];
    return n;
}

enum Token {
    hydrogen,
    oxygen,
    nitrogen,
    water,
    carbonDioxide,
    ammonia,
    methane,
    ethene,
    ethane,
    ethanol,
    propane,
    methanol,
    sugar,
    blank
};
struct Card {
    const char *label;
    Counts atoms;
};
constexpr Card cards[] = {{"H₂", {2, 0, 0, 0}},       {"O₂", {0, 2, 0, 0}},
                          {"N₂", {0, 0, 0, 2}},       {"H₂O", {2, 1, 0, 0}},
                          {"CO₂", {0, 2, 1, 0}},      {"NH₃", {3, 0, 0, 1}},
                          {"CH₄", {4, 0, 1, 0}},      {"C₂H₄", {4, 0, 2, 0}},
                          {"C₂H₆", {6, 0, 2, 0}},     {"C₂H₆O", {6, 1, 2, 0}},
                          {"C₃H₈", {8, 0, 3, 0}},     {"CH₄O", {4, 1, 1, 0}},
                          {"C₆H₁₂O₆", {12, 6, 6, 0}}, {"", {}}};
struct Equation {
    array<Token, 4> terms;
    Counts ratio;
};
constexpr Equation puzzles[] = {{{hydrogen, oxygen, water, blank}, {2, 1, 2, 0}},
                                {{water, blank, hydrogen, oxygen}, {2, 0, 2, 1}},
                                {{nitrogen, hydrogen, ammonia, blank}, {1, 3, 2, 0}},
                                {{methane, oxygen, carbonDioxide, water}, {1, 2, 1, 2}},
                                {{ethene, oxygen, carbonDioxide, water}, {1, 3, 2, 2}},
                                {{ethanol, oxygen, carbonDioxide, water}, {1, 3, 2, 3}},
                                {{propane, oxygen, carbonDioxide, water}, {1, 5, 3, 4}},
                                {{methanol, oxygen, carbonDioxide, water}, {2, 3, 2, 4}},
                                {{carbonDioxide, water, sugar, oxygen}, {6, 6, 1, 6}},
                                {{ethane, oxygen, carbonDioxide, water}, {2, 7, 4, 6}}};
struct Supply {
    int puzzle, a, b;
};
constexpr Supply shelves[] = {{0, 4, 4},  {0, 9, 2},  {2, 3, 9},  {2, 4, 8},  {3, 7, 9},
                              {4, 5, 12}, {5, 3, 13}, {6, 3, 14}, {7, 9, 10}, {9, 7, 20}};
inline const Equation &puzzle(const Lab &r) {
    return puzzles[r.mode == 3 ? shelves[r.level].puzzle : r.level];
}
inline int bundles(const Lab &r, int side) {
    auto p = shelves[r.level];
    return (side ? p.b : p.a) / puzzles[p.puzzle].ratio[side];
}
inline int capacity(const Lab &r) {
    return std::min(bundles(r, 0), bundles(r, 1));
}
inline int bottleneck(const Lab &r) {
    return bundles(r, 0) == bundles(r, 1) ? 2 : int(bundles(r, 0) > bundles(r, 1));
}
inline int stockLeft(const Lab &r, int side) {
    auto p = shelves[r.level];
    return (side ? p.b : p.a) - r.s[0] * puzzle(r).ratio[side];
}
inline string label(Token token, int n) {
    if (token == blank)
        return "";
    return (n == 1 ? string() : to_string(n) + " ") + cards[token].label;
}
inline string equation(const Equation &eq, const Counts &ratio) {
    string out;
    for (int i = 0; i < 4; ++i) {
        if (eq.terms[i] == blank)
            continue;
        if (i == 2)
            out += " → ";
        else if (i % 2)
            out += " + ";
        out += label(eq.terms[i], ratio[i]);
    }
    return out;
}
inline Counts totals(const Lab &r, int side) {
    auto &terms = puzzle(r).terms;
    Counts total{};
    for (int col = side * 2; col < side * 2 + 2; ++col)
        for (int i = 0; i < 4; ++i)
            total[i] += r.s[col] * cards[terms[col]].atoms[i];
    return total;
}
inline int commonFactor(const Lab &r) {
    int factor = 0;
    for (int i = 0; i < 4; ++i)
        factor = std::gcd(factor, r.s[i]);
    return factor;
}
inline int slots(const Lab &r) {
    if (r.mode == 1)
        return sample(r).n - 1;
    if (r.mode == 2)
        return puzzle(r).terms[1] == blank || puzzle(r).terms[3] == blank ? 3 : 4;
    return 4;
}
inline int slot(const Lab &r, int cursor) {
    if (r.mode == 2 && cursor >= 1 && puzzle(r).terms[1] == blank)
        return cursor + 1;
    return cursor;
}
inline int minimum(const Lab &r, int i) {
    return r.mode == 2 && puzzle(r).terms[i] != blank ? 1 : 0;
}
inline int maximum(const Lab &r, int i) {
    if (r.mode == 0)
        return 10;
    if (r.mode == 1)
        return 3;
    if (r.mode == 2)
        return puzzle(r).terms[i] == blank ? 0 : 8;
    if (i == 0)
        return capacity(r);
    if (i == 1)
        return 2;
    return i == 2 ? shelves[r.level].a : shelves[r.level].b;
}
inline void init(Lab &r) {
    r.s.fill(0);
    r.cursor = 0;
    if (r.mode == 2) {
        for (int i = 0; i < 4; ++i)
            r.s[i] = minimum(r, i);
    }
}
inline bool valid(const Lab &r) {
    if (r.cursor < 0 || r.cursor >= slots(r))
        return false;
    int n = r.mode == 1 ? slots(r) : 4;
    for (int i = 0; i < n; ++i)
        if (r.s[i] < minimum(r, i) || r.s[i] > maximum(r, i))
            return false;
    for (int i = n; i < 96; ++i)
        if (r.s[i])
            return false;
    return true;
}
inline Event key(Lab &r, Key k) {
    if (arrow(k)) {
        r.cursor = wrap(r.cursor + delta(k), slots(r));
        return Event::Move;
    }
    if (k != A && k != L1 && k != R1)
        return Event::None;
    int i = slot(r, r.cursor);
    int &n = r.s[i];
    int lo = minimum(r, i);
    int hi = maximum(r, i);
    if (r.mode == 0 || (r.mode == 3 && !i)) {
        int next = n + delta(k);
        if (next < lo || next > hi)
            return Event::Blocked;
        n = next;
    } else {
        n = lo + wrap(n - lo + delta(k), hi - lo + 1);
    }
    return Event::Turn;
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    if (r.mode == 0) {
        auto wanted = recipe(sample(r));
        for (int i = 0; i < 4; ++i)
            if (r.s[i] != wanted[i])
                return false;
        return true;
    }
    if (r.mode == 1)
        return balancedSites(r) == sample(r).n;
    if (r.mode == 2)
        return totals(r, 0) == totals(r, 1) && commonFactor(r) == 1;
    return r.s[0] == capacity(r) && r.s[1] == bottleneck(r) && r.s[2] == stockLeft(r, 0) &&
           r.s[3] == stockLeft(r, 1);
}
inline string instructions(int mode) {
    if (mode == 0)
        return tr("Сосчитай шары каждой буквы в образце. Стрелками выбери элемент. A кладёт один жетон в лоток, "
               "L1 убирает. Индекс в формуле показывает, сколько нужно таких атомов.");
    if (mode == 1)
        return tr("Стрелки перебирают линии. A добавляет штрих, L1 убирает. Число на узле показывает занятые "
               "связи и цель через дробь. Добейся равенства на каждом узле.");
    if (mode == 2)
        return tr("Подбери самые маленькие целые множители перед карточками. Их можно менять, маленькие числа "
               "внутри формул закреплены. Слева и справа должно быть поровну атомов каждой буквы.");
    return tr("Собирай полные наборы по карточке. Найди максимум наборов, выбери запас, который мешает собрать "
           "следующий, и укажи оба остатка. Если не хватает обоих, выбери «Оба».");
}
inline string tally(const Counts &c) {
    string value;
    for (int i = 0; i < 4; ++i) {
        if (!c[i])
            continue;
        if (!value.empty())
            value += "   ";
        value += string(symbols[i]) + " × " + to_string(c[i]);
    }
    return value.empty() ? "0" : value;
}
inline Report report(const Lab &r) {
    Report q;
    auto &s = r.s;
    if (r.mode == 0) {
        auto &m = sample(r);
        auto need = recipe(m);
        q.goal = string(tr("Собери состав по модели   •   ")) + tr(m.name);
        q.readout = tr("В лотке    ") + tally({s[0], s[1], s[2], s[3]});
        q.hint = tr("Считай по буквам. Проверь и те лотки, где цель равна нулю.");
        q.theory = tr("Модель состоит из цветных шаров с буквами элементов. В формуле справа от буквы стоит "
                   "число атомов этого элемента. Одна буква без числа обозначает один атом.");
        q.formula = string(m.formula) + "   →   " + tally(need);
        q.analysis = string(tr(m.name)) + tr(" содержит ") + to_string(m.n) +
                     tr(" атомов в одной модели. У тебя сейчас ") + to_string(s[0] + s[1] + s[2] + s[3]) +
                     tr(" жетонов. Проверь каждую букву отдельно. Лоток показывает состав модели.");
        for (int i = 0; i < 4; ++i)
            q.knobs.push_back({tr(atomNames[i]), to_string(s[i]) + " " + symbols[i]});
        q.action = tr("Добавить");
    } else if (r.mode == 1) {
        auto &m = sample(r);
        auto &a = m.atoms;
        int active = r.cursor + 1;
        int parent = a[active].parent;
        q.goal = string(tr("Восстанови связи   •   ")) + tr(m.name);
        q.readout = tr("Готовые узлы    ") + to_string(balancedSites(r)) + tr(" из ") + to_string(m.n) +
                    tr("    •    Линия ") + symbols[a[parent].type] + tr(" и ") + symbols[a[active].type];
        q.hint = tr("Сверь оба конца линии. У каждого узла нужна своя сумма.");
        q.theory = tr("В модели каждую связь изображает один штрих. Двойная связь занимает два места у каждого "
                   "соседа, тройная три. Все штрихи, касающиеся узла, входят в его сумму.");
        q.formula = "H → 1     O → 2     N → 3     C → 4";
        q.analysis = tr("На концах линии сейчас ") + to_string(linksAt(r, parent)) + tr(" и ") +
                     to_string(linksAt(r, active)) + tr(" штрихов. Нужно ") + to_string(valence[a[parent].type]) +
                     tr(" и ") + to_string(valence[a[active].type]) +
                     tr(". Здесь у узлов заданы соседи. Модель показывает только штрихи.");
        q.controls = tr("←→ линия   A или R1 добавить   L1 убрать");
        q.action = tr("Связать");
    } else if (r.mode == 2) {
        auto &eq = puzzle(r);
        auto l = totals(r, 0), right = totals(r, 1);
        q.goal = tr("Уравняй атомы самыми малыми целыми числами");
        q.readout = equation(eq, {s[0], s[1], s[2], s[3]});
        q.hint = commonFactor(r) > 1 ? tr("Проверь общий делитель и сократи все множители.")
                                     : tr("Сверь по строкам число атомов каждой буквы слева и справа.");
        q.theory = tr("Коэффициент умножает целую карточку. Индексы внутри неё остаются на месте. Чтобы "
                   "сбалансировать схему, уравняй число атомов каждого элемента по обе стороны.");
        q.formula = tr("Атомов = число карточек × индекс элемента");
        int i = 0;
        while (i < 3 && l[i] == right[i])
            ++i;
        if (l == right)
            i = cards[eq.terms[0]].atoms[H] ? H : O;
        q.analysis = string(tr("Сверим ")) + symbols[i] + tr(". Слева ") + to_string(l[i]) + tr(", справа ") +
                     to_string(right[i]) + tr(". Разница по модулю ") + to_string(std::abs(l[i] - right[i])) +
                     tr(". Схема сравнивает только числа атомов. Общий делитель множителей равен ") +
                     to_string(commonFactor(r)) + ".";
        for (int i = 0; i < 4; ++i) {
            if (eq.terms[i] == blank)
                continue;
            q.knobs.push_back({cards[eq.terms[i]].label, "× " + to_string(s[i])});
        }
    } else {
        auto &eq = puzzle(r);
        auto stock = shelves[r.level];
        const char *limits[] = {tr("Первый"), tr("Второй"), tr("Оба")};
        q.goal = tr("Собери максимум наборов. Найди лимит и остатки");
        q.readout = tr("Запасы    ") + to_string(stock.a) + " " + cards[eq.terms[0]].label + "     +     " +
                    to_string(stock.b) + " " + cards[eq.terms[1]].label;
        q.hint = s[0] < capacity(r) ? tr("Хватит на ещё один набор. Добавь его первой кнопкой.")
                                    : tr("Проверь, чего мало для следующего набора, и оба остатка.");
        q.theory = tr("Карточки соединяются целыми наборами. Для каждого запаса раздели стартовое число на "
                   "расход за один набор и округли вниз. Самый маленький результат задаёт предел.");
        q.formula = tr("Остаток = запас − наборы × расход");
        q.analysis = tr("Для первого запаса осталось ") + to_string(stock.a) + " − " + to_string(s[0]) + " × " +
                     to_string(eq.ratio[0]) + " = " + to_string(stockLeft(r, 0)) +
                     tr(". Так же проверь второй запас. Можно собрать лишь столько наборов, сколько допускают "
                     "оба запаса.");
        q.knobs = {{tr("Наборы"), to_string(s[0])},
                   {pick("Limiting stock", "Лимит", "限量试剂"), limits[s[1]]},
                   {tr("Остаток 1"), to_string(s[2])},
                   {tr("Остаток 2"), to_string(s[3])}};
        q.action = tr("Выбрать");
    }
    return q;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &start) {
    Lab r = start;
    std::vector<Key> keys;
    auto set = [&](int goal) {
        int i = slot(r, r.cursor);
        for (int j = 0; j <= maximum(r, i) && r.s[i] != goal; ++j) {
            auto k = r.s[i] < goal ? A : L1;
            key(r, k);
            keys.push_back(k);
        }
    };
    for (int i = 0; i < slots(r); ++i) {
        if (i) {
            key(r, Right);
            keys.push_back(Right);
        }
        if (r.mode == 0)
            set(recipe(sample(r))[i]);
        if (r.mode == 1)
            set(sample(r).atoms[i + 1].order);
        if (r.mode == 2)
            set(puzzle(r).ratio[slot(r, i)]);
        if (r.mode == 3) {
            Counts answer{capacity(r), bottleneck(r), stockLeft(r, 0), stockLeft(r, 1)};
            set(answer[i]);
        }
    }
    return keys;
}
#endif
} // namespace pocket::lesson
