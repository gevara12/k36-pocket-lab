#pragma once
namespace pocket {
inline void View::paint(Game& g) {
    auto& r = g.round();
    auto& cave = r.layout();
    auto beam = r.trace();
    sidebar(g, tr("Лабиринт"));
    int tile = std::min({404 / cave.w, 398 / cave.h, 74});
    int bw = cave.w * tile, bh = cave.h * tile;
    int x0 = 215 - bw / 2, y0 = 217 - bh / 2;
    auto cell = [&](int i) { return Rect{x0 + i % cave.w * tile, y0 + i / cave.w * tile, tile, tile}; };
    auto center = [&](int i) {
        auto p = cell(i);
        return SDL_Point{p.x + tile / 2, p.y + tile / 2};
    };
    v.box({x0 - 9, y0 - 8, bw + 18, bh + 19}, 0x100d22, 235, 13);
    v.box({x0 - 8, y0 - 8, bw + 16, bh + 16}, 0xb29fcd, 255, 12);
    v.box({x0 - 6, y0 - 6, bw + 12, bh + 12}, 0x483763, 255, 11);
    v.box({x0 - 2, y0 - 2, bw + 4, bh + 4}, 0x100f25, 255, 5);
    int h = tile / 2;
    for (int i = 0; i < cave.size(); i++) {
        auto q = cell(i);
        auto [x, y] = center(i);
        bool wall = cave.data[i] == '#';
        v.box({q.x + 1, q.y + 1, tile - 2, tile - 2},
              wall                     ? 0x41305b
              : ((i + i / cave.w) % 2) ? 0x21203b
                                       : 0x242343,
              255, 4);
        if (wall) {
            v.box({q.x + 2, q.y + 1, tile - 4, tile - 6}, 0x645084, 255, 6);
            v.box({q.x + 4, q.y + 3, tile - 8, tile - 10}, 0x4f3f70, 255, 5);
            v.box({q.x + 6, q.y + 3, tile / 2, 2}, 0xb29cd9, 144, 1);
            v.gem(x, y - 2, tile / 5, 0x41325a);
            v.gem(x, y - 3, tile / 5 - 2, 0x796395);
            v.gem(x - 2, y - 6, 2, 0xc2aed5);
        } else {
            v.disk(x, y, 1, 0x968caf, 142);
            if (cave.bit[i] >= 0) {
                v.disk(x, y, h - 5, 0x101025);
                v.disk(x, y, h - 7, 0x383956);
            }
            clickable(q, Target::Square, i);
        }
    }
    const int dx[] = {0, 1, 0, -1}, dy[] = {-1, 0, 1, 0};
    for (int i = 0; i < cave.size(); i++)
        if (beam.rays[i]) {
            auto [x, y] = center(i);
            for (int d = 0; d < 4; d++)
                if (beam.rays[i] & (1 << d)) {
                    int xx = x + dx[d] * (h + 1), yy = y + dy[d] * (h + 1);
                    stroke(x, y, xx, yy, 12, 0xf88028, 55);
                    stroke(x, y, xx, yy, 6, 0xffa12c, 175);
                    stroke(x, y, xx, yy, 2.8, 0xfff6a6);
                }
        }
    double phase = (g.scene % 2000) / 500.;
    for (double n = phase; n < beam.length - 1; n += 4) {
        int i = int(n);
        double a = n - i;
        auto p = center(beam.path[i]), q = center(beam.path[i + 1]);
        v.disk(int(p.x + (q.x - p.x) * a), int(p.y + (q.y - p.y) * a), 3, 0xffffff);
    }
    for (int i = 0; i < cave.size(); i++) {
        auto [x, y] = center(i);
        auto q = cell(i);
        if (i == cave.source) {
            v.disk(x, y, h - 4, 0x111730);
            v.disk(x, y, h - 6, gold);
            v.disk(x, y, h - 9, 0x8c462b);
            v.shapes.direction(x, y, (cave.dir - 1) * pi / 2, light);
        } else if (cave.bit[i] >= 0) {
            int d = r.forward(i) ? -1 : 1, k = h - 7;
            double theta = d * pi / 4;
            if (g.focus == i && (g.fx == Event::Turn || g.fx == Event::Back) && g.age() < 145)
                theta -= d * pi / 2 * std::pow(1. - g.age() / 145., 2.);
            int u = int(std::round(k * 1.35 * std::cos(theta))),
                z = int(std::round(k * 1.35 * std::sin(theta)));
            stroke(x - u, y - z + 1, x + u, y + z + 1, 10, 0x171328);
            stroke(x - u, y - z, x + u, y + z, 8, 0x5193ae);
            stroke(x - u, y - z - 1, x + u, y + z - 1, 4, 0xbcfaff);
            for (int e : {1, -1}) {
                v.disk(x + u * e, y + z * e, 4, 0x523431);
                v.disk(x + u * e, y + z * e, 3, gold);
            }
            if (beam.rays[i]) {
                v.disk(x, y, 5, gold, 135);
                v.disk(x, y, 3, light);
            }
        } else if (cave.data[i] == 'x') {
            bool lit = beam.rays[i];
            v.disk(x, y, h - 3, lit ? 0x27cda8 : 0x101930, lit ? 146 : 205);
            v.icon(21, x, y, tile - 6, lit ? 255 : 172);
            if (lit) {
                v.gem(x + 6, y - h / 2, 5, 0xffffff);
                v.disk(x + h - 9, y + h - 9, 9, 0x106c57);
                v.center(Fine, "✓", x + h - 9, y + h - 9, light);
            }
        }
        if (!r.won && r.cursor == i) {
            bool blocked = g.fx == Event::Blocked && g.age() < 610;
            selected({q.x + 1, q.y + 1, tile - 3, tile - 3}, blocked ? coral : gold);
        }
    }
    metric(tr("Зал"), to_string(g.level + 1) + " / 10", 237, gold);
    metric(tr("Горит"), to_string(beam.lit) + " / " + to_string(cave.total), 276, mint);
    bar(beam.lit, cave.total, 298);
    metric(tr("Повороты"), to_string(r.moves), 335);
    if (beam.loop)
        status(tr("Луч зациклен"), tr("Смени поворот"), coral);
    else if (cave.bit[r.cursor] < 0)
        status(tr("Выбери зеркало"), tr("Y  К зеркалу"));
    else
        status(tr("Поверни зеркало"), tr("Y  Следующее"));
    footer({{A, tr("Повернуть")}, {X, pick("Undo", "Отмена", "撤销")}, {Start, tr("Пауза")}, {Select, tr("Правила")}});
}
} // namespace pocket
