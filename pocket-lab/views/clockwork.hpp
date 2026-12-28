#pragma once
namespace pocket::lesson {
constexpr Color brass = 0xe7a94d, seaGlass = 0x55cabc, blued = 0x172736, slate = 0x35485c;

inline void bench(View &ui, uint64_t ms) {
    auto &v = ui.v;
    v.box({8, 62, 624, 258}, 0x4c3031);
    for (int y = 64; y < 320; y += 32) {
        v.box({8, y, 624, 28}, 0x84412e, 140);
        v.box({8, y, 624, 2}, 0xd78949, 100);
    }
    v.box({19, 69, 602, 244}, 0xb67d4c, 255, 16);
    v.box({22, 72, 596, 238}, 0x101d2b, 255, 14);
    v.glow(320, 191, 295, 117, 0x447392, 125);
    for (int x : {36, 604})
        for (int y : {86, 296}) {
            v.disk(x, y, 7, slate);
            v.disk(x, y, 5, 0xab9776);
            ui.stroke(x - 3, y + 2, x + 3, y - 2, 2, blued);
        }
    v.disk(567, 86, 4, mint, 175 + int(70 * std::sin(ms * .003)));
}
inline void wheel(View &ui, int x, int y, int teeth, double pitch, double phase, Color metal, int sense,
                  bool belt) {
    auto &v = ui.v;
    int radius = int(std::round(pitch * teeth));
    double depth = 1.17 * pitch;
    int rim = belt ? radius : int(radius - depth);
    v.disk(x, y + 3, rim + 1, 0x06101c);
    v.disk(x, y, rim, metal);
    if (!belt) {
        // Constant circular pitch and half-pitch offset put each tooth in the mating gap.
        for (int j = 0; j < teeth; ++j) {
            double a = phase + 2 * pi * j / teeth;
            double dx = std::cos(a), dy = std::sin(a);
            ui.stroke(x + (radius - 2 * depth) * dx, y + (radius - 2 * depth) * dy,
                      x + (radius + .78 * depth) * dx, y + (radius + .78 * depth) * dy, 2.9 * pitch, metal);
        }
    }
    v.disk(x, y, rim - 4, blued);
    v.disk(x, y, rim - 6, metal, 90);
    if (radius >= 29) {
        for (int j = 0; j < 4; j++) {
            double a = phase + j * pi * .5;
            int dx = int((rim - 11) * std::cos(a)), dy = int((rim - 11) * std::sin(a));
            v.disk(x + dx, y + dy, std::max(3, (rim - 18) / 4), blued);
        }
    }
    v.disk(x, y, 14, blued);
    v.center(Tag, to_string(teeth), x, y, light, 27);
    // One bright index per revolution and a fixed arrow show motion even at low speed.
    v.disk(x + int((rim - 3) * std::cos(phase)), y + int((rim - 3) * std::sin(phase)), 3, light);
    int top = y - radius - 12;
    ui.stroke(x - sense * 9, top, x + sense * 9, top, 3, metal);
    ui.stroke(x + sense * 9, top, x + sense * 4, top - 5, 3, metal);
    ui.stroke(x + sense * 9, top, x + sense * 4, top + 5, 3, metal);
}
inline void nameplate(Canvas &v, int x, int y, const string &text, Color metal, int width) {
    v.box({x - width / 2, y - 12, width, 24}, slate, 250, 6);
    v.center(Tag, text, x, y, metal, width - 7);
}
inline void beltPair(View &ui, const Transmission &t, double angle) {
    auto &v = ui.v;
    constexpr int x = 159, right = 481, y = 191;
    constexpr double pitch = 2.;
    double ra = pitch * t.a, rb = pitch * t.b;
    int sign = t.turns;
    // The common tangent touches both pitch circles at right angles to their radii.
    double ux = (ra - sign * rb) / (right - x);
    double uy = std::sqrt(1 - ux * ux);
    wheel(ui, x, y, t.a, pitch, angle, brass, 1, true);
    wheel(ui, right, y, t.b, pitch, angle * sign * t.a / t.b, seaGlass, sign, true);
    for (int side : {1, -1}) {
        double x1 = x + ux * ra, x2 = right + sign * ux * rb;
        double y1 = y + side * uy * ra, y2 = y + side * sign * uy * rb;
        ui.stroke(x1, y1, x2, y2, 9, blued);
        ui.stroke(x1, y1, x2, y2, 5, coral);
        double length = std::hypot(x2 - x1, y2 - y1);
        double tick = std::fmod(ra * angle, 30.);
        for (double d = side < 0 ? tick : 30. - tick; d < length; d += 30.)
            v.disk(int(x1 + d * (x2 - x1) / length), int(y1 + d * (y2 - y1) / length), 2, light);
    }
    nameplate(v, 159, 290, tr("Вход · ") + to_string(t.a) + tr(" мм"), gold, 170);
    nameplate(v, 481, 290, tr("Выход · ") + to_string(t.b) + tr(" мм"), mint, 170);
    v.center(Tag, t.crossed ? tr("Крестом") : tr("Прямой ремень"), 320, 93, light, 162);
    v.center(Fine, tr("Диаметры"), 320, 291, quiet, 134);
}
inline void gearRow(View &ui, const Transmission &t, double angle, int mode) {
    auto &v = ui.v;
    int total = t.a + t.b + t.idlers * 16;
    // Fit the complete train with one scale so mating wheels always share a tooth pitch.
    int largest = std::max({t.a, t.b, t.idlers ? 16 : 0});
    double pitch = std::min(245. / total, (mode == 0 ? 74. : 63.) / largest);
    int edge = int(std::round(320 - pitch * total));
    v.box({edge, 182, 640 - 2 * edge, 21}, slate, 255, 8);
    int used = 0;
    for (int i = 0; i <= t.idlers + 1; ++i) {
        bool last = i == t.idlers + 1;
        int z = i == 0 ? t.a : last ? t.b : 16;
        int x = edge + int(std::round(pitch * (used + z)));
        int sign = i % 2 ? -1 : 1;
        double phase = sign * angle * t.a / z + (sign < 0 ? pi / z : 0.);
        wheel(ui, x, 192, z, pitch, phase, i == 0 ? brass : last ? seaGlass : 0x8aaece, sign, false);
        used += 2 * z;
    }
    nameplate(v, 128, 291, tr("Вход · ") + rpmText(t.rpm), gold, 154);
    nameplate(v, 512, 291, tr("Выход · ") + rpmText(t.speed()), mint, 154);
    if (mode == 1) {
        v.center(Tag, tr("Зацеплений ") + to_string(t.idlers + 1), 320, 94, light, 175);
        v.center(Fine, tr("Вставок ") + to_string(t.idlers), 320, 291, light, 140);
    } else {
        v.center(Fine, tr("Число зубьев"), 320, 291, quiet, 140);
    }
}
inline void twoStages(View &ui, const Transmission &t, double angle) {
    auto &v = ui.v;
    constexpr double pitch = 1.64;
    v.center(Fine, tr("Момент"), 320, 249, quiet, 116);
    v.center(Fine, tr("1 Н·м"), 320, 268, light, 116);
    v.center(Tag, "↓ " + num(t.outputTorque(), 3) + tr(" Н·м"), 320, 291, mint, 119);
    constexpr int y = 196;
    int x1 = 165 - int(std::round(pitch * t.b)), x2 = 165 + int(std::round(pitch * t.a));
    int x3 = 475 - int(std::round(pitch * t.d)), x4 = 475 + int(std::round(pitch * t.c));
    double shared = -angle * t.a / t.b;
    v.box({x2 - 1, 96, 2, 100}, aqua, 128);
    v.box({x3 - 1, 96, 2, 100}, aqua, 128);
    v.box({x2, 95, x3 - x2, 3}, aqua);
    nameplate(v, 320, 96, tr("Один вал · ") + rpmText(t.middle()),
              t.middleMax && t.middle() > t.middleMax ? coral : aqua, 207);
    wheel(ui, x1, y, t.a, pitch, angle, brass, 1, false);
    wheel(ui, x2, y, t.b, pitch, shared + pi / t.b, 0x8aaece, -1, false);
    wheel(ui, x3, y, t.c, pitch, shared, 0x8aaece, -1, false);
    wheel(ui, x4, y, t.d, pitch, -shared * t.c / t.d + pi / t.d, seaGlass, 1, false);
    int pos[] = {x1, x2, x3, x4};
    const char *names[] = {tr("А"), tr("Б"), pick("C","В","C"), tr("Г")};
    for (int i = 0; i < 4; ++i) {
        nameplate(v, pos[i], 290, names[i], i == 0 ? gold : i == 3 ? mint : aqua, 35);
    }
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    bench(ui, ms);
    auto t = setup(r);
    double angle = ms * (2 * pi / 60000.) * t.rpm;
    if (r.mode == 3)
        twoStages(ui, t, angle);
    else if (r.mode == 2)
        beltPair(ui, t, angle);
    else
        gearRow(ui, t, angle, r.mode);
}
} // namespace pocket::lesson
