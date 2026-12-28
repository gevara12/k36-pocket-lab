#pragma once
namespace pocket::lesson {
inline void cloud(Canvas &v, int x, int y, int size, Color body) {
    v.disk(x - 2 * size, y, size, body);
    v.disk(x - size, y - size, size + 3, body);
    v.disk(x + size, y - size / 2, size + 3, body);
    v.disk(x + 2 * size, y, size, body);
    v.box({x - 2 * size, y, 4 * size, size}, body);
    v.box({x - size, y - size - 11, size, 5}, light, 94, 2);
}
inline void flow(View &ui, int x, int y, int x2, int y2, Color color, uint64_t ms, double speed) {
    if (std::abs(speed) < .05)
        return;
    double length = std::hypot(x2 - x, y2 - y);
    double u = (x2 - x) / length, w = (y2 - y) / length;
    ui.stroke(x, y, x2, y2, 3, deep, 119);
    ui.stroke(x, y - 2, x2, y2 - 2, 3, color);
    for (int sign : {-1, 1})
        ui.stroke(x2, y2 - 2, x2 - 10 * u + sign * w * 7, y2 - 2 - 10 * w - sign * u * 7, 4, color);
    double t = std::fmod(ms * .00017 * (1. + std::abs(speed)), 1.);
    ui.v.disk(int(x + t * (x2 - x)), int(y + t * (y2 - y) - 2), 5, color);
}
inline void tree(Canvas &v, int x, int y, int h, Color top) {
    v.box({x - 3, y - h, 6, h}, 0x764741, 255, 2);
    v.disk(x, y - h, h / 2, top);
    v.disk(x - h / 5, y - h - h / 4, h / 4, mint, 83);
}
inline void tag(Canvas &v, int x, int y, int w, const string &s, Color c = light) {
    v.box({x - w / 2, y - 14, w, 28}, deep, 230, 9);
    v.center(Tag, s, x, y, c, w - 9);
}
inline void vessel(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto b = jar(r);
    v.box({8, 62, 419, 218}, 0x27617a, 255, 14);
    v.box({21, 77, 291, 188}, 0x143650, 255, 17);
    v.box({27, 84, 279, 175}, 0x376e91, 255, 13);
    v.box({32, 89, 11, 156}, aqua, 43, 5);
    v.box({44, 88, 245, 4}, light, 80, 2);
    v.box({88, 68, 159, 12}, 0x9eced8, 255, 4);
    for (int j = 0; j < int(b.vapor * 1.8); ++j) {
        int x = 42 + (j * 97 + int(ms / 42)) % 250;
        int y = 104 + int(5 * std::sin(j + ms * .002)) + (j * 53) % 141;
        v.disk(x, y, 2, aqua, 192);
    }
    if (b.water > .001) {
        int size = 10 + std::min(21, int(2 * b.water));
        cloud(v, 161, 153, size, b.water < 4 ? 0xd1eaf4 : 0x9bc7d9);
        for (int j = 0; j < 4 + std::min(23, int(2 * b.water)); ++j) {
            int x = 51 + ((j * 43) % 224), y = 172 + (j * 31 + int(ms / 19)) % 70;
            v.disk(x, y, 4, aqua, 200);
            ui.stroke(x, y, x, y - 5, 3, aqua, 210);
        }
    }
    tag(v, 165, 245, 179, tr("Воздух 1 м³"));
    v.box({355, 103, 28, 133}, paper, 255, 12);
    v.disk(369, 235, 23, paper);
    v.disk(369, 235, 17, coral);
    int t = 220 - int((b.t + 4) * 2.7);
    v.box({362, 110, 14, 121}, ink, 255, 7);
    v.box({362, t, 14, 233 - t}, coral, 255, 5);
    for (int j = 0; j < 5; ++j)
        v.box({380, 209 - 27 * j, 13, 3}, paper, 255, 1);
    tag(v, 368, 86, 90, num(b.t) + " °C");
    v.box({8, 286, 419, 92}, deep, 255, 13);
    v.center(Tag, tr("Пар ") + num(b.vapor, 1) + tr(" г"), 108, 311, aqua, 184);
    v.center(Tag, tr("Капли ") + num(b.water, 1) + tr(" г"), 315, 311, gold, 176);
    int n = int(385 * b.vapor / b.initial);
    v.box({25, 329, 385, 10}, gold, 255, 4);
    v.box({25, 329, n, 10}, aqua, 255, 4);
    v.center(Tag, tr("Начало ") + to_string(clouds[r.level].start) + tr(" °C    Роса при ") + num(b.dew, 1) + " °C",
             217, 359, light, 389);
}
inline void stations(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto w = pressure(r);
    v.box({8, 62, 419, 316}, 0x63b7d8, 255, 14);
    v.disk(225, 112, 44, 0xffd281, 102);
    v.disk(225, 112, 28, 0xffe4a4);
    cloud(v, 84, 108, 14, paper);
    cloud(v, 351, 117, 17, 0xd9f1f3);
    for (int i = 0; i < 10; ++i)
        v.disk(42 + i * 38, 250 + (i * 83) % 30, 29, 0x438c7e);
    v.box({8, 254, 419, 111}, 0x6bb18a);
    v.box({8, 295, 419, 83}, 0x327860, 255, 11);
    int a = 147 - r.s[2] * 17, b = 434 - a;
    int sign = w.speed < 0 ? -1 : 1;
    for (int j = 0; j < 3; ++j) {
        if (j != 1 && std::abs(w.speed) < j + 1)
            continue;
        int y = 150 + 24 * j;
        int length = 36 + int(std::abs(w.speed) * 3);
        flow(ui, 217 - sign * length, y, 217 + sign * length, y, light, ms, w.speed);
    }
    if (!w.speed)
        tag(v, 217, 173, 95, tr("Штиль"));
    for (int x : {a, b}) {
        int p = x == a ? w.west : w.east;
        int y = 212 - 3 * (p - 996);
        v.box({x - 4, y, 8, 286 - y}, ink, 255, 4);
        v.box({x - 10, y - 3, 20, 14}, paper, 255, 4);
        v.box({x - 14, 277, 28, 12}, ink, 255, 3);
        v.disk(x, y + 4, 5, coral);
        int arrow = x == a ? -1 : 1;
        if (w.speed != 0) {
            int len = std::min(56, int(15 + 7 * std::abs(w.speed)));
            for (int j = 0; j < 4; ++j) {
                int yy = y + int(std::sin(ms * .009 + j * .62) * 2) - 6 + j;
                int start = x + sign * (4 + j * len / 4);
                v.box({sign > 0 ? start : start - len / 4, yy, len / 4, 16 - 2 * j},
                      j % 2 ? paper : 0xd65042);
            }
        }
        tag(v, x + arrow * 2, 244, 103, to_string(p) + tr(" гПа"));
        tag(v, x, 309, 107, x == a ? tr("Запад") : tr("Восток"));
    }
    v.box({a, 339, b - a, 3}, mint);
    for (int x : {a, b})
        v.box({x - 1, 330, 3, 19}, mint);
    tag(v, 217, 347, 107, to_string(w.km) + tr(" км"), mint);
}
inline void mountains(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto s = ridge(r);
    int peak = 265 - 19 * r.s[0];
    int d = r.s[1] ? -1 : 1;
    v.box({8, 62, 419, 317}, 0x74bfdf, 255, 11);
    v.disk(216 + 145 * d, 104, 23, 0xffe092);
    for (int j = 0; j < 8; ++j)
        v.disk(41 + 50 * j, 263 + (j * 71) % 23, 30, 0x548c96);
    // Tapered horizontal rock layers, with a shaded face and snow line.
    for (int j = 0; j < 36; ++j) {
        int width = 4 + j * 5;
        int y = peak + (304 - peak) * j / 36, end = peak + (304 - peak) * (j + 1) / 36;
        v.box({216 - width, y, width, end - y}, j < 7 ? 0xfdf8e9 : 0x4f8795);
        v.box({216, y, width, end - y}, j < 10 ? 0xc5e1eb : 0x396277);
    }
    v.box({8, 304, 419, 75}, 0x87724e, 255, 11);
    int wet = std::min(145, int(25 * s.rain()));
    v.box({8, 303, 419, 18}, 0xd7b374);
    v.box({d > 0 ? 8 : 216, 303, 211, 18}, 0x348d62, 90 + wet);
    for (int j = 0; j < 3; ++j)
        tree(v, 216 - d * (124 + j * 19), 309, 18 + int(wet * .12) + j * 3, 0x34745a);
    int x = 216 - 105 * d, y = (304 + peak) / 2 - 47;
    if (s.rain() > .01) {
        cloud(v, x, y, 19, 0xdee6ee);
        for (int j = 0; j < 12 + wet / 12; ++j) {
            int dx = (j * 17) % 89 - 44;
            int drop = (int(ms / 11) + j * 51) % 49;
            int yy = y + 21 + drop;
            ui.stroke(x + dx, yy, x + dx - 2, yy + 6, 2, 0x155c8e);
        }
    }
    flow(ui, 216 - 173 * d, 238, 216 - 49 * d, peak - 17, light, ms, 2);
    flow(ui, 216 + 49 * d, peak - 17, 216 + 173 * d, 238, gold, ms, 2);
    tag(v, 216, peak - 23, 81, setting(r, 0));
    tag(v, 96, 351, 146, to_string(passes[r.level].shoreTemp) + tr(" °C у моря"));
    tag(v, 324, 351, 156, tr("Влага ") + setting(r, 2));
    if (s.base)
        tag(v, 216, 77, 224, tr("Облако от ") + num(s.base, 1) + tr(" км"), aqua);
    else
        tag(v, 216, 77, 200, tr("Подъём без дождя"));
}
inline void seaWind(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto b = breeze(r);
    int hour = r.s[0];
    bool day = hour >= 6 && hour < 18;
    Color sky = day ? 0x77c4e0 : 0x253360;
    v.box({8, 62, 419, 315}, sky, 255, 12);
    double arc = pi * wrap(hour - 6, 12) / 12;
    int sunX = 48 + int(336 * arc / pi), sunY = 159 - int(58 * std::sin(arc));
    if (day) {
        v.disk(sunX, sunY, 24 + 3 * r.s[1], gold, 84);
        v.disk(sunX, sunY, 21, 0xffe0a0);
        if (r.s[1] < 4)
            cloud(v, sunX + 5, sunY + 15, 13, 0xc3d8df);
    } else {
        for (int i = 0; i < 18; ++i)
            v.disk(17 + 23 * i, 72 + (67 * i) % 112, 1 + (i % 2), light, 180);
        v.disk(sunX, sunY, 19, light);
        v.disk(sunX + 7, sunY - 6, 15, sky);
    }
    v.box({8, 265, 419, 113}, 0x237c9d, 255, 11);
    v.box({8, 265, 419, 9}, 0x63bec7);
    for (int i = 0; i < 15; ++i) {
        int x = 23 + (i * 41 + int(ms / 42)) % 158;
        v.box({x, 275 + (i * 29) % 72, 16 + i % 9, 3}, aqua, 134, 2);
    }
    v.box({192, 263, 235, 115}, 0xe2b16c, 255, 41);
    v.box({215, 255, 212, 113}, array<Color, 3>{0xce894e, 0x3c975c, 0x2a7964}[r.s[2]], 255, 29);
    for (int x : {340, 374, 399})
        tree(v, x, 270, 23 + 9 * r.s[2], 0x255c54);
    v.box({247, 225, 59, 42}, paper, 255, 4);
    v.box({269, 238, 16, 29}, 0x834643, 255, 3);
    ui.stroke(241, 225, 276, 206, 12, 0xc15347);
    ui.stroke(276, 206, 312, 225, 12, 0xc15347);
    v.box({50, 246, 83, 19}, 0x793b3c, 255, 9);
    v.box({53, 247, 76, 6}, coral, 255, 3);
    v.box({87, 185, 4, 62}, ink);
    for (int i = 0; i < 12; ++i)
        v.box({93, 189 + 4 * i, 4 + 3 * i, 4}, paper);
    int d = b.speed() < 0 ? -1 : 1;
    if (tenth(b.speed())) {
        flow(ui, 216 - 115 * d, 189, 216 + 115 * d, 189, gold, ms, b.speed());
        flow(ui, 216 + 81 * d, 133, 216 - 81 * d, 133, light, ms, b.speed());
        flow(ui, 216 + 115 * d, 171, 216 + 115 * d, 139, light, ms, b.speed());
        flow(ui, 216 - 115 * d, 139, 216 - 115 * d, 171, light, ms, b.speed());
    }
    tag(v, 108, 325, 151, tr("Море ") + num(b.sea, 1) + " °C", aqua);
    tag(v, 318, 325, 153, tr("Суша ") + num(b.land, 1) + " °C", gold);
    tag(v, 216, 359, 289, tr("Грунт — ") + setting(r, 2));
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    if (!r.mode)
        vessel(ui, r, ms);
    else if (r.mode == 1)
        stations(ui, r, ms);
    else if (r.mode == 2)
        mountains(ui, r, ms);
    else
        seaWind(ui, r, ms);
    v.box({438, 62, 192, 49}, deep, 255, 11);
    v.center(Tag, array<string, 4>{tr("Сосуд"), tr("Барометры"), tr("Перевал"), tr("У берега")}[r.mode], 534, 86, light, 176);
    for (int j = 0; j < rows(r); ++j) {
        int y = 119 + 65 * j;
        bool focus = r.cursor == j;
        v.box({438, y, 192, 58}, focus ? gold : cloth, 255, 12);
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
    int bottom = 119 + 65 * rows(r);
    v.box({438, bottom, 192, 378 - bottom}, deep, 198, 10);
    string first, second;
    if (!r.mode) {
        first = tr("На старте ") + setting(r, 1);
        second = tr("Предел ") + num(capacity(jar(r).t), 1) + tr(" г/м³");
    } else if (r.mode == 1) {
        auto w = pressure(r);
        first = tr("Разница ") + to_string(std::abs(w.west - w.east)) + tr(" гПа");
        second = tr("Путь ") + setting(r, 2);
    } else if (r.mode == 2) {
        first = tr("Подъём ") + string(r.s[1] ? tr("справа") : tr("слева"));
        second = tr("Влага ") + setting(r, 2);
    } else {
        first = setting(r, 0) + "   " + (r.s[0] >= 6 && r.s[0] < 18 ? tr("день") : tr("ночь"));
        second = tr("Солнце ") + setting(r, 1);
    }
    v.center(Tag, first, 534, bottom + 18, light, 176);
    v.center(Tag, second, 534, bottom + 43, aqua, 176);
    if (rows(r) == 1)
        v.center(Tag, tr("←  меньше     больше  →"), 534, bottom + 94, quiet, 174);
}
} // namespace pocket::lesson
