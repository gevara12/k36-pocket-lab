#pragma once
#include "common.hpp"
namespace pocket {
struct Lab : BaseRound {
    array<int, 96> s{};
    bool lab = false;
};
struct Knob {
    string name, value;
};
struct Report {
    string goal, readout, hint, theory, formula, analysis;
    std::vector<Knob> knobs;
    string action = tr("Изменить");
    string controls;
};
// Use vertical steps on long scales. Short selectors keep all four arrows
// available for cursor movement, as in the other games.
inline int coarseStep(int count) {
    return count >= 45 ? 10 : count >= 20 ? 5 : 0;
}
inline Event selectScale(Lab &r, Key key, int controls, int count) {
    int stride = coarseStep(count);
    if (stride && (key == Up || key == Down)) {
        auto &value = r.s[r.cursor];
        value = std::clamp(value + (key == Up ? stride : -stride), 0, count - 1);
        return Event::Turn;
    }
    r.cursor = wrap(r.cursor + delta(key), controls);
    return Event::Move;
}
inline string scaleHelp(int count) {
    int stride = coarseStep(count);
    return stride ? tr("←→ выбор    ↑↓ по ") + to_string(stride) + tr("    A или R1 +1    L1 −1") : string{};
}
inline Event dialControl(Lab &r, Key k, int count, const int *options) {
    if (arrow(k)) {
        r.cursor = wrap(r.cursor + delta(k), count);
        return Event::Move;
    }
    if (k != A && k != L1 && k != R1)
        return Event::None;
    int i = r.cursor;
    r.s[i] = wrap(r.s[i] + delta(k), options[i]);
    return Event::Turn;
}
#ifdef POCKET_QA
inline std::vector<Key> dialSolution(const Lab &r, const int *sizes, int n, const int *goal) {
    std::vector<Key> keys;
    for (int i = 0; i < n; i++) {
        if (i)
            keys.push_back(Right);
        for (int j = 0; j < wrap(goal[i] - r.s[i], sizes[i]); j++)
            keys.push_back(A);
    }
    return keys;
}
#endif
} // namespace pocket

#if GAME_ID == 6
#include "modules/crane.hpp"
#elif GAME_ID == 7
#include "modules/clockwork.hpp"
#elif GAME_ID == 8
#include "modules/buoyancy.hpp"
#elif GAME_ID == 9
#include "modules/water.hpp"
#elif GAME_ID == 10
#include "modules/optics.hpp"
#elif GAME_ID == 11
#include "modules/homeheat.hpp"
#elif GAME_ID == 12
#include "modules/orbit.hpp"
#elif GAME_ID == 13
#include "modules/acoustics.hpp"
#elif GAME_ID == 14
#include "modules/molecules.hpp"
#elif GAME_ID == 15
#include "modules/garden.hpp"
#elif GAME_ID == 16
#include "modules/island.hpp"
#elif GAME_ID == 17
#include "modules/weather.hpp"
#elif GAME_ID == 18
#include "modules/logic.hpp"
#elif GAME_ID == 19
#include "modules/postbot.hpp"
#elif GAME_ID == 20
#include "modules/bridges.hpp"
#elif GAME_ID == 21
#include "modules/chance.hpp"
#elif GAME_ID == 22
#include "modules/blackbox.hpp"
#endif

namespace pocket {
struct Round : Lab {
    template <class C> void detail(C &c) { c(s); }
    void deal(int m, int l, uint32_t seedValue, bool freePlay = false) {
        *this = {};
        BaseRound::init(m, l, seedValue);
        lab = freePlay;
        lesson::init(*this);
    }
    void experiment(int m, int l = 0) { deal(m, l, 1, true); }
    bool valid() const { return !lab && lesson::valid(*this) && (!won || lesson::pass(*this)); }
    Event key(Key k) {
        if (won)
            return Event::None;
        if (k == Y) {
            if (lab) {
                experiment(mode, (level + 1) % 10);
                return Event::Show;
            }
            if (!lesson::pass(*this))
                return Event::Miss;
#if GAME_ID == 19
            // Record delivery distance rather than instruction editor taps.
            moves = lesson::Run(*this).steps;
#endif
            if (!moves)
                count();
            return win();
        }
        Event e = lesson::key(*this, k);
        if (e != Event::None && e != Event::Move && e != Event::Blocked && e != Event::Wait &&
            e != Event::Show)
            count();
        return e;
    }
};
} // namespace pocket
