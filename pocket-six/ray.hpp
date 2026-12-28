#pragma once
#include "common.hpp"
#include "levels/mirror.hpp"

namespace pocket {
struct Cavern : Grid {
    array<int, 80> bit{};
    int source = 0, dir = 0, total = 0, mirrors = 0;
    explicit Cavern(const char* map) : Grid(map) {
        bit.fill(-1);
        for (int i = 0; i < size(); ++i) {
            char c = data[i];
            if (c == 'x') ++total;
            if (c == '/' || c == '\\') bit[i] = mirrors++;
            size_t at = std::string_view("^>v<").find(c);
            if (at != string::npos) {
                dir = int(at);
                source = i;
            }
        }
    }
};
inline const Cavern& cavern(int i) {
    static const auto rooms = [] {
        std::vector<Cavern> v;
        for (auto line : mazes)
            v.emplace_back(line);
        return v;
    }();
    return rooms.at(i);
}
struct Beam {
    int lit = 0, length = 0;
    bool loop = false;
    array<uint8_t, 80> rays{};
    array<int, 321> path{};
};
struct Round : BaseRound {
    uint32_t flipped = 0;
    int history = 0;
    array<uint8_t, 512> trail{};
    const Cavern& layout() const { return cavern(mode * 10 + level); }
    bool forward(int at) const {
        auto& b = layout();
        return (b.data[at] == '/') != bool(flipped & (1u << b.bit[at]));
    }
    Beam trace() const {
        auto& b = layout();
        Beam a;
        int at = b.source, d = b.dir;
        array<uint8_t, 80> entered{};
        a.path[a.length++] = at;
        while (true) {
            a.rays[at] |= 1 << d;
            at = b.next(at, d);
            if (at < 0 || b.data[at] == '#' || at == b.source) break;
            if (entered[at] & (1 << d)) {
                a.loop = true;
                break;
            }
            a.path.at(a.length++) = at;
            if (b.data[at] == 'x' && !entered[at]) ++a.lit;
            entered[at] |= 1 << d;
            a.rays[at] |= 1 << (d ^ 2);
            if (b.bit[at] >= 0) d ^= forward(at) ? 1 : 3;
        }
        return a;
    }
    void jump(int d) {
        int n = layout().size();
        for (int i = 0; i < n; ++i) {
            cursor = wrap(cursor + d, n);
            if (layout().bit[cursor] >= 0) break;
        }
    }
    void deal(int m, int l, uint32_t s) {
        *this = {};
        init(m, l, s);
        const auto b = trace();
        cursor = -1;
        for (int i = 0; i < b.length; i++)
            if (layout().bit[b.path[i]] >= 0) {
                cursor = b.path[i];
                break;
            }
        if (cursor < 0) jump(1);
    }
    template <class C> void detail(C& c) {
        c(flipped);
        c(history);
        if (history < 0 || history > int(trail.size())) throw std::out_of_range("Mirror history length");
        for (int i = 0; i < history; i++)
            c(trail[i]);
    }
    bool valid() const {
        auto& b = layout();
        if (cursor < 0 || cursor >= b.size() || history < 0 || history > int(trail.size()) ||
            history > int(moves) || (flipped >> b.mirrors) || won != (trace().lit == b.total))
            return false;
        uint32_t mask = flipped;
        for (int i = 0; i < history; ++i) {
            if (trail[i] >= b.size() || b.bit[trail[i]] < 0) return false;
            mask ^= 1u << b.bit[trail[i]];
        }
        return (history < int(moves) || mask == 0);
    }
    Event key(Key k) {
        if (won) return Event::None;
        auto& b = layout();
        if (arrow(k)) {
            cursor = step(cursor, k, b.w, b.h);
            return Event::Move;
        }
        if (k == Y || k == L1 || k == R1) {
            jump(k == L1 ? -1 : 1);
            return Event::Move;
        }
        if (k == X) {
            if (!history) return Event::Blocked;
            cursor = trail[--history];
            flipped ^= 1u << b.bit[cursor];
            --moves;
            return Event::Back;
        }
        if (k != A) return Event::None;
        if (b.bit[cursor] < 0 || moves == maxMoves) return Event::Blocked;
        if (history == int(trail.size())) {
            std::move(trail.begin() + 256, trail.end(), trail.begin());
            history = 256;
        }
        trail[history++] = cursor;
        flipped ^= 1u << b.bit[cursor];
        count();
        return trace().lit == b.total ? win() : Event::Turn;
    }
};
} // namespace pocket
