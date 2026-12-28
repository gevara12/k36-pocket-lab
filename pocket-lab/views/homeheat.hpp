#pragma once
namespace pocket::lesson {
inline void cupScene(View &ui, const Lab &r, uint64_t ms, double amount) {
    auto &v = ui.v;
    v.box({8, 62, 419, 196}, 0x285069, 255, 14);
    for (int x = 28; x < 420; x += 42)
        v.box({x, 65, 3, 160}, deep, 40);
    v.box({8, 218, 419, 41}, 0xb66746);
    v.box({8, 220, 419, 5}, 0xffc881);
    for (int j = 0; j < 3; ++j)
        v.box({28 + 15 * j, 232 + j * 9, 349 - 9 * j, 2}, deep, 45);
    // Kitchen clock, book shelf and a small plant.
    v.disk(65, 122, 32, 0x14394c);
    v.disk(65, 119, 30, 0xdd9165);
    v.disk(65, 119, 26, paper);
    ui.stroke(65, 119, 65, 102, 3, ink);
    double angle = 2 * pi * r.s[3] / 12.;
    ui.stroke(65, 119, 65 + 19 * std::sin(angle), 119 - 19 * std::cos(angle), 3, 0xb33f2f);
    v.disk(65, 119, 4, ink);
    for (int j = 0; j < 5; ++j) {
        int y = 125 - (j * 19) % 43;
        v.box({310 + 16 * j, y, 14, 141 - y}, array<Color, 5>{mint, gold, coral, aqua, light}[j], 240, 3);
        v.box({312 + 16 * j, y + 6, 10, 4}, ink, 108);
    }
    v.box({302, 140, 99, 8}, 0xd69561, 255, 3);
    for (int j = -2; j <= 2; ++j) {
        int y = 174 + 4 * j * j;
        ui.stroke(64, 213, 64 + j * 17, y, 4, 0x70cba1);
        v.disk(64 + 17 * j, y, 10, j % 2 ? 0x64af92 : mint);
    }
    v.box({40, 198, 48, 23}, 0xd67050, 255, 6);
    v.box({36, 193, 56, 8}, 0xffba80, 255, 3);
    v.box({113, 226, 208, 14}, deep, 145, 7);
    v.box({103, 220, 208, 13}, aqua, 255, 6);
    v.box({108, 220, 200, 5}, light, 255, 2);
    v.box({238, 142, 68, 62}, 0xe1b782, 255, 25);
    v.box({256, 154, 37, 37}, 0x285069, 255, 14);
    v.box({133, 114, 130, 108}, paper, 255, 24);
    v.box({139, 115, 107, 104}, light, 255, 20);
    v.box({131, 112, 134, 24}, paper, 255, 12);
    v.box({137, 116, 122, 17}, ice(r) ? 0x69bfd8 : 0xa94b29, 255, 9);
    if (ice(r)) {
        int size = int(17 * std::sqrt(amount / 100.));
        for (int j = 0; j < 3 && size > 0; ++j) {
            int x = 163 + 36 * j;
            v.box({x - size, 124 - size, 2 * size, 2 * size}, 0xc0f6fe, 235, 5);
            v.box({x - size + 2, 126 - size, 2 * size - 4, 4}, light, 214, 2);
        }
    } else if (!r.s[1]) {
        for (int j = 0; j < 3; ++j) {
            for (int z = 0; z < 6; ++z) {
                int rise = (int(ms / 32) + z * 7 + j * 12) % 43;
                v.disk(165 + j * 30 + int(4 * std::sin(.16 * rise + j)), 117 - rise, 4, light,
                       int(std::max(0., amount - cups[r.level].air) * (43 - rise) / 22));
            }
        }
    }
    for (int j = 0; j < r.s[0]; ++j) {
        int x = 126 - j * 4;
        v.box({x, 143, 2 * (198 - x), 68}, array<Color, 3>{0x479bb0, 0x258279, 0xaa5542}[j], 255, 10);
        for (int k = 0; k < 4; ++k)
            v.box({x + 4, 150 + k * 15, 2 * (194 - x), 3}, light, 90, 1);
    }
    if (r.s[1]) {
        v.box({124, 106, 148, 15}, 0x326985, 255, 7);
        v.box({176, 98, 42, 12}, aqua, 255, 6);
        v.box({132, 107, 128, 3}, aqua, 202, 1);
    }
    v.box({144, 160, 108, 36}, deep, 243, 12);
    v.center(Action, ice(r) ? num(amount, 1) + "%" : degrees(amount), 198, 178, ice(r) ? aqua : gold, 102);
    v.box({318, 188, 98, 34}, night, 225, 10);
    v.center(Tag, to_string(mass(r)) + tr(" г"), 367, 205, light, 87);
}

inline void cabinScene(View &ui, const Lab &r, uint64_t ms, double temp) {
    auto &v = ui.v;
    int i = r.level;
    bool summer = r.mode == 2;
    bool after = r.mode == 3 && r.s[3] > ticks(r) / 2;
    int outside = r.mode == 1 ? cabins[i].air
                  : summer    ? summers[i].air
                              : (after ? winters[i].night : winters[i].day);
    v.box({8, 62, 419, 197}, after ? 0x21366a : summer ? 0x70cde4 : 0x6199b8, 255, 13);
    v.disk(370, 108, 39, after ? aqua : gold, 75);
    v.disk(370, 108, 25, after ? paper : 0xffe1a4);
    if (after)
        v.disk(379, 101, 20, 0x364d86);
    for (int j = 0; j < 12; ++j) {
        int x = 34 + 31 * j, y = 182 + (j * 43) % 27;
        v.disk(x, y, 25, summer ? 0x46a584 : 0xaad4df);
    }
    v.box({8, 194, 419, 65}, summer ? 0x79b867 : 0xd5e9ec);
    for (int x : {42, 75, 354, 395}) {
        int y = 224 - (x % 21);
        v.box({x - 4, y - 40, 8, 53}, 0x755449, 255, 3);
        for (int j = 0; j < 3; ++j) {
            v.disk(x, y - 12 - 17 * j, 23 - 4 * j, j == 0 ? 0x236362 : 0x338474);
            if (!summer)
                v.box({x - 16 + 3 * j, y - 29 - 17 * j, 33 - j * 6, 10}, 0xf2f7ff, 240, 5);
        }
    }
    if (!summer)
        for (int j = 0; j < 16; ++j)
            v.disk(19 + (j * 53) % 397, 69 + (j * 31 + int(ms / 36)) % 135, 2, 0xffffff, 185);
    int wall = r.mode == 1 ? r.s[0] : 0;
    int window = r.mode == 1 ? r.s[1] : 0;
    int roof = r.mode == 1 ? r.s[2] : 0;
    v.box({90, 227, 250, 23}, ink, 110, 11);
    v.box({100 - 3 * wall, 127, 220 + 6 * wall, 111}, 0x814134, 255, 5);
    v.box({107 - 3 * wall, 134, 206 + 6 * wall, 97}, 0xe7ae62, 255, 3);
    v.box({109, 135, 202, 92}, temp < 12 ? 0x49749a : temp > 25 ? 0xe68457 : 0xf8d99e);
    v.box({109, 220, 202, 9}, 0xac6c46);
    for (int j = 0; j < 2; ++j) {
        int x = j ? 330 : 90;
        ui.stroke(x, 138, 210, 85, 26 + 4 * roof, 0x653c4a);
        ui.stroke(x, 134, 210, 81, 17 + 4 * roof, 0xc95647);
        ui.stroke(x, 130 - 2 * roof, 210, 77 - 2 * roof, 6, summer ? 0xff9973 : 0xf7f3de);
    }
    v.box({125 - window * 2, 146 - window, 62 + window * 4, 61 + 2 * window}, 0x714343, 255, 4);
    v.box({130, 151, 52, 51}, after ? 0x324875 : 0x87d9eb);
    v.box({154, 151, 4, 51}, paper);
    v.box({130, 174, 52, 4}, paper);
    if (summer) {
        v.box({128, 149, 56, 10 * r.s[0]}, 0x42768c, 255, 3);
        for (int j = 0; j < r.s[0]; ++j)
            v.box({129, 150 + 10 * j, 54, 2}, 0x92e2db);
        for (int j = 0; j < r.s[1]; ++j) {
            int x = 65 + (int(ms / 11) + 14 * j) % 83;
            ui.stroke(x, 173 + j * 9, x + 20, 173 + j * 9, 3, light);
            ui.stroke(x + 14, 169 + j * 9, x + 20, 173 + j * 9, 3, light);
        }
    }
    v.box({201, 149, 98, 33}, deep, 245, 9);
    v.center(Action, degrees(temp), 250, 166, light, 92);
    if (r.mode > 1) {
        int power = r.s[summer ? 2 : after ? 1 : 0];
        Color color = summer ? aqua : gold;
        if (power)
            v.glow(251, 201, 52, 38, color, 152);
        v.box({210, 190, 82, 28}, ink, 255, 7);
        for (int j = 0; j < 12; ++j)
            v.box({216 + 6 * j, 194, 4, 19}, j < power ? color : quiet, 255, 2);
    } else {
        v.box({226, 207, 50, 12}, 0x9d4940, 255, 5);
        v.box({217, 190, 68, 21}, 0xd96855, 255, 6);
        v.box({212, 197, 9, 22}, 0xa74a41, 255, 3);
        v.box({281, 197, 9, 22}, 0xa74a41, 255, 3);
    }
    v.box({16, 70, 130, 28}, deep, 233, 9);
    v.center(Tag, tr("Улица ") + degrees(outside), 81, 84, light, 123);
}
inline void roomScene(View &ui, const Lab &r, const Thermal &p, uint64_t ms) {
    auto &v = ui.v;
    const int h = r.s[3];
    const auto start = roomStart(r);
    const bool nightTime = h >= winters[r.level].hoursPerShift;
    v.box({8, 62, 419, 197}, nightTime ? 0x21366a : 0x5aaac8, 255, 13);
    v.disk(392, 89, 17, nightTime ? paper : gold);
    if (nightTime)
        v.disk(399, 84, 13, 0x21366a);
    for (int j = 0; j < 14; ++j)
        v.disk(17 + j * 30, 68 + (17 * j + int(ms / 48)) % 170, 2, light, 205);
    v.box({18, 68, 192, 27}, deep, 230, 8);
    v.center(Tag, pick("Start ", "Старт ", "初始 ") + to_string(start.left) + " / " + degrees(start.right), 114, 81, light, 180);
    v.box({218, 68, 139, 27}, deep, 230, 8);
    v.center(Tag, string(nightTime ? tr("Ночь") : tr("День")) + "  ·  " + timeLabel(r, h), 287, 81, light, 127);

    // A cutaway of two rooms, each with a window, thermometer and heater.
    v.box({24, 100, 387, 146}, 0x87474a, 255, 9);
    v.box({17, 99, 401, 14}, 0xc85c42, 255, 6);
    v.box({15, 97, 405, 7}, light, 255, 3);
    for (int side = 0; side < 2; ++side) {
        int x = side ? 224 : 32;
        int window = side ? 346 : 45;
        int center = side ? 283 : 151;
        double temp = side ? p.right[h] : p.t[h];
        Color tone = temp < 12 ? 0x598fb0 : temp < 18 ? 0x88babb : temp < 24 ? 0xffd18c : 0xe8875f;
        v.box({x, 113, 179, 112}, tone);
        v.box({x, 222, 179, 9}, 0xbb7754);
        v.box({x, 231, 179, 9}, 0x86474a);
        v.box({window - 5, 121, 57, 51}, 0x884e39, 255, 6);
        v.box({window, 126, 47, 41}, nightTime ? 0x2f4679 : 0x7dd8f1);
        for (int j = 0; j < 5; ++j)
            v.disk(window + 4 + j * 9, 129 + (17 * j + int(ms / 42)) % 35, 2, light);
        v.box({window + 22, 126, 3, 41}, paper);
        v.box({window, 145, 47, 3}, paper);
        v.box({window - 7, 167, 61, 5}, light, 255, 2);
        v.box({center - 51, 122, 102, 43}, deep, 245, 11);
        v.box({center - 39, 122, 78, 4}, side ? aqua : gold, 255, 2);
        v.center(Action, degrees(temp), center, 144, side ? aqua : gold, 94);
        int power = r.s[side];
        if (power)
            v.glow(window + 23, 201, 38, 31, coral, 80 + power * 12);
        v.box({window - 11, 189, 69, 31}, ink, 255, 6);
        for (int k = 0; k < 12; ++k)
            v.box({window - 6 + k * 5, 193, 4, 22}, k < power ? gold : quiet, 255, 2);
        for (int k = 0; k < power; k += 3) {
            int rise = (int(ms / 42) + 5 * k) % 15;
            int px = window + 5 * k + int(3 * std::sin(.3 * rise));
            v.disk(px, 186 - rise, 3, light, 230 - 13 * rise);
        }
    }
    const double flow = throughDoor(r, p, h);
    string caption = tr("Дверь закрыта");
    v.box({210, 113, 15, 47}, 0x87474a);
    v.box({198, 158, 39, 6}, 0x643c3d, 255, 2);
    if (!r.s[2]) {
        v.box({198, 164, 39, 67}, 0x794345, 255, 2);
        v.box({202, 166, 31, 61}, 0xc47749, 255, 2);
        v.box({206, 170, 23, 22}, 0x9e5536, 255, 2);
        v.disk(225, 200, 4, gold);
    } else {
        v.box({198, 164, 39, 60}, paper, 120);
        v.box({194, 164, 9, 62}, 0x9e5536, 255, 2);
        caption = tr("Поток ≈ 0 кВт");
        if (std::abs(flow) >= .05) {
            int sign = flow > 0 ? 1 : -1;
            int tip = 217 + sign * 74;
            int tail = 217 - sign * 74;
            ui.stroke(tail, 195, tip, 195, 15, deep, 231);
            ui.stroke(tail, 195, tip, 195, 5, gold);
            for (int dy : {-11, 11}) {
                ui.stroke(tip, 195, tip - 14 * sign, 195 + dy, 14, deep);
                ui.stroke(tip, 195, tip - 14 * sign, 195 + dy, 5, gold);
            }
            int speed = std::min(7, 1 + int(std::abs(flow)));
            for (int k = 0; k < 3; ++k)
                v.disk(tail + sign * ((int(ms * speed / 25) + k * 44) % 132), 195, 4, light);
            caption = string(flow > 0 ? tr("Вправо ") : tr("Влево ")) + num(std::abs(flow), 1) + tr(" кВт");
        }
    }
    v.box({112, 227, 211, 29}, deep, 245, 9);
    v.center(Tag, caption, 217, 241, light, 196);
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto p = forecast(r);
    int i = r.level, n = ticks(r), time = r.s[3];
    bool rooms = twoRooms(r);
    if (rooms)
        roomScene(ui, r, p, ms);
    else if (!r.mode)
        cupScene(ui, r, ms, p.t[time]);
    else
        cabinScene(ui, r, ms, p.t[time]);
    v.box({438, 62, 192, 49}, deep, 255, 11);
    v.center(Tag,
             rooms         ? tr("Две комнаты")
             : r.mode == 3 ? tr("Отопление")
             : r.mode == 2 ? tr("Окно и воздух")
             : r.mode == 1 ? tr("Слои за монеты")
             : ice(r)      ? tr("Лёд при 0 °C")
                           : tr("Чай ") + degrees(cups[i].start),
             534, 86, light, 176);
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
    array<string, 4> info = {tr("1 шаг = 5 мин"), tr("Стена 2 · окно 2"), tr("Улица ") + degrees(summers[i].air),
                             tr("Смена ") + timeLabel(r, ticks(r) / 2)};
    array<string, 4> extra = {tr("Воздух ") + degrees(cups[i].air), tr("Крыша 1"),
                              tr("На свету ") + to_string(summers[i].sun) + tr(" кВт"),
                              to_string(winters[i].day) + " / " + degrees(winters[i].night)};
    if (rooms) {
        info[3] = tr("Улица ") + degrees(time >= n / 2 ? winters[i].night : winters[i].day);
        extra[3] = tr("Ночь с ") + timeLabel(r, n / 2);
    }
    v.box({438, bottom, 192, 378 - bottom}, deep, 185, 10);
    v.center(Tag, info[r.mode], 534, bottom + 18, light, 179);
    v.center(Tag, extra[r.mode], 534, bottom + 43, aqua, 178);
    if (r.mode == 3 && !rooms) {
        v.center(Fine, tr("День  /  ночь"), 534, bottom + 76, quiet, 176);
        v.center(Tag, tr("Потери ") + to_string(winters[i].lossPercent) + tr("% в час"), 534, bottom + 105, gold,
                 176);
    }
    if (!r.mode && rows(r) < 3)
        v.center(Tag, tr("Порция 200 г"), 534, bottom + 76, quiet, 176);
    if (r.mode == 2 && rows(r) == 2)
        v.center(Tag, tr("Без охладителя"), 534, bottom + 76, quiet, 176);
    v.box({8, 267, 419, 111}, deep, 255, 12);
    if (rooms) {
        v.center(Tag, timeLabel(r, time), 72, 284, light, 108);
        for (int side = 0; side < 2; ++side) {
            int cy = 310 + side * 37;
            Color color = side ? aqua : gold;
            v.center(Fine, side ? tr("Справа") : tr("Слева"), 72, cy, color, 105);
            v.center(Tag, degrees(side ? p.right[time] : p.t[time]), 72, cy + 17, color, 107);
        }
    } else {
        v.center(Tag, timeLabel(r, time), 72, 292, light, 108);
        v.center(Action, ice(r) ? num(p.t[time], 1) + "%" : degrees(p.t[time]), 72, 321, gold, 109);
        v.center(Fine, ice(r) ? tr("Остаток льда") : r.mode ? tr("В доме") : tr("Чай"), 72, 352, quiet, 111);
    }
    double lo = 18, hi = 23;
    if (rooms) {
        lo = *std::min_element(p.right.begin(), p.right.begin() + n + 1);
        hi = *std::max_element(p.right.begin(), p.right.begin() + n + 1);
    }
    if (r.mode != 3) {
        lo = !r.mode ? cups[i].goal - 1 : r.mode == 1 ? cabins[i].minimum : summers[i].goal - .6;
        hi = !r.mode ? cups[i].goal + 1 : r.mode == 1 ? cabins[i].start : summers[i].goal + .6;
    }
    double base = std::min(lo, *std::min_element(p.t.begin(), p.t.begin() + n + 1)) - 1;
    double scale = 68. / (std::max(hi, *std::max_element(p.t.begin(), p.t.begin() + n + 1)) + 1 - base);
    auto y = [&](double value) { return 348 - int(std::round((value - base) * scale)); };
    auto x = [&](int k) { return 143 + 268 * k / n; };
    if (!rooms)
        v.box({143, y(hi) - 2, 268, y(lo) - y(hi) + 5}, mint, 83, 2);
    if (r.mode == 3)
        v.box({x(n / 2), 276, 134, 76}, aqua, 27);
    for (int j = 0; j <= n; ++j) {
        v.box({x(j), 278, 1, 74}, light, 36);
        if (j) {
            ui.stroke(x(j - 1), y(p.t[j - 1]), x(j), y(p.t[j]), rooms ? 5 : 3, rooms ? gold : light);
            if (rooms)
                ui.stroke(x(j - 1), y(p.right[j - 1]), x(j), y(p.right[j]), 2.5, aqua);
        }
    }
    v.box({x(time) - 1, 277, 2, 75}, gold, 184);
    v.disk(x(time), y(p.t[time]), 6, gold);
    v.disk(x(time), y(p.t[time]), 3, deep);
    if (rooms) {
        v.disk(x(time), y(p.right[time]), 5, aqua);
        v.disk(x(time), y(p.right[time]), 2, deep);
    }
    v.center(Fine, pick("Start", "Старт", "初始"), 153, 363, quiet, 58);
    if (r.mode == 3)
        v.center(Fine, tr("Ночь →"), 278, 363, aqua, 80);
    v.center(Fine, timeLabel(r, n), 392, 363, light, 61);
}
} // namespace pocket::lesson
