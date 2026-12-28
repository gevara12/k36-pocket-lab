#pragma once
#include "canvas.hpp"
#include "game.hpp"

namespace pocket {
inline string keyName(Key k) {
    if (k == Up)
        return "↑↓";
    if (k == Left)
        return "←→";
#ifdef __APPLE__
    switch (k) {
    case B:
        return "Esc";
    case A:
        return "Enter";
    case Start:
        return tr("Пробел");
    case Select:
        return "Tab";
    case L1:
        return "Q";
    case R1:
        return "E";
    case NoKey:
        return "←↑↓→";
    default:
        break;
    }
#endif
    switch (k) {
    case B:
        return "B";
    case A:
        return "A";
    case Start:
        return "START";
    case Select:
        return "SELECT";
    case X:
        return "X";
    case Y:
        return "Y";
    case L1:
        return "L1";
    case R1:
        return "R1";
    default:
        return "";
    }
}
inline string counted(int n, const string &one, const string &some, const string &many) {
    if (language != Language::Russian) return to_string(n) + " " + (n == 1 ? one : many);
    if (n % 100 < 11 || n % 100 > 14) {
        if (n % 10 == 1)
            return to_string(n) + " " + one;
        if (n % 10 >= 2 && n % 10 <= 4)
            return to_string(n) + " " + some;
    }
    return to_string(n) + " " + many;
}
inline string movesText(int n) {
    return counted(n, tr("ход"), tr("хода"), tr("ходов"));
}

struct View {
    enum class Target { Keycap, Layout, GlyphKey, Player, Mode, Level, Square, Menu, Answer, Volume, Forecast, Job };
    struct Hit {
        Rect rect;
        Target what;
        int id;
    };
    Canvas v;
    std::vector<Hit> hits;
    Page drawn = Page::Players;
    explicit View(SDL_Renderer *r) : v(r) {}
    void clickable(Rect r, Target what, int n) { hits.push_back({r, what, n}); }
    bool click(Game &g, int x, int y) {
        if (g.page != drawn || g.suspended)
            return false;
        SDL_Point pt{x, y};
        for (auto it = hits.rbegin(); it != hits.rend(); ++it)
            if (SDL_PointInRect(&pt, &it->rect)) {
                int i = it->id;
                switch (it->what) {
                case Target::Layout:
                    if(g.page==Page::Players && g.editor.open){
                        auto &e=g.editor;
                        e.layout=NameEditor::Layout(i);e.cursor=0;e.query.clear();e.refresh();g.redraw=true;
                    }
                    break;
                case Target::GlyphKey:
                    if(g.page == Page::Players && g.editor.open) {
                        g.editor.cursor=i;
                        g.press(A);
                    }
                    break;
                case Target::Keycap:
                    g.press(Key(i));
                    break;
                case Target::Player:
                    g.player = i;
                    g.press(A);
                    break;
                case Target::Mode:
                    g.mode = i;
                    g.press(A);
                    break;
                case Target::Level:
                    g.level = i;
                    g.press(A);
                    break;
                case Target::Square:
                    g.choose(i);
                    g.redraw = true;
                    break;
                case Target::Menu:
                    g.menu = i;
                    g.press(A);
                    break;
                case Target::Answer:
                    g.yes = i;
                    g.press(A);
                    break;
                case Target::Job:
#if GAME_ID == 2
                    g.studio.level = i;
                    g.press(A);
#endif
                    break;
                case Target::Forecast:
                    g.prediction = i;
                    g.press(A);
                    break;
                case Target::Volume:
                    g.menu = menuVolume;
                    g.press(Key(i));
                    break;
                }
                return true;
            }
        return false;
    }
    int capWidth(Key k) {
#ifndef __APPLE__
        if (k == NoKey)
            return 26;
#endif
        return std::max(24, v.width(Fine, keyName(k)) + 12);
    }
    void cap(Key k, int x, int y) {
        int width = capWidth(k);

#ifndef __APPLE__
        if (k == NoKey) {
            v.box({x + 8, y - 12, 10, 24}, light, 255, 2);
            v.box({x + 1, y - 5, 24, 10}, light, 255, 2);
            v.disk(x + 13, y, 2, night, 200);
            return;
        }
#endif
        Color bg = k == A ? gold : k == B ? coral : k == X ? 0xb5e0d1 : light;
        v.box({x, y - 12, width, 24}, bg, 255, width == 24 ? 12 : 6);
        v.center(Fine, keyName(k), x + width / 2, y, deep);
    }
    void footer(std::initializer_list<std::pair<Key, string>> items) {
        v.box({0, 438, 640, 42}, deep);
        v.box({0, 438, 640, 1}, gold, 116);
        int total = 0;
        for (const auto &kv : items)
            total += capWidth(kv.first) + 7 + v.width(Tag, kv.second);
        int n = int(items.size());
        int gap = n > 1 ? std::max(6, std::min(34, (618 - total) / (n - 1))) : 0;
        int x = (640 - total - gap * (n - 1)) / 2;
        if (x < 5)
            ++v.overflow;
        for (const auto &kv : items) {
            auto k = kv.first;
            int left = x;
            cap(k, x, 459);
            x += capWidth(k) + 7;
            v.text(Tag, kv.second, x, 459, light);
            x += v.width(Tag, kv.second);
            if (k != NoKey && !arrow(k))
                clickable({left - 3, 440, x - left + 6, 40}, Target::Keycap, k);
            x += gap;
        }
    }
    void backdrop(const Game &g, bool broad) {
        v.background(0);
        int start = broad ? 245 : 180;
        // A feathered shadow gives names and controls a quiet strip over the art.
        v.box({0, 0, start, 438}, deep, 98);
        v.image(v.sideFade, {start, 0, 144, 438}, {}, 98);
        for (int i = 0; i < 13; ++i) {
            double t = g.now * .001;
            int x = 310 + (i * 79) % 302 + int(std::sin(i * 91 + t * .61) * 5);
            int y = 26 + (i * 61) % 390 + int(std::sin(i * 55 + t * .31) * 9);
            int a = int(118 + 96 * std::sin(i * 6.42 + t * (1 + i % 3) * .57));
            if (i % 4 == 0)
                v.gem(x, y, 2, light, a);
            else
                v.disk(x, y, i % 2, 0xffde81, a);
        }
    }
    void ribbon(Rect r, bool selected) {
        v.box({r.x, r.y + 4, r.w, r.h}, 0x041521, 173, 13);
        v.box(r, selected ? 0xffe1a0 : 0xb39e70, selected ? 255 : 200, 13);
        v.box({r.x + 1, r.y + 1, r.w - 2, r.h - 2}, selected ? gold : night, 255, 12);
        if (selected) {
            v.box({r.x + 4, r.y + 4, r.w - 8, r.h - 8}, 0xd58b36, 255, 10);
            v.box({r.x + 5, r.y + 5, r.w - 10, r.h - 10}, gold, 255, 9);
            v.shapes.direction(r.x + r.w - 23, r.y + r.h / 2, 0, ink);
        }
    }
    #include "../shared/players.inc"
    void modes(Game &g) {
        backdrop(g, true);
        v.player(g.player, 42, 35, 18);
        v.text(Action, g.profileName(g.player), 71, 35, gold);
        v.text(Head, tr(chapter), 23, 78, light, LeftAligned, 345);
        for (int i = 0; i < 4; ++i) {
            auto &saved = g.library.games[g.player][i];
            auto &slot = saved.data;
            auto &record = slot.games[0];
            bool selected = i == g.mode;
            Rect r{selected ? 17 : 22, 113 + i * 78, selected ? 349 : 339, 68};
            ribbon(r, selected);
            int x = r.x + 33, y = r.y + 34;
            Color fg = selected ? ink : light;
            v.disk(x, y, 19, selected ? 0xe8ac51 : cloth);
            v.center(Serif, to_string(i + 1), x, y - 1, fg);
            v.text(Stat, modeTitle(i), r.x + 62, r.y + 21, fg, LeftAligned, 244);
            string sub = tr(captions[i]);
            if (saved.damaged && !saved.exists())
                sub = tr("Сбой чтения");
            else if (campaign && saved.exists())
                sub = tr("Пройдено ") + to_string(slot.completed()) + tr(" из 10");
            else if (record.ongoing())
                sub = tr("Продолжить · ") + duration(record.round.elapsed);
            else if (record.wins)
                sub = tr("Рекорд · ") + movesText(record.bestMoves) + " · " + duration(record.bestTime);
            v.text(Read, sub, r.x + 63, r.y + 46, selected ? 0x553821 : quiet, LeftAligned, 249);
            clickable(r, Target::Mode, i);
        }
        if (electrician)
            footer({{A, tr("Задачи")}, {X, tr("Опыты")}, {Y, tr("Квартира")}, {Select, tr("Правила")}, {B, tr("Назад")}});
        else
            footer({{A, tr("Задачи")}, {X, tr("Опыты")}, {Select, tr("Правила")}, {B, tr("Назад")}});
    }
#if GAME_ID == 19
    void deliveryStar(int x, int y) {
        v.disk(x, y, 14, deep);
        // Ten points around a five-point star, rasterised as horizontal runs.
        for (int row = -12; row <= 11; row++) {
            double edges[10];
            int n = 0;
            for (int i = 0; i < 10; i++) {
                double a = (i * .2 - .5) * pi, b = a + .2 * pi;
                double r = i % 2 ? 5.7 : 12., s = i % 2 ? 12. : 5.7;
                double top = r * std::sin(a), bottom = s * std::sin(b);
                if ((top <= row) == (bottom <= row))
                    continue;
                double t = (row - top) / (bottom - top);
                edges[n++] = (1 - t) * r * std::cos(a) + t * s * std::cos(b);
            }
            for (int i = 0; i < n; i++)
                for (int j = i + 1; j < n; j++)
                    if (edges[i] > edges[j])
                        std::swap(edges[i], edges[j]);
            for (int i = 1; i < n; i += 2) {
                int start = int(std::round(edges[i - 1]));
                v.box({x + start, y + row, 1 + int(std::round(edges[i])) - start, 1}, gold);
            }
        }
    }
#endif
    void levels(Game &g) {
        v.background(148);
        auto &s = g.slot();
        v.player(g.player, 50, 35, 18);
        v.text(Action, g.profileName(g.player), 80, 34, gold);
        v.right(Tag, tr("Пройдено ") + to_string(s.completed()) + " / 10", 605, 35, light);
        v.center(Head, modeTitle(g.mode), 320, 82, light, 570);
        v.ornament(320, 115, 255, gold);
        for (int i = 0; i < 10; i++) {
            int x = 39 + (i % 5) * 114, y = 137 + (i / 5) * 102;
            bool on = i == g.level;
            auto &stage = s.games[i];
            Rect a{x, y, 105, 92};
            v.box({x, y + 5, 105, 92}, deep, 170, 15);
            v.box(a, on ? gold : stage.wins ? mint : rule, 255, 15);
            v.box({x + 2, y + 2, 101, 88}, on ? 0xffd77e : night, 255, 13);
            v.center(Head, to_string(i + 1), x + 52, y + 30, on ? ink : light);
            if (stage.wins)
                v.icon(22, x + 52, y + 66, 32);
            else if (stage.ongoing())
                v.center(Fine, tr("В игре"), x + 52, y + 66, on ? ink : gold);
            else
                v.ornament(x + 52, y + 66, 27, on ? 0x9e713d : rule);
#if GAME_ID == 19
            if (lesson::star(g.mode, i, stage.bestMoves))
                deliveryStar(x + 85, y + 20);
#endif
            clickable(a, Target::Level, i);
        }
        v.box({32, 350, 576, 66}, night, 236, 12);
        const auto &a = g.stage();
        string label = a.ongoing() ? tr("Продолжить · ") + movesText(a.round.moves)
                       : a.wins    ? tr("Сыграть ещё раз")
                                   : string(tr(captions[g.mode]));
        if (!a.ongoing() && !a.wins) {
#if GAME_ID == 2
            const auto &scheme = schematic(g.mode * 10 + g.level);
            label = to_string(scheme.volts) + tr(" В  ·  ") + counted(scheme.bulbs, tr("лампа"), tr("лампы"), tr("ламп"));
#else
            Round sample;
            sample.deal(g.mode, g.level, 1);
            label = lesson::report(sample).goal;
#endif
        }
#if GAME_ID == 19
        if (a.wins && !a.ongoing() && lesson::star(g.mode, g.level, a.bestMoves))
            label = tr("Звезда за кратчайший путь");
#endif
        if (g.entry().damaged && !g.entry().exists())
            label = tr("Сбой чтения");
        v.center(Tag, label, 320, a.wins ? 369 : 382, gold, 551);
        if (a.wins)
            v.center(Read, tr("Рекорд · ") + movesText(a.bestMoves) + " · " + duration(a.bestTime), 320, 397,
                     light, 545);
        if (a.ongoing())
            footer({{A, tr("Продолжить")}, {Y, tr("Заново")}, {Select, tr("Правила")}, {B, tr("Назад")}});
        else
            footer({{NoKey, tr("Выбор")}, {A, tr("Играть")}, {Select, tr("Правила")}, {B, tr("Назад")}});
    }
    void portrait(int y = 0) {
        const auto &c = v.cover;
        int top = electrician ? 72 : 80;
        Rect src{339 * c.w / W, top * c.h / H, 289 * c.w / W, 190 * c.h / H};
        v.image(c, {432, y, 208, 136}, src);
        v.image(v.downFade, {432, y + 76, 208, 61});
    }
    void sidebar(Game &g, const string &label) {
        v.background(182);
        v.box({432, 0, 208, 438}, night);
        v.box({430, 0, 2, 438}, gold, 105);
        portrait();
        v.center(Serif, label, 536, 143, light, 189);
        int w = std::min(146,v.width(Action, g.profileName(g.player)));
        v.player(g.player, 536 - w / 2 - 6, 181, 16);
        v.text(Action, g.profileName(g.player), 536 - w / 2 + 17, 181, gold, LeftAligned, 146);
        v.ornament(536, 207, 79, rule);
    }
    void metric(const string &label, const string &value, int y, Color fg = light) {
        v.text(Tag, label, 447, y, quiet);
        v.right(Stat, value, 624, y, fg, 170 - v.width(Tag, label));
    }
    void bar(int count, int total, int y) {
        for (int i = 0; i < total; i++) {
            int x = 182 * i / total, end = 182 * (i + 1) / total;
            v.box({447 + x, y, end - x - 4, 7}, i < count ? gold : rule, i < count ? 255 : 132, 3);
        }
    }
    void status(const string &line, const string &sub = "", Color color = gold) {
        v.box({449, 364, 174, 1}, rule, 146);
        v.center(Action, line, 536, sub.empty() ? 400 : 387, color, 184);
        if (!sub.empty())
            v.center(Tag, sub, 536, 414, light, 185);
    }
    void selected(Rect cell, Color c = gold) {
        int len = std::clamp(cell.w / 4, 7, 18);
        for (int dx : {0, 1})
            for (int dy : {0, 1}) {
                int x = cell.x + dx * (cell.w - 1), y = cell.y + dy * (cell.h - 1);
                v.box({x - (dx ? len - 1 : 0), y - (dy ? 3 : 0), len, 4}, c, 255, 2);
                v.box({x - (dx ? 3 : 0), y - (dy ? len - 1 : 0), 4, len}, c, 255, 2);
            }
    }
    void stroke(double x1, double y1, double x2, double y2, double thickness, Color c, int opacity = 255) {
        double len = std::hypot(x2 - x1, y2 - y1);
        if (len < .1)
            return;
        // Overlap segment ends by a subpixel to keep thin waveforms continuous
        // even when the software renderer rounds the transformed quad.
        len += 1.25;
        if (!line.texture) {
            std::array<uint8_t, 4 * 16> p{};
            p.fill(255);
            p[3] = p[63] = 115;
            line.upload(v.renderer, p.data(), 1, 16);
        }
        tint(line.texture.get(), c, opacity);
        SDL_FRect dest{float((x1 + x2 - len) / 2 + .5), float((y1 + y2 - thickness) / 2 + .5), float(len),
                       float(thickness)};
        if (SDL_RenderCopyExF(v.renderer, line.texture.get(), nullptr, &dest,
                              std::atan2(y2 - y1, x2 - x1) * 180 / pi, nullptr, SDL_FLIP_NONE))
            throw std::runtime_error(SDL_GetError());
    }
    Bitmap line;
    void circuitWin(Game &g) {
        v.box({432, 0, 208, 438}, night);
        portrait();
        v.box({432, 0, 208, 139}, night, 100);
        v.icon(23, 536, 73 + int(4 * std::sin((g.now - g.wonAt) * .005)), 105);
        v.center(Serif, tr("Получилось!"), 536, 156, light, 187);
        v.center(Action, g.profileName(g.player), 536, 193, gold, 180);
        v.ornament(536, 221, 82, rule);
        metric(tr("Ходы"), to_string(g.round().moves), 249);
        metric(tr("Время"), duration(g.round().elapsed), 286);
        if (campaign)
            metric(tr("Пройдено"), to_string(g.slot().completed()) + " / 10", 325, mint);
        else
            metric(tr("Победы"), to_string(g.stage().wins), 325, mint);
        status(g.newBest ? tr("Новый рекорд!") : tr("Отлично!"),
               campaign && g.slot().completed() == 10 ? tr("Все уровни пройдены") : tr("Так держать!"));
        double t = (g.now - g.wonAt) * .001;
        if (t < 2.2)
            for (int i = 0; i < 48; i++) {
                int x = 18 + (i * 169) % 582 + int(13 * std::sin(t * 5 + i));
                int y = int(-16 - i * 7 + (340 + (i * 37) % 131) * t);
                if (y > 1 && y < 432)
                    v.gem(x, y, i % 3 + 2, array<Color, 4>{gold, mint, coral, light}[i % 4]);
            }
        if (campaign)
            footer({{A, g.level == 9 ? tr("К режимам") : tr("Дальше")}, {Y, tr("Ещё раз")}, {B, tr("Уровни")}});
        else
            footer({{A, tr("Ещё раз")}, {B, tr("Режимы")}});
    }
    void board(Game &g) {
        paint(g);
        if (g.page == Page::Victory) {
            hits.clear();
#if GAME_ID == 2
            circuitWin(g);
#else
            discovery(g);
#endif
        }
        if (g.failed || int64_t(g.now) < g.noticeUntil) {
            v.box({15, 7, 401, 36}, deep, 243, 9);
            v.center(Tag, g.failed ? tr("Ошибка записи · проверь карту") : g.notice, 215, 25,
                     g.failed ? coral : gold, 392);
        }
    }
    void paint(Game &g);
    void rules(Game &g);
    void measurements(Game &g);
    void paragraph(const string &line, int x, int y, int width, int rows, Color color = light,
                   Font face = Body, int gap = 25);
#if GAME_ID == 2
    void project(Game &g);
#else
    void discovery(Game &g);
#endif
    void modal(Rect rect) {
        v.background(176);
        v.box({rect.x, rect.y + 6, rect.w, rect.h}, 0x010e17, 150, 20);
        v.box(rect, 0xcfa565, 255, 20);
        v.box({rect.x + 2, rect.y + 2, rect.w - 4, rect.h - 4}, night, 255, 18);
    }
    void paused(Game &g) {
        modal({93, 12, 454, 413});
        v.center(Head, tr("Пауза"), 320, 45, light);
        v.center(Tag, string(g.profileName(g.player)) + "  ·  " + (g.practice ? string(tr("Опыты")) : modeTitle(g.mode)),
                 320, 79, gold);
        int step = 47;
        for (int i = 0; i <= menuQuit; i++) {
            bool on = i == g.menu;
            int y = 104 + i * step;
            Rect r{118, y, 404, step - 4};
            int cy = y + r.h / 2;
            if (on)
                v.box(r, gold, 255, 9);
            else if (i == menuVolume || i == menuQuit)
                v.box({r.x + 10, y - 2, r.w - 20, 1}, rule, 100);
            Color fg = on ? ink : i == menuQuit ? coral : light;
            string label;
            if (i == menuQuit)
                label = tr("Выйти из игры");
            else
                label = array<const char *, 5>{tr("Продолжить"),
                                               g.practice ? tr("Сбросить опыт")
                                               : campaign ? tr("Начать уровень заново")
                                                          : tr("Новая партия"),
                                               campaign && !g.practice ? tr("Выбрать уровень") : tr("Выбрать режим"),
                                               tr("Сменить игрока"), tr("Звук")}[i];
            v.text(Action, label, 139, cy, fg);
            clickable(r, Target::Menu, i);
            if (i == menuVolume) {
                string value = !g.sound.ready() ? tr("Нет звука")
                               : g.prefs.volume ? to_string(g.prefs.volume * 20) + "%"
                                                : tr("Выкл.");
                v.center(Tag, value, 412, cy, fg, 130);
                v.shapes.direction(326, cy, pi, fg);
                v.shapes.direction(498, cy, 0, fg);
                if (i == menuVolume) {
                    clickable({307, y, 38, r.h}, Target::Volume, Left);
                    clickable({478, y, 39, r.h}, Target::Volume, Right);
                }
            } else if (on)
                v.shapes.direction(498, cy, 0, ink);
        }
        if (g.failed)
            v.center(Tag, tr("Не удалось сохранить партию"), 320, 408, coral);
        else if (g.menu == menuVolume) {
#ifdef __APPLE__
            v.center(Fine, tr("Звук игры · X для проверки"), 320, 408, quiet);
#else
            v.center(Fine, g.sound.isDirect() ? tr("X   Аудиовыход · прямой") : tr("X   Аудиовыход · системный"), 320,
                     408, quiet);
#endif
        } else
            v.center(Fine, g.practice ? tr("Опыт можно повторить с начала") : tr("Игра сохраняется автоматически"),
                     320, 408, quiet);
        if (g.menu == menuVolume)
            footer({{Left, tr("Изменить")}, {B, tr("К игре")}});
        else
            footer({{A, tr("Выбрать")}, {B, tr("К игре")}, {Select, tr("Правила")}});
    }
    void confirm(Game &g) {
        bool lost = g.entry().damaged && !g.entry().exists();
        modal({74, 93, 492, 272});
        v.center(Head,
                 lost         ? tr("Сбой чтения")
                 : g.practice ? tr("Сбросить опыт")
                 : campaign   ? tr("Начать заново")
                              : tr("Новая партия"),
                 320, 145, light);
        v.center(Action,
                 string(g.profileName(g.player)) + "  ·  " + (g.practice ? string(tr("Опыты")) : modeTitle(g.mode)), 320,
                 189, gold);
        v.center(Body,
                 lost         ? tr("Обе копии недоступны. Начать заново?")
                 : g.practice ? tr("Вернуть исходные условия?")
                              : tr("Начать заново? Рекорд сохранится."),
                 320, 233, light, 435);
        for (int i = 0; i < 2; i++) {
            bool on = bool(i) == g.yes;
            Rect r{109 + i * 220, 275, 202, 55};
            v.box(r, on ? gold : cloth, 255, 12);
            v.center(Action, i ? tr("Заново") : tr("Отмена"), r.x + 101, 302, on ? ink : light);
            clickable(r, Target::Answer, i);
        }
        footer({{Left, tr("Выбор")}, {A, tr("Подтвердить")}, {B, tr("Назад")}});
    }
    void error() {
        modal({53, 99, 534, 245});
        v.center(Head, tr("Ошибка сохранения"), 320, 153, coral);
        v.center(Body, tr("Не удалось записать партию. Проверь место"), 320, 213, light);
        v.center(Body, tr("на карте или попробуй сохранить ещё раз."), 320, 239, light);
        v.center(Tag, tr("При выходе можно потерять последние ходы."), 320, 299, quiet);
        footer({{A, tr("Повторить")}, {B, tr("Назад")}, {Y, tr("Выйти без записи")}});
    }
    void render(Game &g) {
        hits.clear();
        drawn = g.page;
        v.begin();
        SDL_SetRenderDrawColor(v.renderer, 4, 12, 20, 255);
        SDL_RenderClear(v.renderer);
        switch (g.page) {
        case Page::Players:
            players(g);
            break;
        case Page::Modes:
            modes(g);
            break;
        case Page::Play:
        case Page::Victory:
            board(g);
            break;
        case Page::Levels:
            levels(g);
            break;
        case Page::Meter:
            measurements(g);
            break;
        case Page::Project:
#if GAME_ID == 2
            project(g);
#endif
            break;
        case Page::Pause:
            paused(g);
            break;
        case Page::Rules:
            rules(g);
            break;
        case Page::Confirm:
            confirm(g);
            break;
        case Page::SaveError:
            error();
            break;
        }
        g.redraw = false;
    }
};
} // namespace pocket

