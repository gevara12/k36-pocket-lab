#pragma once

namespace pocket::lesson {
constexpr Color scarlet = 0xff6278, blossom = 0xffb8ca, willow = 0x69ce8c, shadowLeaf = 0x286659;
inline void rosette(Canvas &v, int x, int y, int rad, int hue, bool dotted = false) {
    Color petal = hue < 0 ? cloth : hue == 0 ? scarlet : hue == 1 ? blossom : 0xfff9e9;
    Color shade = hue < 0 ? ink : hue == 0 ? 0xc94061 : hue == 1 ? 0xe17695 : 0xbcceef;
    for (int k = 0; k < 6; ++k) {
        double t = k * pi / 3;
        int tx = x + int(std::round(rad * .56 * std::sin(t)));
        int ty = y + int(std::round(rad * .56 * std::cos(t)));
        int rr = std::max(3, int(rad * .44));
        if (rad >= 15)
            v.disk(tx, ty + 2, rr, shade);
        v.disk(tx, ty, rr, petal);
        if (dotted)
            v.disk(tx, ty, std::max(2, rad / 9), 0x522260);
    }
    v.disk(x, y, std::max(4, rad / 3), hue < 0 ? deep : amber);
    if (hue < 0)
        v.center(Tag, "?", x, y, quiet, 20);
    else if (rad >= 15)
        v.disk(x - rad / 10, y - rad / 10, std::max(2, rad / 9), light);
}
inline void gardenPlant(View &ui, int x, int y, int rad, int colour, int sway) {
    auto &v = ui.v;
    int height = rad + 39;
    ui.stroke(x, y + height, x + sway, y, 5, willow);
    for (int side : {-1, 1}) {
        int py = y + height - 15 + side * 5;
        ui.stroke(x, py + 11, x + side * 21, py - 3, 12, shadowLeaf);
        ui.stroke(x, py + 8, x + side * 21, py - 5, 10, willow);
        ui.stroke(x, py + 8, x + side * 19, py - 4, 2, shadowLeaf);
    }
    v.box({x - 25, y + height, 50, 21}, 0xb86247, 255, 7);
    v.box({x - 29, y + height - 2, 58, 9}, coral, 255, 4);
    v.box({x - 19, y + height + 8, 6, 9}, 0xdc8960, 255, 3);
    rosette(v, x + sway, y, rad, colour);
}
inline void bouquetView(View &ui, const Lab &r, double t) {
    auto &v = ui.v;
    for (int i = 0; i < 3; ++i) {
        bool on = i == r.cursor;
        int x = 116 + i * 204;
        v.box({x - 99, 65, 198, 251}, on ? gold : cloth, 255, 15);
        v.box({x - 96, 68, 192, 245}, deep, 255, 13);
        v.box({x - 83, 82, 166, 197}, cloth, 130, 75);
        v.box({x - 71, 94, 142, 166}, night, 205, 69);
        for (int j = 0; j < 5; ++j) {
            int dx = (j % 2 ? -1 : 1) * (48 + 5 * j);
            int y = 145 + 20 * j + int(5 * std::sin(t + j));
            v.disk(x + dx, y, 2 + j % 2, gold, on ? 180 : 75);
        }
        int pair = bouquetPair(r, i);
        v.box({x - 39, 78, 78, 34}, on ? gold : cloth, 255, 13);
        v.center(Stat, pairName(pair), x, 95, on ? ink : light, 74);
        gardenPlant(ui, x, 170, 43, answerColour(r, i), int(3 * std::sin(t + i)));
        v.center(Tag, tr("Цветок ") + to_string(i + 1), x, 293, on ? gold : quiet, 174);
    }
}
inline void largeGrid(View &ui, const Lab &r, double t) {
    auto &v = ui.v;
    auto e = example(r);
    v.box({15, 67, 350, 305}, deep, 255, 15);
    for (int i = 0; i < 2; ++i) {
        int x = 142 + 138 * i, y = 188 + 115 * i;
        v.box({x - 65, 77, 130, 45}, i == r.cursor % 2 ? gold : cloth, 255, 10);
        v.center(Stat, columnTile(r, i) ? "a" : "A", x, 99, i == r.cursor % 2 ? ink : light, 85);
        v.box({24, y - 52, 44, 106}, i == r.cursor / 2 ? gold : cloth, 255, 10);
        v.center(Stat, tile(e.left, i) ? "a" : "A", 46, y, i == r.cursor / 2 ? ink : light, 36);
    }
    for (int i = 0; i < 4; ++i) {
        int x = 142 + 138 * (i % 2), y = 188 + 115 * (i / 2);
        int pair = r.s[i] - 1;
        bool on = r.cursor == i;
        v.box({x - 65, y - 53, 130, 106}, on ? gold : cloth, 255, 12);
        v.box({x - 61, y - 49, 122, 98}, on ? ink : night, 255, 9);
        if (pair < 0) {
            v.center(Stat, "?", x, y, on ? gold : quiet, 90);
        } else {
            rosette(v, x, y - 14 + (on ? int(2 * std::sin(t)) : 0), 25, flowerType(pair, false));
            v.center(Action, pairName(pair), x, y + 25, light, 105);
        }
    }
    v.box({374, 67, 251, 305}, deep, 255, 15);
    v.center(Tag, tr("Выбранная клетка"), 500, 92, light, 232);
    string top = columnTile(r, r.cursor % 2) ? "a" : "A";
    string left = tile(e.left, r.cursor / 2) ? "a" : "A";
    v.center(Tag, tr("Слева"), 437, 124, quiet, 94);
    v.center(Tag, tr("Сверху"), 560, 124, quiet, 94);
    v.box({406, 141, 62, 54}, cloth, 255, 10);
    v.box({529, 141, 62, 54}, cloth, 255, 10);
    v.center(Stat, left, 437, 168, mint, 59);
    v.center(Stat, top, 560, 168, mint, 59);
    v.center(Stat, "+", 499, 168, gold, 40);
    v.center(Tag, tr("Варианты ответа"), 500, 228, light, 211);
    for (int i = 0; i < 3; ++i) {
        int x = 427 + i * 72;
        bool on = r.s[r.cursor] == i + 1;
        v.box({x - 31, 248, 62, 72}, on ? gold : cloth, 255, 10);
        rosette(v, x, 269, 15, flowerType(i, false));
        v.center(Tag, pairName(i), x, 302, on ? ink : light, 58);
    }
    v.center(Tag, tr("Любая A даёт алый цвет"), 500, 347, quiet, 227);
}
inline void smallGrid(Canvas &v, int x, int y, int a, int b, bool spots, Color rim) {
    v.box({x - 72, y - 72, 144, 144}, rim, 255, 12);
    v.box({x - 69, y - 69, 138, 138}, deep, 255, 10);
    for (int i = 0; i < 2; ++i) {
        string top = spots ? (tile(b, i) ? "b" : "B") : (tile(b, i) ? "a" : "A");
        string side = spots ? (tile(a, i) ? "b" : "B") : (tile(a, i) ? "a" : "A");
        v.center(Tag, top, x - 12 + 53 * i, y - 52, aqua, 42);
        v.center(Tag, side, x - 54, y - 11 + 52 * i, mint, 27);
    }
    for (int i = 0; i < 4; ++i) {
        int cx = x - 12 + 53 * (i % 2), cy = y - 11 + 52 * (i / 2);
        int pair = gridCell(a, b, i);
        Color fill = spots ? aqua : pair == 2 ? paper : scarlet;
        v.box({cx - 24, cy - 23, 48, 46}, fill, 255, 8);
        if (spots && pair != 2) {
            v.disk(cx - 12, cy - 15, 3, ink);
            v.disk(cx + 12, cy - 15, 3, ink);
            v.disk(cx, cy + 15, 3, ink);
        }
        v.center(Tag, pairName(pair, spots), cx, cy, ink, 44);
    }
}
inline void familyView(View &ui, const Lab &r, double t) {
    auto &v = ui.v;
    auto clues = ancestry(r);
    v.box({14, 65, 199, 251}, deep, 255, 13);
    v.box({427, 65, 199, 251}, deep, 255, 13);
    for (int i = 0; i < 2; ++i) {
        int x = 113 + 413 * i;
        int colour = flowerType(i ? clues.right : clues.left, false);
        v.center(Tag, tr("Родитель ") + to_string(i + 1), x, 87, quiet, 168);
        gardenPlant(ui, x, 140, 30, colour, int(3 * std::sin(t + i)));
        v.center(Tag, tr(colours[colour]), x, 252, light, 161);
        v.box({x - 77, 270, 154, 32}, i == r.cursor ? gold : cloth, 255, 8);
        v.center(Tag, inheritedClue(r) == i ? tr("Есть буква a") : tr("Пара ") + pairName(r.s[i]), x, 286,
                 i == r.cursor ? ink : light, 144);
    }
    v.center(Tag, tr("Твоя решётка"), 320, 84, light, 196);
    smallGrid(v, 320, 179, r.s[0], r.s[1], false, quiet);
    auto cells = counts(r.s[0], r.s[1]);
    for (int i = 0; i < 3; ++i) {
        int x = 252 + 68 * i;
        v.center(Tag, pairName(i), x, 272, quiet, 58);
        v.center(Action, to_string(cells[i]), x, 297,
                 cells[i] == counts(clues.left, clues.right)[i] ? mint : gold, 58);
    }
}
inline void traitsView(Canvas &v, const Lab &r, double t) {
    auto &s = r.s;
    int red = visibleCount(s[0], s[1]);
    int dotted = visibleCount(s[2], s[3]);
    v.center(Tag, tr("Алые"), 91, 86, light, 149);
    v.center(Tag, tr("Крапинки"), 257, 86, light, 149);
    smallGrid(v, 91, 185, s[0], s[1], false, r.cursor < 2 ? gold : cloth);
    smallGrid(v, 257, 185, s[2], s[3], true, r.cursor > 1 ? gold : cloth);
    v.center(Action, to_string(red) + " / 4", 91, 286, gold, 137);
    v.center(Action, to_string(dotted) + " / 4", 257, 286, aqua, 137);
    auto actual = actualCounts(r);
    auto target = targetCounts(r);
    v.box({346, 65, 280, 251}, deep, 255, 13);
    v.center(Tag, tr("Лепестки"), 426, 86, quiet, 139);
    v.center(Tag, tr("Цель"), 526, 86, quiet, 59);
    v.center(Tag, tr("Сад"), 592, 86, quiet, 58);
    for (int i = 0; i < 4; ++i) {
        int y = 124 + 53 * i;
        bool match = target[i] == actual[i];
        v.box({354, y - 24, 264, 48}, cloth, 195, 8);
        rosette(v, 385, y + int(std::sin(t + i) * 2), 19, i < 2 ? 0 : 2, i % 2 == 0);
        v.center(Tag, i % 2 ? tr("Чистые") : tr("В точку"), 448, y, light, 81);
        v.center(Action, to_string(target[i]), 526, y, gold, 47);
        v.box({563, y - 18, 49, 36}, match ? mint : ink, 255, 7);
        v.center(Action, to_string(actual[i]), 587, y, match ? ink : light, 45);
    }
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    double t = ms * .002;
    if (r.mode == 0)
        bouquetView(ui, r, t);
    if (r.mode == 1)
        largeGrid(ui, r, t);
    if (r.mode == 2)
        familyView(ui, r, t);
    if (r.mode == 3)
        traitsView(ui.v, r, t);
}
} // namespace pocket::lesson
