#pragma once

namespace pocket::lesson {
inline void rotor(Canvas &v, int x, int y, double a, Color c) {
    for (int i = 0; i < 8; ++i) {
        double t = a + i * pi / 4;
        v.disk(x + int(17 * std::cos(t)), y + int(17 * std::sin(t)), 5, c);
    }
    v.disk(x, y, 18, c);
    v.disk(x, y, 13, ink);
    v.disk(x, y, 4, light);
    v.disk(x + int(9 * std::cos(a)), y + int(9 * std::sin(a)), 3, c);
}
inline void instrument(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    int m = r.mode;
    auto &s = r.s;
    int in = s[portIndex];
    double t = ms * .002;
    v.box({13, 65, 303, 249}, deep, 255, 15);
    v.center(Tag, tr("Вход"), 59, 84, quiet, 82);
    v.center(Tag, tr("Ящик"), 164, 84, light, 100);
    v.center(Tag, tr("Выход"), 268, 84, quiet, 84);
    v.box({25, 110, 275, 7}, cloth, 255, 3);
    for (int i = 0; i < 6; ++i) {
        int x = 25 + (int(ms / 14) + i * 46) % 272;
        v.disk(x, 113, 2, aqua);
    }
    v.box({106, 96, 116, 66}, ink, 255, 10);
    v.box({106, 93, 116, 65}, cloth, 255, 10);
    v.box({111, 98, 106, 55}, night, 255, 8);
    for (int x : {117, 211})
        for (int y : {105, 146})
            v.disk(x, y, 2, quiet);
    if (m == 0) {
        rotor(v, 145, 124, t, aqua);
        rotor(v, 181, 130, -t, gold);
    } else if (m == 1) {
        v.disk(164, 126, 25, paper);
        v.disk(164, 126, 21, ink);
        for (int i = -3; i <= 3; ++i) {
            double a = i * .39;
            v.disk(164 + int(17 * std::sin(a)), 126 - int(17 * std::cos(a)), 2, quiet);
        }
        double a = std::sin(t) * .9;
        ui.stroke(164, 130, 164 + 15 * std::sin(a), 130 - 15 * std::cos(a), 2, coral);
        v.disk(164, 130, 3, gold);
        v.center(Fine, "A", 164, 140, light, 20);
    } else if (m == 2) {
        for (int i = 0; i < 3; ++i) {
            int y = 110 + 15 * i;
            bool on = in & (4 >> i);
            v.disk(132, y, 5, on ? mint : cloth);
            ui.stroke(139, y, i == 2 ? 182 : 151, y, 2, on ? mint : quiet);
        }
        v.box({150, 103, 19, 29}, aqua, 255, 4);
        v.box({177, 118, 19, 29}, gold, 255, 4);
        ui.stroke(169, 120, 177, 124, 2, light);
        v.center(Tag, "?", 159, 118, ink, 17);
        v.center(Tag, "?", 186, 132, ink, 17);
    } else {
        ui.stroke(120, 138, 207, 138, 1, quiet);
        ui.stroke(160, 102, 160, 149, 1, quiet);
        for (int i = 0; i < 8; ++i) {
            int x = 124 + i * 12;
            int h = 8 + int(17 * (.5 + .5 * std::sin(t + i * .6)));
            v.box({x - 3, 138 - h, 6, h}, i == in ? gold : aqua, 255, 3);
        }
    }
    v.box({20, 100, 79, 51}, cloth, 255, 9);
    v.box({229, 100, 79, 51}, cloth, 255, 9);
    v.center(Tag, inputText(m, in), 59, 126, aqua, 75);
    string value = tested(r, in) ? valueText(m, signal(m, device(r), in)) : "?";
    v.center(Tag, value, 268, 126, gold, 75);
    v.center(Fine, tr("Опыт"), 59, 178, quiet, 80);
    v.center(Fine, tr("Ящик"), 164, 178, quiet, 84);
    v.center(Fine, tr("Версия"), 268, 178, quiet, 84);
    for (int i = 0; i < limit(r); ++i) {
        int y = 202 + i * 30;
        v.box({21, y - 13, 287, 26}, cloth, 125, 6);
        if (i >= s[used]) {
            v.center(Tag, "…", 164, y, quiet, 70);
            continue;
        }
        int port = s[history + i];
        int measured = signal(m, device(r), port);
        int predictedY = signal(m, s[modelIndex], port);
        v.center(Tag, inputText(m, port), 59, y, aqua, 78);
        v.center(Tag, valueText(m, measured), 164, y, light, 91);
        v.center(Tag, valueText(m, predictedY), 268, y, predictedY == measured ? mint : coral, 78);
    }
    if (limit(r) == 2) {
        const char *line1 = m == 0 ? tr("I и II — валы после ступеней")
                           : m == 1 ? tr("AB — оба резистора")
                                    : tr("Сравни x и −x");
        const char *line2 = m == 0 ? tr("Число справа — обороты входа")
                           : m == 1 ? tr("A или B — отдельно")
                                    : tr("|x| — модуль числа x");
        v.center(Tag, line1, 164, 267, quiet, 284);
        v.center(Tag, line2, 164, 292, quiet, 284);
    }
}

inline void draw(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    instrument(ui, r, ms);
    v.box({324, 65, 303, 249}, deep, 255, 15);
    const char *labels[] = {tr("Зубья двух колёс"), tr("Сопротивления в омах"), tr("Первые и вторые ворота"),
                                      tr("Возможные правила")};
    v.center(Tag, labels[r.mode], 476, 85, light, 284);
    int n = variants(r);
    int rows = (n + 1) / 2;
    int step = std::min(48, 184 / rows);
    for (int i = 0; i < n; ++i) {
        int x = 404 + (i % 2) * 144;
        int y = 192 + ((2 * (i / 2) + 1 - rows) * step) / 2;
        bool active = r.s[modelIndex] == i;
        v.box({x - 69, y - step / 2 + 2, 139, step - 4}, active ? gold : cloth, 255, 7);
        v.center(Fine, to_string(i + 1), x - 52, y, active ? ink : quiet, 26);
        v.center(Tag, card(r.mode, i), x + 13, y, active ? ink : light, 104);
    }
    string footer =
        remaining(r) == 1 ? tr("Осталась одна версия") : tr("Осталось версий • ") + to_string(remaining(r));
    if (r.s[used] == limit(r) && remaining(r) > 1)
        footer = tr("Сбрось журнал и повтори");
    v.center(Tag, footer, 476, 298, remaining(r) == 1 ? mint : quiet, 282);
}
} // namespace pocket::lesson
