#pragma once
namespace pocket::lesson {
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    const auto &f = frameFor(r);
    int n = f.n;
    int cursor = r.cursor, stage = r.s[21], weight = load(r);
    bool changeWeight = cursor == f.options();
    constexpr Color sky = 0x73afc8, steel = 0xc7d9e4, wood = 0xecab58, rope = 0x94eef3;
    v.box({8, 62, 624, 212}, sky, 255, 10);
    for (int j = 0; j < 7; j++)
        v.box({8, 88 + 24 * j, 624, 25}, 0xffdc99, 18 + 20 * j);
    v.glow(519, 108, 52, 51, 0xffda74, 155);
    v.disk(519, 108, 25, 0xffe896);
    for (int i = 0; i < 7; i++) {
        int x = 44 + i * 85, y = 103 + (i * 117) % 26;
        ui.stroke(x - 21, y + 22, x + 23, y + 22, 44, 0x6c98a4);
        v.disk(x, y + 11, 39, 0x6c98a4);
        v.box({x - 32, y + 22, 67, 65}, 0x6c98a4);
    }
    v.box({8, 151, 624, 115}, 0x466970);
    v.box({8, 221, 624, 54}, 0x286478);
    for (int i = 0; i < 24; i++) {
        int x = 31 + (i * 53 + int(ms / 77)) % 560;
        v.box({x, 224 + (i * 13) % 48, 11 + i % 9, 2}, 0x80c6bf, 142, 1);
    }
    int deck = f.points[n + 1].y < 0 ? 129 : 218;
    double highest = 0.;
    for (int i = n + 1; i <= 2 * n; i++)
        highest = std::max(highest, std::abs(f.points[i].y));
    // Keep member directions true, even when the introductory span is short.
    double scale = std::min(492. / n, (deck == 129 ? 132. : 140.) / highest);
    auto x = [&](int i) { return int(std::lround(320 + scale * (f.points[i].x - .5 * n))); };
    auto y = [&](int i) { return int(std::lround(deck - f.points[i].y * scale)); };
    int shore = x(0) - 5;
    for (int k = 0; k < 2; k++) {
        int x = k ? 632 - shore : 8;
        v.box({x, deck + 8, shore, 266 - deck}, 0x804f40);
        v.box({x, deck + 8, shore, 13}, 0xc88956);
        for (int j = 0; j < 4; j++) {
            int left = k ? x + 11 + j * 10 : 8;
            v.box({left, deck + 23 + j * 12, shore - 11 - j * 10, 11}, 0x9a6646, 235, 3);
        }
        v.box({x + 5, deck - 5, shore - 10, 16}, 0x6c8461, 255, 4);
    }
    v.box({48, deck, 544, 11}, 0x162f42);
    v.box({48, deck, 544, 4}, 0xf6d89f);
    v.box({x(0) - 21, deck + 10, 47, 13}, steel, 255, 4);
    v.box({x(n) - 21, deck + 17, 42, 4}, steel);
    for (int dx : {-12, 0, 12})
        v.disk(x(n) + dx, deck + 14, 5, ink);
    auto member = [&](int idx) {
        int type = r.s[idx];
        auto e = f.bars[idx];
        int xa = x(e.a), ya = y(e.a), xb = x(e.b), yb = y(e.b);
        auto peaks = extremes(f, idx, weight);
        double loadAt = f.force[stage][idx] * weight;
        Color c = type == 1 ? wood : type == 3 ? rope : steel;
        bool safe = peaks.ok(type);
        if (type == 0) {
            for (int j = 0; j < 7; ++j) {
                double a = j / 7., b = a + .074;
                ui.stroke(xa + (xb - xa) * a, ya + (yb - ya) * a, xa + (xb - xa) * b, ya + (yb - ya) * b, 3,
                          light, 155);
            }
        } else {
            double w = type == 4 ? 12 : type == 3 ? 4 : 8;
            ui.stroke(xa, ya + 2, xb, yb + 2, w + 3, 0x183d4c);
            ui.stroke(xa, ya, xb, yb, w, c);
            if (type == 4)
                ui.stroke(xa, ya, xb, yb, 3, 0x5e7384);
            if (type == 3 && loadAt < -.001)
                ui.stroke(xa, ya, xb, yb, 5, coral);
        }
        int cx = (xa + xb) / 2, cy = (ya + yb) / 2;
        if (idx == cursor || (!safe && type)) {
            v.disk(cx, cy, 13, deep);
            v.disk(cx, cy, 11, idx == cursor ? gold : coral);
            v.center(Fine, idx == cursor ? to_string(idx + 1) : "!", cx, cy, ink);
        } else {
            v.disk(cx, cy, 5, deep);
            v.disk(cx, cy, 3, type ? (loadAt < -.001 ? 0xff9982 : mint) : light);
        }
    };
    for (int idx = 0; idx < f.options(); idx++)
        if (idx != cursor)
            member(idx);
    if (!changeWeight)
        member(cursor);
    for (int i = 0; i <= 2 * n; i++) {
        v.disk(x(i), y(i), 5, deep);
        v.disk(x(i), y(i), 2, light);
    }
    int tx = x(stage);
    constexpr Color redPaint = 0xc44538;
    auto truck = [&] {
        int y0 = deck - 19;
        v.box({tx - 27, y0 - 10, 34, 22}, 0x9d4836, 255, 3);
        v.box({tx - 25, y0 - 8, 30, 17}, 0xe99942, 255, 2);
        v.box({tx + 7, y0 - 4, 18, 17}, redPaint, 255, 4);
        v.box({tx + 10, y0 - 2, 11, 7}, 0x91def7, 255, 2);
        v.box({tx - 25, y0 + 8, 51, 6}, redPaint, 255, 2);
        for (int k : {-14, 15}) {
            v.disk(tx + k, y0 + 12, 7, deep);
            v.disk(tx + k, y0 + 12, 3, light);
        }
    };
    truck();
    v.box({15, 68, 126, 27}, deep, 230, 6);
    v.center(Fine, tr("Узел ") + to_string(stage) + " / " + to_string(n - 1), 78, 82, light, 114);
    v.box({505, 68, 119, 27}, changeWeight ? gold : deep, 235, 6);
    v.center(Tag, kn(weight), 564, 82, changeWeight ? ink : light, 110);
    v.box({9, 280, 622, 98}, cloth, 255, 10);
    if (changeWeight) {
        v.center(Stat, tr("Машина   ·   ") + kn(weight), 320, 307, gold, 580);
        v.center(Tag, tr("A и L1 меняют нагрузку. R1 передвигает машину."), 320, 349, light, 593);
        return;
    }
    auto s = extremes(f, cursor, weight);
    int mat = r.s[cursor];
    double now = f.force[stage][cursor] * weight;
    v.text(Action, "№ " + to_string(cursor + 1) + "   " + (mat == 4 ? pick("Double beam", "Двойная", "双梁") : tr(stock[mat].name)), 22, 300, gold, LeftAligned, 209);
    v.text(Fine,
           tr("Цена ") + to_string(cost(f, cursor, mat)) + "   ·   " + (now < -.001 ? tr("Сжатие") : tr("Тяга")) + " " +
               kn(std::abs(now)),
           23, 329, light, LeftAligned, 232);
    v.text(Fine, tr("R1 проверяет следующий узел"), 23, 358, quiet, LeftAligned, 233);
    v.text(Fine, tr("За весь путь"), 268, 299, quiet);
    v.center(Fine, tr("Пик"), 457, 299, quiet);
    v.center(Fine, tr("Предел"), 565, 299, quiet);
    for (int k = 0; k < 2; k++) {
        int py = 329 + 28 * k;
        double peak = k ? s.push : s.pull;
        int cap = k ? stock[mat].compression : stock[mat].tension;
        v.disk(274, py, 4, k ? coral : mint);
        v.text(Tag, k ? tr("Сжатие") : tr("Растяжение"), 287, py, light);
        v.center(Tag, kn(peak), 457, py, peak <= cap + 1e-7 ? mint : coral, 99);
        v.center(Tag, kn(cap), 565, py, light, 86);
    }
}
} // namespace pocket::lesson
