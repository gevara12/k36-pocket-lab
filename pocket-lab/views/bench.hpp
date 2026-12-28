#pragma once
#include <cstdio>
namespace pocket {
inline string decimal(double value) {
    char buf[48];
    std::snprintf(buf, sizeof buf, "%.3f", std::abs(value) < .0005 ? 0. : value);
    string s = buf;
    auto at = s.find('.');
    if (at != string::npos) {
        while (s.back() == '0')
            s.pop_back();
        if (s.back() == '.')
            s.pop_back();
        else if (language == Language::Russian)
            s[at] = ',';
    }
    return s;
}
inline const char *comparison(std::initializer_list<double> terms) {
    for (double x : terms)
        if (std::abs(x * 1000 - std::round(x * 1000)) > epsilon)
            return " ≈ ";
    return " = ";
}
inline string lampNames(int mask) {
    string s;
    for (int i = 0; i < maxBulbs; i++)
        if (mask & (1 << i)) {
            if (!s.empty())
                s += " ";
            s += lampSymbol(i);
        }
    return s;
}
// A second view derives the same result by reducing the actual branches.
// Only use the design's topology after every free lead has been joined.
inline void reduction(Canvas &v, const Round &r, const Meter &a) {
    const auto &c = r.board();
    v.center(Serif, tr("Разбор цепи"), 320, 45, light);
    v.ornament(320, 78, 225, gold);
    if (a.fault || a.loose) {
        v.center(Stat, a.fault ? tr("Замыкание") : tr("Не все концы соединены"), 320, 139, coral);
        v.center(Body, tr("Сначала поверни провода на поле."), 320, 181, light);
        v.center(Body, tr("Красные точки отмечают свободные концы."), 320, 211, light);
        v.center(Stat, "I = U / R", 320, 291, gold);
        v.center(Body, tr("Ток в замкнутой цепи зависит от её сопротивления."), 320, 340, quiet, 529);
        return;
    }
    auto &p = r.plan();
    int at = c.common;
    auto ohm = [&](int id) { return resistance[r.dial[c.lampAt(id)]]; };
    double conductance = 0;
    string parallel;
    auto row = [&](int y, const string &label, const string &value, Color color = light) {
        v.text(Tag, label, 50, y, quiet, LeftAligned, 131);
        v.right(Body, value, 586, y, color, 393);
    };
    for (int j = 0; j < c.branches; j++) {
        int n = array<int, 3>{p.a, p.b, p.c}[j], first = at;
        string names, add;
        double sum = 0;
        bool removed = false;
        for (int k = 0; k < n; k++, at++) {
            if (k) {
                names += " + ";
                add += " + ";
            }
            names += lampSymbol(at);
            add += decimal(ohm(at));
            sum += ohm(at);
            removed |= ohm(at) == 0;
        }
        bool opened = !r.dial[c.switches[j]];
        string desc;
        if (removed || opened)
            desc = removed ? tr("Лампа снята · ток 0 А") : tr("Выключатель разомкнут · ток 0 А");
        else {
            if (!parallel.empty())
                parallel += " + ";
            parallel += "1 / " + decimal(sum);
            conductance += 1. / sum;
            desc =
                (n > 1 ? add + " = " : "") + decimal(sum) + tr(" Ом   ·   ") + decimal(a.lamp[first].amps) + tr(" А");
        }
        row(111 + 34 * j, (c.branches == 1 ? tr("Цепь ") : tr("Ветвь ")) + names, desc);
    }
    int y = 111 + 34 * c.branches;
    if (c.branches > 1) {
        if (conductance > 0) {
            row(y, tr("1 / R ветвей"), parallel, aqua);
            row(y + 34, tr("R ветвей"), decimal(1. / conductance) + tr(" Ом"), aqua);
        } else
            row(y, tr("Ветви"), tr("Нет пути для тока"), coral);
        y += 68;
    }
    if (c.common) {
        row(y, tr("Общая лампа А"), ohm(0) > 0 ? decimal(ohm(0)) + tr(" Ом") : tr("Снята"));
        y += 34;
    }
    if (a.total > epsilon) {
        string equation;
        if (c.common)
            equation =
                decimal(ohm(0)) + " + " + decimal(1. / conductance) + comparison({a.ohms, 1. / conductance});
        row(y, tr("R всей цепи"), equation + decimal(a.ohms) + tr(" Ом"), mint);
        row(y + 36, "I = U / R",
            to_string(r.volts) + " / " + decimal(a.ohms) + comparison({a.ohms, a.total}) + decimal(a.total) +
                tr(" А"),
            gold);
    } else {
        row(y, tr("Вся цепь"), tr("Разрыв · общий ток 0 А"), coral);
        row(y + 36, tr("Мощность"), tr("Все лампы погасли"), quiet);
    }
    if (y < 235) {
        v.center(Stat, c.branches == 1 ? "I = U / R" : tr("Токи ветвей складываются"), 320, 309, light, 521);
        v.center(Body,
                 c.branches == 1 ? tr("В цепи с одним путём ток везде одинаков.")
                                 : tr("Напряжение на параллельных ветвях одно и то же."),
                 320, 346, quiet, 524);
    }
    v.center(Fine, tr("Сопротивление в омах · значения округлены до тысячных"), 320, 399, quiet, 523);
}
inline void compareLamps(Canvas &v, const Round &r) {
    const auto &b = r.board();
    auto describe = [&](int k) {
        int setting = r.dial[b.lampAt(k)];
        return string(lampSymbol(k)) + (setting == 3 ? tr(" снята") : " · " + decimal(resistance[setting]) + tr(" Ом"));
    };
    v.center(Serif, tr("Те же две лампы"), 320, 40, light);
    v.center(Tag, describe(0) + "      " + describe(1) + tr("      Батарея · ") + to_string(r.volts) + tr(" В"), 320,
             76, gold, 535);
    v.box({42, 101, 556, 34}, cloth, 255, 6);
    v.center(Tag, tr("Последовательно"), 306, 117, light);
    v.center(Tag, tr("Параллельно"), 498, 117, light);
    const char *labels[] = {tr("R цепи"), tr("Общий ток"), tr("Лампа А"), tr("Лампа Б"), tr("Мощность")};
    for (int i = 0; i < 5; i++) {
        int y = 159 + i * 36;
        if (i % 2)
            v.box({42, y - 17, 556, 34}, cloth, 93, 4);
        v.text(Tag, labels[i], 57, y, quiet);
    }
    for (int i = 0; i < 2; ++i) {
        auto m = r.compare(i == 1);
        int x = i ? 498 : 306;
        v.center(Body, m.total > 0 ? decimal(m.ohms) + tr(" Ом") : tr("Обрыв"), x, 159, light);
        v.center(Action, decimal(m.total) + tr(" А"), x, 195, aqua);
        for (int k = 0; k < 2; k++) {
            int y = 231 + k * 36;
            bool on = m.lit & (1 << k);
            v.disk(x - 63, y, 8, on ? gold : rule);
            if (!on)
                v.disk(x - 63, y, 5, night);
            v.center(Body, on ? decimal(m.lamp[k].watts) + tr(" Вт") : tr("Не горит"), x + 7, y, on ? gold : quiet);
        }
        v.center(Action, decimal(r.volts * m.total) + tr(" Вт"), x, 303, mint);
    }
    v.ornament(320, 333, 211, rule);
    v.center(Tag, tr("Сравниваем только А и Б при замкнутых выключателях."), 320, 363, light, 543);
    v.center(Read,
             r.lab ? tr("Смени или сними одну лампу и сравни ещё раз.")
                   : tr("В опытах можно снять лампу и повторить сравнение."),
             320, 392, quiet, 545);
}
inline void View::measurements(Game &g) {
    auto &r = g.round();
    auto &b = r.board();
    auto a = r.measure();
    modal({18, 11, 604, 415});
    if (g.meterPage == 2) {
        compareLamps(v, r);
        footer({{Left, tr("Страницы  3/3")}, {X, tr("К схеме")}, {B, tr("Назад")}});
        return;
    }
    string count = b.bulbs >= 2 ? "3" : "2";
    if (g.meterPage == 1) {
        reduction(v, r, a);
        footer({{Left, tr("Страницы  2/") + count}, {X, tr("К схеме")}, {B, tr("Назад")}});
        return;
    }
    v.center(Serif, tr("Приборы"), 320, 39, light);
    v.center(Tag,
             tr("Источник ") + to_string(r.volts) + tr(" В     ·     Общий ток ") + decimal(a.total) +
                 tr(" А     ·     R = ") +
                 (a.total > 0 ? decimal(a.ohms) + tr(" Ом")
                  : a.fault   ? string(tr("0 Ом"))
                              : string(tr("обрыв"))),
             320, 75, gold, 550);
    constexpr int xs[] = {90, 204, 321, 428, 542};
    const char *labels[] = {tr("Лампа"), tr("R, Ом"), tr("U, В"), tr("I, А"), tr("P, Вт")};
    v.box({40, 98, 560, 31}, cloth, 255, 6);
    for (int j = 0; j < 5; ++j)
        v.center(Tag, labels[j], xs[j], 113, quiet);
    for (int i = 0; i < b.bulbs; i++) {
        int y = 146 + i * 29;
        int pos = b.lampAt(i), index = r.dial[pos];
        auto m = a.lamp[i];
        if (r.cursor == pos)
            v.box({41, y - 14, 557, 28}, 0x27636b, 255, 5);
        else if (i % 2)
            v.box({41, y - 14, 557, 28}, cloth, 106, 4);
        v.center(Tag, lampSymbol(i), xs[0], y, (a.lit & (1 << i)) ? gold : quiet);
        v.center(Body, index == 3 ? tr("Снята") : decimal(resistance[index]), xs[1], y, light);
        v.center(Body, (m.floating || a.fault) ? "—" : decimal(m.volts), xs[2], y, light);
        v.center(Body, decimal(m.amps), xs[3], y, aqua);
        v.center(Body, decimal(m.watts), xs[4], y, gold);
    }
    int y = 146 + 29 * b.bulbs;
    if (y <= 254) {
        v.ornament(320, y + 13, 174, rule);
        v.center(Action, "I = U / R                 P = U × I", 320, y + 44, mint);
    }
    v.box({47, 308, 546, 1}, rule);
    string heading, tip;
    if (a.fault) {
        heading = tr("Короткое замыкание");
        tip = tr("Источник отключён. Проверь провода.");
    } else if (a.loose) {
        heading = tr("Есть свободные концы");
        tip = tr("Поверни провода. Тире означает, что U не определено.");
    } else if (b.branches == 1) {
        heading = tr("Последовательно · ток во всех лампах одинаков");
        tip = tr("Сложи сопротивления. Напряжение делится между лампами.");
    } else if (!b.common) {
        heading = tr("Параллельно · общий ток равен сумме токов ветвей");
        tip = tr("У подключённых ветвей одинаковое напряжение.");
    } else {
        heading = tr("Смешанная цепь · лампа А на общем участке");
        tip = tr("Через неё проходит сумма токов всех подключённых ветвей.");
    }
    v.center(Tag, heading, 320, 332, mint, 553);
    v.center(Read, tip, 320, 359, light, 553);
    v.center(Fine, tr("Модель с постоянным сопротивлением · значения округлены"), 320, 397, quiet, 547);
    if (b.bulbs >= 2)
        footer({{Left, tr("Сравнение и разбор")}, {X, tr("К схеме")}, {B, tr("Назад")}});
    else
        footer({{Left, tr("Разбор цепи")}, {X, tr("К схеме")}, {B, tr("Назад")}});
}
inline void View::paint(Game &g) {
    auto &r = g.round();
    const auto &b = r.board();
    auto a = r.measure(), goal = r.goal();
    auto &selectedPart = b.parts[r.cursor];
    bool ready = r.matches(a);
    v.background(196);
    v.box({432, 0, 208, 438}, night);
    v.box({430, 0, 2, 438}, gold, 133);
    v.text(Action, r.lab ? tr("Опыты") : modeTitle(r.mode), 16, 21, light, LeftAligned, 267);
    v.right(Tag, r.lab ? modeTitle(r.mode) : tr("Задача ") + to_string(g.level + 1) + tr(" из 10"), 414, 22, gold,
            211);
    const int pitch = 54, x0 = 26, y0 = 46;
    v.box({17, 38, 396, 394}, 0xab8357, 255, 14);
    v.box({19, 40, 392, 390}, 0x132b38, 255, 13);
    constexpr int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    auto pos = [&](int i) { return SDL_Point{x0 + i % 7 * pitch + 27, y0 + i / 7 * pitch + 27}; };
    for (int i = 0; i < wires; i++) {
        auto [x, y] = pos(i);
        auto &e = b.parts[i];
        if (e.part == Part::Empty) {
            v.disk(x, y, 2, 0x46626d);
            continue;
        }
        Color base = r.cursor == i ? 0x47544b : 0x1e414e;
        v.box({x - 26, y - 26, 52, 52}, base, 255, 6);
        clickable({x - 27, y - 27, 54, 54}, Target::Square, i);
    }
    for (int i = 0; i < wires; i++) {
        auto [x, y] = pos(i);
        auto &e = b.parts[i];
        if (e.part == Part::Empty)
            continue;
        int value = r.dial[i], mask = e.mask(value);
        int h = e.part == Part::Lamp ? 15 : e.part == Part::Switch ? 13 : e.part == Part::Cell ? 20 : 0;
        bool current = false;
        for (int d = 0; d < 4; ++d)
            if (mask & (1 << d)) {
                int j = b.adjacent(i, d);
                bool open = j < 0 || !(b.parts[j].mask(r.dial[j]) & (1 << (d ^ 2)));
                int l = open ? 22 : 27;
                int x1 = x + dx[d] * h, y1 = y + dy[d] * h, x2 = x + dx[d] * l, y2 = y + dy[d] * l;
                double flow = a.flow[i][d];
                bool live = std::abs(flow) > epsilon;
                current |= live;
                stroke(x1, y1, x2, y2, 9, 0x0a232e);
                stroke(x1, y1, x2, y2, 6, live ? 0x35c5b4 : 0xbf8050);
                stroke(x1, y1 - 1, x2, y2 - 1, 2, live ? 0xa2ffe7 : 0xf0b876);
                if (open) {
                    v.disk(x2, y2, 4, 0x9b352f);
                    v.disk(x2, y2, 2, coral);
                }
                if (live) {
                    double f = std::fmod(g.scene * .001 * (.9 + std::min(1., std::abs(flow))) + .3, 1.);
                    if (flow < 0)
                        f = 1 - f;
                    int t = int(h + f * (l - h));
                    v.disk(x + dx[d] * t, y + dy[d] * t, 2, light);
                }
            }
        if (e.part == Part::Lead) {
            v.disk(x, y, __builtin_popcount(unsigned(mask)) == 3 ? 6 : 3, current ? 0x51e9cb : 0xdf9b5b);
            if (__builtin_popcount(unsigned(mask)) == 3)
                v.disk(x, y, 2, deep);
        }
        if (e.part == Part::Switch) {
            int dir = e.positive, xx = dx[dir], yy = dy[dir];
            int px = x - xx * 13, py = y - yy * 13;
            int ux = x + xx * 13, uy = y + yy * 13;
            int ax = value ? ux : x + xx * 8 + yy * 14, ay = value ? uy : y + yy * 8 - xx * 14;
            stroke(px, py, ax, ay, 7, deep);
            stroke(px, py, ax, ay, 4, value ? mint : coral);
            for (int s : {-1, 1}) {
                v.disk(x + s * xx * 13, y + s * yy * 13, 6, 0x141c28);
                v.disk(x + s * xx * 13, y + s * yy * 13, 4, value ? mint : coral);
            }
            if (!value)
                v.disk(ax, ay, 3, coral);
        }
        if (e.part == Part::Cell) {
            int d = e.positive;
            bool horizontal = d % 2 == 1;
            v.box({x - (horizontal ? 20 : 12), y - (horizontal ? 12 : 20), horizontal ? 41 : 25,
                   horizontal ? 25 : 41},
                  0x0d1c25, 255, 5);
            for (int s : {1, -1}) {
                int mx = x + dx[d] * s * 10, my = y + dy[d] * s * 10;
                v.box({mx - 9, my - 9, 19, 19}, s > 0 ? 0xbc4935 : 0x465f72, 255, 4);
                v.center(Tag, s == 1 ? "+" : "−", mx, my, light);
            }
        }
        if (e.part == Part::Lamp) {
            auto m = a.lamp[e.bulb];
            bool lit = (a.lit & (1 << e.bulb)) != 0;
            double brightness = std::min(1., std::pow(m.watts / 24., .34));
            if (lit) {
                v.disk(x, y, 25, gold, 33 + int(80 * brightness));
                v.disk(x, y, 20, gold, 50 + int(100 * brightness));
            }
            v.disk(x, y, 16, lit ? 0xffc84a : 0x718c94);
            v.disk(x, y, 14, lit ? 0xee9a32 : 0x102c3d);
            if (lit)
                v.disk(x, y, 14, 0xffffb3, 105 + int(150 * brightness));
            v.center(Action, lampSymbol(e.bulb), x, y - 1, lit ? 0x5e3613 : light);
            if (value == 3)
                stroke(x - 11, y + 10, x + 11, y - 11, 3, coral);
            else if (r.lab || r.mode == 3) {
                bool flat = mask == 10;
                int tx = flat ? x : x + 20, ty = flat ? y - 19 : y + 2;
                v.box({tx - 11, ty - 8, 22, 16}, 0x0b1d2a, 240, 5);
                v.center(Fine, decimal(resistance[value]), tx, ty, light, 20);
            }
        }
    }
    // The open centre of one- and two-branch diagrams is a live notebook.
    // Do not cover a contact even when the challenge has been rotated.
    if (b.branches <= 2) {
        int mx = 3, my = b.branches == 1 ? 3 : 2;
        for (int n = 0; n < b.rotation; n++) {
            int t = mx;
            mx = 6 - my;
            my = t;
        }
        auto center = pos(mx + my * 7);
        int cx = center.x, cy = center.y;
        bool narrow = b.branches == 2 && (b.rotation % 2);
        int w = narrow ? 148 : 250;
        int h = b.branches == 1 ? 190 : narrow ? 200 : 142;
        int top = cy - h / 2, mid = cy;
        v.box({cx - w / 2, top, w, h}, 0x294a52, 255, 13);
        v.box({cx - w / 2 + 1, top + 1, w - 2, h - 2}, 0x102b37, 255, 12);
        if (b.branches == 1) {
            v.center(Action, tr("Один путь для тока"), cx, top + 27, gold, 225);
            v.ornament(cx, top + 50, 93, rule);
            if (a.loose || a.fault || a.total <= epsilon) {
                v.center(Action, tr("Цепь разомкнута"), cx, top + 82, light, 226);
                v.center(Stat, tr("I = 0 А"), cx, top + 120, aqua);
                v.center(Tag,
                         a.loose                 ? tr("Соедини красные точки")
                         : r.dial[b.switches[0]] ? tr("Верни лампу в цепь")
                                                 : tr("Замкни выключатель"),
                         cx, top + 162, quiet, 226);
            } else {
                string sum;
                for (int k = 0; k < b.bulbs; k++) {
                    if (k)
                        sum += " + ";
                    sum += decimal(resistance[r.dial[b.lampAt(k)]]);
                }
                v.center(Tag, "R = " + sum + (b.bulbs > 1 ? " = " + decimal(a.ohms) : "") + tr(" Ом"), cx,
                         top + 75, light, 224);
                v.center(Stat, "I = U / R", cx, top + 111, aqua);
                v.center(Body,
                         to_string(r.volts) + " / " + decimal(a.ohms) + comparison({a.ohms, a.total}) +
                             decimal(a.total) + tr(" А"),
                         cx, top + 149, light, 226);
            }
        } else {
            int u = b.common, vv = u + r.plan().a;
            string i1 = decimal(a.lamp[u].amps), i2 = decimal(a.lamp[vv].amps);
            v.center(Tag, b.common ? tr("Смешанная") : tr("Две ветви"), cx, top + 22, gold, w - 11);
            if (narrow) {
                v.center(Tag, "I1 = " + i1 + tr(" А"), cx, mid - 42, quiet, w - 10);
                v.center(Tag, "I2 = " + i2 + tr(" А"), cx, mid - 11, quiet, w - 10);
                v.center(Tag, "I = I1 + I2", cx, mid + 27, light, w - 10);
                v.center(Action, decimal(a.total) + tr(" А"), cx, mid + 63, aqua, w - 10);
            } else {
                v.center(Tag, "I = I1 + I2", cx, top + 53, light, w - 18);
                v.center(Action,
                         i1 + " + " + i2 + comparison({a.lamp[u].amps, a.lamp[vv].amps, a.total}) +
                             decimal(a.total) + tr(" А"),
                         cx, top + 84, aqua, w - 18);
                v.center(Read, b.common ? tr("Через А идёт весь ток") : tr("Токи ветвей складываются"), cx, top + 118,
                         quiet, w - 18);
            }
        }
    }
    auto [x, y] = pos(r.cursor);
    selected({x - 25, y - 25, 51, 51}, g.fx == Event::Blocked && g.age() < 400 ? coral : gold);
    v.player(g.player, 462, 28, 16);
    v.text(Action, g.profileName(g.player), 488, 27, gold, LeftAligned, 137);
    v.box({447, 52, 178, 1}, rule);
    v.center(Tag,
             r.lab                            ? tr("Свободный опыт")
             : r.mode == 3                    ? tr("Нужный ток")
             : goal.lit == (1 << b.bulbs) - 1 ? tr("Зажги все")
                                              : tr("Зажги только"),
             536, 76, quiet);
    string objective = r.lab         ? (tr("Схема ") + to_string(r.mode + 1) + tr(" из 3"))
                       : r.mode == 3 ? (decimal(goal.total) + tr(" А"))
                                     : lampNames(goal.lit);
    v.center(Stat, objective, 536, 104, gold, 185);
    metric(tr("Батарея"), to_string(r.volts) + tr(" В"), 144);
    metric(tr("Ток"), decimal(a.total) + tr(" А"), 178, aqua);
    metric(tr("R цепи"), a.total > epsilon ? decimal(a.ohms) + tr(" Ом") : a.fault ? tr("0 Ом") : tr("Обрыв"), 210);
    v.ornament(536, 237, 77, rule);
    string label, description, action;
    int dial = r.dial[r.cursor];
    bool lamp = selectedPart.part == Part::Lamp;
    switch (selectedPart.part) {
    case Part::Lead:
        label = tr("Провод");
        description = a.loose ? tr("Есть разрывы") : tr("Стыки на месте");
        action = r.lab ? tr("Выбери лампу") : keyName(A) + tr("  Повернуть");
        break;
    case Part::Lamp: {
        int id = selectedPart.bulb;
        label = string(tr("Лампа ")) + lampSymbol(id);
        if (dial != 3)
            label += " · " + decimal(resistance[dial]) + tr(" Ом");
        auto m = a.lamp[id];
        description = dial == 3    ? tr("Лампа снята")
                      : m.floating ? tr("Нет контакта")
                                   : decimal(m.volts) + tr(" В  ") + decimal(m.amps) + tr(" А");
        action = r.active(r.cursor) ? keyName(A) + tr("  Сменить") : tr("X  Измерения");
        break;
    }
    case Part::Switch:
        label = tr("Выключатель");
        description = dial ? tr("Замкнут") : tr("Разомкнут");
        action = keyName(A) + (dial ? tr("  Разомкнуть") : tr("  Замкнуть"));
        break;
    case Part::Cell:
        label = tr("Источник");
        description = to_string(r.volts) + tr(" В");
        action = r.lab ? keyName(A) + tr("  Изменить") : tr("X  Измерения");
        break;
    case Part::Empty:
        break;
    }
    v.center(Action, label, 536, 262, light, 181);
    v.center(Tag, description, 536, 291, lamp ? aqua : quiet, 184);
    v.center(Tag, action, 536, 326, gold, 183);
    if (a.fault)
        status(tr("Замыкание"), tr("Проверь провода"), coral);
    else if (r.lab)
        status(tr("Y  Другая схема"), keyName(B) + tr("  К режимам"));
    else if (ready)
        status(tr("Цель достигнута"), tr("Y  Завершить"), mint);
    else if (a.loose)
        status(tr("Концы проводов"), tr("Соедини их"), g.fx == Event::Miss ? coral : gold);
    else if (g.fx == Event::Miss && g.age() < 1600)
        status(r.mode == 3 ? tr("Ток другой") : tr("Проверь лампы"), tr("Попробуй ещё"), coral);
    else if (r.mode == 3)
        status(tr("Меняй лампы"), tr("Зажги все"));
    else
        status(tr("Выключатели"), tr("Меняй их по ") + keyName(A));
    if (r.lab)
        footer({{A, tr("Изменить")}, {X, tr("Приборы")}, {Y, tr("Схема")}, {Select, tr("Правила")}});
    else {
        const char *command = selectedPart.part == Part::Lead ? tr("Повернуть")
                              : selectedPart.part == Part::Switch ? (dial ? tr("Разомкнуть") : tr("Замкнуть"))
                              : lamp && r.active(r.cursor) ? tr("Сменить")
                                                          : tr("Действие");
        footer({{A, command}, {X, tr("Приборы")}, {Y, ready ? tr("Завершить") : tr("Проверить")},
                {Start, tr("Пауза")}});
    }
}
} // namespace pocket
