#pragma once
namespace pocket::lesson {
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto a = measure(r);
    auto b = goal(r);
    double t = double(ms) * .001;
    auto grid = [&] {
        v.box({9, 63, 622, 257}, 0x161933, 255, 8);
        for (int x = 23; x < 629; x += 24)
            v.box({x, 69, 1, 244}, 0x52648c, 74);
        for (int y = 81; y < 318; y += 24)
            v.box({12, y, 615, 1}, 0x52648c, 74);
    };
    auto trace = [&](int x1, int x2, int steps, auto sample, Color color, int opacity = 255,
                     double width = 3.2) {
        double last = sample(0.);
        for (int i = 1; i <= steps; i++) {
            double now = sample(double(i) / steps);
            ui.stroke(x1 + (x2 - x1) * double(i - 1) / steps, last, x1 + (x2 - x1) * double(i) / steps, now,
                      width, color, opacity);
            last = now;
        }
    };
    if (r.mode == 1) {
        grid();
        int wall = 185 + int(3.34 * a.distance);
        v.box({37, 134, 43, 73}, 0x9b622f, 255, 10);
        v.box({47, 143, 42, 55}, gold, 255, 8);
        for (int j = 0; j < 11; ++j)
            v.box({78 + j, 139 - j * 2, 9, 62 + j * 4}, 0x986335);
        v.box({92, 118, 6, 105}, gold, 255, 3);
        for (int j = 0; j < 6; j++) {
            v.box({wall, 105 + 22 * j, 26, 20}, j % 2 ? 0xb66c58 : 0xcf9073, 255, 4);
            v.box({wall + 4, 109 + 22 * j, 17, 3}, paper, 120);
        }
        double until = a.delay * a.echoes;
        double u = std::fmod(t, 3.0) * until / 3;
        if (u <= a.delay * a.echoes) {
            double pos = u / a.delay;
            bool back = pos - std::floor(pos) >= .5;
            int x = 98 + int((wall - 98) * (1 - std::abs(2 * (pos - std::floor(pos)) - 1)));
            v.glow(x, back ? 191 : 148, 30, 25, back ? mint : gold, 160);
            for (int e = -1; e <= 1; e++)
                v.box({x + e * 5, back ? 180 : 137, 3, 22}, back ? mint : gold, 230, 1);
        }
        v.text(Tag, tr("Туда →"), 109, 116, gold);
        v.text(Tag, tr("← Эхо"), 109, 219, mint);
        v.center(Action, to_string(a.distance) + tr(" м"), 320, 85, light, 350);
        v.right(Fine, tr("Импульсы"), 601, 229, quiet);
        v.box({37, 276, 566, 2}, rule);
        for (int j = 0; j <= a.echoes; j++) {
            int x = 81 + int(474 * j * a.delay / until), h = int(30 * std::pow(.6, j));
            v.box({x - 2, 276 - h, 5, h}, j ? mint : gold);
            v.center(Fine, msText(j * a.delay), x, 296, j ? mint : gold, 86);
        }
        return;
    }
    if (r.mode == 2) {
        grid();
        // 10 ms across the plot. The display advances 1 ms per second.
        double z = tau * a.frequency * t * .001;
        for (int k = 0; k < 3; ++k) {
            int center = 106 + 82 * k;
            v.box({102, center, 504, 1}, quiet, 118);
            Color c = array<Color, 3>{gold, aqua, mint}[k];
            v.text(Tag, array<string, 3>{"A", "B", tr("Сумма")}[k], 22, center - 12, c);
            v.text(Fine, num(k == 0 ? a.first : k == 1 ? a.second : a.amplitude, 3), 22, center + 10, quiet);
            trace(
                103, 604, 110,
                [&](double u) {
                    double p = tau * a.frequency * .010 * u - z;
                    double y = k == 0   ? a.first * std::sin(p)
                               : k == 1 ? a.second * std::sin(p + a.phase)
                                        : a.sum(p);
                    return center - 18 * y;
                },
                c);
        }
        v.right(Fine, tr("10 мс   ·   в 1000 раз медленнее"), 604, 307, quiet);
        return;
    }
    bool pipe = r.mode == 3;
    int width = std::max(97, int(a.length * 487)), x = 320 - width / 2;
    grid();
    v.center(Tag, pipe ? tr("Колебания воздуха в трубе") : tr("Стоячая волна на струне"), 320, 88, light, 523);
    double slowPhase = tau * a.frequency * t * .001;
    if (pipe) {
        for (int y : {128, 249}) {
            v.box({x - 4, y - 4, width + 8, 10}, 0xb6753d, 255, 3);
            v.box({x - 4, y - 4, width + 8, 3}, gold);
        }
        if (a.closed)
            v.box({x - 6, 127, 9, 126}, gold, 255, 3);
        for (int i = 0; i < 16; i++) {
            double u = (i + .5) / 16,
                   amp = a.closed ? std::sin(a.harmonic * pi * .5 * u) : std::cos(pi * u * a.harmonic);
            v.box({int(x + u * width + 5 * amp * std::sin(slowPhase)), 141, 2, 94}, aqua, 70);
        }
    } else {
        v.box({33, 233, 574, 13}, 0xbe7851, 255, 6);
        v.box({33, 232, 574, 5}, gold, 255, 3);
        for (int end : {x, x + width}) {
            v.box({end - 10, 177, 20, 61}, 0x99633d, 255, 5);
            v.disk(end, 190, 16, gold);
            v.disk(end, 190, 11, ink);
            v.disk(end, 190, 6, paper);
        }
    }
    auto wave = [&](double u) {
        if (!pipe)
            return std::sin(pi * a.harmonic * u);
        return a.closed ? std::sin(pi * .5 * a.harmonic * u) : std::cos(pi * a.harmonic * u);
    };
    v.box({x, 190, width, 1}, quiet, 190);
    for (int sign : {1, -1})
        trace(x, x + width, 42, [&](double u) { return 190 + sign * 45 * wave(u); }, quiet, 110, 1.3);
    trace(
        x, x + width, 62, [&](double u) { return 190 + 45 * wave(u) * std::sin(slowPhase); }, mint, 255, 3.5);
    v.text(Tag, tr("Частота"), 25, 277, quiet);
    v.text(Action, hz(a.frequency), 25, 300, mint);
    v.right(Tag, r.lab ? tr("Гармоника") : tr("Цель"), 616, 277, quiet);
    v.right(Action, r.lab ? to_string(a.harmonic) : hz(b.frequency), 616, 300, gold);
    v.center(Fine, tr("В 1000 раз медленнее"), 320, 292, quiet, 204);
}
} // namespace pocket::lesson
