#pragma once
namespace pocket::lesson {
struct Point {
    double x, y;
};
inline Point offset(Point a, double angle, double length) {
    return {a.x + length * std::cos(angle * rad), a.y + length * std::sin(angle * rad)};
}
// Clip a directed segment to the optical bench before stroking the luminous core.
inline void beam(View &ui, Point p, Point q, Color color, uint64_t ms, int alpha = 255) {
    double u = q.x - p.x, w = q.y - p.y;
    double lo = 0, hi = 1;
    auto edge = [&](double a, double b, double low, double high) {
        if (std::abs(b) < 1e-8)
            return a >= low && a <= high;
        double left = (low - a) / b, right = (high - a) / b;
        if (left > right)
            std::swap(left, right);
        lo = std::max(lo, left);
        hi = std::min(hi, right);
        return lo < hi;
    };
    if (!edge(p.x, u, 18, 416) || !edge(p.y, w, 110, 308))
        return;
    Point a{p.x + lo * u, p.y + lo * w}, b{p.x + hi * u, p.y + hi * w};
    ui.stroke(a.x, a.y, b.x, b.y, 10, color, alpha / 9);
    ui.stroke(a.x, a.y, b.x, b.y, 5, color, alpha / 5);
    ui.stroke(a.x, a.y, b.x, b.y, 2.4, color, alpha);
    double t = (ms % 1450) / 1450.;
    if (alpha >= 155)
        ui.v.disk(int(a.x + (b.x - a.x) * t), int(a.y + (b.y - a.y) * t), 3, light);
}
inline void panelTitle(Canvas &v, const string &text, Color color) {
    v.box({8, 62, 418, 316}, 0x0c1a31, 255, 13);
    for (int j = 0; j < 13; ++j)
        v.box({29 + j * 31, 99, 1, 219}, 0x244366, 121);
    for (int j = 0; j < 8; ++j)
        v.box({17, 100 + j * 31, 399, 1}, 0x244366, 121);
    v.center(Tag, text, 217, 82, color, 396);
}
inline void waterLine(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto b = bend(r, material(r));
    bool out = borders[r.level].out;
    string stuff = setting(r, 1);
    string from = out ? stuff : tr("воздух"), to = out ? tr("воздух") : stuff;
    panelTitle(v, from + " → " + to + "     n = " + num(material(r)), aqua);
    v.box({9, out ? 101 : 208, 415, 107}, array<Color, 3>{0x174864, 0x28456b, 0x4f4480}[r.s[1]], 236);
    if (!r.s[1]) {
        for (int j = 0; j < 9; ++j) {
            int y = (out ? 116 : 224) + (j * 47 + int(ms / 31)) % 79;
            v.disk(38 + (j * 103) % 359, y, 3, aqua, 93);
        }
    }
    v.box({13, 206, 407, 4}, aqua, 191, 2);
    for (int j = 0; j < 19; ++j)
        v.box({216, 105 + j * 11, 2, 6}, quiet, 192);
    constexpr Point hit{217, 208};
    double angle = incidence(r);
    for (int j = 0; j <= 90; j += 10) {
        double size = j % 30 ? 63 : 66;
        for (double a : {270. - j, 90. - j}) {
            Point u = offset(hit, a, 58), w = offset(hit, a, size);
            ui.stroke(u.x, u.y, w.x, w.y, 2, quiet, 177);
        }
    }
    Point source = offset(hit, 270 - angle, 350);
    beam(ui, source, hit, gold, ms);
    beam(ui, hit, offset(hit, 270 + angle, 350), coral, ms, b.reflected ? 255 : 119);
    if (!b.reflected)
        beam(ui, hit, offset(hit, 90 - b.emergence, 360), mint, ms);
    v.glow(217, 208, 40, 39, light, 149);
    v.disk(217, 208, 5, light);
    v.center(Tag, tr("Нормаль"), 217, 332, quiet, 103);
    v.center(Tag, tr("Падение ") + setting(r, 0), 112, 358, gold, 176);
    v.center(Tag, b.reflected ? tr("Отражение ") + setting(r, 0) : tr("Выход ") + angleText(b.emergence), 316, 358,
             b.reflected ? coral : mint, 194);
}
inline void glassPrism(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    panelTitle(v, tr("Белый свет   ·   угол призмы ") + setting(r, 1), light);
    double half = .5 * apex(r), k = std::tan(half * rad);
    constexpr Point peak{217, 111};
    for (int j = 0; j < 57; ++j) {
        int w = int(3 * (j + 1) * k);
        v.box({217 - w, 111 + 3 * j, 2 * w, 3}, j % 2 ? 0x265275 : 0x255174, 230);
    }
    for (int d : {-1, 1})
        ui.stroke(peak.x, peak.y, peak.x + d * 171 * k, 282, 3, aqua);
    ui.stroke(217 - 171 * k, 282, 217 + 171 * k, 282, 3, aqua);
    Point entry{217 - 88 * k, 199};
    Point lamp = offset(entry, 180 + half - incidence(r), 370);
    beam(ui, lamp, entry, light, ms);
    auto green = bend(r, 1.519);
    double inside = half - green.first;
    double distance = (176 * k) / (std::cos(inside * rad) - k * std::sin(inside * rad));
    Point face = offset(entry, inside, distance);
    beam(ui, entry, face, paper, ms);
    auto normal = offset(face, -half, 58);
    ui.stroke(face.x, face.y, normal.x, normal.y, 1.8, quiet, 167);
    for (int j = 0; j < 3; ++j) {
        auto b = bend(r, array<double, 3>{1.514, 1.519, 1.528}[j]);
        Color tone = array<Color, 3>{0xff7361, mint, 0x73bfff}[j];
        double direction = b.emergence - half;
        if (b.reflected) {
            direction = 180 - 2 * half - inside;
            double reach = (282 - face.y) / std::sin(direction * rad);
            double side = (face.x - 217 + (face.y - 111) * k) /
                          (-std::cos(direction * rad) - k * std::sin(direction * rad));
            if (side > 0)
                reach = std::min(reach, side);
            beam(ui, face, offset(face, direction, reach), tone, ms);
        } else
            beam(ui, face, offset(face, direction, 390), tone, ms);
        v.center(Tag, array<string, 3>{tr("Красный"), tr("Зелёный"), tr("Синий")}[j], 81 + j * 135, 332, tone, 122);
        v.center(Body, b.reflected ? tr("Отражён") : angleText(b.deviation), 81 + j * 135, 356, light, 122);
    }
    v.disk(int(entry.x), int(entry.y), 5, light);
    v.disk(int(face.x), int(face.y), 4, light);
}
inline void glass(Canvas &v, int x, int y, int height, bool diverge = false) {
    Color c = diverge ? 0x9497eb : aqua;
    v.box({x - 8, y - height, 16, 2 * height}, c, 154, 8);
    v.box({x - 4, y - height, 5, 2 * height}, light, 160, 2);
    for (int sign : {-1, 1}) {
        int end = y + sign * (height - 4);
        v.box({x - 13, end - 4, 26, 8}, c, 249, 4);
        v.box({x - 9, end - 1, 17, 2}, light, 193, 1);
    }
    if (diverge) {
        for (int d : {-1, 1})
            v.box({x + 6 * d - 2, y - height / 2, 4, height}, 0x0c1a31, 251, 2);
    }
}
inline void candle(Canvas &v, int x, int y, int tip, Color c, int alpha) {
    int length = std::abs(tip - y);
    int s = tip > y ? 1 : -1;
    v.box({x - 4, std::min(y, tip) + int(s < 0) * 7, 8, std::max(1, length - 7)}, c, alpha, 2);
    v.disk(x, tip - s * 3, 5, c, alpha);
    v.disk(x, tip - s * 3, 2, light, alpha);
}
inline void bench(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto z = lens(r);
    panelTitle(v, magnifier(r) ? tr("Лупа    ·    продолжения лучей") : tr("Оптическая скамья"), aqua);
    double left = std::max(double(z.distance), -z.image);
    double right = std::max(double(magnifier(r) ? 0 : z.screen), z.image);
    double unit = 374. / (left + right);
    int x = 31 + int(left * unit), base = 208;
    int obj = x - int(z.distance * unit), target = x + int(z.image * unit);
    double h = std::min(22., 86. / std::max(1., std::abs(z.gain)));
    if (z.parallel())
        h = 18;
    double ratio = h / unit;
    v.box({16, base - 1, 401, 2}, quiet, 161);
    v.box({16, 301, 401, 7}, cloth, 255, 3);
    for (int j = -z.distance; j <= 100; j += 5) {
        int index = x + int(j * unit);
        if (index < 18 || index > 414)
            continue;
        v.box({index, 297, 2, 10}, light, 180);
    }
    glass(v, x, base, 76);
    int screen = x + int(z.screen * unit);
    if (!magnifier(r)) {
        v.box({screen - 5, 133, 10, 166}, light, 164, 5);
        v.box({screen - 2, 134, 3, 163}, light);
        v.box({screen - 12, 293, 24, 8}, quiet, 255, 4);
    }
    double source = x - z.distance * unit;
    double tip = base - h;
    beam(ui, {source, tip}, {double(x), tip}, gold, ms);
    beam(ui, {source, tip}, {double(x), double(base)}, mint, ms + 210);
    beam(ui, {double(x), tip}, {417., tip + (417 - x) * ratio / z.focus}, gold, ms);
    beam(ui, {double(x), double(base)}, {417., base + (417 - x) * ratio / z.distance}, mint, ms + 210);
    if (z.image < 0) {
        for (int j = 0; j < 11; ++j) {
            double dx = z.image * unit * j / 11;
            double x2 = x + dx;
            v.disk(int(x2), int(tip + dx * ratio / z.focus), 2, gold, 185);
            v.disk(int(x2), int(base + dx * ratio / z.distance), 2, mint, 185);
        }
    }
    for (int direction : {-1, 1}) {
        int focus = x + int(z.focus * unit * direction);
        if (focus >= 22 && focus <= 411)
            v.disk(focus, base, 4, coral);
    }
    candle(v, obj, base, int(tip), gold, 255);
    if (!z.parallel()) {
        int imageTip = int(base - z.gain * h);
        candle(v, target, base, imageTip, z.image < 0 ? aqua : coral, z.image < 0 ? 142 : 233);
        if (!magnifier(r) && std::abs(z.image - z.screen) < .01)
            v.glow(screen, imageTip, 18, 17, light, 180);
    }
    v.center(Tag, tr("Свеча ") + cm(z.distance), 98, 331, gold, 165);
    v.center(Tag, tr("Фокус ") + cm(z.focus), 315, 331, aqua, 158);
    string image = z.parallel()                                          ? tr("Лучи параллельны")
                   : z.image < 0                                         ? tr("Мнимый прямой образ")
                   : std::abs(z.image - z.screen) < .01 && !magnifier(r) ? tr("В резкости")
                                                                         : tr("Перевёрнутый образ");
    v.center(Tag, image, 216, 358, light, 374);
}
inline Color emitted(Beam rgbValue) {
    auto encode = [](int value) {
        double x = value / 100.;
        return int(std::round(255 * (x < .0031308 ? 12.92 * x : 1.055 * std::pow(x, 1 / 2.4) - .055)));
    };
    return (encode(rgbValue[0]) << 16) | (encode(rgbValue[1]) << 8) | encode(rgbValue[2]);
}
inline void mixer(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto c = palettes[r.level];
    auto output = mix(r);
    panelTitle(v, tr("Лампы и смеситель"), paper);
    for (int j = 0; j < 3; ++j) {
        auto profile = array<Beam, 3>{c.a, c.b, c.c}[j];
        Color shade = emitted({10 * profile[0], 10 * profile[1], 10 * profile[2]});
        int y = 128 + 60 * j;
        if (r.s[j]) {
            ui.stroke(100, y, 229, 187, 5 + 2 * r.s[j], shade, 49);
            beam(ui, {100., double(y)}, {229, 187}, shade, ms + 220 * j, 95 + 16 * r.s[j]);
        }
        v.box({19, y - 21, 89, 42}, r.cursor == j ? gold : cloth, 255, 9);
        v.box({22, y - 18, 82, 36}, deep, 255, 7);
        v.center(Tag, string(1, char('A' + j)), 36, y, light, 16);
        v.box({49, y - 12, 41, 24}, shade, 255, 6);
        v.box({94, y - 11, 5, 22}, shade, 255, 2);
    }
    v.disk(227, 187, 36, deep);
    v.disk(227, 187, 31, emitted(output));
    if (output != Beam{})
        beam(ui, {245, 187}, {304, 187}, emitted(output), ms);
    v.box({295, 105, 119, 157}, cloth, 255, 11);
    for (int j = 0; j < 2; ++j) {
        int y = 114 + 78 * j;
        v.box({303, y, 103, 41}, emitted(j ? c.goal : output), 255, 7);
        v.center(Tag, j ? tr("Цель") : tr("Смесь"), 355, y + 55, light, 92);
    }
    for (int j = 0; j < 3; ++j) {
        int y = 289 + 32 * j;
        Color channel = array<Color, 3>{0xff7162, 0x58da90, 0x69a7ff}[j];
        v.center(Tag, string(1, "RGB"[j]), 28, y, channel, 20);
        v.box({49, y - 6, 298, 12}, cloth, 255, 5);
        v.box({49, y - 6, 298 * output[j] / 100, 12}, channel, 255, 5);
        v.box({47 + 298 * c.goal[j] / 100, y - 11, 4, 22}, light, 255, 2);
        v.center(Tag, to_string(output[j]) + "%", 385, y, light, 62);
    }
}
inline void assembly(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto z = scope(r);
    auto c = devices[r.level];
    bool scopeOnly = !microscope(r);
    panelTitle(v, scopeOnly ? tr("Свет далёкой звезды") : tr("Образец в ") + cm(c.object) + tr(" от объектива"), paper);
    constexpr int axis = 211;
    double scale = 258. / std::max({z.length, z.objective, z.plane, 25.});
    double first = 101, second = first + z.length * scale;
    double object = first - c.object * scale;
    if (!scopeOnly && object < 26) {
        scale = 326. / (std::max(z.length, z.plane) + c.object);
        first = 27 + scale * c.object;
        second = first + z.length * scale;
        object = 27;
    }
    v.box({16, axis, 401, 2}, quiet, 132);
    if (scopeOnly) {
        v.glow(39, axis, 25, 64, aqua, 132);
        v.disk(39, axis, 5, light);
        ui.stroke(28, axis, 50, axis, 2, light);
        ui.stroke(39, axis - 12, 39, axis + 12, 2, light);
    } else {
        v.box({int(object) - 5, 177, 10, 68}, aqua, 144, 5);
        v.disk(int(object), axis, 5, coral);
    }
    if (z.plane > 0) {
        int focus = int(first + scale * z.plane);
        for (int j = 0; j < 10; ++j)
            v.box({focus - 1, 148 + 13 * j, 3, 6}, coral, 182);
        v.disk(focus, axis, 5, coral);
    }
    double delta = 1 - z.length / z.objective + (scopeOnly ? 0 : z.length / c.object);
    double spread = std::min(36., 41. / std::max(1., std::abs(delta)));
    glass(v, int(first), axis, 72);
    glass(v, int(second), axis, 53, z.eye < 0);
    for (int sign : {-1, 1}) {
        double height = sign * spread;
        double slope = -height / z.objective + (scopeOnly ? 0 : height / c.object);
        double offset2 = height * delta;
        double exit = slope - offset2 / z.eye;
        beam(ui, {scopeOnly ? 24. : object, scopeOnly ? axis + height : double(axis)}, {first, axis + height},
             gold, ms);
        beam(ui, {first, axis + height}, {second, axis + offset2}, gold, ms + 215);
        beam(ui, {second, axis + offset2}, {416., axis + offset2 + exit * (416 - second) / scale},
             z.focused() ? mint : coral, ms + 431);
    }
    v.box({int(first), 303, std::max(1, int(second - first)), 3}, aqua);
    for (int x : {int(first), int(second)})
        v.box({x - 1, 296, 3, 16}, aqua);
    v.center(Tag, tr("Длина ") + cm(z.length), 217, 327, aqua, 356);
    string state = z.plane <= 0  ? tr("Предмет в фокусе или ближе")
                   : z.focused() ? tr("Лучи параллельны")
                                 : tr("Настрой выходящие лучи");
    v.center(Tag, state, 217, 356, z.focused() ? mint : light, 364);
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    if (!r.mode && prism(r))
        glassPrism(ui, r, ms);
    else if (!r.mode)
        waterLine(ui, r, ms);
    else if (r.mode == 1)
        bench(ui, r, ms);
    else if (r.mode == 2)
        mixer(ui, r, ms);
    else
        assembly(ui, r, ms);
    v.box({438, 62, 192, 49}, deep, 255, 11);
    string head = array<string, 4>{tr("Граница сред"), tr("Линза"), tr("Яркость ламп"), tr("Две линзы")}[r.mode];
    if (prism(r))
        head = tr("Дисперсия");
    if (magnifier(r))
        head = tr("Лупа");
    if (microscope(r))
        head = tr("Микроскоп");
    v.center(Tag, head, 534, 86, light, 177);
    for (int j = 0; j < rows(r); ++j) {
        int y = 119 + 65 * j;
        bool focus = r.cursor == j;
        v.box({438, y, 192, 58}, focus ? gold : cloth, 255, 12);
        v.center(Tag, label(r, j), 486, y + 17, focus ? ink : light, 85);
        v.center(Tag, setting(r, j), 577, y + 17, focus ? ink : mint, 88);
        v.box({456, y + 39, 156, 5}, focus ? ink : deep, 200, 2);
        for (int k = 0; k <= limit(r, j); ++k) {
            int x = 456 + 156 * k / limit(r, j);
            if (limit(r, j) > 15 && k % 5 && k != r.s[j])
                continue;
            v.disk(x, y + 41, 3, focus ? ink : quiet);
            if (k == r.s[j]) {
                v.disk(x, y + 41, 8, focus ? ink : mint);
                v.disk(x, y + 41, 4, focus ? light : deep);
            }
        }
    }
    int bottom = 118 + 65 * rows(r);
    v.box({438, bottom, 192, 378 - bottom}, deep, 211, 11);
    string upper, lower;
    if (!r.mode) {
        upper = prism(r) ? tr("n зелёного 1,519") : tr("Среда ") + setting(r, 1);
        lower = prism(r) ? tr("Воздух снаружи") : "n = " + num(material(r));
        if (rows(r) == 1)
            v.center(Tag, tr("Отсчёт от нормали"), 534, bottom + 92, aqua, 181);
    } else if (r.mode == 1) {
        upper = tr("Ось в сантиметрах");
        lower = magnifier(r) ? tr("Образ слева") : tr("Экран справа");
        if (rows(r) < 3) {
            upper = tr("Фокус ") + cm(lens(r).focus);
            if (rows(r) == 1)
                v.center(Tag, tr("Свеча ") + cm(lens(r).distance), 534, bottom + 81, aqua, 181);
        }
    } else if (r.mode == 2) {
        auto c = palettes[r.level];
        upper = label(r, r.cursor) + tr(" за шаг");
        lower = rgb(array<Beam, 3>{c.a, c.b, c.c}[r.cursor]) + "%";
    } else {
        upper =
            microscope(r) ? tr("Предмет ") + cm(devices[r.level].object) : tr("Объектив ") + cm(scope(r).objective);
        lower = galilean(r) ? tr("Окуляр с минусом") : tr("Окуляр ") + cm(scope(r).eye);
        if (rows(r) == 1)
            v.center(Tag, tr("Источник на ∞"), 534, bottom + 85, aqua, 181);
    }
    v.center(Tag, upper, 534, bottom + 19, light, 177);
    v.center(Tag, lower, 534, bottom + 45, aqua, 178);
}
} // namespace pocket::lesson