#include "views/text.hpp"
#if GAME_ID == 2
#include "views/guide.hpp"
#include "views/bench.hpp"
#include "views/apartment.hpp"
#else
#if GAME_ID == 6
#include "views/crane.hpp"
#elif GAME_ID == 7
#include "views/clockwork.hpp"
#elif GAME_ID == 8
#include "views/buoyancy.hpp"
#elif GAME_ID == 9
#include "views/water.hpp"
#elif GAME_ID == 10
#include "views/optics.hpp"
#elif GAME_ID == 11
#include "views/homeheat.hpp"
#elif GAME_ID == 12
#include "views/orbit.hpp"
#elif GAME_ID == 13
#include "views/acoustics.hpp"
#elif GAME_ID == 14
#include "views/molecules.hpp"
#elif GAME_ID == 15
#include "views/garden.hpp"
#elif GAME_ID == 16
#include "views/island.hpp"
#elif GAME_ID == 17
#include "views/weather.hpp"
#elif GAME_ID == 18
#include "views/logic.hpp"
#elif GAME_ID == 19
#include "views/postbot.hpp"
#elif GAME_ID == 20
#include "views/bridges.hpp"
#elif GAME_ID == 21
#include "views/chance.hpp"
#elif GAME_ID == 22
#include "views/blackbox.hpp"
#endif

#include "views/lab.hpp"
#endif
