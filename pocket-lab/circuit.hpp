#pragma once
#include "electricity.hpp"

namespace pocket {
struct Plan {
    int trunk, a, b, c, closed, volts;
    const char *ohms; // 1, 2 and 4 denote 6, 12 and 24 ohms.
};
inline constexpr array<Plan, 40> lessons{
    {{0, 1, 0, 0, 1, 6, "2"},      {0, 2, 0, 0, 1, 6, "22"},    {0, 2, 0, 0, 1, 9, "12"},
     {0, 3, 0, 0, 1, 9, "222"},    {1, 1, 0, 0, 1, 6, "24"},    {0, 3, 0, 0, 1, 12, "124"},
     {1, 2, 0, 0, 1, 12, "112"},   {1, 3, 0, 0, 1, 12, "2222"}, {1, 2, 0, 0, 1, 9, "142"},
     {1, 3, 0, 0, 1, 12, "4121"},  {0, 1, 1, 0, 3, 6, "22"},    {0, 1, 1, 0, 1, 6, "22"},
     {0, 1, 1, 0, 2, 9, "24"},     {0, 1, 1, 0, 3, 6, "42"},    {0, 1, 1, 1, 7, 6, "222"},
     {0, 1, 1, 1, 5, 6, "122"},    {0, 1, 1, 1, 6, 9, "124"},   {0, 1, 1, 1, 2, 12, "224"},
     {0, 1, 1, 1, 3, 9, "421"},    {0, 1, 1, 1, 7, 12, "124"},  {1, 1, 1, 0, 3, 6, "222"},
     {1, 1, 1, 0, 2, 6, "222"},    {0, 2, 1, 0, 3, 9, "222"},   {1, 1, 2, 0, 3, 9, "1124"},
     {0, 2, 2, 0, 1, 6, "2124"},   {1, 1, 1, 1, 5, 12, "1224"}, {1, 2, 1, 0, 2, 9, "2142"},
     {0, 1, 2, 2, 7, 12, "24122"}, {1, 1, 2, 1, 3, 9, "22142"}, {1, 2, 1, 2, 7, 12, "124241"},
     {0, 1, 0, 0, 1, 6, "4"},      {0, 2, 0, 0, 1, 6, "12"},    {0, 1, 1, 0, 3, 6, "42"},
     {0, 2, 0, 0, 1, 12, "44"},    {0, 1, 1, 1, 7, 6, "124"},   {1, 1, 1, 0, 3, 9, "422"},
     {1, 1, 1, 0, 3, 6, "112"},    {0, 2, 2, 0, 3, 12, "4422"}, {1, 2, 1, 0, 3, 9, "1241"},
     {1, 1, 1, 1, 7, 12, "2124"}}};
inline Circuit assemble(Plan p, int rotation) {
    Circuit c;
    c.rotation = rotation;
    c.volts = p.volts;
    c.common = p.trunk;
    c.branches = p.c ? 3 : p.b ? 2 : 1;
    auto at = [&](int x, int y) {
        for (int n = 0; n < rotation; n++) {
            int t = x;
            x = 6 - y;
            y = t;
        }
        return y * 7 + x;
    };
    auto add = [&](int x, int y, Part type, int ends, int setting = 0) {
        int i = at(x, y);
        auto &e = c.parts[i];
        e.part = type;
        e.ends = rotateBits(ends, rotation);
        e.positive = (1 + rotation) % 4;
        if (type == Part::Lamp) {
            e.bulb = c.bulbs++;
            char r = p.ohms[e.bulb];
            setting = r == '1' ? 0 : r == '2' ? 1 : 2;
        }
        if (type == Part::Cell)
            c.source = i;
        c.goal[i] = setting;
    };
    constexpr int N = 1, E = 2, S = 4, W = 8;
    add(0, 0, Part::Lead, E | S);
    add(6, 0, Part::Lead, W | S);
    for (int x = 1; x <= 5; x++)
        add(x, 0, x == 3 ? Part::Cell : Part::Lead, E | W);
    int firstRow = 8 - c.branches * 2;
    for (int y = 1; y <= 6; ++y) {
        bool branch = y >= firstRow && !(y % 2);
        int vertical = N | (y == 6 ? 0 : S);
        add(0, y, y == 1 && p.trunk ? Part::Lamp : Part::Lead, vertical | (branch ? E : 0));
        add(6, y, Part::Lead, vertical | (branch ? W : 0));
        if (!branch)
            continue;
        int row = (y - firstRow) / 2;
        int count = array<int, 3>{p.a, p.b, p.c}[row];
        int sw = row == 1 ? 4 : 2;
        c.switches[row] = at(sw, y);
        for (int x = 1; x <= 5; ++x) {
            bool lamp = count == 1 ? x == 3 : count == 2 ? (x == 1 || x == 5) : x % 2 == 1;
            if (x == sw)
                add(x, y, Part::Switch, E | W, (p.closed >> row) & 1);
            else
                add(x, y, lamp ? Part::Lamp : Part::Lead, E | W);
        }
    }
    return c;
}
inline const Circuit &schematic(int index) {
    static const auto all = [] {
        array<Circuit, 43> a{};
        for (int i = 0; i < 40; ++i) {
            int turn = i % 10 < 3 ? 0 : (i % 10 + i / 10) % 4;
            a[i] = assemble(lessons[i], turn);
        }
        for (int i = 0; i < 3; ++i)
            a[40 + i] = assemble(lessons[array<int, 3>{1, 10, 20}[i]], 0);
        return a;
    }();
    return all.at(index);
}
struct Round : BaseRound {
    Settings dial{};
    bool lab = false;
    int volts = 6;
    int number() const { return lab ? 40 + mode : mode * 10 + level; }
    const Plan &plan() const { return lessons[lab ? array<int, 3>{1, 10, 20}[mode] : number()]; }
    const Circuit &board() const { return schematic(number()); }
    Meter measure() const { return board().read(dial, volts); }
    Meter goal() const { return board().read(board().goal, board().volts); }
    bool matches(const Meter &a) const {
        if (lab || a.fault || a.loose)
            return false;
        auto b = goal();
        return a.lit == b.lit && (mode != 3 || std::abs(a.total - b.total) < epsilon);
    }
    bool active(int i) const {
        Part p = board().parts[i].part;
        if (p == Part::Cell)
            return lab;
        if (p == Part::Lamp)
            return lab || mode == 3;
        if (p == Part::Lead)
            return !lab;
        return p == Part::Switch;
    }
    void jump(int d) {
        for (int n = 0; n < wires; ++n) {
            cursor = wrap(cursor + d, wires);
            if (active(cursor))
                break;
        }
    }
    void experiment(int kind) {
        *this = {};
        init(kind, 0, 1);
        lab = true;
        dial = board().goal;
        volts = board().volts;
        cursor = board().lampAt(0);
    }
    void deal(int m, int l, uint32_t s) {
        *this = {};
        init(m, l, s);
        const auto &b = board();
        volts = b.volts;
        dial = b.goal;
        Random r(41 + number() * 10007);
        array<int, wires> leads{};
        int n = 0;
        cursor = -1;
        for (int i = 0; i < wires; i++) {
            auto &part = b.parts[i];
            if (part.part == Part::Lead)
                leads[n++] = i;
            if (part.part == Part::Switch && mode != 3 && (cursor == -1 || level > 3 || mode == 1)) {
                dial[i] ^= 1;
                if (cursor < 0)
                    cursor = i;
            }
            if (part.part == Part::Lamp && mode == 3) {
                dial[i] = 1;
                if (cursor < 0 && dial[i] != b.goal[i])
                    cursor = i;
            }
        }
        r.shuffle(leads, n);
        int broken = mode == 3 ? std::max(0, level - 4) : level;
        for (int k = 0; k < broken; k++) {
            int i = leads[k];
            int ends = b.parts[i].ends;
            dial[i] = ends == 5 || ends == 10 ? 1 : 1 + r.next(3);
        }
        if (broken)
            cursor = leads[0];
        if (cursor < 0)
            jump(1);
        if (matches(measure())) {
            cursor = b.lampAt(0);
            dial[cursor] = (dial[cursor] + 1) % 3;
        }
    }
    template <class C> void detail(C &c) {
        c(dial);
        c(volts);
    }
    bool valid() const {
        if (lab || cursor < 0 || cursor >= wires || volts != board().volts)
            return false;
        for (int i = 0; i < wires; ++i) {
            auto &e = board().parts[i];
            if (dial[i] > 3 || (e.part == Part::Switch && dial[i] > 1) ||
                (e.part == Part::Lamp && mode == 3 && dial[i] > 2) ||
                (!active(i) && dial[i] != board().goal[i]))
                return false;
        }
        return !won || matches(measure());
    }
    Meter compare(bool parallel) const {
        const Circuit &pair = schematic(parallel ? 41 : 40);
        auto d = pair.goal;
        for (int i = 0; i < 2; i++)
            d[pair.lampAt(i)] = dial[board().lampAt(i)];
        return pair.read(d, volts);
    }
    Event key(Key k) {
        if (won)
            return Event::None;
        if (arrow(k)) {
            for (int n = 0; n < 7; n++) {
                cursor = step(cursor, k, 7, 7);
                if (board().parts[cursor].part != Part::Empty)
                    break;
            }
            return Event::Move;
        }
        if (k == L1 || k == R1) {
            jump(delta(k));
            return Event::Move;
        }
        if (k == Y && lab) {
            experiment(wrap(mode + 1, 3));
            return Event::Show;
        }
        if (k == Y && !lab)
            return matches(measure()) ? win() : Event::Miss;
        if (k != A)
            return Event::None;
        if (!active(cursor))
            return Event::Blocked;
        auto &v = dial[cursor];
        auto &piece = board().parts[cursor];
        switch (piece.part) {
        case Part::Lead:
            v = (v + 1) % (piece.ends == 5 || piece.ends == 10 ? 2 : 4);
            break;
        case Part::Lamp:
            v = (v + 1) % (lab ? 4 : 3);
            break;
        case Part::Switch:
            v ^= 1;
            break;
        case Part::Cell:
            volts = volts % 12 + 3;
            break;
        default:
            return Event::None;
        }
        count();
        return Event::Turn;
    }
};
} // namespace pocket
