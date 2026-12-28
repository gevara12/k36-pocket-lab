#pragma once
namespace pocket::lesson {
inline void sheepShape(View &ui, int x, int y, int d, double phase) {
    auto &v = ui.v;
    Color wool = 0xfff1ce;
    v.box({x - 15, y + 9, 31, 6}, deep, 98, 3);
    for (int j : {-1, 1}) {
        int end = x + 10 * j + int(std::sin(phase) * j * 2);
        ui.stroke(x + j * 9, y + 1, end, y + 11, 4, 0x452f40);
    }
    v.box({x - 16, y - 9, 32, 15}, paper, 255, 6);
    for (int j = -1; j < 2; ++j)
        v.disk(x + j * 8, y - 7, j ? 7 : 9, wool);
    int dx = x + d * 15;
    v.disk(dx, y - 6, 8, 0x503a43);
    v.disk(dx - d * 7, y - 9, 4, 0x714849);
    v.disk(dx + d, y - 8, 2, paper);
    v.disk(dx - d * 2, y - 14, 5, wool);
}
inline void wolfShape(View &ui, int x, int y, double phase) {
    auto &v = ui.v;
    Color coat = 0x465970;
    v.box({x - 18, y + 8, 38, 7}, deep, 97, 3);
    ui.stroke(x + 11, y - 4, x + 27, y + int(std::sin(phase) * 4), 7, coat);
    ui.stroke(x + 27, y + int(std::sin(phase) * 4), x + 31, y - 1 + int(std::sin(phase) * 4), 5, paper);
    for (int j : {-1, 1})
        ui.stroke(x + 11 * j, y, x + 11 * j - 2, y + 11, 4, 0x2e3956);
    v.box({x - 17, y - 10, 35, 17}, coat, 255, 8);
    v.box({x - 11, y + 1, 21, 5}, 0xa7bec1, 255, 3);
    v.box({x - 19, y - 23, 6, 13}, coat, 255, 2);
    v.box({x - 10, y - 22, 6, 13}, coat, 255, 2);
    v.disk(x - 14, y - 10, 10, coat);
    v.box({x - 30, y - 10, 17, 9}, 0xd1d5cb, 255, 4);
    v.disk(x - 29, y - 9, 3, ink);
    v.disk(x - 18, y - 13, 2, gold);
}
inline void panorama(View &ui, const Lab &r, const History &h, uint64_t ms) {
    auto &v = ui.v;
    auto c = site(r);
    int year = r.s[3];
    auto stock = h.data[year];
    bool dry = drought(c, year);
    double phase = ms * .004;
    v.box({8, 62, 417, 186}, dry ? 0xe6ab70 : 0x7dc5d6, 255, 11);
    v.disk(374, 108, 38, gold, 80);
    v.disk(374, 108, 22, 0xffe5a2);
    for (int j = 0; j < 2; ++j) {
        int x = 132 + 142 * j + int(6 * std::cos(.3 * phase + j)), y = 91 + j * 16;
        v.disk(x, y, 16, paper);
        v.disk(x + 21, y + 1, 12, paper);
        v.box({x - 30, y + 1, 64, 13}, paper, 255, 6);
        if (!dry && year && int(h.flux[year].rain) >= 12) {
            for (int k = 0; k < 4; ++k) {
                int z = y + 16 + (k * 17 + int(ms / 18)) % 30;
                ui.stroke(x - 21 + 10 * k, z, x - 24 + 10 * k, z + 8, 2, 0x377ca4);
            }
        }
    }
    for (int j = 0; j < 8; ++j)
        v.disk(43 + j * 49, 152 + (j * 37) % 17, 31, 0x669e9c);
    v.box({8, 147, 417, 101}, 0x26758d, 255, 11);
    for (int j = 0; j < 7; ++j) {
        int x = 19 + (int(ms / 36) + j * 41) % 377;
        v.box({x, 157 + (j * 29) % 84, 17 + j % 10, 2}, aqua, 142, 1);
    }
    // Shallow terraces keep the changing waterline visible behind the flock.
    v.box({19, 171, 394, 60}, 0x825546, 255, 30);
    v.box({19, 164, 394, 59}, 0xdcb06a, 255, 29);
    v.box({25, 156, 382, 59}, 0xe8c07c, 255, 29);
    v.box({30, 151, 372, 58}, 0x9c8845, 255, 29);
    if (stock.grass > 0)
        v.box({30, 151, 372, 58}, 0x47965c, int(std::min(255., stock.grass * 3)), 29);
    for (int x : {66, 337, 374}) {
        int height = 19 + x % 18;
        v.box({x - 3, 163 - height, 7, height}, 0x70413b, 255, 3);
        v.disk(x, 159 - height, 15, 0x256755);
        v.disk(x - 5, 155 - height, 10, 0x498a58);
        if (!dry)
            v.disk(x - 8, 152 - height, 5, mint, 116);
    }
    int pool = int(stock.water * .69) + r.s[2] * 4;
    if (pool > 0) {
        v.box({79 - pool / 2, 174, pool, 22}, 0xa1e2da, 255, 11);
        v.box({79 - pool / 2, 174, pool, 18}, 0x257e9c, 255, 9);
        v.box({79 - pool / 3, 180, 2 * pool / 3, 3}, aqua, 211, 1);
    }
    for (int j = 0; j < r.s[2]; ++j)
        v.box({104 + j * 6, 164, 5, 37}, 0x935849, 255, 2);
    for (int j = 0; j < std::min(6, int(stock.grass * .10)); ++j) {
        int x = 108 + j * 29, y = 193 + j * 17 % 14;
        ui.stroke(x, y, x - 3 + std::sin(phase + j), y - 7, 2, mint);
        ui.stroke(x, y, x + 4 + std::sin(phase + j), y - 5, 2, mint);
    }
    int sheep = stock.sheep >= 1 ? 1 + int(stock.sheep / 19) : 0;
    for (int j = 0; j < std::min(3, sheep); ++j) {
        int x = 142 + j * 46 + int(3 * std::sin(j + phase * .5));
        sheepShape(ui, x, j % 2 ? 192 : 165, j == 0 ? -1 : 1, phase + j);
    }
    if (stock.wolves > 0)
        wolfShape(ui, 354 + int(2 * std::sin(phase * .55)), 183, phase);
    v.box({16, 69, 94, 28}, deep, 235, 9);
    v.center(Tag, tr("Год ") + to_string(year), 63, 83, light, 85);
    v.box({141, 216, 153, 26}, deep, 226, 8);
    v.center(Tag, year ? (dry ? tr("Засуха") : tr("Обычный год")) : tr("До старта"), 217, 229, dry ? gold : light, 143);
}
inline void chart(View &ui, const Lab &r, const History &h) {
    auto &v = ui.v;
    int n = site(r).duration;
    v.box({8, 256, 623, 122}, deep, 255, 13);
    auto x = [&](int j) { return 168 + 447. * j / n; };
    auto y = [](double value) { return 355 - .86 * value; };
    for (int j : {0, 25, 50, 75, 100})
        v.box({168, int(y(j)), 448, 1}, quiet, 66);
    for (int j = 0; j <= n; j += n > 16 ? 10 : 1)
        v.box({int(x(j)), 269, 1, 87}, quiet, 39);
    for (int j = 1; j <= n; ++j) {
        if (!drought(site(r), j))
            continue;
        int begin = j - 1;
        while (j < n && drought(site(r), j + 1))
            ++j;
        v.box({int(x(begin)), 269, int(x(j)) - int(x(begin)), 87}, gold, 32);
    }
    int selected = r.s[3];
    v.box({int(x(selected)) - 1, 265, 2, 95}, light, 190);
    auto line = [&](double Year::*metric, int scale, int row, Color tone, const string &title) {
        auto height = [&](int j) { return y((h.data[j].*metric) * scale); };
        // Merge nearly straight runs, keeping changes larger than two screen pixels.
        int start = 0;
        while (start < n) {
            int end = start + 1;
            while (end < n) {
                double slope = (height(end + 1) - height(start)) / (end + 1 - start);
                bool bend = false;
                for (int j = start + 1; j <= end; ++j) {
                    if (std::abs(height(start) + slope * (j - start) - height(j)) > 1.8) {
                        bend = true;
                        break;
                    }
                }
                if (bend)
                    break;
                ++end;
            }
            ui.stroke(x(start), height(start), x(end), height(end), 2.5, tone);
            start = end;
        }
        v.disk(int(x(selected)), int(height(selected)), 5, tone);
        int yy = 278 + row * 29;
        v.disk(23, yy, 5, tone);
        v.center(Tag, title, 72, yy, tone, 77);
        v.center(Tag, num(h.data[selected].*metric, 1), 132, yy, light, 49);
    };
    line(&Year::grass, 1, 0, mint, tr("Трава %"));
    if (!r.mode)
        line(&Year::water, 1, 1, aqua, tr("Вода"));
    else
        line(&Year::sheep, 1, 1, gold, tr("Овцы"));
    if (r.mode >= 2)
        line(&Year::wolves, 10, 2, coral, tr("Волки ×10"));
    else {
        v.center(Fine, tr("Сухие годы"), 82, 341, paper, 120);
        v.box({21, 335, 12, 12}, gold, 163, 3);
    }
    v.center(Fine, "0", 169, 367, quiet, 27);
    v.center(Fine, tr("Год ") + to_string(selected), 390, 367, light, 124);
    v.center(Fine, to_string(n), 606, 367, quiet, 42);
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto h = simulate(r);
    auto c = site(r);
    panorama(ui, r, h, ms);
    int start = 62 + 54 * rows(r);
    v.box({436, start, 195, 249 - start}, deep, 215, 8);
    if (rows(r) == 3)
        v.center(Fine,
                 tr("Дождь ") + to_string(c.rain) + tr("   Засуха ") + to_string(c.dry) + tr(" из ") +
                     to_string(c.period),
                 533, start + 13, paper, 188);
    else {
        v.center(Tag, tr("Дождь ") + to_string(c.rain) + tr(" ед."), 533, start + 15, aqua, 182);
        v.center(Tag, c.dry ? tr("Засуха ") + to_string(c.dry) + tr(" из ") + to_string(c.period) : tr("Без засухи"), 533,
                 start + 39, paper, 182);
        if (rows(r) == 1) {
            string other = !r.mode       ? tr("Бак 60 ед.")
                           : r.mode == 1 ? tr("Полив ") + to_string(quota(r)) + tr(" ед.")
                                         : tr("Овцы ") + to_string(c.sheep);
            v.center(Tag, other, 533, start + 78, light, 181);
            v.center(Fine, r.mode == 1 ? tr("В год") : tr("В начале"), 533, start + 103, quiet, 180);
        }
    }
    for (int j = 0; j < rows(r); ++j) {
        int y = 62 + 54 * j;
        bool focus = r.cursor == j;
        v.box({436, y, 195, 50}, focus ? gold : cloth, 255, 12);
        v.center(Tag, label(r, j), 486, y + 17, focus ? ink : light, 85);
        v.center(Tag, setting(r, j), 577, y + 17, focus ? ink : mint, 88);
        v.box({456, y + 39, 156, 5}, focus ? ink : deep, 200, 2);
        for (int k = 0; k <= limit(r, j); ++k) {
            int x = 456 + 156 * k / limit(r, j);
            v.disk(x, y + 41, 3, focus ? ink : quiet);
            if (k == r.s[j]) {
                v.disk(x, y + 41, 8, focus ? ink : mint);
                v.disk(x, y + 41, 4, focus ? light : deep);
            }
        }
    }
    chart(ui, r, h);
}
} // namespace pocket::lesson
