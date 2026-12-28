#pragma once
namespace pocket {
inline void View::paint(Game& g) {
    auto& r = g.round();
    auto hunt = r.hunt();
    sidebar(g, tr("Найди лишнего"));
    const int cols = r.cols(), pitch = 408 / cols;
    const bool solved = r.phase == Round::Celebrate || r.won;
    auto symbol = [&](int x, int y, int w, int value) {
        int k = w / 2;
        auto around = [&](double phi, double radius) {
            return SDL_Point{x + int(std::round(radius * std::cos(phi))),
                             y + int(std::round(radius * std::sin(phi)))};
        };
        switch (hunt.kind) {
        case Round::Pictures:
            v.icon(value, x, y, w);
            break;
        case Round::Clock: {
            v.disk(x, y, k, 0x624127);
            v.disk(x, y, k - 2, 0x1b6068);
            v.disk(x, y, k - 5, 0xffefc0);
            for (int t = 0; t < 12; t++) {
                auto q = around(t * pi / 6, k - 8);
                v.disk(q.x, q.y, t % 3 ? 1 : 2, 0x7c553b);
            }
            auto p = around(value * pi / 6, k - 8);
            stroke(x, y, p.x, p.y, 4, 0xa1352e);
            v.disk(p.x, p.y, 2, 0xc04025);
            v.disk(x, y, 3, 0x18394a);
            break;
        }
        case Round::Dice: {
            v.box({x - k, y - k, w, w}, 0x7c302b, 255, 8);
            v.box({x - k + 1, y - k + 1, w - 2, w - 5}, 0xce4d3b, 255, 7);
            v.box({x - k + 4, y - k + 3, w - 9, 2}, 0xff9986, 190);
            for (int a : {-1, 1})
                for (int b : {-1, 1})
                    if (value != 3 || a == b) v.disk(x + a * k / 2, y - 1 + b * k / 2, k / 6, paper);
            if (value % 2) v.disk(x, y - 1, k / 6, paper);
            if (value == 6)
                for (int a : {-1, 1})
                    v.disk(x + a * k / 2, y - 1, k / 6, paper);
            break;
        }
        case Round::Petals: {
            for (int i = 0; i < value; i++) {
                auto p = around(2 * pi * i / value - pi / 2, .67 * k);
                v.disk(p.x, p.y, k / 3, 0xbb4554);
                v.disk(p.x, p.y - 1, k / 3 - 1, 0xf57d78);
            }
            v.disk(x, y, k / 3 + 2, 0x8b481f);
            v.disk(x, y, k / 3 + 1, 0xffc643);
            v.disk(x - 2, y - 2, 2, 0xffefba);
            break;
        }
        case Round::Flag: {
            int d = value ? 1 : -1;
            stroke(x, y - k + 3, x, y + k - 2, 4, 0x603923);
            v.disk(x, y - k + 2, 3, 0xe99e34);
            for (int i = 0; i < k; i++) {
                int h = std::max(1, (k - i) / 2);
                v.box({x + (i + 2) * d, y - k / 3 - h, 1, h * 2}, 0xc0382f);
            }
            v.box({x - 10, y + k - 5, 21, 5}, 0x15747b, 255, 2);
            break;
        }
        case Round::Dots: {
            v.disk(x, y, k, 0x102d42);
            v.disk(x, y, k - 2, 0x285777);
            for (int i = 0; i < 6; i++) {
                auto p = around(2 * pi * i / 6, .61 * k);
                if (i == value)
                    v.gem(p.x, p.y, k / 5 + 1, 0xffc045);
                else
                    v.disk(p.x, p.y, k / 6, paper);
            }
            v.disk(x, y, k / 6, 0x83e9d4);
            break;
        }
        }
    };
    for (int i = 0; i < r.size(); ++i) {
        const int x = 215 + (i % cols) * pitch - pitch * cols / 2 + pitch / 2;
        const int y = 217 + (i / cols) * pitch - pitch * cols / 2 + pitch / 2;
        bool correct = solved && i == hunt.answer;
        bool cursor = !solved && i == r.cursor;
        bool wrong = cursor && g.fx == Event::Miss && g.age() < 660;
        int w = pitch - (cols == 3 ? 11 : 6), half = w / 2;
        Rect q{x - half, y - half, w, w};
        v.box({q.x, q.y + 3, w, w}, 0x021b13, 210, 11);
        v.box(q, cursor ? gold : correct ? mint : 0xd5ad69, 255, 11);
        Color paperTone = correct ? 0xb2efc7 : wrong ? 0xffbcb0 : 0xffedc7;
        v.box({q.x + 2, q.y + 2, w - 4, w - 5}, paperTone, 255, 9);
        if (cursor || correct) {
            v.box({q.x + 3, q.y + 3, w - 6, w - 6},
                  correct ? 0x198667
                  : wrong ? 0xbc4838
                          : 0xe38924,
                  255, 8);
            v.box({q.x + 6, q.y + 6, w - 12, w - 12}, paperTone, 255, 6);
            selected(q, correct ? mint : wrong ? coral : gold);
        }
        symbol(x + (wrong ? int(3 * std::sin(g.age() * .064)) : 0), y - 1, w - 15,
               i == hunt.answer ? hunt.other : hunt.ordinary);
        if (correct) {
            v.disk(q.x + w - 12, q.y + 12, 11, 0x20624c);
            v.center(Tag, "✓", q.x + w - 12, q.y + 11, light);
        }
        clickable(q, Target::Square, i);
    }
    metric(tr("Набор"), to_string(r.turn + 1) + " / 8", 237, gold);
    bar(r.turn + int(solved), 8, 258);
    metric(tr("Ошибки"), to_string(r.mistakes), 295);
    metric(tr("Время"), duration(r.elapsed), 335);
    if (solved)
        status(tr("Верно!"), tr("Следующий набор"), mint);
    else if (g.fx == Event::Miss && g.age() < 900)
        status(tr("Почти!"), tr("Посмотри ещё"), coral);
    else
        status(tr("Что отличается?"), tr("Отметь картинку"));
    footer({{NoKey, tr("Выбор")}, {A, tr("Отметить")}, {Start, tr("Пауза")}, {Select, tr("Правила")}});
}
} // namespace pocket
