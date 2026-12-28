#pragma once
#include "common.hpp"

namespace pocket {
// Every round can be reconstructed from the original seed. Unique objects
// and a disjoint replacement pool make every changed square unambiguous.
struct Round : BaseRound {
    enum Phase { Study, Curtain, Search, Review, Celebrate, Done };
    int turn = 0, phase = changes ? Study : Search, remaining = 0, mistakes = 0, reviews = 0;
    uint32_t marked = 0;
    static constexpr int total = changes ? 5 : 8;
    int cols() const { return changes ? array<int, 4>{3, 3, 4, 5}[mode] : 3 + mode; }
    int rows() const { return changes ? array<int, 4>{2, 3, 3, 4}[mode] : 3 + mode; }
    int size() const { return cols() * rows(); }
    int target() const { return changes ? mode + 1 : 1; }
    int hit() const { return __builtin_popcount(marked); }
    struct Shelf {
        array<int, 24> old{}, now{};
        uint32_t mask = 0;
    };
    Random random() const { return Random(seed + 0x9e3779b9u * uint32_t(turn + 1)); }
    Shelf shelf() const {
        Shelf a;
        Random r = random();
        array<int, 24> places{};
        for (int i = 0; i < 24; ++i) {
            a.old[i] = i;
            places[i] = i;
        }
        r.shuffle(a.old, 24);
        r.shuffle(places, size());
        a.now = a.old;
        int i = 0;
        if (target() >= 2 && (turn % 2 || turn == 4)) {
            std::swap(a.now[places[0]], a.now[places[1]]);
            i = 2;
        }
        for (; i < target(); i++)
            a.now[places[i]] = a.old[size() + i];
        for (int j = 0; j < size(); ++j)
            if (a.old[j] != a.now[j]) a.mask |= 1u << j;
        return a;
    }
    // Sprite pairs, then procedurally drawn details that remain readable
    // on the smallest board cells. IDs 24..47 are the cabinet objects.
    enum Motif { Pictures, Clock, Dice, Petals, Flag, Dots };
    struct Hunt {
        int answer, ordinary, other, kind;
    };
    Hunt hunt() const {
        Random r = random();
        int answer = r.next(size());
        int j = (int(seed % 8) + turn * 3) % 8;
        const bool flip = r.next(2);
        int a = 0, b = 0, k = Pictures;
        if (mode == 0) {
            // The first game contrasts silhouettes rather than shades.
            static constexpr int pairs[][2] = {{6, 9},   {18, 20}, {12, 15}, {24, 29},
                                               {26, 34}, {8, 11},  {30, 32}, {25, 40}};
            a = pairs[j][0];
            b = pairs[j][1];
        } else if (mode == 1 || j < 3) {
            static constexpr int pairs[][2] = {{6, 7},   {13, 12}, {9, 10},  {6, 8},
                                               {18, 19}, {16, 17}, {14, 12}, {10, 11}};
            a = pairs[j][0];
            b = pairs[j][1];
        } else {
            k = j - 2;
            switch (k) {
            case Clock:
                a = r.next(12);
                b = (a + (mode == 2 ? 3 : 1)) % 12;
                break;
            case Dice:
                a = mode == 2 ? 3 : 5;
                b = a + 1;
                break;
            case Petals:
                a = mode == 2 ? 5 : 6;
                b = a + 1;
                break;
            case Flag:
                a = 0;
                b = 1;
                break;
            case Dots:
                a = r.next(4);
                b = (a + 1) % 4;
                break;
            }
        }
        if (flip) std::swap(a, b);
        return {answer, a, b, k};
    }
    void deal(int m, int l, uint32_t s) {
        *this = {};
        init(m, l, s);
    }
    template <class C> void detail(C& c) {
        c(turn);
        c(phase);
        c(remaining);
        c(mistakes);
        c(reviews);
        c(marked);
    }
    bool valid() const {
        if (turn < 0 || turn >= total || cursor < 0 || cursor >= size() || phase < Study || phase > Done ||
            remaining < 0 || remaining > 1000 || mistakes < 0 || reviews < 0 || mistakes > int(moves) ||
            reviews > int(moves))
            return false;
        if ((phase == Curtain || phase == Celebrate) != (remaining != 0) || won != (phase == Done) ||
            (won && turn != total - 1))
            return false;
        if (!changes && (phase < Search || phase == Review || marked || reviews)) return false;
        if (changes && ((marked & ~shelf().mask) || ((phase == Study || phase == Curtain) && marked) ||
                        ((phase == Celebrate || phase == Done) != (hit() == target()))))
            return false;
        return true;
    }
    Event tick(int dt) {
        if (!remaining || (remaining -= dt) > 0) return Event::None;
        remaining = 0;
        if (phase == Curtain) {
            phase = Search;
            return Event::Show;
        }
        ++turn;
        marked = 0;
        cursor = 0;
        phase = changes ? Study : Search;
        return Event::Show;
    }
    Event key(Key k) {
        if (won || remaining) return Event::None;
        if (changes) {
            if (phase == Study) {
                if (k != A) return Event::None;
                phase = Curtain;
                remaining = 560;
                return Event::Turn;
            }
            if (phase == Review) {
                if (k != X && k != A && k != B) return Event::None;
                phase = Search;
                return Event::Back;
            }
            if (k == X) {
                count();
                reviews = std::min(int(maxMoves), reviews + 1);
                phase = Review;
                return Event::Hint;
            }
        }
        if (arrow(k)) {
            cursor = step(cursor, k, cols(), rows());
            return Event::Move;
        }
        if (k != A) return Event::None;
        uint32_t bit = changes ? (1u << cursor) : 0u;
        if (marked & bit) return Event::None;
        count();
        if (changes ? !(shelf().mask & bit) : cursor != hunt().answer) {
            mistakes = std::min(int(maxMoves), mistakes + 1);
            return Event::Miss;
        }
        marked |= bit;
        if (changes && hit() < target()) return Event::Pick;
        if (turn + 1 == total) {
            phase = Done;
            return win();
        }
        phase = Celebrate;
        remaining = 800;
        return Event::Match;
    }
};
} // namespace pocket
