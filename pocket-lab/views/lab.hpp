#pragma once
namespace pocket {
inline void View::paint(Game &g) {
    auto &r = g.round();
    Report p = lesson::report(r);
    v.box({0, 0, W, 438}, deep);
    v.box({0, 0, W, 58}, night);
    v.player(g.player, 23, 17, 12);
    v.text(Tag, g.profileName(g.player), 43, 16, quiet, LeftAligned,131);
    v.center(Action, modeTitle(r.mode), 320, 16, gold, 295);
    v.right(Tag, string(r.lab ? tr("Опыт ") : tr("Задача ")) + to_string(1 + r.level) + " / 10", 626, 16, quiet, 139);
    v.center(Action, r.lab ? string(tr(captions[r.mode])) + tr("  ·  Свободный опыт") : p.goal, 320, 43, light, 604);
    v.box({8, 62, 624, p.knobs.empty() ? 318 : 259}, night, 255, 10);
    lesson::draw(*this, r, g.scene);
    const int n = int(p.knobs.size());
    for (int i = 0; i < n; ++i) {
        int x = 7 + i * 626 / n;
        int w = 7 + (i + 1) * 626 / n - x - 4;
        bool on = i == r.cursor;
        Rect box{x + 2, 325, w, 55};
        v.box(box, on ? gold : cloth, 255, 8);
        v.center(Tag, p.knobs[i].name, x + 2 + w / 2, 340, on ? ink : quiet, w - 9);
        v.center(Action, p.knobs[i].value, x + 2 + w / 2, 363, on ? ink : light, w - 8);
        clickable(box, Target::Square, i);
    }
    bool miss = g.fx == Event::Miss && g.age() < 4100;
    v.center(Tag, miss ? p.hint : p.readout, 320, 397, miss ? coral : mint, 612);
    string prompt = p.controls.empty() ? tr("Стрелки выбирают    A и R1 вперёд    L1 назад") : p.controls;
    v.center(Read, portableKeys(prompt), 320, 422, quiet, 614);
    footer({{A, p.action}, {X, tr("Разбор")}, {Y, r.lab ? tr("Пример") : tr("Проверка")}, {Select, tr("Правила")}});
}
inline void View::measurements(Game &g) {
    const auto &r = g.round();
    int page = g.meterPage;
    auto p = lesson::report(r);
    modal({15, 10, 610, 415});
    for (int i = 0; i < 3; i++) {
        int x = 33 + i * 193;
        v.box({x, 27, 187, 42}, i == page ? gold : cloth, 255, 10);
        v.center(Action, array<string, 3>{tr("Наблюдение"), tr("Объяснение"), tr("Прогноз")}[i], x + 93, 48,
                 i == page ? ink : light);
    }
    if (page == 0) {
        v.text(Stat, r.lab ? tr("Свободный опыт") : tr("Задание"), 42, 100, gold);
        paragraph(p.goal, 42, 134, 556, 2, light);
        v.box({33, 184, 574, 83}, cloth, 230, 12);
        v.center(Tag, tr("Сейчас"), 320, 206, quiet);
        v.center(Action, p.readout, 320, 241, mint, 550);
        v.text(Stat, tr("Что попробовать"), 42, 301, gold);
        paragraph(lesson::pass(r) && !r.lab ? tr("Все условия выполнены. Вернись к задаче и нажми Y.") : p.hint,
                  42, 338, 550, 3, light);
    } else if (page == 1) {
        paragraph(p.theory, 42, 101, 556, 4, light);
        v.box({32, 204, 576, 59}, cloth, 255, 10);
        v.center(Stat, p.formula, 320, 234, gold, 549);
        paragraph(p.analysis, 42, 292, 556, 5, mint);
    } else {
        auto q = forecast(r.mode);
        paragraph(q.question, 42, 100, 556, 3, light, Action, 24);
        for (int i = 0; i < 3; i++) {
            bool active = i == g.prediction;
            Color fill = !g.revealed     ? (active ? gold : cloth)
                         : i == q.answer ? mint
                         : active        ? coral
                                         : cloth;
            v.box({39, 171 + 44 * i, 562, 39}, fill, 255, 9);
            v.text(Tag, to_string(i + 1) + "    " + q.options[i], 55, 190 + 44 * i,
                   fill == cloth ? light : ink, LeftAligned, 525);
            if (!g.revealed)
                clickable({39, 171 + 44 * i, 562, 39}, Target::Forecast, i);
        }
        if (g.revealed)
            paragraph(q.explanation, 43, 328, 552, 4, g.prediction == q.answer ? mint : light, Body, 23);
        else
            v.center(Body, tr("Сделай прогноз и проверь себя."), 320, 362, quiet);
    }
    if (page == 2 && !g.revealed)
        footer({{Left, tr("Страницы")}, {Up, tr("Ответ")}, {A, tr("Проверить")}, {B, tr("Назад")}});
    else
        footer({{Left, tr("Страницы")}, {X, tr("К опыту")}, {B, tr("Назад")}});
}
inline void View::rules(Game &g) {
    modal({23, 13, 594, 410});
    int page = g.helpPage;
    v.center(Head, array<string, 3>{tr("Как играть"), modeTitle(g.mode), tr("Лаборатория")}[page], 320, 52, light,
             547);
    v.ornament(320, 84, 230, gold);
    if (page == 1) {
        paragraph(lesson::instructions(g.mode), 46, 118, 548, 5, light);
        Round sample;
        sample.deal(g.mode, 0, 1);
        auto p = lesson::report(sample);
        v.box({42, 244, 556, 53}, cloth, 255, 8);
        v.center(Action, p.formula, 320, 271, gold, 536);
        paragraph(p.controls.empty()
                      ? tr("Выбирай стрелками. A или R1 листают варианты вперёд, L1 возвращает предыдущий.")
                      : p.controls,
                  49, 326, 537, 3, mint);
    } else {
        auto row = [&](int i, const string &label, const string &line) {
            int y = 114 + i * 91;
            v.disk(63, y + 3, 15, gold);
            v.center(Tag, to_string(i + 1), 63, y + 3, ink);
            v.text(Action, label, 94, y, gold, LeftAligned, 484);
            paragraph(line, 94, y + 28, 485, 2, light, Body, 23);
        };
        if (!page) {
            row(0, tr("Выбери главу"),
                tr("Кнопка ") + keyName(A) +
                    tr(" откроет задачи. У каждой свой результат и своя сохранённая партия."));
            row(1, tr("Проверь идею"),
                tr("Меняй условия. Нажми Y для проверки. Если что-то не сходится, появится подсказка."));
            row(2, tr("Разберись в расчётах"),
                tr("Нажми X и листай страницы стрелками. На третьей странице проверь свой прогноз."));
        } else {
            row(0, tr("Опыты без оценок"),
                tr("На экране глав нажми X. Меняй параметры, наблюдай и сравнивай разные примеры по Y."));
            row(1, tr("Возвращайся к задаче"),
                tr("Опыты не меняют рекорды и решения. ") + keyName(B) + tr(" возвращает к главам."));
            row(2, tr("Пауза и выход"),
                keyName(Start) + tr(" открывает меню. Для выхода на K36 удерживай START и SELECT вместе."));
        }
    }
    v.center(Tag, to_string(page + 1) + " / 3", 320, 397, quiet);
    footer({{Left, tr("Страницы")}, {A, tr("Понятно")}, {B, tr("Назад")}});
}
inline void View::discovery(Game &g) {
    auto &r = g.round();
    auto p = lesson::report(r);
    v.box({0, 0, 640, 438}, deep, 196);
    v.box({26, 20, 588, 397}, gold, 255, 18);
    v.box({28, 22, 584, 393}, night, 255, 17);
    v.icon(23, 80, 78, 69);
#if GAME_ID == 19
    if (lesson::star(r.mode, r.level, r.moves))
        deliveryStar(105, 98);
#endif
    v.text(Head, g.slot().completed() == 10 ? tr("Глава пройдена!") : tr("Получилось!"), 128, 59, light, LeftAligned,
           450);
    v.text(Tag, modeTitle(g.mode) + "  ·  " + to_string(g.slot().completed()) + " / 10", 129, 97, quiet,
           LeftAligned, 443);
    v.box({45, 127, 550, 58}, cloth, 255, 10);
    v.center(Action, p.readout, 320, 156, mint, 532);
    paragraph(p.analysis, 55, 219, 530, 5, light, Body, 24);
    v.ornament(320, 345, 240, gold);
    v.center(Tag,
             string(g.newBest ? tr("Новый рекорд") : tr("Задача решена")) + "   ·   " + movesText(r.moves) +
                 "   ·   " + duration(r.elapsed),
             320, 378, gold, 516);
    footer({{A, g.level == 9 ? tr("К главам") : tr("Дальше")}, {Y, tr("Ещё раз")}, {B, tr("Задачи")}});
}
} // namespace pocket
