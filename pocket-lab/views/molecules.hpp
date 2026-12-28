#pragma once

namespace pocket::lesson {
constexpr array<Color, 4> dyes{0xfff2dc, 0xff9082, 0x88eac4, 0x93cdff};
inline void sphere(Canvas &v, int type, int x, int y, int radius) {
    v.disk(x, y + 2, radius, ink);
    v.disk(x, y, radius, dyes[type]);
    v.disk(x - radius / 3, y - radius / 2, std::max(2, radius / 5), light, 146);
    v.center(radius > 18 ? Action : Tag, symbols[type], x, y + 1, ink, radius * 2 - 3);
}
inline void assembly(View &ui, const Lab &r, int pulse) {
    auto &v = ui.v;
    auto &m = sample(r);
    bool editing = r.mode == 1;
    int cx = editing ? 215 : 197;
    int cy = editing ? 226 : 191;
    v.box({13, 65, 2 * cx - 26, editing ? 308 : 251}, deep, 255, 16);
    int radius = editing ? 28 : 21;
    for (int i = 1; i < m.n; ++i) {
        auto &b = m.atoms[i];
        auto &a = m.atoms[b.parent];
        int number = editing ? r.s[i - 1] : b.order;
        bool on = editing && r.cursor == i - 1;
        double x = b.x - a.x, y = b.y - a.y;
        double dist = std::hypot(x, y);
        double half = radius - 2;
        int ax = cx + a.x, ay = cy + a.y, bx = cx + b.x, by = cy + b.y;
        if (on)
            ui.stroke(ax, ay, bx, by, 22 + pulse, gold, 110);
        if (!number) {
            ui.stroke(ax, ay, bx, by, 3, on ? gold : quiet, 180);
            v.disk((ax + bx) / 2, (ay + by) / 2, 5, deep);
        }
        for (int k = 0; k < number; ++k) {
            double d = (2 * k + 1 - number) * 4.;
            double u = -d * y / dist, w = d * x / dist;
            ui.stroke(ax + u + half * x / dist, ay + w + half * y / dist, bx + u - half * x / dist,
                      by + w - half * y / dist, 4, on ? gold : light);
        }
    }
    for (int i = 0; i < m.n; ++i) {
        auto &a = m.atoms[i];
        int x = cx + a.x, y = cy + a.y;
        if (!editing) {
            sphere(v, a.type, x, y, radius);
            continue;
        }
        int filled = linksAt(r, i), need = valence[a.type];
        Color rim = filled == need ? mint : filled > need ? coral : cloth;
        v.disk(x, y, radius + 3, rim);
        v.disk(x, y, radius, ink);
        v.center(Action, symbols[a.type], x, y - 10, dyes[a.type], 40);
        v.center(Fine, to_string(filled) + "/" + to_string(need), x, y + 11, rim == cloth ? light : rim, 41);
    }
    v.center(Tag, editing ? tr("Занято / нужно") : tr("Образец"), cx, 87, quiet, 315);
    v.center(Tag, editing ? tr("Кольцо цвета мяты — узел готов") : tr("Один шар — один атом"), cx,
             editing ? 352 : 296, quiet, 327);
}
inline void atomTray(Canvas &v, const Lab &r, int pulse) {
    auto need = recipe(sample(r));
    v.box({388, 65, 239, 251}, deep, 255, 15);
    v.center(Tag, tr("Лотки с жетонами"), 507, 87, light, 222);
    for (int i = 0; i < 4; ++i) {
        int y = 127 + 51 * i;
        bool on = r.cursor == i;
        v.box({397, y - 21, 221, 43}, on ? gold : cloth, 255, 9);
        v.box({400, y - 18, 215, 37}, ink, 255, 7);
        sphere(v, i, 421, y, 15);
        for (int j = 0; j < 10; ++j)
            v.disk(448 + 14 * j, y, j < r.s[i] ? 6 : 4, j < r.s[i] ? dyes[i] : cloth);
        Color c = r.s[i] == need[i] ? mint : on ? gold : quiet;
        v.center(Tag, to_string(r.s[i]), 596, y, c, 31);
        if (on)
            v.box({408, y + 16, 189 + pulse, 2}, gold, 175, 1);
    }
}
inline void linkLegend(Canvas &v, const Lab &r) {
    v.box({426, 65, 201, 308}, deep, 255, 15);
    v.center(Tag, tr("Цель узла"), 526, 91, light, 188);
    for (int i = 0; i < 4; ++i) {
        int y = 131 + 43 * i;
        sphere(v, i, 455, y, 16);
        v.center(Tag, tr(atomNames[i]), 526, y, light, 93);
        v.center(Action, to_string(valence[i]), 596, y, gold, 35);
    }
    v.box({436, 286, 181, 75}, cloth, 255, 10);
    v.center(Tag, tr("Выбранная линия"), 526, 306, quiet, 174);
    const char *names[] = {tr("Пусто"), tr("Одинарная"), pick("Double","Двойная","双键"), tr("Тройная")};
    v.center(Action, names[r.s[r.cursor]], 526, 337, gold, 169);
}
inline void formulaCards(Canvas &v, const Lab &r, int pulse) {
    auto &eq = puzzle(r);
    int selected = slot(r, r.cursor);
    v.box({13, 65, 614, 83}, deep, 255, 14);
    for (int i = 0; i < 4; ++i) {
        if (eq.terms[i] == blank)
            continue;
        int start = i < 2 ? 151 : 489;
        int x = eq.terms[(i / 2) * 2 + 1] == blank ? start : start + ((i % 2) * 2 - 1) * 72;
        bool on = i == selected;
        v.box({x - 59, 77, 118, 58}, on ? gold : cloth, 255, 9);
        v.box({x - 53, 85, 32, 42}, on ? ink : deep, 255, 7);
        v.center(Action, to_string(r.s[i]), x - 37, 106, on ? gold : light, 30);
        v.center(Action, cards[eq.terms[i]].label, x + 17, 106, on ? ink : light, 74);
        if (i % 2)
            v.center(Action, "+", start, 106, quiet, 24);
    }
    v.center(Stat, "→", 320, 106, mint, 42);
    auto a = totals(r, 0), b = totals(r, 1);
    v.center(Tag, tr("Слева"), 165, 166, quiet, 206);
    v.center(Tag, tr("Справа"), 475, 166, quiet, 206);
    int peak = 1;
    for (int i = 0; i < 4; ++i)
        peak = std::max({peak, a[i], b[i]});
    int n = 0;
    for (int i = 0; i < 4; ++i)
        n += bool(a[i] || b[i]);
    int row = 0;
    for (int i = 0; i < 4; ++i) {
        if (!a[i] && !b[i])
            continue;
        int y = 242 + (2 * row + 1 - n) * 18;
        ++row;
        bool even = a[i] == b[i];
        int len1 = 188 * a[i] / peak, len2 = 188 * b[i] / peak;
        v.box({20, y - 15, 600, 30}, deep, 255, 8);
        v.box({92, y - 6, 188, 12}, cloth, 255, 6);
        v.box({360, y - 6, 188, 12}, cloth, 255, 6);
        v.box({280 - len1, y - 6, len1, 12}, dyes[i], 255, 6);
        v.box({360, y - 6, len2, 12}, dyes[i], 255, 6);
        v.center(Tag, to_string(a[i]), 56, y, even ? mint : light, 60);
        v.center(Tag, to_string(b[i]), 584, y, even ? mint : light, 60);
        v.disk(320, y, 16, even ? mint : coral, even ? 255 : 210 + 10 * pulse);
        v.center(Tag, symbols[i], 320, y, ink, 26);
    }
}
inline void stockBoard(Canvas &v, const Lab &r, int pulse) {
    auto &e = puzzle(r);
    auto stock = shelves[r.level];
    v.box({13, 65, 614, 43}, deep, 255, 11);
    v.center(Action, equation(e, e.ratio), 320, 86, gold, 590);
    for (int i = 0; i < 2; ++i) {
        int start = i ? stock.b : stock.a;
        int cost = e.ratio[i];
        int left = stockLeft(r, i);
        int y = 147 + i * 76;
        v.box({13, y - 32, 614, 66}, deep, 255, 10);
        v.center(Tag, to_string(i + 1) + " • " + cards[e.terms[i]].label, 79, y - 12, light, 118);
        v.center(Fine, tr("По ") + to_string(cost), 79, y + 12, quiet, 116);
        for (int j = 0; j < start; ++j) {
            int x = 155 + 22 * j;
            bool taken = j < start - left;
            bool next = j >= start - left && j < start - left + cost;
            v.box({x - 9, y - 17, 18, 34}, taken ? cloth : next ? gold : aqua, 255, 5);
            if (taken)
                v.disk(x, y, 3, quiet);
            if (next)
                v.box({x - 5, y - 10, 10, 20}, ink, 150 + pulse * 20, 3);
            if (j % cost == 0 && cost > 1)
                v.box({x - 9, y + 21, 22 * std::min(cost, start - j) - 5, 3}, quiet, 220, 1);
        }
    }
    v.box({13, 264, 614, 52}, cloth, 255, 10);
    v.center(Tag, tr("Собрано"), 85, 290, quiet, 124);
    string products = label(e.terms[2], e.ratio[2] * r.s[0]);
    if (e.terms[3] != blank)
        products += " + " + label(e.terms[3], e.ratio[3] * r.s[0]);
    v.center(Action, products, 283, 290, mint, 242);
    v.center(Fine, tr("Золото • следующий набор"), 513, 290, gold, 211);
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    int pulse = int(std::round(2 * std::sin(ms * .005)));
    if (r.mode <= 1)
        assembly(ui, r, pulse);
    if (r.mode == 0)
        atomTray(ui.v, r, pulse);
    if (r.mode == 1)
        linkLegend(ui.v, r);
    if (r.mode == 2)
        formulaCards(ui.v, r, pulse);
    if (r.mode == 3)
        stockBoard(ui.v, r, pulse);
}
} // namespace pocket::lesson
