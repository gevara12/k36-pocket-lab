#pragma once

namespace pocket::lesson {
inline void chanceChart(Canvas &v, const Lab &r) {
    auto &s = r.s;
    bool seen = s[trials] > 0;
    auto p = odds(r);
    double measured = seen ? 100. * s[hits] / s[trials] : 0;
    v.box({388, 65, 239, 251}, deep, 255, 15);
    auto bar = [&](int y, const string &label, const string &value, double amount, Color c) {
        v.center(Tag, label, 451, y, quiet, 99);
        v.center(Tag, value, 561, y, c, 116);
        v.box({403, y + 15, 209, 10}, cloth, 255, 5);
        v.box({403, y + 15, int(std::round(amount * 2.09)), 10}, c, 255, 5);
    };
    if (r.mode == 2) {
        bar(87, tr("Цель"), to_string(calendar(r).target) + "%", calendar(r).target, gold);
    } else {
        bar(87, tr("Прогноз"), to_string(s[forecast]) + "%", s[forecast], gold);
    }
    bar(141, tr("Расчёт"), seen ? percent(p.percent()) : "?", seen ? p.percent() : 0, mint);
    bar(195, tr("В серии"), seen ? percent(measured) : "…", measured, aqua);
    v.center(Action, to_string(s[hits]) + tr(" из ") + to_string(s[trials]), 508, 249, light, 215);
    string detail = tr("Запусти серию");
    if (seen) {
        detail = r.mode == 2 ? tr("Все разные • ") + percent(100 - p.percent()) : distribution(r);
        if (r.mode == 1)
            detail = tr("Доход ≈ ") + num(p.percent() - s[switchDoor] * show(r).fee);
    }
    v.box({400, 269, 215, 36}, cloth, 255, 9);
    v.center(Tag, detail, 508, 287, mint, 202);
}
inline void drawDie(Canvas &v, int x, int y, int points, Color c) {
    v.box({x - 33, y - 29, 66, 66}, ink, 255, 12);
    v.box({x - 33, y - 33, 66, 66}, c, 255, 12);
    v.box({x - 24, y - 30, 48, 3}, light, 150, 1);
    if (points % 2)
        v.disk(x, y, 5, ink);
    for (int k : {-1, 1}) {
        if (points >= 2)
            v.disk(x + 17 * k, y + 17 * k, 5, ink);
        if (points >= 4)
            v.disk(x - 17 * k, y + 17 * k, 5, ink);
        if (points == 6)
            v.disk(x + 17 * k, y, 5, ink);
    }
}
inline void diceScene(Canvas &v, const Lab &r, int bob) {
    v.box({13, 65, 367, 251}, deep, 255, 14);
    v.center(Tag, tr("36 пар"), 154, 84, light, 182);
    for (int i = 1; i <= 6; ++i) {
        v.center(Tag, to_string(i), 39 + 31 * i, 108, aqua, 26);
        v.center(Tag, to_string(i), 36, 111 + 31 * i, coral, 26);
        for (int j = 1; j <= 6; ++j) {
            int x = 39 + 31 * j, y = 111 + 31 * i;
            bool hit = diceHit(r.level, i, j);
            if (r.s[first] == i && r.s[second] == j)
                v.box({x - 15, y - 15, 30, 30}, light, 255, 8);
            v.box({x - 13, y - 13, 26, 26}, hit ? gold : cloth, 255, 6);
            v.center(Fine, to_string(i + j), x, y, hit ? ink : quiet, 23);
        }
    }
    v.center(Tag, tr("Суммы"), 311, 85, light, 102);
    if (r.s[trials]) {
        drawDie(v, 311, 143 + bob, r.s[first], coral);
        drawDie(v, 311, 228 - bob, r.s[second], aqua);
        v.center(Action, diceHit(r.level, r.s[first], r.s[second]) ? tr("Успех") : tr("Мимо"), 311, 289, light, 113);
    } else {
        v.center(Stat, "?", 311, 145 + bob, coral);
        v.center(Stat, "?", 311, 225 - bob, aqua);
    }
}
inline void doorScene(Canvas &v, const Lab &r, int bob) {
    auto g = show(r);
    auto &s = r.s;
    v.box({13, 65, 367, 251}, deep, 255, 14);
    v.center(Action, s[trials] ? tr("Итог последней игры") : tr("Сначала выбираем дверь 1"), 196, 88, light, 340);
    int cols = std::min(g.doors, 4);
    for (int i = 0; i < g.doors; ++i) {
        int n = std::min(cols, g.doors - (i / cols) * cols);
        int x = 196 + (2 * (i % cols) + 1 - n) * 42;
        int y = g.doors <= 4 ? 188 : 150 + 83 * (i / cols);
        bool open = s[third] & (1 << i);
        bool chosen = (s[trials] ? s[second] : 0) == i;
        v.box({x - 33, y - 37, 66, 75}, chosen ? aqua : cloth, 255, 9);
        v.box({x - 29, y - 33, 58, 67}, ink, 255, 6);
        if (open) {
            v.box({x - 27, y - 30, 10, 62}, quiet, 255, 2);
            v.center(Tag, "×", x + 4, y + 12, quiet, 31);
        } else {
            v.box({x - 27, y - 31, 54, 63}, chosen ? 0x227784 : 0x805139, 255, 6);
            v.box({x - 21, y - 25, 42, 51}, deep, 75, 3);
            v.disk(x + 20, y + 5, 3, gold);
            if (s[trials] && s[first] == i) {
                v.disk(x, y + 12 + bob, 11, gold);
                v.disk(x, y + 12 + bob, 8, amber);
                v.gem(x, y + 12 + bob, 5, light);
            }
        }
        v.center(Tag, to_string(i + 1), x, y - 14, light, 29);
    }
    v.center(Tag, tr("Голубая рамка — выбор"), 196, 290, aqua, 325);
}
inline void dateScene(Canvas &v, const Lab &r, int bob) {
    int n = r.s[forecast];
    v.box({13, 65, 367, 251}, deep, 255, 14);
    v.center(Action, tr("Дни рождения"), 196, 91, light, 327);
    int cols = std::min(8, n);
    int rows = (n + cols - 1) / cols;
    int pairs = 0;
    for (int i = 0; i < n; ++i) {
        int x = 196 + (2 * (i % cols) + 1 - cols) * 22;
        int y = 190 + (2 * (i / cols) + 1 - rows) * 17;
        int day = r.s[dates + i];
        bool repeated = false;
        if (day) {
            for (int j = 0; j < n; ++j)
                if (i != j && r.s[dates + j] == day) {
                    repeated = true;
                    if (j < i)
                        ++pairs;
                }
        }
        if (repeated)
            y += bob;
        v.box({x - 20, y - 14, 40, 29}, repeated ? gold : cloth, 255, 6);
        v.box({x - 20, y - 14, 40, 5}, repeated ? coral : aqua, 255, 2);
        v.center(Tag, day ? to_string(day) : "?", x, y + 3, repeated ? ink : light, 36);
    }
    v.center(Tag, r.s[trials] ? tr("Пар с одной датой • ") + to_string(pairs) : tr("У каждого гостя своя карточка"),
             196, 291, gold, 339);
}
inline void walkScene(View &ui, const Lab &r, int bob) {
    auto &v = ui.v;
    auto w = walk(r);
    v.box({13, 65, 367, 251}, deep, 255, 14);
    int scale = 173 / (w.steps + 1);
    v.center(Tag, tr("Финиш • число путей"), 196, 85, light, 330);
    int peak = paths(w.steps, w.steps / 2);
    for (int i = 0; i <= w.steps; ++i) {
        int x = 2 * i - w.steps;
        int pos = 196 + x * scale;
        int count = paths(w.steps, i);
        int h = 5 + 56 * count / peak;
        Color c = w.accepts(x) ? gold : quiet;
        v.box({pos - scale + 4, 184 - h, 2 * scale - 8, h}, c, 215, 4);
        v.center(Fine, to_string(count), pos, 172 - h, c, 2 * scale - 1);
        v.center(Fine, to_string(x), pos, 198, c, 2 * scale - 1);
    }
    v.box({24, 216, 344, 2}, cloth);
    if (!r.s[trials]) {
        v.center(Tag, tr("Монета выбирает шаг   ←  или  →"), 196, 264, aqua, 334);
        return;
    }
    int x = 0;
    for (int i = 0; i < w.steps; ++i) {
        int next = x + (((r.s[first] >> i) & 1) ? 1 : -1);
        ui.stroke(196 + x * scale, 229 + 5 * i, 196 + next * scale, 234 + 5 * i, 3, aqua);
        v.disk(196 + x * scale, 229 + 5 * i, 4, light);
        x = next;
    }
    v.disk(196 + x * scale, 229 + 5 * w.steps, 8 + bob, w.accepts(x) ? gold : coral);
    v.center(Fine, "x = " + to_string(x), std::clamp(196 + x * scale, 52, 340),
             std::min(307, 249 + 5 * w.steps), light, 72);
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    int bob = int(std::round(2 * std::sin(ms * .004)));
    chanceChart(ui.v, r);
    if (r.mode == 0)
        diceScene(ui.v, r, bob);
    if (r.mode == 1)
        doorScene(ui.v, r, bob);
    if (r.mode == 2)
        dateScene(ui.v, r, bob);
    if (r.mode == 3)
        walkScene(ui, r, bob);
}
} // namespace pocket::lesson
