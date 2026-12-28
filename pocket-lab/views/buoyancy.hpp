#pragma once
namespace pocket::lesson {
constexpr Color hullBlue = 0x11314b, foam = 0xc3faf3, tankBlue = 0x26c3da;
inline void sea(View &ui, int surface, uint64_t ms) {
    auto &v = ui.v;
    v.box({8, 62, 624, 258}, 0x70c6d9);
    if (surface > 120) {
        v.glow(365, 119, 55, 55, paper, 195);
        v.disk(365, 119, 24, light);
        for (int i = 0; i < 8; ++i) {
            v.disk(54 + i * 49, 184, 35 + (13 * i) % 24, 0x519292);
            v.disk(36 + i * 50, 191, 29 + (7 * i) % 26, 0x337070);
        }
        v.box({42, 112, 18, 50}, paper);
        v.box({42, 127, 18, 13}, 0xd45c49);
        v.box({39, 103, 24, 11}, hullBlue, 255, 2);
        v.box({45, 105, 12, 8}, gold);
        v.disk(51, 99, 7, 0xcf533a);
    }
    v.box({8, surface, 624, 320 - surface}, 0x13668b);
    for (int j = 0; j < 6; ++j) {
        int x = 72 * j + 73;
        ui.stroke(x, surface, x - 51, 291, 29, 0x79e4e8, 23);
        v.box({x - 55, 299 - j % 4 * 6, 71, 19 + j % 4 * 6}, 0x0d4864, 255, 8);
    }
    for (int i = 0; i < 13; ++i) {
        int x = 38 + (i * 91) % 350;
        int y = 294 - int((ms / 42 + i * 17) % (281 - surface));
        int radius = 3 + i % 3;
        v.disk(x, y, radius, aqua, 142);
        v.disk(x, y, radius - 1, 0x126588);
    }
    v.box({8, 297, 426, 23}, 0xb49263);
    for (int j = 0; j < 7; ++j) {
        int x = 26 + 58 * j;
        int h = 7 + (j * 7) % 22;
        ui.stroke(x, 307, x + 5 * std::sin(ms * .001 + j), 306 - h, 4, 0x408970);
        v.box({x - 7, 304, 22, 6}, 0x77695b, 255, 3);
    }
    v.box({8, surface - 2, 426, 4}, foam);
    for (int j = 0; j < 7; ++j) {
        int x = 22 + j * 55 + int(6 * std::sin(ms * .0015 + j));
        v.box({x, surface + 5, 24, 2}, foam, 146);
    }
}
inline void logbook(Canvas &v, const Lab &r, const Vessel &u) {
    v.box({431, 62, 201, 258}, 0x102538);
    v.box({435, 66, 193, 250}, 0x173651, 255, 9);
    auto entry = [&](int i, const string &title, const string &value, Color color) {
        int y = 84 + 58 * i;
        v.center(Tag, title, 531, y, light, 178);
        v.center(Action, value, 531, y + 24, color, 180);
        if (i < 3)
            v.box({454, y + 41, 155, 1}, aqua, 74);
    };
    if (r.mode == 0) {
        auto f = raft(r);
        entry(0, tr("Один понтон"), litres(f.volume) + " · " + kg(f.empty), gold);
        entry(1, tr("Общий объём"), litres(u.volume), aqua);
        entry(2, tr("Груз на плоту"), kg(cargo(r)), light);
        entry(3, tr("Запас массы"), kg(u.spare()), u.spare() < f.reserve ? coral : mint);
    } else if (r.mode == 1) {
        entry(0, tr("Корпус баржи"), kg(docks[r.level].hull), gold);
        entry(1, tr("Площадь дна"), to_string(u.volume / 1000) + tr(" м²"), light);
        entry(2, tr("Вытеснено"), num(u.litres()) + tr(" л"), aqua);
        entry(3, tr("Борт над водой"), u.spare() < 0 ? tr("Перегруз") : num(100 - u.draft()) + tr(" см"),
              u.spare() < 0 ? coral : mint);
    } else if (r.mode == 2) {
        entry(0, tr("Сухая лодка"), kg(subs[r.level].dry), gold);
        entry(1, tr("Объём корпуса"), litres(u.volume), light);
        entry(2, tr("Плотность воды"), densityText(u.density), aqua);
        entry(3, tr("Масса балласта"), kg(u.mass - subs[r.level].dry), mint);
    } else {
        auto f = rescues[r.level];
        entry(0, tr("Пустой сундук"), kg(u.mass - cargo(r) - 10 * pontoons(r)), gold);
        entry(1, tr("Объём сундука"), litres(f.volume), light);
        entry(2, tr("Один поплавок"), litres(canSize(r)) + tr(" · 10 кг"), aqua);
        entry(3, tr("Общий объём"), litres(u.volume), mint);
    }
}
inline void trimScene(View &ui, const Lab &r, const Vessel &u) {
    auto &v = ui.v;
    Trim trim(r);
    const int centre = 217, arm = 38;
    int deck[2];
    bool edge = false;
    for (int side : {-1, 1}) {
        int x = centre + 4 * side * arm;
        double fraction = trim.supported(u.mass, side) * 2 / u.limit();
        bool flooded = fraction > 1.;
        edge |= flooded;
        int y = std::clamp(100 + int(std::round(80 * fraction)), 100, 211);
        deck[side > 0] = y;
        v.box({x - 33, y, 66, 81}, hullBlue, 255, 9);
        v.box({x - 29, y + 3, 58, 74}, flooded ? coral : 0xe89534, 255, 7);
        for (int k : {13, 58})
            v.box({x - 30, y + k, 61, 7}, hullBlue);
        int n = pontoons(r) / 2;
        for (int j = 0; j < n; j++)
            v.disk(x + 12 * j - 6 * (n - 1), y + 39, 4, hullBlue);
    }
    ui.stroke(38, deck[0], 396, deck[1], 10, hullBlue);
    ui.stroke(38, deck[0] - 3, 396, deck[1] - 3, 5, 0xfbc573);
    auto crate = [&](int offset, int mass) {
        int x = centre + arm * offset;
        int y = int(std::round((deck[0] + deck[1]) * .5 + (deck[1] - deck[0]) * offset * arm / 358.)) - 5;
        v.box({x - 35, y - 32, 70, 33}, 0x854430, 255, 5);
        v.box({x - 32, y - 29, 64, 27}, gold, 255, 3);
        v.center(Tag, kg(mass), x, y - 16, ink, 61);
    };
    crate(-trim.leftArm, trim.leftMass);
    crate(trim.rightArm, trim.rightMass);
    for (int k = -4; k <= 4; k++) {
        int y = (deck[0] + deck[1]) / 2 + (deck[1] - deck[0]) * k * arm / 358;
        v.disk(centre + arm * k, y, k ? 3 : 6, k ? paper : mint);
    }
    v.box({8, 178, 423, 3}, foam, 190);
    v.box({29, 273, 377, 33}, hullBlue, 242, 9);
    string state = u.spare() < 0        ? tr("Плот перегружен")
                   : edge               ? tr("Один борт под водой")
                   : trim.moment() == 0 ? tr("Палуба ровная")
                   : trim.moment() > 0  ? tr("Крен влево")
                                        : tr("Крен вправо");
    v.center(Tag, state, 217, 289, edge ? coral : light, 360);
}
inline void floatScene(View &ui, const Lab &r, const Vessel &u) {
    auto &v = ui.v;
    int y = u.spare() < 0 ? 217 : 99 + int(std::round(.8 * u.draft()));
    int n = r.mode == 0 ? pontoons(r) : 1;
    int step = r.mode == 0 ? 41 : 206 + u.volume / 25;
    int x = 202 - n * step / 2;
    if (r.mode == 0) {
        for (int j = 0; j < n; ++j) {
            int pos = x + j * step;
            v.box({pos + 1, y, step - 2, 80}, hullBlue, 255, 7);
            v.box({pos + 4, y + 2, step - 8, 75}, 0xe48735, 255, 5);
            v.box({pos + 9, y + 4, 6, 69}, gold, 191, 3);
            for (int h : {11, 59})
                v.box({pos + 2, y + h, step - 4, 7}, hullBlue);
        }
    } else {
        v.box({x, y, step, 80}, hullBlue, 255, 6);
        v.box({x + 3, y + 3, step - 6, 73}, 0xb64e3c, 255, 5);
        v.box({x + 3, y + 3, step - 6, 33}, 0xde6548);
        for (int i = -3; i <= 3; ++i) {
            v.disk(202 + i * 29, y + 16, 8, gold);
            v.disk(202 + i * 29, y + 16, 5, hullBlue);
        }
    }
    int half = std::max(55, n * step / 2 + 4);
    v.box({202 - half, y - 6, 2 * half, 7}, hullBlue, 255, 2);
    if (cargo(r)) {
        v.box({157, y - 34, 90, 28}, 0x7d462f, 255, 3);
        v.box({160, y - 31, 84, 21}, gold, 255, 2);
        v.center(Tag, kg(cargo(r)), 202, y - 21, ink, 79);
    }
    v.box({x, 179, n * step, 64}, 0x095789, 65);
    v.box({8, 178, 423, 3}, foam, 201);
    if (r.mode == 1) {
        int target = 179 + int(.8 * docks[r.level].target);
        v.box({348, 179, 4, 82}, hullBlue);
        for (int k = 0; k <= 10; ++k)
            v.box({348, 179 + 8 * k, k % 5 ? 10 : 18, 2}, hullBlue);
        v.box({334, y + 78, 18, 4}, gold);
        v.box({347, target - 2, 22, 4}, mint);
        v.box({369, target - 13, 58, 26}, hullBlue, 255, 5);
        v.center(Tag, to_string(docks[r.level].target) + tr(" см"), 398, target, mint, 54);
    }
    v.box({56, 270, 300, 25}, hullBlue, 225, 9);
    string status = u.spare() < 0    ? tr("Перегруз · на дне")
                    : u.spare() == 0 ? tr("Полное погружение")
                                     : tr("Под водой ") + num(u.draft(), 1) + tr("% объёма");
    v.center(Tag, status, 206, 282, u.spare() < 0 ? coral : light, 293);
}
inline void forceArrow(View &ui, int x, int y, int forceValue, int maxValue, bool up) {
    auto &v = ui.v;
    int sign = up ? -1 : 1;
    int tip = y + sign * int(58. * forceValue / maxValue);
    Color c = up ? mint : coral;
    ui.stroke(x, y, x, tip, 5, c);
    for (int k : {-1, 1})
        ui.stroke(x, tip, x + k * 6, tip - sign * 7, 4, c);
    int ty = y + sign * 74;
    v.box({x - 39, ty - 12, 78, 24}, hullBlue, 235, 6);
    v.center(Tag, force(forceValue), x, ty, c, 73);
}
inline void submarine(View &ui, const Lab &r, const Vessel &u, uint64_t ms) {
    auto &v = ui.v;
    int g = 10 * u.mass, up = 10 * u.limit();
    forceArrow(ui, 53, 194, up, std::max(g, up), true);
    forceArrow(ui, 386, 194, g, std::max(g, up), false);
    int y = 198 - int(40 * std::tanh(u.spare() / 100.)) + int(2 * std::sin(ms * .0017));
    v.box({114, y - 24, 17, 52}, 0xb56831, 255, 5);
    v.box({112, y - 4, 42, 8}, hullBlue);
    v.box({114, y - 21, 5, 42}, gold, 255, 2);
    v.box({194, y - 55, 42, 28}, hullBlue, 255, 7);
    v.box({201, y - 51, 28, 15}, amber, 255, 5);
    v.box({215, y - 69, 6, 20}, hullBlue);
    v.box({215, y - 69, 17, 7}, hullBlue, 255, 2);
    v.box({129, y - 35, 211, 79}, hullBlue, 255, 39);
    v.box({133, y - 31, 203, 69}, 0xd8882f, 255, 34);
    v.box({134, y - 31, 201, 46}, gold, 255, 23);
    for (int x : {171, 213, 255, 297}) {
        v.disk(x, y - 16, 12, hullBlue);
        v.disk(x, y - 16, 8, 0x26779c);
        v.disk(x - 3, y - 18, 3, foam);
    }
    v.box({158, y, 153, 31}, hullBlue, 255, 7);
    v.box({162, y + 3, 145, 24}, 0x294e68, 255, 5);
    v.box({162, y + 27 - (24 * r.s[0] / 20), 145, 24 * r.s[0] / 20}, tankBlue, 203, 4);
    v.center(Tag, litres(25 * r.s[0]) + tr(" / 500 л"), 234, y + 15, light, 135);
    v.box({130, 77, 186, 27}, hullBlue, 236, 8);
    v.center(Tag, tr("Выталкивание и вес"), 223, 90, light, 176);
}
inline void salvage(View &ui, const Lab &r, const Vessel &u, uint64_t ms) {
    auto &v = ui.v;
    int n = pontoons(r);
    int load = 260 - int(62 * std::tanh(std::max(0, u.spare()) / 25.));
    int y = load - 87 + int(2 * std::sin(ms * .002));
    int radius = 11 + canSize(r) / 12;
    for (int j = 0; j < n; ++j) {
        int x = 220 + 23 * (2 * j - n + 1);
        int tie = 220 + (x - 220) / 3;
        ui.stroke(x, y, tie, load, 2, paper);
        v.disk(x, y, radius + 1, hullBlue);
        v.disk(x, y, radius - 1, 0xe78c30);
        v.disk(x - 1, y - 2, radius - 3, gold);
        v.disk(x - 4, y - 6, 4, light);
        v.box({x - radius + 1, y + 3, 2 * radius - 2, 5}, hullBlue);
    }
    v.box({158, load, 124, 37}, 0x4e3533, 255, 5);
    v.box({161, load + 3, 118, 30}, 0x9b5336, 255, 4);
    v.box({158, load + 9, 124, 4}, gold);
    for (int x : {169, 264})
        v.box({x, load + 1, 7, 34}, gold);
    v.box({180, load + 7, 80, 23}, hullBlue, 255, 5);
    v.center(Tag, "+ " + kg(cargo(r)), 220, load + 18, light, 74);
    v.box({121, load - 57, 198, 28}, hullBlue, 244, 7);
    string motion = u.spare() > 0 ? tr("Всплытие ↑") : u.spare() < 0 ? tr("На грунте") : tr("Силы равны");
    v.center(Tag, motion, 220, load - 44, u.spare() > 0 ? mint : light, 186);
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto u = vessel(r);
    sea(ui, r.mode < 2 ? 179 : 80, ms);
    if (twin(r))
        trimScene(ui, r, u);
    else if (r.mode < 2)
        floatScene(ui, r, u);
    else if (r.mode == 2)
        submarine(ui, r, u, ms);
    else
        salvage(ui, r, u, ms);
    logbook(ui.v, r, u);
}
} // namespace pocket::lesson
