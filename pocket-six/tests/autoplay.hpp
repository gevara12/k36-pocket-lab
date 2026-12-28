#pragma once
#include "inputs.hpp"
#include "rules.hpp"
namespace pocket {
inline void demand(bool ok, const string& s) {
    if (!ok) throw std::runtime_error(s);
}
template <class Send, class Wait> void clearStage(Round& r, Send send, Wait wait) {
    int budget = 1000;
    auto settle = [&]() {
        while (!r.won && budget-- > 0) {
#if GAME_ID == 0
            if (r.phase == Round::Listen) return;
#elif GAME_ID == 1 || GAME_ID == 4
            if (!r.remaining) return;
#else
            return;
#endif
            wait(100);
        }
        demand(budget > 0, "Stalled clock");
    };
    auto tile = [&](int dest, int cols) {
        int n = 32;
        while (!r.won && r.cursor != dest && --n)
            send((r.cursor % cols == dest % cols) ? Down : Right);
        demand(n > 0, "Unreachable square");
    };
    (void)tile;
    (void)settle;
#if GAME_ID == 0
    for (int n = 0; n < 100 && !r.won; ++n) {
        settle();
        if (!r.won) send(array<Key, 4>{X, A, B, Y}[r.needed()]);
    }
#elif GAME_ID == 1 || GAME_ID == 4
    for (int n = 0; n < 80 && !r.won; n++) {
        settle();
        if (r.won) break;
        if (r.phase == Round::Study) {
            send(A);
            continue;
        }
        int answer = changes ? __builtin_ctz(r.shelf().mask & ~r.marked) : r.hunt().answer;
        tile(answer, r.cols());
        send(A);
    }
#elif GAME_ID == 3
    for (char c : std::string_view(test::pushes[r.mode * 10 + r.level]))
        send(c == 'U' ? Up : c == 'R' ? Right : c == 'L' ? Left : Down);
#else
    for (int index : test::turns[r.mode * 10 + r.level]) {
        tile(index, r.layout().w);
        send(A);
    }
#endif
    demand(r.won, "No victory at " + to_string(r.mode * 10 + r.level + 1));
}
} // namespace pocket
