#include "saves.hpp"
#include "autoplay.hpp"
#include <cassert>
#include <set>
namespace pocket {
static void check(const fs::path& path) {
    Library saved(path);
    saved.options.data.player = 2;
    saved.options.dirty = true;
    for (int m = 0; m < 4; m++) {
        auto& slot = saved.games[1][m];
        for (int l = 0; l < stages; l++) {
            for (int n = 0; n < (campaign ? 1 : 160); n++) {
                auto& data = slot.data.games[l];
                auto& r = data.round;
                r.deal(m, l, 7919u * n + 7);
                demand(r.valid() && !r.won, "Invalid start");
                auto key = [&](Key k) {
                    r.key(k);
                    demand(r.valid(), "Invalid key " + to_string(k));
                };
                auto tick = [&](int dt) {
                    r.tick(dt);
                    demand(r.valid(), "Invalid tick");
                };
#if GAME_ID == 0
                for (int t = 0; t < 70 && r.phase != Round::Listen; t++)
                    tick(100);
                key(L1);
                for (int t = 0; t < 70 && r.phase != Round::Listen; t++)
                    tick(100);
                key(array<Key, 4>{X, A, B, Y}[(r.needed() + 1) % 4]);
                demand(r.mistakes == 1 && r.repeats == 1, "Wrong signal");
#elif GAME_ID == 1
                key(A);
                tick(700);
                key(X);
                key(X);
                auto a = r.shelf();
                demand(__builtin_popcount(a.mask) == r.target(), "Incorrect number of changes");
                demand(int(std::set<int>(a.now.begin(), a.now.begin() + r.size()).size()) == r.size(),
                       "Duplicate object");
                while (a.mask & (1u << r.cursor))
                    key(Right);
                key(A);
                demand(r.mistakes == 1 && r.reviews == 1, "Bad wrong answer");
#elif GAME_ID == 4
                auto hunt = r.hunt();
                demand(hunt.ordinary != hunt.other, "Ambiguous odd one");
                if (hunt.answer == 0) key(Right);
                key(A);
                demand(r.mistakes == 1, "Bad odd answer");
#elif GAME_ID == 3
                if (!m && !l) {
                    key(Right);
                    key(X);
                    demand(!r.moves && !r.pushes, "Undo crate");
                }
                key(A);
                key(A);
#elif GAME_ID == 5
                if (m > 0) {
                    key(A);
                    key(X);
                    demand(!r.moves && !r.flipped, "Undo mirror");
                }
#endif
                clearStage(r, key, tick);
                data.finish();
                demand(slot.data.valid(m), "Bad win");
            }
        }
        slot.dirty = true;
    }
    demand(saved.flush(), "Writing library");
    for (int m = 0; m < 4; m++) {
        auto& slot = saved.games[1][m];
        slot.dirty = true;
        demand(slot.save(), "Backup");
        auto buffer = encode(slot.data, 4 + m, slot.serial);
        Slot copy;
        uint64_t v;
        demand(decode(buffer, 4 + m, copy, v) && v == slot.serial, "Load valid");
        demand(!decode(buffer, 8 + m, copy, v), "Wrong profile");
        buffer.back() ^= 1;
        demand(!decode(buffer, 4 + m, copy, v), "Bad checksum");
        buffer.resize(15);
        commit(slot.file(slot.current), buffer);
    }
    Library again(path);
    demand(again.options.data.player == 2, "Preferences");
    for (int m = 0; m < 4; m++) {
        auto& item = again.games[1][m];
        demand(item.exists() && item.damaged && item.data.completed() == stages, "Fallback");
        demand(!again.games[2][m].exists() && !again.games[0][m].exists(), "Mixed profile");
    }
    std::cout << "PASS " << app << " all difficulties, complete playthroughs, profiles and recovery\n";
}
} // namespace pocket
int main(int argc, char** argv) {
    if (argc != 2) return 1;
    pocket::check(argv[1]);
}
