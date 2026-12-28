#pragma once
namespace pocket {
inline void View::paint(Game& g) {
    Round& r = g.round();
    sidebar(g, tr("Светлячки"));
    v.image(v.cover, {0, 0, 430, 438}, {0, 0, 378 * v.cover.w / W, 429 * v.cover.h / H});
    v.box({0, 0, 430, 438}, deep, 62);
    double t = g.scene * .001;
    for (int i = 0; i < 26; ++i) {
        int x = 25 + (i * 163) % 375 + int(11 * std::sin(t * .57 + i));
        int y = 14 + (i * 203) % 400 + int(9 * std::cos(t * .8 + i * 7.1));
        int a = 95 + int(74 * std::sin(.93 * t + 7 * i));
        v.glow(x, y, 10, 10, gold, a / 2);
        v.disk(x, y, i % 3 == 0 ? 2 : 1, gold, a);
    }
    for (int i = 0; i < 44; ++i) {
        double phi = i * 2 * pi / 44;
        v.disk(215 + int(135 * std::cos(phi)), 215 + int(135 * std::sin(phi)), 1, quiet, 140);
    }
    const int xs[] = {215, 350, 215, 80}, ys[] = {79, 215, 351, 215};
    const Color colors[] = {0xffce4b, 0x53eddf, 0xff8265, 0xd3a1ff};
    const char* labels[] = {"X", "A", "B", "Y"};
    bool miss = r.phase == Round::Again;
    const bool success = r.phase == Round::Good || r.won;
    for (int i = 0; i < 4; ++i) {
        bool reply =
            r.phase == Round::Listen && g.age() < 241 && g.fx >= Event::Flash0 && g.fx <= Event::Flash3;
        bool active = success || ((r.phase == Round::Flash || reply) && r.cursor == i);
        bool wrong = miss && r.cursor == i;
        Color c = wrong ? coral : colors[i];
        int x = xs[i], y = ys[i] + int(3 * std::sin(t * 2.4 + i));
        int d = active ? 61 : 55;
        v.glow(x, y, d + 42, d + 42, c, active ? 240 : 67);
        v.disk(x, y, d, c, active ? 255 : 182);
        v.disk(x, y, d - 2, active ? 0x544125 : 0x112945);
        v.disk(x, y, d - 4, c, active ? 167 : 15);
        if (active) v.glow(x, y, d + 9, d + 9, light, 242);
        if (wrong) {
            stroke(x - 22, y - 25, x + 22, y + 19, 7, c);
            stroke(x - 22, y + 19, x + 22, y - 25, 7, c);
        } else
            v.icon(i, x, y - 7, active ? 108 : 88, active ? 255 : 221);
        v.disk(x, y + 44, 20, deep);
        v.disk(x, y + 44, 18, c);
        v.center(Stat, labels[i], x, y + 43, deep);
        clickable({x - 67, ys[i] - 64, 134, 133}, Target::Square, i);
    }
    v.disk(215, 215, 61, deep, 235);
    v.disk(215, 215, 59, rule);
    v.disk(215, 215, 58, night);
    bool input = r.phase == Round::Listen;
    const string prompt = success                   ? tr("Верно!")
                          : miss                    ? tr("Ещё раз")
                          : input                   ? tr("Твой ход")
                          : r.phase == Round::Ready ? tr("Готовься")
                                                    : tr("Смотри");
    v.center(Action, prompt, 215, 205, miss ? coral : input ? mint : gold, 105);
    if (miss)
        v.center(Tag, string(tr("Нужна ")) + labels[r.needed()], 215, 233, light);
    else {
        for (int i = 0; i < r.length; i++) {
            int x = 215 + i * 12 - (r.length - 1) * 6;
            bool filled = success || i < r.index ||
                          (!input && i == r.index && (r.phase == Round::Flash || r.phase == Round::Gap));
            v.disk(x, 232, 4, filled ? mint : rule);
        }
    }
    metric(tr("Цепочка"), to_string(r.length) + " / " + to_string(r.target()), 238, gold);
    bar(r.length, r.target(), 258);
    metric(tr("Ошибки"), to_string(r.mistakes), 294);
    metric(tr("Повторы"), to_string(r.repeats), 334);
    if (miss)
        status(tr("Смотри снова"), tr("Та же цепочка"), coral);
    else if (success)
        status(tr("Получилось!"), r.won ? "" : tr("Ещё один сигнал"), mint);
    else if (input)
        status(r.mode == 3 ? tr("С конца") : tr("По порядку"),
               to_string(r.index + 1) + tr(" из ") + to_string(r.length), mint);
    else
        status(tr("Запоминай"), r.mode == 3 ? tr("Ответ с конца") : tr("Цвет и звук"));
    footer({{NoKey, tr("Ответ")}, {L1, tr("Повтор")}, {Start, tr("Пауза")}, {Select, tr("Правила")}});
}
} // namespace pocket
