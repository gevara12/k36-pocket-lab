#pragma once
#include "../shared/locale.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <random>
#include <string>
#include <string_view>
#include <vector>
#include <stdexcept>

#ifndef GAME_ID
#error Set GAME_ID using catalog.tsv
#endif

namespace pocket {
using std::array;
using std::string;
using std::to_string;
// ID 2 is reserved for Electrician. Keep the historical numbering for save files.
constexpr int gameId = GAME_ID;
static_assert(gameId >= 0 && gameId < 6 && gameId != 2);
constexpr bool fireflies = gameId == 0, changes = gameId == 1,
               sokoban = gameId == 3, oddity = gameId == 4, mirrors = gameId == 5;
constexpr bool campaign = sokoban || mirrors;
constexpr int stages = campaign ? 10 : 1;
constexpr uint64_t maxTime = 9999999999ull;
constexpr uint32_t maxMoves = 9999999;
constexpr auto title = array<const char*, 6>{"Светлячки", "Что изменилось?", "",
                                             "Сокобан",   "Найди лишнего",   "Зеркальный лабиринт"}[gameId];
constexpr auto app =
    array<const char*, 6>{"Fireflies", "Changes", "", "Sokoban", "Oddity", "Mirrors"}[gameId];
constexpr auto chapter =
    array<const char*, 6>{"Сигналы", "Витрины", "", "Склады", "Наборы", "Пещеры"}[gameId];
constexpr const char* chapters[6][4] = {{"Полянка", "У ручья", "Ночной лес", "В обратном порядке"},
                                        {"На столе", "В лавке", "В мастерской", "В музее"},
                                        {},
                                        {"У причала", "В амбаре", "Грузовой двор", "Дальний док"},
                                        {"Малыши", "Друзья", "Детали", "Зоркий глаз"},
                                        {"Вход в грот", "Синие своды", "Россыпи", "Глубины"}};
constexpr const char* captions[6][4] = {
    {"От 2 до 4 сигналов", "От 3 до 6 сигналов", "От 3 до 8 сигналов", "От 3 до 7 · с конца"},
    {"6 предметов · 1 отличие", "9 предметов · 2 отличия", "12 предметов · 3 отличия",
     "20 предметов · 4 отличия"},
    {},
    {"Первые шаги", "Два и три ящика", "Тесные проходы", "Для мастеров"},
    {"Поле 3 × 3", "Поле 4 × 4", "Поле 5 × 5", "Поле 6 × 6"},
    {"Первые отражения", "Повороты луча", "Пересечения", "Длинные пути"}};
inline string modeTitle(int m) {
    return tr(chapters[gameId][m]);
}
inline int wrap(int n, int base) {
    return (n % base + base) % base;
}
inline string duration(uint64_t ms) {
    int s = int(ms / 1000);
    auto two = [](int i) { return (i < 10 ? "0" : "") + to_string(i); };
    return (s >= 3600 ? to_string(s / 3600) + ":" + two(s / 60 % 60) : to_string(s / 60)) + ":" +
           two(s % 60);
}
// The first fourteen values are physical button indices on the K36.
enum Key { B, A, X, Y, L1, R1, L2, R2, Up, Down, Left, Right, Select, Start, NoKey };
inline bool arrow(Key k) {
    return k >= Up && k <= Right;
}
inline int delta(Key k) {
    return (k == Up || k == Left || k == L1) ? -1 : 1;
}
inline int step(int pos, Key k, int cols, int rows) {
    int x = pos % cols, y = pos / cols;
    if (k == Up || k == Down) y = wrap(y + delta(k), rows);
    if (k == Left || k == Right) x = wrap(x + delta(k), cols);
    return y * cols + x;
}
enum class Event {
    None,
    Move,
    Pick,
    Blocked,
    Turn,
    Slide,
    Match,
    Miss,
    Win,
    Flash0,
    Flash1,
    Flash2,
    Flash3,
    Wait,
    Back,
    Show,
    Hint
};
struct BaseRound {
    uint32_t seed = 0, moves = 0;
    uint64_t elapsed = 0;
    int level = 0, mode = 0, cursor = 0;
    bool won = false;
    template <class C> void core(C& c) {
        c(seed);
        c(moves);
        c(elapsed);
        c(level);
        c(mode);
        c(cursor);
        c(won);
    }
    void count() {
        if (moves < maxMoves) ++moves;
    }
    Event win() {
        won = true;
        return Event::Win;
    }
    Event tick(int) { return Event::None; }
    void init(int m, int l, uint32_t s) {
        level = l;
        mode = m;
        seed = s ? s : 1;
    }
    bool soundState(int m, int l) const {
        return seed && mode == m && level == l && moves <= maxMoves && elapsed <= maxTime &&
               (!won || moves);
    }
};
// Stable across the macOS and Linux standard libraries, including restored rounds.
struct Random {
    uint32_t state;
    explicit Random(uint32_t s) : state(s ? s : 1) {}
    int next(int n) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return int((uint64_t(state) * uint32_t(n)) >> 32);
    }
    template <class T> void shuffle(T& a, int n) {
        for (int i = n - 1; i > 0; --i)
            std::swap(a[i], a[next(i + 1)]);
    }
};
struct Grid {
    int w = 0, h = 0;
    array<char, 80> data{};
    int size() const { return w * h; }
    int next(int pos, int dir) const {
        int x = pos % w + (dir == 1) - (dir == 3), y = pos / w + (dir == 2) - (dir == 0);
        return x < 0 || y < 0 || x >= w || y >= h ? -1 : y * w + x;
    }
    explicit Grid(std::string_view s) {
        w = int(s.find('\n'));
        int n = 0;
        for (char c : s)
            if (c != '\n') data.at(n++) = c;
        if (w < 1 || w > 10 || n % w) throw std::runtime_error("Bad map");
        h = n / w;
    }
};
} // namespace pocket
