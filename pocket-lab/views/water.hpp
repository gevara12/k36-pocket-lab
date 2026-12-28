#pragma once
namespace pocket::lesson {
constexpr Color waterBlue = 0x1689cb, waterLine = 0x83eeff, machine = 0x112d44, piping = 0x4c7285;
inline void backdrop(View &ui, int bottom) {
    auto &v = ui.v;
    v.box({8, 62, 624, bottom - 62}, 0x153951, 255, 10);
    for (int i = 26; i < 630; i += 29)
        v.box({i, 66, 1, bottom - 70}, aqua, 18);
    for (int y = 80; y < bottom; y += 29)
        v.box({12, y, 615, 1}, aqua, 18);
    v.box({8, bottom - 18, 624, 18}, 0x10293c, 255, 6);
    v.box({8, bottom - 18, 624, 3}, piping);
}
inline void pipe(View &ui, int x, int y, int a, int b, bool full, int d = 17) {
    ui.stroke(x, y, a, b, d + 4, machine);
    ui.stroke(x, y, a, b, d, piping);
    ui.stroke(x, y, a, b, d - 6, full ? waterBlue : machine);
}
inline void tag(Canvas &v, int x, int y, int w, const string &value, Color text = light) {
    v.box({x - w / 2, y - 13, w, 26}, machine, 244, 6);
    v.center(Tag, value, x, y, text, w - 6);
}
inline void arrowMark(View &ui, double x, double y, int d, Color c) {
    ui.stroke(x - 6 * d, y - 5, x, y, 3, c);
    ui.stroke(x - 6 * d, y + 5, x, y, 3, c);
}
inline void surface(Canvas &v, int x, int y, int w, int h, uint64_t ms) {
    if (h <= 0)
        return;
    v.box({x, y, w, h}, waterBlue);
    v.box({x, y, w, 3}, waterLine);
    int dx = int(4 * std::sin(ms * .003));
    if (h > 9)
        v.box({x + w / 2 - 14 + dx, y + 6, 28, 2}, light, 144, 1);
    if (h > 33)
        v.box({x + 6, y + 13, 6, h - 23}, aqua, 80, 3);
}
inline void stopcock(View &ui, int x, int y, bool open, bool selected) {
    auto &v = ui.v;
    if (selected) {
        v.disk(x, y, 27, gold);
        v.disk(x, y, 23, machine);
    }
    v.disk(x, y, 19, machine);
    v.disk(x, y, 16, open ? mint : coral);
    int dx = open ? 22 : 0, dy = open ? 0 : 22;
    ui.stroke(x - dx, y - dy, x + dx, y + dy, 9, machine);
    ui.stroke(x - dx, y - dy, x + dx, y + dy, 5, light);
    v.disk(x, y, 5, machine);
    v.disk(x, y, 2, gold);
}
inline void towerScene(View &ui, const Lab &r, uint64_t ms) {
    auto h = head(r);
    auto &v = ui.v;
    int level = 280 - 10 * h.surface, out = 280 - 10 * h.tap;
    v.box({28, 73, 196, 221}, piping, 255, 8);
    v.box({35, 76, 182, 211}, machine, 255, 3);
    surface(v, 35, level, 182, 287 - level, ms);
    for (int i = 0; i <= 20; ++i)
        v.box({35, 279 - 10 * i, i % 5 ? 10 : 23, 2}, light, 178);
    tag(v, 126, std::clamp(level + 19, 95, 252), 119, tr("Вода ") + meters(h.surface), aqua);
    pipe(ui, 186, 280, 490, 280, true);
    if (out < 280) {
        int fill = std::max(out, level);
        pipe(ui, 490, 280, 490, fill, true);
        if (fill > out)
            pipe(ui, 490, fill, 490, out, false);
    }
    pipe(ui, 490, out, 585, out, h.surface >= h.tap);
    v.box({576, out - 4, 17, 21}, piping, 255, 3);
    v.box({574, out + 10, 21, 7}, light, 255, 2);
    stopcock(ui, 541, out, false, false);
    tag(v, 548, out - 40, 140, tr("Кран ") + meters(h.tap), gold);
    v.box({415, level, 69, 2}, aqua, 180);
    for (int x = 222; x < 411; x += 18)
        v.box({x, level, 10, 2}, aqua, 167);
    int x = 326, y = 161;
    ui.stroke(x, y + 44, x, 274, 8, piping);
    v.disk(x, y, 76, machine);
    v.disk(x, y, 71, 0x355d73);
    v.disk(x, y, 66, machine);
    for (int k = 0; k <= 10; ++k) {
        double a = pi * (1.18 + .064 * k);
        ui.stroke(x + 51 * std::cos(a), y + 51 * std::sin(a), x + 61 * std::cos(a), y + 61 * std::sin(a), 3,
                  k % 5 ? light : gold);
    }
    double angle = pi * (1.18 + .64 * h.pressure() / 200.);
    ui.stroke(x, y, x + 49 * std::cos(angle), y + 49 * std::sin(angle), 4, coral);
    v.disk(x, y, 7, gold);
    v.disk(x, y, 4, machine);
    v.center(Action, kPa(h.pressure()), x, y + 28, light, 98);
    tag(v, 327, 250, 120, tr("Манометр"), light);
    tag(v, 530, 111, 163, h.surface < h.tap ? tr("Труба сухая") : tr("Кран закрыт"),
        h.surface < h.tap ? coral : mint);
}
inline void vesselPair(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto t = tanks(r);
    double time = (ms % 5700) / 1000.;
    double f = std::clamp((time - .95) / 2.75, 0., 1.);
    double fraction = 1. - (1. - f) * (1. - f);
    double moved = t.transfer() * fraction;
    int target = 245 - 14 * mixes[r.level].mark;
    bool open = time >= .95;
    pipe(ui, 159, 241, 481, 241, open);
    stopcock(ui, 320, 241, open, false);
    if (f > 0 && f < 1 && t.transfer() != 0) {
        int dir = t.transfer() > 0 ? 1 : -1;
        double dx = std::fmod(std::abs(moved) * 25., 34.);
        for (int x = 258; x <= 401; x += 34) {
            int px = x + int(dir * dx);
            if (std::abs(px - 320) > 27 && px > 265 && px < 373)
                arrowMark(ui, px, 241, dir, light);
        }
    }
    auto tank = [&](int center, int a, int initial, double now, const string &name) {
        int width = a * 48;
        int left = center - width / 2;
        int surf = 245 - int(std::round(now * 14));
        v.box({left - 6, 99, width + 12, 153}, piping, 255, 4);
        v.box({left, 99, width, 146}, machine);
        surface(v, left, surf, width, 245 - surf, ms);
        for (int j = 0; j < 11; ++j)
            v.box({left, 245 - j * 14, j % 5 ? 6 : 13, 2}, light, 160);
        v.box({left - 4, 243 - int(std::round(14 * t.result())), width + 8, 3}, mint);
        v.box({left + width - 3, target - 2, 12, 4}, gold);
        v.box({left + width - 9, target - 6, 7, 12}, gold, 255, 3);
        tag(v, center, 81, 216, name + tr(" · дно ") + area(a), light);
        tag(v, center, 276, 203, pick("Start ", "Старт ", "初始 ") + to_string(initial) + tr(" дм"), light);
    };
    tank(159, t.a, t.left, t.left - moved / t.a, tr("Бак А"));
    tank(481, t.b, t.right, t.right + moved / t.b, tr("Бак Б"));
    tag(v, 320, 122, 119, tr("Цель ") + to_string(mixes[r.level].mark) + tr(" дм"), gold);
    tag(v, 320, 165, 117, tr("Итог ") + num(t.result()) + tr(" дм"), mint);
    string label = !open               ? tr("До открытия")
                   : t.transfer() == 0 ? tr("Уровни равны")
                   : f == 1            ? tr("После выравнивания")
                   : t.transfer() > 0  ? tr("Вода из А в Б")
                                       : tr("Вода из Б в А");
    v.center(Tag, label, 320, 310, light, 298);
}
inline void pumpScene(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    bool powered = controlCount(r) == 5;
    int q = flow(r), pressureValue = pressure(r);
    v.center(Tag, tr("Вентили"), 212, 83, light, 110);
    v.center(Tag, tr("Сопротивление"), 351, 83, light, 174);
    v.center(Tag, tr("Расход"), 498, 83, light, 105);
    pipe(ui, 144, 125, 144, 305, true);
    pipe(ui, 578, 125, 578, 305, q > 0);
    pipe(ui, 572, 215, 608, 215, q > 0);
    pipe(ui, 93, 215, 148, 215, true);
    for (int j = 0; j < 4; ++j) {
        int y = 125 + j * 60, rate = branch(r, j);
        pipe(ui, 144, y, 210, y, true);
        pipe(ui, 210, y, 578, y, rate > 0);
        if (rate > 0) {
            for (int x = 235; x < 574; x += 40) {
                int px = x + int(std::fmod(ms * .01 * std::sqrt(double(rate)), 40.));
                if (px < 573)
                    arrowMark(ui, px, y, 1, light);
            }
        }
        stopcock(ui, 210, y, rate > 0, r.cursor == j);
        tag(v, 351, y, 101, "R = " + to_string(lines[r.level].resistance[j]), gold);
        tag(v, 498, y, 110, flowText(rate), rate ? mint : quiet);
        v.disk(144, y, 6, waterLine);
        v.disk(578, y, 6, q ? aqua : piping);
    }
    if (r.cursor == 4)
        v.disk(76, 215, 50, gold);
    v.disk(76, 215, 46, machine);
    v.disk(76, 215, 39, waterBlue);
    v.disk(76, 215, 34, machine);
    for (int j = 0; j < 4; ++j) {
        double a = ms * .001 * (1 + r.s[4]) + j * pi * .5;
        ui.stroke(76, 215, 76 + 26 * std::cos(a), 215 + 26 * std::sin(a), 11, aqua);
    }
    v.disk(76, 215, 9, gold);
    v.center(Tag, tr("Насос"), 76, 146, light, 99);
    tag(v, 76, 285, 107, kPa(pressureValue), r.cursor == 4 ? gold : aqua);
    if (powered)
        v.center(Fine, tr("30–120 кПа"), 76, 310, light, 109);
    v.box({24, 339, 592, 32}, machine, 255, 8);
    int selected = r.cursor;
    string status = selected == 4 ? tr("Меняй давление насоса шагом 30 кПа")
                                  : tr("Ветвь ") + to_string(1 + selected) + " · " +
                                        (r.s[selected] ? string(tr("открыта")) : tr("закрыта")) + tr(" · при открытии ") +
                                        to_string(pressureValue) + " / " +
                                        to_string(lines[r.level].resistance[selected]) + " = " +
                                        flowText(pressureValue / lines[r.level].resistance[selected]);
    v.center(Tag, status, 320, 355, gold, 577);
}
inline void jackScene(View &ui, const Press &p, uint64_t ms) {
    auto &v = ui.v;
    // A single slow demonstration stroke, followed by an immediate reset for replay.
    double t = std::clamp(((ms % 5000) / 1000. - .8) / 2.5, 0., 1.);
    double travel = t * t * (3 - 2 * t);
    int smallY = 155 + int(std::round(4 * p.travel * travel));
    int bigY = 236 - int(std::round(4 * p.rise() * travel));
    int small = int(std::round(26 * std::sqrt(double(p.small))));
    int big = int(std::round(26 * std::sqrt(double(p.big))));
    pipe(ui, 141, 270, 497, 270, true, 29);
    for (int x = 207; x < 419; x += 38) {
        if (t > 0 && t < 1)
            arrowMark(ui, x + int(std::fmod(travel * p.small * p.travel * .5, 38.)), 270, 1, light);
    }
    auto piston = [&](int x, int w, int y, int start, int size, bool input) {
        v.box({x - w / 2 - 7, 128, w + 14, 157}, piping, 255, 5);
        v.box({x - w / 2, 128, w, 150}, machine);
        surface(v, x - w / 2, y, w, 278 - y, ms);
        v.box({x - 10, y - 34, 20, 34}, 0x93abb4);
        v.box({x - 5, y - 34, 5, 32}, light, 129);
        v.box({x - w / 2, y - 9, w, 10}, gold, 255, 3);
        v.box({x - w / 2, y - 11, w, 4}, 0x8e573c);
        v.box({x - w / 2 - 16, y - 41, w + 32, 9}, gold, 255, 3);
        v.box({x - w / 2 - 24, start - 7, 17, 4}, light);
        int tx = input ? 48 : 383;
        ui.stroke(tx, start - 5, tx, y - 5, 3, input ? coral : mint);
        v.disk(tx, y - 5, 5, input ? coral : mint);
        tag(v, x, 302, 165, tr("Площадь ") + pistonArea(size), light);
    };
    piston(141, small, smallY, 155, p.small, true);
    piston(497, big, bigY, 236, p.big, false);
    tag(v, 141, 87, 182, tr("Вниз ") + to_string(p.input) + tr(" Н"), gold);
    tag(v, 497, 87, 202, tr("Вверх ") + num(p.output()) + tr(" Н"), mint);
    v.box({221, 133, 154, 110}, machine, 255, 10);
    v.center(Tag, tr("Ход поршней"), 298, 150, light, 145);
    v.center(Action, "↓ " + to_string(p.travel) + tr(" см"), 298, 177, coral, 150);
    v.center(Action, "↑ " + num(p.rise()) + tr(" см"), 298, 203, mint, 150);
    v.center(Fine, travel == 1 ? tr("Конец хода") : travel == 0 ? tr("Начало хода") : tr("Подъём"), 298, 228, light, 146);
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    backdrop(ui, r.mode == 2 ? 379 : 320);
    if (r.mode == 0)
        towerScene(ui, r, ms);
    if (r.mode == 1)
        vesselPair(ui, r, ms);
    if (r.mode == 2)
        pumpScene(ui, r, ms);
    if (r.mode == 3)
        jackScene(ui, press(r), ms);
}
} // namespace pocket::lesson
