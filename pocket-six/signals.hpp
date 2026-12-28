#pragma once
#include "common.hpp"

namespace pocket {
struct Round : BaseRound {
    enum Phase { Ready, Flash, Gap, Listen, Again, Good, Done };
    int phase = Ready, remaining = 700, length = 0, index = 0, mistakes = 0, repeats = 0;
    array<uint8_t, 8> seq{};
    int from() const { return mode == 0 ? 2 : 3; }
    int target() const { return array<int, 4>{4, 6, 8, 7}[mode]; }
    int speed() const { return array<int, 4>{500, 402, 290, 420}[mode]; }
    int needed() const { return seq[mode == 3 ? length - 1 - index : index]; }
    static int pad(Key k) {
        switch (k) {
        case X:
        case Up:
            return 0;
        case A:
        case Right:
            return 1;
        case B:
        case Down:
            return 2;
        case Y:
        case Left:
            return 3;
        default:
            return -1;
        }
    }
    void deal(int m, int l, uint32_t s) {
        *this = {};
        init(m, l, s);
        length = from();
        Random r(seed);
        for (int i = 0; i < target(); ++i) {
            int v = r.next(4);
            if (i && v == seq[i - 1] && (m == 0 || i == 1 || v == seq[i - 2])) v = (v + 1 + r.next(3)) % 4;
            seq[i] = v;
        }
    }
    template <class C> void detail(C& c) {
        c(phase);
        c(remaining);
        c(length);
        c(index);
        c(mistakes);
        c(repeats);
        c(seq);
    }
    bool valid() const {
        if (length < from() || length > target() || index < 0 || index >= length || cursor < 0 ||
            cursor > 3 || phase < Ready || phase > Done || remaining < 0 || remaining > 1500 ||
            mistakes < 0 || repeats < 0 || mistakes > int(moves) || repeats > int(moves))
            return false;
        if (won != (phase == Done) || (won && length != target()) ||
            ((phase == Listen || phase == Done) != (remaining == 0)))
            return false;
        Round base;
        base.deal(mode, level, seed);
        return base.seq == seq;
    }
    void restart() {
        index = 0;
        phase = Ready;
        remaining = 650;
    }
    static Event tone(int i) { return Event(int(Event::Flash0) + i); }
    Event tick(int dt) {
        if (!remaining || won) return Event::None;
        if ((remaining -= dt) > 0) return Event::None;
        remaining = 0;
        if (phase == Good) {
            ++length;
            restart();
            return Event::Wait;
        }
        if (phase == Again) {
            restart();
            return Event::Wait;
        }
        if (phase == Flash) {
            phase = Gap;
            remaining = mode == 0 ? 235 : 158;
            return Event::Wait;
        }
        if (phase == Gap && ++index >= length) {
            index = 0;
            phase = Listen;
            return Event::Show;
        }
        phase = Flash;
        remaining = speed();
        cursor = seq[index];
        return tone(cursor);
    }
    Event key(Key k) {
        if (phase != Listen || won) return Event::None;
        if (k == L1 || k == R1) {
            count();
            repeats = std::min(int(maxMoves), repeats + 1);
            restart();
            return Event::Back;
        }
        int v = pad(k);
        if (v < 0) return Event::None;
        count();
        cursor = v;
        if (v != needed()) {
            mistakes = std::min(int(maxMoves), mistakes + 1);
            phase = Again;
            remaining = 1180;
            return Event::Miss;
        }
        if (index + 1 < length) {
            ++index;
            return tone(v);
        }
        if (length == target()) {
            phase = Done;
            return win();
        }
        phase = Good;
        remaining = 900;
        return Event::Match;
    }
};
} // namespace pocket
