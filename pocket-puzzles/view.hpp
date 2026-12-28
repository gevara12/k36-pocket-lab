#pragma once
#include "tiles.hpp"

namespace pocket {
inline string keyName(Key k) {
    if (k == Up) return "↑↓";
    if (k == Left) return "←→";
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
    case L1: return "Q";
    case R1: return "E";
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
    case L1: return "L1";
    case R1: return "R1";
    case Y:
        return "Y";
    default:
        return "";
    }
}
inline string counted(int n, const string& one, const string& some, const string& many) {
    if (language != Language::Russian) return to_string(n) + " " + (n == 1 ? one : many);
    if (n % 100 < 11 || n % 100 > 14) {
        if (n % 10 == 1) return to_string(n) + " " + one;
        if (n % 10 >= 2 && n % 10 <= 4) return to_string(n) + " " + some;
    }
    return to_string(n) + " " + many;
}
inline string movesText(int n) {
    return counted(n, tr("ход"), tr("хода"), tr("ходов"));
}

struct View {
    enum class Target { Keycap, Layout, GlyphKey, Player, Mode, Square, Menu, Answer, Volume };
    struct Hit {
        Rect rect;
        Target what;
        int id;
    };
    Canvas v;
    Tiles tiles;
    std::vector<Hit> hits;
    Page drawn = Page::Players;
    explicit View(SDL_Renderer* r) : v(r) {}
    void clickable(Rect r, Target what, int n) { hits.push_back({r, what, n}); }
    bool click(Game& g, int x, int y) {
        if (g.page != drawn || g.suspended) return false;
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
        if (k == NoKey) return 26;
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
        for (const auto& kv : items)
            total += capWidth(kv.first) + 7 + v.width(Tag, kv.second);
        int n = int(items.size());
        int gap = n > 1 ? std::max(6, std::min(34, (618 - total) / (n - 1))) : 0;
        int x = (640 - total - gap * (n - 1)) / 2;
        if (x < 5) ++v.overflow;
        for (const auto& kv : items) {
            auto k = kv.first;
            int left = x;
            cap(k, x, 459);
            x += capWidth(k) + 7;
            v.text(Tag, kv.second, x, 459, light);
            x += v.width(Tag, kv.second);
            if (k != NoKey && !arrow(k)) clickable({left - 3, 440, x - left + 6, 40}, Target::Keycap, k);
            x += gap;
        }
    }
    void backdrop(const Game& g, bool broad) {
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
    void previewGrid(int mode, Rect r, bool selected) {
        int cols = columns(mode), rows = sizeOf(mode) / cols;
        int side = cols == 6 ? 6 : 9, gap = 2;
        int x = r.x + 36 - (cols * (side + gap) - gap) / 2;
        int y = r.y + r.h / 2 - (rows * (side + gap) - gap) / 2;
        for (int i = 0; i < sizeOf(mode); ++i) {
            Color c = selected ? 0x28605e : 0x6bb5a2;
            if (!memory) {
                if (i == 15) continue;
                c = (i / 4 <= mode) ? (selected ? 0x264262 : gold) : (selected ? 0xdf9f4b : 0x3c6281);
            }
            v.box({x + i % cols * (side + gap), y + i / cols * (side + gap), side, side}, c, 255, 1);
        }
    }
    void modes(Game& g) {
        backdrop(g, true);
        v.player(g.player, 43, 36, 18);
        v.text(Action, g.profileName(g.player), 72, 36, gold);
        v.text(Head, memory ? tr("Размер поля") : tr("Сложность"), 23, 80, light);
        for (int i = 0; i < 4; ++i) {
            bool selected = g.mode == i;
            auto& saved = g.library.games[g.player][i];
            const auto& s = saved.data;
            Rect r{selected ? 18 : 23, 115 + 78 * i, selected ? 324 : 314, 68};
            ribbon(r, selected);
            previewGrid(i, r, selected);
            v.text(Stat, modeTitle(i), r.x + 74, r.y + 21, selected ? ink : light);
            string sub;
            if (saved.damaged && !saved.exists())
                sub = tr("Сбой чтения");
            else if (saved.exists() && !s.round.won(i) && s.round.started())
                sub = tr("Продолжить · ") + movesText(s.round.moves);
            else if (s.wins)
                sub = tr("Рекорд · ") + movesText(s.bestMoves) + " · " + duration(s.bestTime);
            else if (memory)
                sub = to_string(sizeOf(i) / 2) + tr(" пар");
            else
                sub = array<const char*, 4>{tr("4 хода до цели"), tr("Лёгкий расклад"), tr("Сложный расклад"),
                                            tr("Полное перемешивание")}[i];
            v.text(Read, sub, r.x + 75, r.y + 46, selected ? 0x5e3b1b : quiet, LeftAligned, 215);
            clickable(r, Target::Mode, i);
        }
        footer({{Up, tr("Выбор")}, {A, tr("Играть")}, {Select, tr("Правила")}, {B, tr("Назад")}});
    }
    void panelBackdrop() {
        v.background(memory ? 168 : 202);
        v.box({433, 0, 208, 439}, night);
        v.box({431, 0, 2, 438}, gold, 85);
        const auto& c = v.cover;
        Rect uv = memory ? Rect{319, 43, 297, 211} : Rect{345, 50, 295, 210};
        Rect src{uv.x * c.w / W, uv.y * c.h / H, uv.w * c.w / W, uv.h * c.h / H};
        v.image(c, {433, 0, 208, 147}, src);
        v.image(v.downFade, {433, 90, 208, 58});
    }
    void info(Game& g) {
        const auto& s = g.slot();
        const auto& r = s.round;
        bool won = g.page == Page::Victory;
        const int center = 536;
        if (won) {
            v.box({433, 0, 207, 148}, night, 99);
            v.icon(18, center, 71 + int(3 * std::sin((g.now - g.wonAt) * .004)), 105);
        }
        v.center(Serif, won ? (memory ? tr("Все пары!") : tr("Собрано!")) : tr(title), center, 155, light, 192);
        int w = std::min(146,v.width(Action, g.profileName(g.player)));
        v.player(g.player, center - w / 2 - 6, 193, 16);
        v.text(Action, g.profileName(g.player), center - w / 2 + 17, 192, gold, LeftAligned, 146);
        v.ornament(center, 219, 81, rule);
        auto stat = [&](const string& name, const string& count, int y, Color text) {
            v.text(Tag, name, 449, y, quiet);
            v.right(Stat, count, 624, y, text, 185 - v.width(Tag, name) - 13);
        };
        stat(memory ? tr("Пары") : tr("На месте"), to_string(r.score()) + " / " + to_string(r.target(g.mode)),
             245, gold);
        int n = r.target(g.mode), gap = n > 12 ? 3 : 4;
        for (int i = 0; i < n; i++) {
            int x = i * (175 + gap) / n, x2 = (i + 1) * (175 + gap) / n;
            bool ok = memory ? i < r.score() : r.board[i] == i + 1;
            v.box({449 + x, 265, x2 - x - gap, 7}, ok ? gold : rule, ok ? 255 : 158, 2);
        }
        stat(tr("Ходы"), to_string(r.moves), 300, light);
        stat(tr("Время"), duration(r.elapsed), 338, light);
        v.box({450, 364, 173, 1}, rule, 161);
        string a, b;
        Color c = gold;
        if (g.failed) {
            a = tr("Ошибка записи");
            b = tr("Проверь карту");
            c = coral;
        } else if (int64_t(g.now) < g.noticeUntil)
            a = g.notice;
        else if (won) {
            a = g.newBest ? tr("Новый рекорд!") : tr("Отлично!");
            b = counted(s.wins, tr("победа"), tr("победы"), tr("побед"));
        } else if (memory) {
            if (r.second >= 0)
                a = tr("Сравниваем…");
            else if (r.first >= 0)
                a = tr("Где вторая?");
            else if (g.animation.age() < 1130 && g.animation.change == Change::Match)
                a = tr("Есть пара!");
            else if (g.animation.age() < 1130 && g.animation.change == Change::Miss)
                a = tr("Запомни их");
            else
                a = tr("Найди пару");
        } else {
            a = g.prefs.moveTile ? tr("Двигай плитку") : tr("Двигай клетку");
            b = modeTitle(g.mode);
        }
        v.center(Action, a, center, b.empty() ? 399 : 388, c, 190);
        if (!b.empty()) v.center(Read, b, center, 413, quiet, 184);
    }
    void victory(Game& g) {
        double time = (g.now - g.wonAt) / 1000.;
        if (time > 2.5) return;
        for (int i = 0; i < 52; ++i) {
            double t = time - i % 7 * .075;
            if (t < 0) continue;
            int x = (i * 317) % 640 + int(15 * std::sin(i * 112 + t * 5.));
            int y = int(t * (120 + i % 5 * 24) + t * t * 48) - 10 - i % 6 * 9;
            if (y < 2 || y >= 430) continue;
            Color col = array<Color, 5>{gold, 0xf08054, 0x7bdfb7, light, 0x7bc9ed}[i % 5];
            v.gem(x, y, int(2.6 + 1.7 * std::cos(t * 9 + i * 8)), col, 210);
        }
    }
    void board(Game& g) {
        bool sample = g.page == Page::Sample;
        panelBackdrop();
        if (memory)
            tiles.cards(v, g);
        else
            tiles.fifteen(v, g, sample);
        if (sample) {
            v.center(Serif, tr("Образец"), 536, 160, light);
            v.ornament(536, 196, 72, gold);
            v.center(Action, tr("Числа по рядам"), 536, 236, light, 182);
            v.center(Body, tr("слева направо"), 536, 263, quiet);
            v.center(Action, tr("Пустая клетка"), 536, 308, light);
            v.center(Body, tr("справа внизу"), 536, 335, quiet);
            v.center(Tag, tr("Таймер на паузе"), 536, 400, gold);
            footer({{A, tr("Вернуться")}, {B, tr("Назад")}});
            return;
        }
        info(g);
        if (g.page == Page::Victory) {
            victory(g);
            footer({{A, tr("Ещё раз")}, {B, memory ? tr("Размер поля") : tr("Сложность")}});
            return;
        }
        for (int i = 0; i < sizeOf(g.mode); i++)
            clickable(Layout(g.mode).cell(i), Target::Square, i);
        footer({{NoKey, memory ? tr("Выбор") : tr("Сдвиг")},
                {A, memory ? tr("Открыть") : tr("Образец")},
                {Start, tr("Пауза")},
                {Select, tr("Правила")}});
    }
    void modal(Rect rect) {
        v.background(176);
        v.box({rect.x, rect.y + 6, rect.w, rect.h}, 0x010e17, 150, 20);
        v.box(rect, 0xcfa565, 255, 20);
        v.box({rect.x + 2, rect.y + 2, rect.w - 4, rect.h - 4}, night, 255, 18);
    }
    void paused(Game& g) {
        modal({93, 12, 454, 413});
        v.center(Head, tr("Пауза"), 320, 45, light);
        v.center(Tag, string(g.profileName(g.player)) + "  ·  " + modeTitle(g.mode), 320, 79, gold);
        int step = memory ? 47 : 42;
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
                label = array<const char*, 6>{
                    tr("Продолжить"),     tr("Новая партия"), memory ? tr("Размер поля") : tr("Сложность"),
                    tr("Сменить игрока"), tr("Звук"),         tr("Крестовина")}[i];
#ifdef __APPLE__
            if (i == menuControl) label = tr("Стрелки");
#endif
            v.text(Action, label, 139, cy, fg);
            clickable(r, Target::Menu, i);
            if (i == menuVolume || i == menuControl) {
                string value = i == menuControl   ? (g.prefs.moveTile ? tr("Плитки") : tr("Пустая клетка"))
                               : !g.sound.ready() ? tr("Нет звука")
                               : g.prefs.volume   ? to_string(g.prefs.volume * 20) + "%"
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
            v.center(Fine, g.sound.isDirect() ? tr("X   Аудиовыход · прямой") : tr("X   Аудиовыход · системный"),
                     320, 408, quiet);
#endif
        } else if (!memory && g.menu == menuControl)
            v.center(Fine, tr("Что движется в сторону нажатия"), 320, 408, quiet);
        else
            v.center(Fine, tr("Игра сохраняется автоматически"), 320, 408, quiet);
        if (g.menu == menuVolume || g.menu == menuControl)
            footer({{Left, tr("Изменить")}, {B, tr("К игре")}});
        else
            footer({{A, tr("Выбрать")}, {B, tr("К игре")}, {Select, tr("Правила")}});
    }
    void rules(Game& g) {
        modal({38, 20, 564, 398});
        v.center(Head, tr("Как играть"), 320, 62, light);
        v.ornament(320, 96, 225, gold);
        auto row = [&](int i, const string& first, const string& second) {
            int y = 138 + i * 74;
            v.disk(88, y + 8, 16, gold);
            v.center(Action, to_string(i + 1), 88, y + 8, ink);
            v.text(Action, first, 122, y - 5, light, LeftAligned, 450);
            v.text(Body, second, 122, y + 21, quiet, LeftAligned, 450);
        };
        if constexpr (memory) {
#ifdef __APPLE__
            row(0, tr("Найди две одинаковые картинки."), tr("Выбирай карточки стрелками или мышью."));
#else
            row(0, tr("Найди две одинаковые картинки."), tr("Крестовиной выбирай карточку."));
#endif
            row(1, keyName(A) + tr(" открывает карточку."), tr("Совпавшие картинки останутся на поле."));
            row(2, tr("Запоминай, где спрятались картинки."), tr("Постарайся найти все пары за минимум ходов."));
        } else {
            row(0, tr("Расставь числа от 1 до 15 по рядам."), tr("Оставь пустое место справа внизу."));
#ifdef __APPLE__
            row(1, g.prefs.moveTile ? tr("Стрелки двигают плитку.") : tr("Стрелки двигают пустую клетку."),
                tr("Можно нажать на золотую плитку мышью."));
#else
            row(1, g.prefs.moveTile ? tr("Крестовина двигает плитку.") : tr("Крестовина двигает пустую клетку."),
                tr("Золотые плитки можно сдвинуть."));
#endif
            row(2, keyName(A) + tr(" показывает собранное поле."), tr("Направление движения меняется в паузе."));
        }
#ifdef __APPLE__
        v.center(Tag, tr("Пробел открывает паузу. Для выхода нажми Cmd + Q."), 320, 376, gold, 508);
#else
        v.center(Tag, tr("START открывает паузу. Для выхода держи START + SELECT."), 320, 376, gold, 520);
#endif
        footer({{A, tr("Понятно")}, {B, tr("Назад")}});
    }
    void confirm(Game& g) {
        bool lost = g.entry().damaged && !g.entry().exists();
        modal({74, 93, 492, 272});
        v.center(Head, lost ? tr("Сбой чтения") : tr("Новая партия"), 320, 145, light);
        v.center(Action, string(g.profileName(g.player)) + "  ·  " + modeTitle(g.mode), 320, 189, gold);
        v.center(Body,
                 lost ? tr("Обе копии недоступны. Начать заново?") : tr("Начать заново? Рекорд сохранится."), 320,
                 233, light, 435);
        for (int i = 0; i < 2; i++) {
            bool on = bool(i) == g.yes;
            Rect r{109 + i * 220, 275, 202, 55};
            v.box(r, on ? gold : cloth, 255, 12);
            v.center(Action, i ? tr("Новая игра") : tr("Отмена"), r.x + 101, 302, on ? ink : light);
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
    void render(Game& g) {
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
        case Page::Sample:
        case Page::Victory:
            board(g);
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
