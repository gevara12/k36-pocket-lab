#ifdef NDEBUG
#error Compile the test executable with assertions enabled
#endif
#include "saves.hpp"
#include <iostream>
#include <cassert>

using namespace pocket;
int main(int argc, char** argv) {
    assert(argc == 2);
    const fs::path output = argv[1];
    assert(fs::create_directories(output));
    std::mt19937 rng(76);
    assert(duration(0) == "0:00" && duration(65000) == "1:05" && duration(3600000) == "1:00:00");
    int deals = 0;
    for (int mode = 0; mode < 4; mode++) {
        for (int deal = 0; deal < 1000; ++deal) {
            Round g;
            g.deal(rng, mode);
            assert(!g.won(mode) && g.valid(mode) && !g.started());
            assert(g.advance(mode, 100000) == Change::None && g.elapsed == 0);
            assert(g.play(mode, -1) == Change::None && g.play(mode, sizeOf(mode)) == Change::None);
            ++deals;
            if constexpr (memory) {
                int j = 1;
                while (g.board[0] / 2 == g.board[j] / 2)
                    ++j;
                assert(g.play(mode, 0) == Change::Flip);
                assert(g.play(mode, 0) == Change::None && g.moves == 0);
                g.advance(mode, 500);
                assert(g.play(mode, j) == Change::Flip && g.moves == 1);
                assert(g.advance(mode, 719) == Change::None && g.remaining == 1);
                assert(g.play(mode, j + 1) == Change::None && g.remaining == 1);
                assert(g.advance(mode, 1) == Change::Miss && g.first < 0 && g.second < 0 &&
                       g.elapsed == 1220);
                for (int i = 0; i < sizeOf(mode); ++i) {
                    if (g.found(i)) continue;
                    int other = i + 1;
                    while (g.board[i] / 2 != g.board[other] / 2)
                        ++other;
                    assert(g.play(mode, i) == Change::Flip);
                    assert(g.play(mode, other) == Change::Flip);
                    assert(g.valid(mode));
                    auto ch = g.advance(mode, 720);
                    assert(ch == (g.won(mode) ? Change::Win : Change::Match));
                    assert(g.found(i) && g.found(other) && g.play(mode, i) == Change::None);
                }
                assert(g.moves == sizeOf(mode) / 2 + 1u && g.won(mode));
                uint64_t time = g.elapsed;
                assert(g.advance(mode, 100000) == Change::None && g.elapsed == time);
            } else {
                Board start = g.board;
                int gap = hole(start);
                int degree = 0;
                for (int pos = 0; pos < 16; pos++) {
                    Round copy = g;
                    auto ch = copy.play(mode, pos);
                    if (adjacent(pos, gap)) {
                        ++degree;
                        assert(hole(copy.board) == pos && copy.moves == 1 && copy.valid(mode));
                        if (ch != Change::Win) {
                            assert(copy.play(mode, gap) == Change::Slide && copy.board == start);
                            assert(copy.moves == 2);
                        }
                    } else
                        assert(ch == Change::None && copy.board == start && copy.moves == 0);
                }
                assert(degree >= 2 && degree <= 4);
                assert(mode != 0 || distance(start) == 4);
                assert(mode != 1 || distance(start) >= 10);
                assert(mode != 2 || distance(start) >= 20);
                g.board = goal();
                std::swap(g.board[14], g.board[15]);
                assert(g.play(mode, 15) == Change::Win && g.moves == 1 && g.won(mode));
                assert(g.play(mode, 14) == Change::None);
            }
            Slot finished{g};
            finished.finish();
            assert(finished.valid(mode) && finished.record());
            finished.round.deal(rng, mode);
            assert(finished.wins == 1 && finished.valid(mode));
        }
    }
    assert(!adjacent(3, 4) && !adjacent(0, 5) && !adjacent(15, 16));
    Board broken = goal();
    std::swap(broken[7], broken[8]);
    assert(!solvable(broken));
    broken[7] = broken[8];
    assert(!solvable(broken));
    Library lib(output);
    assert(fs::is_empty(output));
    for (int p = 0; p < 3; ++p)
        for (int m = 0; m < 4; ++m) {
            auto& slot = lib.games[p][m];
            assert(!slot.exists());
            slot.data.round.deal(rng, m);
            if (memory) {
                slot.data.round.play(m, 2);
                if (p == 2) {
                    slot.data.round.play(m, 3);
                    slot.data.round.advance(m, 419);
                }
            } else {
                int gap = hole(slot.data.round.board);
                slot.data.round.play(m, gap < 4 ? gap + 4 : gap - 4);
            }
            slot.dirty = true;
        }
    lib.options.data.volume = 2;
    lib.options.data.player = 2;
    lib.options.data.moveTile = true;
    lib.options.data.last[1] = 2;
    lib.options.dirty = true;
    assert(lib.flush());
    Library restored(output);
    assert(restored.options.data.player == 2 && restored.options.data.moveTile &&
           restored.options.data.last[1] == 2);
    for (int p = 0; p < 3; ++p)
        for (int m = 0; m < 4; ++m) {
            auto& slot = restored.games[p][m];
            auto& other = lib.games[p][m];
            assert(slot.exists() && slot.serial == 1 && !slot.damaged);
            auto original = encode(other.data, other.id, 1);
            assert(original == encode(slot.data, slot.id, 1));
            Slot data;
            uint64_t seq = 0;
            assert(!decode(original, slot.id ^ 1, data, seq));
            for (size_t n = 0; n < original.size(); ++n) {
                Bytes b = original;
                b[n] ^= 64;
                assert(!decode(b, slot.id, data, seq));
                b.resize(n);
                assert(!decode(b, slot.id, data, seq));
            }
            auto invalid = slot.data;
            invalid.round.board[1] = invalid.round.board[0];
            assert(!decode(encode(invalid, slot.id, 9), slot.id, data, seq));
            if (memory) {
                invalid = slot.data;
                invalid.round.first = 36;
                assert(!decode(encode(invalid, slot.id, 9), slot.id, data, seq));
                if (p == 2) assert(slot.data.round.remaining == 301);
            }
        }
    auto& primary = restored.games[0][0];
    primary.data.round.advance(0, 100);
    primary.dirty = true;
    assert(primary.save() && primary.current == 1 && primary.serial == 2);
    commit(primary.file(1), {0, 1, 2});
    Library fallback(output);
    auto& old = fallback.games[0][0];
    assert(old.exists() && old.damaged && old.serial == 1 && old.data.round.elapsed == 0);
    old.dirty = true;
    assert(old.save() && !old.damaged && old.serial == 2);
    assert(Library(output).games[0][0].serial == 2);
    std::ofstream(output / "not-a-directory") << "error";
    Library bad(output / "not-a-directory");
    bad.options.dirty = true;
    assert(!bad.flush() && bad.options.dirty);
    std::cout << "PASS " << app << " " << deals
              << " deals, legal moves, clocks, wins, 12 slots, corruption and fallback\n";
}
