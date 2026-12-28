#pragma once
namespace pocket::lesson {
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    Flight f(r);
    v.box({8, 62, 378, 259}, 0x06172d, 255, 12);
    v.glow(282, 139, 103, 76, 0x5650bd, 65);
    for (int i = 0; i < 52; i++) {
        int x = 16 + (i * 137 + 27) % 360, y = 71 + (i * 79 + i * i * 11) % 237;
        v.disk(x, y, i % 7 == 0 ? 2 : 1, light, int(127 + 72 * std::sin(ms * .001 + i * 37)));
    }
    double edge = std::max({f.path.far, f.r2, f.desiredFar});
    double scale = 111 / edge;
    constexpr int cx = 195, cy = 192;
    auto px = [&](Vec p) { return int(std::round(cx + scale * p.x)); };
    auto py = [&](Vec p) { return int(std::round(cy - scale * p.y)); };
    auto ring = [&](double size, Color c) {
        for (int i = 0; i < 48; i += 2) {
            Vec x = Vec{size, 0}.rotate(circle * i / 48), y = Vec{size, 0}.rotate(circle * (i + 1) / 48);
            ui.stroke(px(x), py(x), px(y), py(y), 2, c, 195);
        }
    };
    if (!r.mode) {
        ring(f.desiredFar, gold);
        if (f.desiredFar - f.desiredNear > 300)
            ring(f.desiredNear, gold);
    } else
        ring(f.r2, gold);
    for (int i = 0; i < 62; i++) {
        Vec a = f.path.shape(circle * i / 62), b = f.path.shape(circle * (i + 1) / 62);
        ui.stroke(px(a), py(a), px(b), py(b), 3.0, f.path.unsafe() ? coral : mint, 198);
    }
    int rad = std::max(6, int(radius * scale + .5));
    v.glow(cx, cy, rad + 9, rad + 9, aqua, 180);
    v.disk(cx, cy, rad + 1, 0x7fe2f5);
    v.disk(cx, cy, rad, 0x22699e);
    v.disk(cx - rad / 6, cy - rad / 6, rad * 4 / 5, 0x3590b4);
    for (int i = 0; i < 7; i++) {
        double a = 2.6 * i + .25;
        int x = cx + int(rad * .56 * std::cos(a)), y = cy + int(rad * .57 * std::sin(a));
        v.disk(x, y, rad * (i % 3 + 2) / 13, i % 2 ? 0x3aa980 : 0x94cc80);
    }
    v.box({cx - rad / 2, cy - rad / 3, rad / 2, 3}, light, 156, 2);
    v.box({cx, cy + rad / 3, rad * 3 / 5, 3}, light, 193, 2);
    v.disk(px({f.r1, 0}), cy, 4, light);
    double t = double((r.elapsed + 2000000000ull - uint64_t(r.s[3])) % 2000000000ull) * .001;
    double fraction = std::min(1., std::fmod(t, 6.) / 4.9);
    double duration = r.mode >= 2 ? f.arrival : f.path.period;
    const double time = std::min(f.path.impact, duration * fraction);
    if (r.mode == 3) {
        Vec st = f.station(time);
        int x = px(st), y = py(st);
        v.glow(x, y, 17, 17, gold, 120);
        v.box({x - 17, y - 6, 34, 12}, gold, 255, 3);
        v.box({x - 15, y - 4, 30, 8}, 0x4c5997, 255, 1);
        v.box({x - 5, y - 10, 10, 20}, gold, 255, 3);
        v.disk(x, y, 4, light);
    }
    Vec craft = f.path.position(time);
    int x = px(craft), y = py(craft);
    Vec behind = f.path.position(time - .0006 * duration);
    double angle = std::atan2(behind.y - craft.y, craft.x - behind.x);
    v.glow(x, y, 18, 18, mint, 155);
    auto tip = [&](double d, double k) {
        return std::make_pair(x + d * std::cos(angle) - k * std::sin(angle),
                              y + d * std::sin(angle) + k * std::cos(angle));
    };
    auto hull = [&](double start, double end, double offset, double width, Color color) {
        auto u = tip(start, offset), w = tip(end, offset);
        ui.stroke(u.first, u.second, w.first, w.second, width, color);
    };
    hull(-10, -5, 0, 4, gold);
    for (int sign : {-1, 1})
        hull(-6, 1, 4 * sign, 4, coral);
    hull(-6, 7, 0, 7, light);
    hull(4, 8, 0, 5, 0xe9714b);
    v.disk(x, y, 2, 0x006899);
    if (time >= f.path.impact)
        v.gem(x, y, 8, coral);
    if (r.mode >= 2) {
        v.disk(px({-f.r2, 0}), cy, 4, gold);
        v.gem(px({-f.turn, 0}), cy, 3, mint);
    }
    v.text(Fine, tr("Цель"), 21, 81, gold);
    v.text(Fine, tr("Полёт"), 21, 104, f.path.unsafe() ? coral : mint);
    v.right(Fine, tr("Ускорено"), 371, 301, quiet);
    v.box({394, 62, 238, 259}, cloth, 255, 11);
    auto row = [&](int i, const string &label, const string &value, Color c) {
        int y0 = 84 + 62 * i;
        v.text(Fine, label, 411, y0, quiet, LeftAligned, 202);
        v.text(Stat, value, 411, y0 + 27, c, LeftAligned, 202);
        if (i < 3)
            v.box({411, y0 + 45, 199, 1}, rule, 128);
    };
    if (!r.mode) {
        row(0, tr("Высота старта"), km(f.r1 - radius), gold);
        row(1, tr("Нижняя точка"), km(f.path.near - radius), f.path.unsafe() ? coral : mint);
        row(2, tr("Верхняя точка"), km(f.path.far - radius), mint);
        row(3, tr("Наклон к касательной"), num(f.tilt) + "°", light);
    } else if (r.mode == 1) {
        row(0, tr("Радиус от центра"), km(f.r1), gold);
        row(1, tr("Для круга"), velocity(f.v0), light);
        row(2, tr("Период сейчас"), minutes(f.path.period), mint);
        row(3, tr("Цель"), minutes(f.need), gold);
    } else {
        row(0, tr("Высота старта"), km(f.r1 - radius), light);
        row(1, tr("Высота после дуги"), km(f.turn - radius), std::abs(f.r2 - f.turn) < .1 ? mint : coral);
        row(2, tr("Отличие от круговой"), velocity(f.drift), std::abs(f.drift) < .001 ? mint : coral);
        row(3, r.mode == 3 ? tr("Положение станции") : tr("Время перелёта"),
            r.mode == 3 ? num(f.phase * 360 / circle, 1) + "°" : minutes(f.arrival), light);
    }
}
} // namespace pocket::lesson
