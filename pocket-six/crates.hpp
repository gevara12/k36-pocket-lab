#pragma once
#include "common.hpp"
#include "levels/warehouse.hpp"

namespace pocket {
struct Store : Grid {
    array<uint8_t, 80> home{}, dead{}, boxes{};
    int start = 0, total = 0;
    explicit Store(const char* layout) : Grid(layout) {
        for (int i = 0; i < size(); ++i) {
            char c = data[i];
            home[i] = (c == '.' || c == '*' || c == '+');
            boxes[i] = (c == '$' || c == '*');
            if (c == '@' || c == '+') start = i;
            total += home[i];
            dead[i] = !home[i] && c != '#';
        }
        // Reverse every possible push while ignoring other boxes. A tile
        // this flood cannot reach is a certain dead square for a crate.
        bool again = true;
        while (again) {
            again = false;
            for (int i = 0; i < size(); ++i) {
                if (!dead[i]) continue;
                for (int d = 0; d < 4; d++) {
                    int dest = next(i, d);
                    if (floor(dest) && !dead[dest] && floor(next(i, d ^ 2))) {
                        dead[i] = false;
                        again = true;
                        break;
                    }
                }
            }
        }
    }
    bool floor(int i) const { return i >= 0 && i < size() && data[i] != '#'; }
};
inline const Store& warehouse(int i) {
    static const auto rooms = [] {
        std::vector<Store> v;
        for (auto line : warehouses)
            v.emplace_back(line);
        return v;
    }();
    return rooms.at(i);
}
struct Round : BaseRound {
    static constexpr int limit = 2048;
    array<uint8_t, 80> boxes{};
    array<uint8_t, limit> trail{};
    int history = 0, pushes = 0;
    bool warnings = false;
    const Store& layout() const { return warehouse(mode * 10 + level); }
    int score() const {
        int n = 0;
        for (int i = 0; i < layout().size(); ++i)
            n += boxes[i] && layout().home[i];
        return n;
    }
    bool trapped() const {
        auto& b = layout();
        for (int i = 0; i < b.size(); ++i)
            if (boxes[i] && b.dead[i]) return true;
        return false;
    }
    void deal(int m, int l, uint32_t s) {
        *this = {};
        init(m, l, s);
        boxes = layout().boxes;
        cursor = layout().start;
    }
    template <class C> void detail(C& c) {
        c(boxes);
        c(pushes);
        c(warnings);
        c(history);
        if (history < 0 || history > limit) throw std::out_of_range("Warehouse history length");
        for (int i = 0; i < history; ++i)
            c(trail[i]);
    }
    bool undo() {
        if (!history) return false;
        int code = trail[history - 1];
        if (code > 7) return false;
        int d = code & 3;
        const auto& b = layout();
        int back = b.next(cursor, d ^ 2);
        if (!b.floor(back) || boxes[back]) return false;
        if (code & 4) {
            int front = b.next(cursor, d);
            if (!b.floor(front) || !boxes[front] || pushes == 0) return false;
            boxes[front] = 0;
            boxes[cursor] = 1;
            --pushes;
        }
        cursor = back;
        --history;
        --moves;
        return true;
    }
    bool valid() const {
        auto& b = layout();
        if (!b.floor(cursor) || boxes[cursor] || history < 0 || history > limit || history > int(moves) ||
            pushes < 0 || pushes > int(moves) || won != (score() == b.total))
            return false;
        int n = 0;
        for (int i = 0; i < int(boxes.size()); ++i) {
            if (boxes[i] > 1 || (boxes[i] && !b.floor(i))) return false;
            n += boxes[i];
        }
        if (n != b.total) return false;
        Round test = *this;
        while (test.history)
            if (!test.undo()) return false;
        return test.moves || (test.boxes == b.boxes && test.cursor == b.start && !test.pushes);
    }
    Event key(Key k) {
        if (won) return Event::None;
        if (k == X) return undo() ? Event::Back : Event::Blocked;
        if (k == A) {
            warnings = !warnings;
            return Event::Hint;
        }
        if (!arrow(k)) return Event::None;
        int d = k == Up ? 0 : k == Right ? 1 : k == Down ? 2 : 3;
        auto& b = layout();
        int dest = b.next(cursor, d);
        if (!b.floor(dest) || moves == maxMoves) return Event::Blocked;
        bool push = boxes[dest];
        if (push) {
            int ahead = b.next(dest, d);
            if (!b.floor(ahead) || boxes[ahead]) return Event::Blocked;
            boxes[dest] = 0;
            boxes[ahead] = 1;
            ++pushes;
        }
        if (history == limit) {
            std::move(trail.begin() + limit / 2, trail.end(), trail.begin());
            history = limit / 2;
        }
        trail[history++] = uint8_t(d + 4 * push);
        cursor = dest;
        count();
        if (push && score() == b.total) return win();
        return push ? Event::Slide : Event::Move;
    }
};
} // namespace pocket
