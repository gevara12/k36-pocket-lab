#pragma once
namespace pocket::lesson {
// Orthographic streets. Only roofs and platform sides recede by a few pixels.
// Both world coordinates follow the corresponding D-pad axes exactly.
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    const Run z(r);
    constexpr Color plaza = 0xcfac7b, paving = 0xf1cd91, red = 0xdd4536;
    auto x = [](int i) { return 36 + 44 * (i % 8); };
    auto y = [](int i) { return 91 + 43 * (i / 8); };
    v.box({9, 62, 366, 310}, 0x2b5a61, 255, 12);
    v.box({15, 73, 354, 261}, 0x765446, 255, 5);
    int show = frame(r, z);
    std::bitset<tiles> collected;
    for (int i = 0; i <= show; i++)
        collected.set(z.frames[i].cell);
    for (int i = 0; i < tiles; ++i) {
        int cx = x(i), cy = y(i);
        char c = tile(r, i);
        v.box({cx - 20, cy - 20, 42, 41}, (i + i / 8) % 2 ? plaza : paving, 255, 3);
        if (c != '#') {
            v.box({cx - 15, cy - 17, 12, 2}, paper, 100);
            v.box({cx + 7, cy + 11, 9, 2}, ink, 49);
        }
        if (c == 'S')
            v.disk(cx, cy, 15, 0x86bfb4);
        if (c == 'X') {
            v.box({cx - 6, cy, 12, 17}, 0x915437);
            v.box({cx - 15, cy - 15, 30, 24}, 0xaa2d2e, 255, 6);
            v.box({cx - 13, cy - 17, 26, 22}, red, 255, 6);
            v.box({cx - 9, cy - 11, 18, 4}, deep);
            v.box({cx - 5, cy - 4, 10, 6}, light, 255, 2);
        }
        if (c == '+' && !collected[i]) {
            v.glow(cx, cy, 22, 20, gold, 170);
            v.box({cx - 15, cy - 10, 30, 22}, 0x865330, 255, 4);
            v.box({cx - 13, cy - 9, 26, 19}, light, 255, 3);
            ui.stroke(cx - 12, cy - 8, cx, cy + 1, 2, 0xb27447);
            ui.stroke(cx + 12, cy - 8, cx, cy + 1, 2, 0xb27447);
            v.disk(cx, cy + 1, 3, red);
        }
        if (c == '#') {
            if (i % 4 == 1) {
                v.box({cx - 20, cy - 20, 42, 41}, 0x739965, 255, 4);
                v.box({cx - 4, cy, 8, 14}, 0x885942);
                v.disk(cx, cy - 3, 17, 0x296d5d);
                v.disk(cx + 2, cy - 7, 14, 0x419769);
                v.disk(cx + 5, cy - 11, 9, 0x85bd62);
            } else {
                v.box({cx - 16, cy - 11, 33, 26}, 0xa0644a, 255, 3);
                v.box({cx - 17, cy - 11, 29, 25}, 0xffdc96);
                v.box({cx - 5, cy + 3, 8, 11}, 0x724544);
                v.box({cx + 6, cy, 5, 6}, 0x44828c);
                v.box({cx - 18, cy - 17, 36, 14}, 0x823c3b, 255, 3);
                v.box({cx - 15, cy - 21, 33, 14}, i % 2 ? 0xb24e38 : 0x326680, 255, 3);
                v.box({cx - 11, cy - 19, 22, 2}, paper, 110);
            }
        }
    }
    for (int i = 1; i <= z.n; i++) {
        int f = z.frames[i - 1].cell, b = z.frames[i].cell;
        if (f != b) {
            int dx = (x(b) - x(f)) / 4, dy = (y(b) - y(f)) / 4;
            ui.stroke(x(f) + dx, y(f) + dy, x(b) - dx, y(b) - dy, 4, i <= show ? 0x007775 : 0x365873,
                      r.s[16] ? 210 : 135);
            v.disk(x(f) + 2 * dx, y(f) + 2 * dy, 3, light);
        }
    }
    if (r.s[19]) {
        int u = r.s[18];
        ui.selected({x(u) - 19, y(u) - 19, 40, 40}, gold);
    } else {
        int pos = z.frames[show].cell, rx = x(pos), ry = y(pos);
        if (r.s[16] && show < z.n) {
            int nextCell = z.frames[show + 1].cell;
            double t = std::min(
                1., double((r.elapsed + 2000000000ull - uint64_t(r.s[17])) % 2000000000ull % 305) / 242.);
            t = t * t * (3 - 2 * t);
            rx += int(std::round((x(nextCell) - rx) * t));
            ry += int(std::round((y(nextCell) - ry) * t));
        }
        int bounce = int(std::sin(ms * .012) * 1.7);
        v.box({rx - 15, ry + 11, 31, 7}, 0x523a34, 161, 4);
        v.disk(rx - 8, ry + 10, 6, ink);
        v.disk(rx + 8, ry + 10, 6, ink);
        ry += bounce;
        v.box({rx - 14, ry - 13, 28, 24}, 0xa7312c, 255, 8);
        v.box({rx - 13, ry - 15, 26, 22}, 0xf2543b, 255, 7);
        v.box({rx - 11, ry - 9, 22, 11}, deep, 255, 5);
        v.disk(rx - 5, ry - 4, 3, gold);
        v.disk(rx + 5, ry - 4, 3, gold);
        v.box({rx - 10, ry - 17, 20, 5}, 0x2c4262, 255, 3);
        v.box({rx - 12, ry - 14, 25, 3}, 0x294378);
        v.box({rx - 6, ry + 4, 12, 4}, paper);
    }
    v.center(Tag,
             r.s[19]   ? tr("Карта · письмо / дом / дорога")
             : r.s[16] ? (tr("Кадр ") + to_string(show) + " / " + to_string(z.n) +
                          (z.frames[show].skipped ? tr("   ·   пропуск") : ""))
             : r.lab   ? string(tr("От робота к красному ящику"))
                       : tr("Звезда за кратчайший путь · ") + to_string(route(r).shortest),
             192, 353, light, 349);
    v.box({383, 62, 248, 312}, cloth, 255, 10);
    v.text(Tag, tr("Программа"), 395, 81, gold);
    v.right(Fine, r.lab ? tr("Опыт") : to_string(z.used) + " / " + to_string(route(r).budget), 617, 81,
            r.lab || z.used <= route(r).budget ? light : coral);
    for (int i = 0; i < length(r); i++) {
        int px = 393 + 58 * (i % 4), py = 99 + 46 * (i / 4) + (i >= 12 ? 23 : 0);
        if (i == sub)
            v.text(Fine, tr("Процедура Ф"), 395, 246, mint);
        bool active = !r.s[16] && i == r.cursor;
        bool running = r.s[16] && i == z.frames[show].pc;
        v.box({px, py, 52, 40}, active ? gold : running ? mint : night, 255, 7);
        v.center(Stat, name(r.s[i]), px + 26, py + 20,
                 (active || running) ? ink
                 : !r.s[i]           ? quiet
                                     : light,
                 47);
    }
    if (variable(r)) {
        v.right(Tag, "N = " + to_string(r.s[16] ? z.frames[show].memory : z.memory), 617, 246, gold, 87);
    }
    if (r.mode < 3) {
        v.center(Tag, array<string, 3>{"→ ↓ ← ↑", "×3 →  =  → → →", tr("?→   если путь свободен")}[r.mode], 505,
                 256, mint, 221);
        v.center(Fine,
                 r.mode == 0   ? tr("Собери все конверты")
                 : r.mode == 1 ? tr("Знак перед командой")
                               : tr("Иначе пропусти шаг"),
                 505, 283, quiet, 218);
    }
    bool map = r.lab && r.cursor == length(r);
    v.center(Tag, map ? tr("Редактор карты") : meaning(r.s[r.cursor]), 506, 323, gold, 226);
    if (r.lab) {
        v.box({393, 339, 226, 26}, map ? gold : night, 255, 6);
        v.center(Fine, tr("Карта после последней ячейки"), 506, 352, map ? ink : mint, 220);
    } else
        v.center(Fine,
                 r.s[16]       ? tr("R1 снова к записи")
                 : variable(r) ? tr("N от 1 до 4  ·  старт с 1")
                               : tr("L1 очистит ячейку"),
                 506, 352, quiet, 216);
}
} // namespace pocket::lesson
