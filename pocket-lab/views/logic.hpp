#pragma once
namespace pocket::lesson {
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    int row = r.s[4], n = rows(r);
    auto z = read(r, row);
    v.box({8, 62, 390, 259}, 0x0e383e, 255, 10);
    for (int y = 75; y < 315; y += 18)
        for (int x = 22; x < 394; x += 30)
            v.disk(x, y, 1, 0x408275, 120);
    auto wire = [&](int x, int y, int a, int b, bool bit) {
        ui.stroke(x, y, a, b, bit ? 4 : 3, bit ? mint : 0x537576);
        if (bit) {
            double t = double(ms % 1300) / 1300;
            v.disk(int(x + t * (a - x)), int(y + t * (b - y)), 2, light);
        }
    };
    auto elbow = [&](int x, int y, int a, int b, int bend, bool bit) {
        wire(x, y, bend, y, bit);
        wire(bend, y, bend, b, bit);
        wire(bend, b, a, b, bit);
    };
    auto port = [&](const string &label, int x, int y, int bit) {
        v.disk(x, y, 14, bit ? mint : 0x537576);
        v.center(Tag, to_string(bit), x, y, bit ? ink : light);
        v.center(Fine, label, x, y - 26, quiet, 65);
    };
    auto block = [&](int i, int x, int y, int w, int out) {
        bool sel = r.cursor == i;
        v.box({x - w / 2, y - 24, w, 51}, 0x00141f, 200, 7);
        v.box({x - w / 2, y - 26, w, 51}, sel ? gold : rule, 255, 8);
        v.box({x - w / 2 + 2, y - 24, w - 4, 47}, sel ? 0x60411e : deep, 255, 7);
        v.center(Fine, i == 4 ? tr("Перенос") : "№ " + to_string(i + 1), x, y - 10, sel ? gold : quiet, w - 5);
        v.center(Tag, i == 4 ? tr("ИЛИ") : tr(namesGate[r.s[i]]), x, y + 9, light, w - 6);
        v.disk(x + w / 2, y, 4, out ? mint : quiet);
    };
    if (r.mode == 0 || r.mode == 1) {
        int x = r.mode ? 140 : 195;
        elbow(50, 133, x - 45, 178, 82, z.a);
        elbow(50, 247, x - 45, 202, 82, z.b);
        port("A", 41, 133, z.a);
        port("B", 41, 247, z.b);
        if (r.mode) {
            elbow(185, 190, 225, 178, 202, z.d);
            elbow(175, 270, 225, 202, 212, z.c);
            port("C", 164, 270, z.c);
            block(1, 270, 190, 90, z.actual);
            wire(315, 190, 355, 190, z.actual);
        } else
            wire(240, 190, 355, 190, z.actual);
        block(0, x, 190, 90, z.d);
        port(tr("Выход"), 364, 190, z.actual);
        v.center(Tag, r.mode ? tr("Два каскада") : tr("Проба входов"), 201, 85, gold, 345);
        v.center(Fine, tr("Светлый провод несёт единицу"), 203, 302, quiet, 362);
    } else if (r.mode == 2) {
        bool full = r.level >= 5;
        for (int group = 0; group < 2; group++) {
            int cy = 130 + group * 135;
            wire(48, cy - 13, 76, cy - 13, z.a);
            wire(48, cy + 13, 76, cy + 13, z.b);
            v.center(Fine, "A " + to_string(z.a), 34, cy - 13, z.a ? mint : quiet);
            v.center(Fine, "B " + to_string(z.b), 34, cy + 13, z.b ? mint : quiet);
            block(group, 112, cy, 76, group ? z.e : z.d);
        }
        if (full) {
            wire(150, 130, 206, 130, z.d);
            elbow(158, 130, 206, 205, 158, z.d);
            wire(150, 265, 289, 265, z.e);
            wire(178, 146, 208, 146, z.c);
            wire(178, 221, 208, 221, z.c);
            wire(178, 146, 178, 221, z.c);
            v.box({163, 165, 31, 28}, deep, 255, 5);
            v.center(Fine, "C" + to_string(z.c), 178, 179, z.c ? mint : light);
            block(2, 243, 140, 74, z.f);
            block(3, 243, 213, 74, z.h);
            elbow(280, 213, 308, 244, 297, z.h);
            elbow(282, 265, 308, 268, 298, z.e);
            block(4, 334, 256, 61, z.actual >> 1);
            wire(280, 140, 365, 140, z.f);
            v.center(Tag, "0", 380, 256, light);
            v.disk(380, 256, 12, z.actual >= 2 ? mint : rule);
            v.center(Tag, to_string(z.actual >> 1), 380, 256, ink);
        } else {
            wire(150, 130, 364, 130, z.f);
            wire(150, 265, 364, 265, z.e);
            port(tr("Старший"), 364, 265, z.e);
        }
        port(tr("Младший"), 364, full ? 140 : 130, z.f);
        v.center(Tag, full ? tr("Две ступени") : tr("Два выхода"), 191, 83, gold);
        v.center(Fine, tr("Старший бит — перенос или заём"), 202, 305, quiet, 361);
    } else {
        v.center(Action, tr("Начало ") + binary(initial(r), true) + tr("  ·  такт ") + to_string(row + 1), 203, 84,
                 gold, 362);
        for (int line = 0; line < 3; ++line) {
            int y = 121 + line * 53;
            v.text(Tag, array<const char *, 3>{"A", tr("Ст."), tr("Мл.")}[line], 21, y + 9, quiet);
            int last = -1;
            for (int t = 0; t < 8; t++) {
                int x = 61 + 40 * t;
                auto e = read(r, t);
                int val = line == 0 ? e.a : line == 1 ? e.actual / 2 : e.actual % 2, yy = y + (1 - val) * 23;
                if (t == row)
                    v.box({x, y - 8, 41, 40}, gold, 55);
                if (last >= 0 && last != yy)
                    ui.stroke(x, last, x, yy, 3, quiet);
                ui.stroke(x, yy, x + 40, yy, 3, line == 0 ? gold : line == 1 ? mint : aqua);
                last = yy;
            }
        }
        v.center(Tag,
                 tr("Было   ") + binary(z.b + 2 * z.c, true) + tr("     →     Стало   ") + binary(z.actual, true),
                 201, 291, light, 360);
    }
    v.box({404, 62, 228, 259}, cloth, 255, 9);
    int left = 456;
    v.center(Fine, r.mode == 3 ? tr("Такт   A") : n == 4 ? "A   B" : "A  B  C", left, 83, quiet);
    v.center(Fine, tr("Выход"), 540, 83, quiet);
    v.center(Fine, tr("Цель"), 602, 83, quiet);
    for (int i = 0; i < n; i++) {
        auto s = read(r, i);
        int h = n == 4 ? 49 : 27, y = n == 4 ? 127 + 49 * i : 110 + 27 * i;
        bool sel = i == row;
        v.box({410, y - h / 2 + 1, 216, h - 2}, sel ? gold : night, 255, 6);
        string a = to_string(s.a), b = to_string(s.b), c = to_string(s.c);
        string input = r.mode == 3 ? to_string(i + 1) + "   " + a
                       : n == 4    ? a + "   " + b
                                   : a + "  " + b + "  " + c;
        v.center(Tag, input, left, y, sel ? ink : quiet, 88);
        v.center(Tag, binary(s.actual, r.mode >= 2), 540, y, sel ? ink : s.actual == s.want ? mint : coral);
        v.center(Tag, binary(s.want, r.mode >= 2), 602, y, sel ? ink : light);
        v.disk(570, y, 3, s.actual == s.want ? 0x3abc85 : 0xdd5946);
    }
}
} // namespace pocket::lesson
