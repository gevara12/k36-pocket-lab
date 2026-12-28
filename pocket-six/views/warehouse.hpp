#pragma once
namespace pocket {
inline void View::paint(Game& g) {
    auto& r = g.round();
    const auto& room = r.layout();
    sidebar(g, tr("Сокобан"));
    int tile = std::min({405 / room.w, 400 / room.h, 67}), bw = room.w * tile, bh = room.h * tile;
    int x0 = 215 - bw / 2, y0 = 217 - bh / 2;
    auto cell = [&](int i) { return Rect{x0 + i % room.w * tile, y0 + i / room.w * tile, tile, tile}; };
    v.box({x0 - 8, y0 - 7, bw + 16, bh + 19}, 0x25190e, 240, 10);
    v.box({x0 - 7, y0 - 7, bw + 14, bh + 15}, 0xcd9256, 255, 9);
    v.box({x0 - 5, y0 - 5, bw + 10, bh + 11}, 0x724327, 255, 8);
    v.box({x0 - 2, y0 - 2, bw + 4, bh + 5}, 0x213332, 255, 5);
    for (int i = 0; i < room.size(); ++i) {
        Rect q = cell(i);
        int x = q.x, y = q.y, cx = x + tile / 2, cy = y + tile / 2;
        if (!room.floor(i)) {
            // Cut blocks, with a lit bevel and a dark course along the foot.
            Color base = array<Color, 3>{0x455c56, 0x52645c, 0x435557}[(17 * i + i / room.w) % 3];
            v.box({x + 1, y + 1, tile - 2, tile - 2}, 0x233634, 255, 5);
            v.box({x + 1, y, tile - 2, tile - 6}, 0x758177, 255, 5);
            v.box({x + 2, y + 2, tile - 4, tile - 8}, base, 255, 4);
            v.box({x + 5, y + 3, tile / 2 - 4, 2}, 0xc8be91, 135, 1);
            v.box({x + 4, y + 6, 2, tile / 3}, 0xbcbd92, 83, 1);
            v.box({x + tile / 3, y + tile - 10, tile / 2, 2}, 0x1b3833, 105);
            if (i % 3 == 0) {
                v.disk(x + tile - 10, y + 10, 2, 0x304344);
                v.disk(x + tile - 9, y + 9, 1, rule);
            }
            continue;
        }
        v.box(q, 0x80512a);
        for (int j = 0; j < 3; j++) {
            int yy = y + j * tile / 3;
            v.box({x, yy, tile - 1, (j + 1) * tile / 3 - j * tile / 3 - 1},
                  array<Color, 3>{0xdeae6b, 0xd09a58, 0xe7b772}[(i + j) % 3]);
            int offset = 3 + ((i + 3 * j) * 11) % (tile / 3);
            v.box({x + offset, yy + 3, tile / 3, 1}, 0x75481e, 67);
            v.box({x + 3, yy + 6, tile / 3, 1}, 0xffe095, 85);
        }
        if (room.home[i]) {
            v.disk(cx, cy, tile * 32 / 100, 0x73432b);
            v.disk(cx, cy, tile * 32 / 100 - 2, 0xffdda0);
            v.disk(cx, cy, tile * 32 / 100 - 4, 0x226a59);
            v.gem(cx, cy, tile / 8, 0xffe8ad);
        } else if (r.warnings && room.dead[i]) {
            int k = tile / 6;
            for (int d : {1, -1})
                stroke(cx - k, cy + d * k, cx + k, cy - d * k, 4, 0xa24029);
        }
        clickable(q, Target::Square, i);
    }
    int old = g.oldCell;
    bool moving = (g.fx == Event::Move || g.fx == Event::Slide || g.fx == Event::Back) && g.age() < 114;
    double t = moving ? 1. - std::min(1., g.age() / 114.) : 0.;
    int dx = 0, dy = 0;
    if (moving) {
        dx = int((cell(old).x - cell(r.cursor).x) * t * t);
        dy = int((cell(old).y - cell(r.cursor).y) * t * t);
    }
    auto crate = [&](int i) {
        Rect q = cell(i);
        bool push = g.fx == Event::Slide && i == r.cursor + (r.cursor - old);
        int x = q.x + tile / 2 + (push ? dx : 0), y = q.y + tile / 2 + (push ? dy : 0);
        bool on = room.home[i];
        if (on) v.box({q.x + 1, q.y + 1, tile - 2, tile - 2}, 0x58bd84, 255, 5);
        v.box({x - tile / 2 + 3, y - tile / 2 + 6, tile - 6, tile - 8}, 0x3d2319, 155, 6);
        v.icon(5, x, y - 1, tile - (on ? 7 : 2));
        if (on) {
            v.disk(x, y, tile / 4, 0x126049);
            v.center(tile >= 50 ? Stat : Tag, "✓", x, y - 1, light);
        }
    };
    for (int i = 0; i < room.size(); i++)
        if (r.boxes[i]) crate(i);
    Rect p = cell(r.cursor);
    int x = p.x + tile / 2 + dx, y = p.y + tile / 2 + dy;
    if (g.fx == Event::Blocked && g.age() < 161) x += int(3 * std::sin(g.age() * .08));
    v.disk(x, y + 2, tile / 2 - 2, 0x713915, 149);
    v.disk(x, y, tile / 2 - 2, 0x153e53);
    v.disk(x, y, tile / 2 - 4, 0x88d4df);
    v.icon(4, x, y - 2, tile);
    metric(tr("Склад"), to_string(r.level + 1) + " / 10", 236, gold);
    metric(tr("На месте"), to_string(r.score()) + " / " + to_string(room.total), 270, mint);
    bar(r.score(), room.total, 290);
    metric(tr("Ходы"), to_string(r.moves), 312);
    metric(tr("Толчки"), to_string(r.pushes), 343);
    if (r.trapped())
        status(tr("Ящик в тупике"), tr("X  Отмени ход"), coral);
    else if (r.warnings)
        status(tr("Крестик — тупик"), keyName(A) + tr("  Скрыть"), coral);
    else if (g.fx == Event::Blocked && g.age() < 720)
        status(tr("Нет пути"), tr("Попробуй иначе"), coral);
    else
        status(tr("Ящики на метки"), tr("Y  Начать заново"));
    footer({{NoKey, tr("Шаг")}, {X, pick("Undo", "Отмена", "撤销")}, {A, tr("Тупики")}, {Start, tr("Пауза")}, {Select, tr("Правила")}});
}
} // namespace pocket
