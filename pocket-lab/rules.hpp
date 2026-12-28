#pragma once
#include "common.hpp"
#if GAME_ID == 2
#include "circuit.hpp"
#include "apartment.hpp"
#else
#include "lab.hpp"
#include "forecast.hpp"
#endif

namespace pocket {
struct Stage {
    Round round{};
    uint32_t wins = 0, bestMoves = 0;
    uint64_t bestTime = 0;
    bool ongoing() const { return round.seed && !round.won; }
    bool finish() {
        const bool record =
            !wins || round.moves < bestMoves || (round.moves == bestMoves && round.elapsed < bestTime);
        if (record) {
            bestMoves = round.moves;
            bestTime = round.elapsed;
        }
        wins = std::min(wins + 1, maxMoves);
        return record;
    }
    template <class C> void archive(C &c) {
        c(wins);
        c(bestMoves);
        c(bestTime);
        round.core(c);
        if (round.seed)
            round.detail(c);
    }
    bool valid(int mode, int level) const {
        if (wins > maxMoves || bestMoves > maxMoves || bestTime > maxTime)
            return false;
        if (!round.seed)
            return !wins && !bestMoves && !bestTime && !round.moves && !round.won && !round.elapsed;
        if (!round.soundState(mode, level) || !round.valid())
            return false;
        if (!wins)
            return !bestMoves && !bestTime && !round.won;
        return bestMoves && (!round.won || bestMoves < round.moves ||
                             (bestMoves == round.moves && bestTime <= round.elapsed));
    }
};
struct Slot {
    int last = 0;
    array<Stage, stages> games{};
    int completed() const {
        int n = 0;
        for (auto &a : games)
            n += bool(a.wins);
        return n;
    }
    template <class C> void archive(C &c) {
        c(last);
        for (auto &a : games)
            a.archive(c);
    }
    bool valid(int mode) const {
        if (last < 0 || last >= stages)
            return false;
        for (int i = 0; i < stages; ++i)
            if (!games[i].valid(mode, i))
                return false;
        return true;
    }
};
struct Preferences {
    int player = 0, volume = 3;
    array<int, 3> last{};
    bool directAudio = false;
    template <class C> void archive(C &c) {
        c(player);
        c(volume);
        c(last);
        c(directAudio);
    }
    bool valid(int) const {
        return player >= 0 && player < 3 && volume >= 0 && volume <= 5 &&
               std::all_of(last.begin(), last.end(), [](int n) { return n >= 0 && n < 4; });
    }
};
} // namespace pocket
