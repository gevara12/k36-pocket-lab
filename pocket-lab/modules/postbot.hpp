#pragma once
#include <bitset>
namespace pocket::lesson {
struct Route {
    const char *cells;
    int budget, shortest;
};
constexpr Route routes[] = {
    {"#......#......#...S+X#......#..#...#..#...#..#..", 4, 2},
    {".#..#..##..S..#...#+.#...#..X...#..#......#.....", 5, 3},
    {".#......#...X..#......#...S+.#......#..#...#..#.", 6, 4},
    {"..#..#...#..+S.##..#..#...X+.#...#..#...#..#....", 7, 5},
    {"..#......#......#.+..+.#..S..X#......#......#..#", 5, 5},
    {"...#..#...+..#...#..+..##.X#S.#...#..#...#..#...", 6, 6},
    {"#..#......S+.....#.+....#......#..X...#......#..", 7, 5},
    {"....#..#.....+#...#+.X...#..#..##S+#..#...#..#..", 8, 8},
    {".#..#...#..X......#+.....#...S..#.+..+.#......#.", 8, 8},
    {".S+..#......+..#..+...#......#...#.+.X.##..#..#.", 12, 12},
    {"..#..#...#..#..##.S+.X#...#..#...#..#...#..#...#", 4, 3},
    {"..#S..#..#.+.#..#...#..#......#...#X.#...#..#..#", 4, 4},
    {"#..#..#...#.X#...#..+..##..#..#...S+.#...#..#...", 6, 5},
    {"#..#...#..#..S#..#...+..#...#..#..X.+.#...#..#..", 6, 6},
    {".#..#..##S+..+#...#......#.X+..##..#..#...#..#..", 6, 8},
    {".#..#...#.+..+.#..#...#..+......#S..#X.#...#..#.", 6, 10},
    {"..#..#....+.X..##..#..#..+..+S...#..#..##..#..#.", 6, 9},
    {"..#..#...S..#...#+.#..X#..#.+.#...+..#..#...#..#", 8, 10},
    {".S+..+#...#......#..#..##.+..+#......#...#X.#..#", 8, 12},
    {"#....+....#+.#.+S+..#...#..#......#.X..+.#...#..", 10, 16},
    {"#..##..#..##..#..#S+.#..##..X..##..#..#...#..#..", 3, 3},
    {".#..#..##..#S.#...#.+#...#X....##..##.##..#..##.", 4, 4},
    {".##.##..#..+X..#...#..#..#+..#..##S.#..##..#..#.", 4, 5},
    {"..#..#...#..+S.##.+#..#.....X#...#..#..##..#..##", 6, 7},
    {"..#..##..#S+##..#...#X.#..#.+.#..##..#..##..#..#", 7, 6},
    {"#..##.#....+.#...#.....##.+X+.#...#.S#...#..#..#", 7, 8},
    {"#..#..##..S+..#..#..#+..#..#X..#..##+.#..##..#..", 6, 8},
    {"###.#..##..+..#......+...#+S#X.##..#..#...#..#..", 7, 8},
    {".#..#S.##..#.+##..#...#..#..+#..#.X....#..###.#.", 7, 7},
    {".###.#..##.+..+##........S+.##...#..#.X##..#..#.", 8, 10},
    {"..#..#...#S+#..##.....##..#.X##..#..##.##..##.##", 4, 4},
    {"..##X##..##..#..##..+..##.#...#..#S+.#..##..#..#", 5, 6},
    {"#..#..#...#.+S....+.#..##X.#..##..#..##..#..##.#", 5, 6},
    {"#..##.##S+##.##....+##..##...+.##.##..X..##..#..", 5, 9},
    {"##..#..#S++...#.....+....#..#.X##..#..##..#..##.", 7, 8},
    {".#S.##.##.+.#.##....+##..#+.##..##..X..##.##..#.", 8, 10},
    {".##..#..S+.....##.+.+.....#.X#...#..#..##..#..##", 6, 6},
    {"S.#..##..#..##.#+.+...##...#.....#+.+.+X##.##..#", 10, 11},
    {"#.##..#.S+...#..#+.+...##..+.+....#..#X.....#..#", 6, 9},
    {"#..#..##.....#+..#.+.+.##+....+.S+#...X..##.##..", 9, 12},
};
constexpr int sub = 12, count = 16, tiles = 48;
inline int length(const Lab &r) {
    return r.mode == 3 ? 16 : 12;
}
inline bool variable(const Lab &r) {
    return r.mode == 3 && (r.lab || r.level >= 6);
}
inline bool star(int mode, int level, int steps) {
    return steps > 0 && steps == routes[mode * 10 + level].shortest;
}
inline int vocabulary(const Lab &r) {
    return variable(r) ? 16 : array<int, 4>{5, 8, 12, 13}[r.mode];
}
inline const Route &route(const Lab &r) {
    return routes[r.mode * 10 + r.level];
}
inline char tile(const Lab &r, int i) {
    if (i < 0 || i >= tiles)
        return '#';
    char c = route(r).cells[i];
    if (!r.lab || c == 'S' || c == 'X' || r.s[24 + i] == 0)
        return c;
    return ".+#"[r.s[24 + i] - 1];
}
inline int next(int from, int dir) {
    if ((dir == 0 && from % 8 == 7) || (dir == 2 && from % 8 == 0))
        return -1;
    return from + array<int, 4>{1, 8, -1, -8}[dir];
}
inline string name(int op) {
    return array<const char *, 16>{"·",  "→",  "↓",  "←",  "↑", "×2", "×3", "×4",
                                   "?→", "?↓", "?←", "?↑", tr("Ф"), "N+", "N−", "×N"}[op];
}
inline string meaning(int op) {
    if (!op)
        return tr("Пустая ячейка");
    if (op <= 4)
        return tr("Шаг ") + name(op);
    if (op <= 7)
        return tr("Повтор следующей команды");
    if (op <= 11)
        return tr("Шаг, если свободно");
    if (op == 12)
        return tr("Выполнить строку Ф");
    if (op == 13)
        return tr("Прибавить 1 к N");
    if (op == 14)
        return tr("Вычесть 1 из N");
    return tr("Повторить N раз");
}
struct Run {
    struct Trace {
        int cell = 0, pc = -1;
        bool skipped = false;
        int memory = 1;
    };
    array<Trace, 205> frames{};
    int n = 0, used = 0, letters = 0, calls = 0, counted = 0, guards = 0, skipped = 0, steps = 0;
    // Shared register. Capture a repeat count once before its body runs.
    int memory = 1;
    bool usedMemory = false, decremented = false;
    std::bitset<tiles> got;
    bool end = false;
    string issue;
    int pos() const { return frames[n].cell; }
    int post = 0;
    void error(const string &s, int pc) {
        if (issue.empty()) {
            issue = s;
            frames[n].pc = pc;
        }
    }
    void execute(const Lab &r, int start, int stop) {
        int reps = 1;
        bool prefix = false;
        for (int p = start; p < stop && issue.empty(); p++) {
            int cmd = r.s[p];
            if (cmd == 0) {
                if (prefix)
                    error(tr("После знака повтора нужна команда."), p - 1);
                continue;
            }
            if ((cmd >= 5 && cmd <= 7) || cmd == 15) {
                if (prefix || p + 1 >= stop) {
                    error(tr("Ставь повтор перед одной командой."), p);
                    return;
                }
                prefix = true;
                reps = cmd == 15 ? memory : cmd - 3;
                if (cmd == 15 && memory > 1)
                    usedMemory = true;
                counted++;
                continue;
            }
            for (int j = 0; j < reps && issue.empty(); j++) {
                if (cmd == 12) {
                    if (start == sub) {
                        error(tr("Внутри Ф нельзя снова вызывать Ф."), p);
                        return;
                    }
                    ++calls;
                    int before = n;
                    execute(r, sub, count);
                    if (n == before)
                        error(tr("Заполни нижнюю строку Ф."), p);
                    continue;
                }
                if (cmd == 13 || cmd == 14) {
                    int after = memory + (cmd == 13 ? 1 : -1);
                    if (after < 1 || after > 4) {
                        error(tr("Переменная N должна быть от 1 до 4."), p);
                        return;
                    }
                    if (n + 1 >= int(frames.size())) {
                        error(tr("Программа слишком длинная."), p);
                        return;
                    }
                    if (cmd == 14)
                        decremented = true;
                    memory = after;
                    int stay = pos();
                    frames[++n] = {stay, p, false, memory};
                    continue;
                }
                bool conditional = cmd >= 8;
                int dest = next(pos(), cmd - (conditional ? 8 : 1));
                bool blocked = tile(r, dest) == '#';
                if (blocked && !conditional) {
                    error(tr("На пути дом или край. Измени шаг ") + to_string(p + 1) + ".", p);
                    return;
                }
                if (n + 1 >= int(frames.size())) {
                    error(tr("Маршрут слишком длинный."), p);
                    return;
                }
                int x = blocked ? pos() : dest;
                if (conditional)
                    guards++;
                if (blocked)
                    skipped++;
                else
                    steps++;
                if (tile(r, x) == '+')
                    got.set(x);
                frames[++n] = {x, p, blocked, memory};
            }
            reps = 1;
            prefix = false;
        }
    }
    explicit Run(const Lab &r) {
        for (int i = 0; i < tiles; i++) {
            if (tile(r, i) == 'S')
                frames[0].cell = i;
            if (tile(r, i) == 'X')
                post = i;
            letters += tile(r, i) == '+';
        }
        for (int i = 0; i < length(r); i++)
            used += r.s[i] != 0;
        execute(r, 0, sub);
        end = pos() == post;
        if (issue.empty()) {
            if (!r.lab && used > route(r).budget)
                issue = tr("Сократи запись. Удали лишние команды по L1.");
            else if (!used)
                issue = tr("Выбери первый шаг и запусти программу по R1.");
            else if (int(got.count()) < letters)
                issue = tr("Посети все конверты, затем вернись на почту.");
            else if (!end)
                issue = tr("Закончи путь на красном почтовом ящике.");
            else if (r.mode == 1 && !counted && !r.lab)
                issue = tr("Поставь ×2, ×3 или ×4 перед повторяемым шагом.");
            else if (r.mode == 2 && (!skipped || guards <= skipped) && !r.lab)
                issue = tr("Проверь путь и на свободной клетке, и у стены.");
            else if (r.mode == 3 && calls < 2 && !r.lab)
                issue = tr("Вызови строку Ф хотя бы дважды.");
            else if (variable(r) && !r.lab && !usedMemory)
                issue = tr("Увеличь N и повтори команду знаком ×N.");
            else if (variable(r) && !r.lab && r.level == 9 && !decremented)
                issue = tr("Примени N−, чтобы уменьшить переменную.");
        }
    }
};
inline void init(Lab &r) {
    r.s[16] = 0;
}
inline bool valid(const Lab &r) {
    if (r.cursor < 0 || r.cursor >= length(r) + int(r.lab) || r.s[16] < 0 || r.s[16] > 1 || r.s[17] < 0 ||
        r.s[17] > 1999999999 || r.s[18] < 0 || r.s[18] >= 48 || r.s[19] < 0 || r.s[19] > 1 ||
        (!r.lab && r.s[19]))
        return false;
    for (int k = 0; k < count; k++)
        if (r.s[k] < 0 || r.s[k] >= vocabulary(r) || (k >= length(r) && r.s[k]))
            return false;
    for (int i = 24; i < 72; i++)
        if (r.s[i] < 0 || r.s[i] > 3 || (!r.lab && r.s[i]))
            return false;
    return !r.won || int(r.moves) == Run(r).steps;
}
inline Event key(Lab &r, Key k) {
    int &x = r.s[r.cursor];
    if (r.lab && r.s[19]) {
        if (arrow(k)) {
            r.s[18] = step(r.s[18], k, 8, 6);
            return Event::Move;
        }
        if (k == A) {
            int t = r.s[18];
            char c = tile(r, t);
            if (c == 'S' || c == 'X')
                return Event::Blocked;
            r.s[24 + t] = c == '.' ? 2 : c == '+' ? 3 : 1;
            return Event::Turn;
        }
        if (k == L1 || k == R1) {
            r.s[19] = 0;
            r.cursor = 0;
            return Event::Move;
        }
        return Event::None;
    }
    if (k == R1) {
        r.s[16] ^= 1;
        r.s[17] = int(r.elapsed % 2000000000);
        return Event::Show;
    }
    if (r.s[16])
        r.s[16] = 0;
    if (k == Left || k == Right) {
        r.cursor = wrap(r.cursor + delta(k), length(r) + int(r.lab));
        return Event::Move;
    }
    if (r.cursor == length(r)) {
        if (k == A) {
            r.s[19] = 1;
            return Event::Move;
        }
        return Event::None;
    }
    if (k == L1)
        x = 0;
    else if (k == A || k == Up || k == Down)
        x = wrap(x + (k == Up ? -1 : 1), vocabulary(r));
    else
        return Event::None;
    return Event::Turn;
}
inline bool pass(const Lab &r) {
    return Run(r).issue.empty();
}
inline int frame(const Lab &r, const Run &z) {
    if (!r.s[16])
        return 0;
    uint64_t t = (r.elapsed + 2000000000ull - uint64_t(r.s[17])) % 2000000000ull;
    return int(std::min<uint64_t>(z.n, t / 305));
}
inline string instructions(int mode) {
    return array<string, 4>{
        tr("Собери все конверты и остановись у красного ящика. Команды выполняются слева направо, строка за "
        "строкой. Стрелка означает один шаг по экрану."),
        tr("Знак ×3 перед стрелкой повторит следующий шаг трижды. Запиши путь короче с помощью хотя бы одного "
        "повтора. Пустая клетка сразу после знака запрещена."),
        tr("Знак ? перед стрелкой пропускает шаг, если путь закрыт. Применяй условие и на свободной клетке, и у "
        "стены. Например, ×4 ?→ доведёт до стены в пределах 4 шагов."),
        tr("Ф вызывает нижнюю строку. В задачах 7–10 есть переменная N от 1 до 4. Сначала N = 1. Команды N+ и "
        "N− меняют её на 1. ×N повторяет следующую команду N раз.")}[mode];
}
inline Report report(const Lab &r) {
    Run z(r);
    Report p;
    string ruleText = array<string, 4>{tr("Доставь письма"), tr("Примени повтор"), tr("Проверь путь у стены и на дороге"),
                                       tr("Вызови Ф хотя бы дважды")}[r.mode];
    if (variable(r))
        ruleText = r.level == 9 ? tr("Ф от 2 раз, N+, N− и ×N") : tr("Ф от 2 раз, увеличь N и примени ×N");
    p.goal = ruleText + tr("  ·  до ") + to_string(route(r).budget) + tr(" команд");
    p.readout = tr("Письма ") + to_string(z.got.count()) + "/" + to_string(z.letters) + tr("   ·   Шаги ") +
                to_string(z.steps) + tr("   ·   Команды ") + to_string(z.used);
    if (!r.lab)
        p.readout += "/" + to_string(route(r).budget);
    if (r.s[16]) {
        int now = frame(r, z);
        std::bitset<tiles> delivered;
        for (int t = 0; t <= now; t++)
            if (tile(r, z.frames[t].cell) == '+')
                delivered.set(z.frames[t].cell);
        p.readout = tr("Письма ") + to_string(delivered.count()) + "/" + to_string(z.letters) + "   ·   " +
                    (now == z.n ? tr("Программа завершена") : tr("Робот в пути"));
        if (now == z.n && !z.issue.empty())
            p.readout = z.issue;
    }
    p.hint = z.issue.empty() ? tr("Маршрут готов. Нажми R1 и проследи за роботом.") : z.issue;
    p.theory = instructions(r.mode);
    p.formula = array<string, 4>{tr("1 стрелка = 1 шаг"), "×3 → = → → →", tr("?→ = шаг вправо, если путь открыт"),
                                 tr("Ф = вызов нижней строки")}[r.mode];
    if (variable(r))
        p.formula = tr("N = 1     N+   ×N   →     даёт два шага вправо");
    p.analysis = tr("В записи ") + to_string(z.used) + tr(" команд. Робот делает ") + to_string(z.steps) +
                 tr(" шагов. Проверок пути ") + to_string(z.guards) + tr(", пропусков ") + to_string(z.skipped) +
                 tr(", вызовов Ф ") + to_string(z.calls) + ". " +
                 (z.issue.empty() ? tr("Все письма у цели.") : z.issue);
    if (z.issue.empty() && !r.lab) {
        p.analysis += star(r.mode, r.level, z.steps)
                          ? tr(" Звезда за кратчайший путь!")
                          : tr(" Звезда за минимум шагов · ") + to_string(route(r).shortest) + ".";
    }
    p.controls = tr("←→ ячейка   ↑↓ команда   L1 стереть   R1 пуск");
    if (r.s[19])
        p.controls = tr("Стрелки перемещают    A меняет клетку    L1 к коду");
    else if (r.lab && r.cursor == length(r))
        p.controls = tr("Нажми A, чтобы менять карту опыта");
    p.action = r.s[19] ? tr("Клетка") : r.cursor == length(r) ? tr("Карта") : tr("Команда");
    return p;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &r) {
    constexpr const char *scripts[][2] = {
        {"RR", ""},       {"DDR", ""},    {"RRUU", ""},       {"LDDLL", ""},    {"URRRD", ""},
        {"UULLDD", ""},   {"RDDDL", ""},  {"RURUURRD", ""},   {"DLLLURUU", ""}, {"RRRDDLLDDRRR", ""},
        {"3R", ""},       {"4D", ""},     {"2R3U", ""},       {"3D3L", ""},     {"4R2D2L", ""},
        {"3U4R3D", ""},   {"4L2U3R", ""}, {"3D3R2U2R", ""},   {"4R3D3L2D", ""}, {"3R2U4R4D3L", ""},
        {"4rD", ""},      {"4d2L", ""},   {"4u2R", ""},       {"4l2D2R", ""},   {"3r2D2RU", ""},
        {"4u2L2DR", ""},  {"4r3DLU", ""}, {"L3u3R2D", ""},    {"3dL3d2L", ""},  {"4r3u3R3D", ""},
        {"FF", "RD"},     {"FF", "RUU"},  {"FF", "LLD"},      {"3F", "RDR"},    {"RRFF", "RRD"},
        {"FF2LFF", "DR"}, {"+xF", "RRD"}, {"+xF+xR", "DDRR"}, {"3F", "xRD+"},   {"3F-xD", "xRU+"},
    };
    std::vector<Key> out;
    int p = 0;
    auto &item = scripts[r.mode * 10 + r.level];
    for (int page = 0; page < 2; page++) {
        int off = page ? sub : 0;
        for (char c : std::string_view(item[page])) {
            while (p < off) {
                out.push_back(Right);
                ++p;
            }
            size_t op = std::string_view(".RDLU234rdluF+-x").find(c);
            if (op >= size_t(vocabulary(r)))
                throw std::runtime_error("Bad reference command");
            for (size_t j = 0; j < op; ++j)
                out.push_back(A);
            off++;
        }
    }
    return out;
}
#endif
} // namespace pocket::lesson
