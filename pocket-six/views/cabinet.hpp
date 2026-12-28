#pragma once
namespace pocket {
inline void View::paint(Game& g) {
    Round& r = g.round();
    auto shelf = r.shelf();
    sidebar(g, tr("Что изменилось?"));
    const bool before = r.phase == Round::Study || r.phase == Round::Review;
    bool shutter = r.phase == Round::Curtain;
    int cols = r.cols(), rows = r.rows();
    int cw = 390 / cols, ch = std::min(145, 349 / rows), x0 = 215 - cw * cols / 2, y0 = 221 - ch * rows / 2;
    int yb = y0 + ch * rows;
    v.box({7, y0 - 25, 416, ch * rows + 54}, 0x130d13, 184, 14);
    v.box({9, y0 - 24, 412, ch * rows + 47}, 0x9c5736, 255, 13);
    v.box({12, y0 - 21, 406, ch * rows + 41}, 0x613325, 255, 10);
    for (int side : {0, 1}) {
        int x = side ? 414 : 16;
        v.box({x - 2, y0 - 12, 5, ch * rows + 20}, 0xe49b56, 222, 2);
        v.gem(x, y0 - 11, 4, gold);
        v.gem(x, yb + 11, 4, gold);
    }
    for (int j = 0; j < rows; ++j) {
        int y = y0 + j * ch;
        v.box({x0, y, cols * cw, ch}, 0x301c22);
        v.box({x0 + 2, y + 1, cols * cw - 4, ch - 4}, 0x492827, 255, 3);
        for (int k = 0; k < ch - 8; k += 3) {
            v.box({x0, y + k, cw * cols, 3}, 0xe8af6f, 30 + 50 * k / ch);
        }
        for (int i = 0; i < cols; ++i) {
            int cx = x0 + cw * i + cw / 2;
            int index = j * cols + i;
            Rect cell{x0 + cw * i + 2, y + 2, cw - 4, ch - 12};
            bool found = r.marked & (1u << index);
            bool cursor = r.phase == Round::Search && r.cursor == index;
            bool fail = cursor && g.fx == Event::Miss && g.age() < 610;
            v.box({cell.x, cell.y, 1, cell.h}, 0xf2ba73, 34);
            if (cursor || (!before && found)) {
                Color c = found ? mint : fail ? coral : gold;
                v.box(cell, c, found ? 54 : 70, 9);
                selected(cell, c);
            }
            if (!shutter) {
                int s = std::min({113, cw - 13, ch - 20});
                int base = y + ch - 12;
                v.glow(cx, base - 1, s * 2 / 3, 10, 0x170b10, 220);
                v.glow(cx, base - 2, s / 2, 5, 0x170b10, 204);
                int shake = fail ? (int)(std::sin(g.age() * .05) * 3) : 0;
                v.icon(24 + (before ? shelf.old[index] : shelf.now[index]), cx + shake, base - s / 2, s);
                if (!before && found) {
                    int px = cell.x + cell.w - 13;
                    v.disk(px, y + 15, 12, 0x21604a);
                    v.center(Tag, "✓", px, y + 14, light);
                }
            }
            if (!r.remaining) clickable(cell, Target::Square, index);
        }
        v.box({16, y + ch - 10, 398, 11}, 0x4a251c, 255, 2);
        v.box({16, y + ch - 10, 398, 7}, 0xb66e37, 255, 2);
        v.box({17, y + ch - 10, 396, 2}, 0xffc578, 235);
        v.box({17, y + ch - 6, 395, 1}, 0x863f27, 155);
    }
    for (int y : {y0 - 15, yb + 10}) {
        v.box({5, y - 6, 420, 12}, 0xb36839, 255, 5);
        v.box({6, y - 5, 418, 2}, 0xf9c17f, 189, 1);
        v.ornament(215, y, 171, 0xffcc88);
    }
    if (shutter) {
        for (int i = 0; i < 22; i++) {
            int x = 17 + i * 18;
            v.box({x, y0, 18, yb - y0}, i % 2 ? 0x72203c : 0x902844);
            v.box({x + 1, y0, 3, yb - y0}, 0xcd5b65, 115);
        }
        v.box({74, 186, 282, 65}, night, 235, 14);
        v.center(Serif, tr("Что изменилось?"), 215, 217, gold, 262);
    }
    metric(tr("Витрина"), to_string(r.turn + 1) + " / 5", 237, gold);
    bar(r.turn + int(r.won || r.phase == Round::Celebrate), 5, 258);
    metric(tr("Найдено"), to_string(r.hit()) + " / " + to_string(r.target()), 291);
    metric(tr("Ошибки"), to_string(r.mistakes), 334);
    if (r.phase == Round::Review)
        status(tr("Как было"), keyName(X) + tr("  Вернуться"));
    else if (before)
        status(tr("Запомни полки"), keyName(A) + tr("  Готово"));
    else if (shutter)
        status(tr("Один миг…"));
    else if (r.phase == Round::Celebrate)
        status(tr("Всё найдено!"), tr("Следующая витрина"), mint);
    else if (g.fx == Event::Miss && g.age() < 830)
        status(tr("Здесь всё так же"), tr("Поищи ещё"), coral);
    else
        status(tr("Что изменилось?"), tr("Отметь место"));
    if (before)
        footer(
            {{A, r.phase == Round::Review ? tr("К поиску") : tr("Готово")}, {Start, tr("Пауза")}, {Select, tr("Правила")}});
    else
        footer({{A, tr("Отметить")}, {X, tr("Как было")}, {Start, tr("Пауза")}, {Select, tr("Правила")}});
}
} // namespace pocket
