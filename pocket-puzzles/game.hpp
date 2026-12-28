#pragma once
#include "saves.hpp"
#include "sound.hpp"

namespace pocket {
// Raw button indexes on the K36. Both the Mac and SDL hat/axis paths map here.
enum Key { B, A, X, Y, L1, R1, L2, R2, Up, Down, Left, Right, Select, Start, NoKey };
inline bool arrow(Key k) {
    return k >= Up && k <= Right;
}
inline int delta(Key k) {
    return k == Up || k == Left || k == L1 ? -1 : 1;
}
} // namespace pocket
#include "../shared/profiles.hpp"
namespace pocket {
enum class Page { Players, Modes, Play, Pause, Rules, Sample, Confirm, Victory, SaveError };
constexpr int menuVolume = 4, menuControl = memory ? -1 : 5, menuQuit = memory ? 5 : 6;

struct Motion {
    uint64_t clock = 0;
    array<int64_t, 36> turned{}, closed{};
    int64_t event = -1000, blocked = -1000;
    Change change = Change::None;
    int first = -1, second = -1, from = -1, to = -1;
    Motion() {
        turned.fill(-1000);
        closed.fill(-1000);
    }
    void start(Change c, int a = -1, int b = -1) {
        event = clock;
        change = c;
        if (c == Change::Flip) turned[a] = event;
        if (c == Change::Miss) closed[a] = closed[b] = event;
        if (memory) {
            first = a;
            second = b;
        } else {
            from = a;
            to = b;
        }
    }
    int64_t age() const { return int64_t(clock) - event; }
};
struct Game {
    ProfileBook profiles;
    NameEditor editor;
    std::string profileName(int i) const { return profiles.name(i); }

    Library library;
    Preferences& prefs;
    Sound sound;
    std::mt19937 rng;
    bool running = true, demo = false, suspended = false, yes = false, failed = false, redraw = true;
    Page page = Page::Players, errorReturn = Page::Players, previous = Page::Players,
         confirmFrom = Page::Modes;
    int player = 0, mode = defaultMode, menu = 0;
    Motion animation;
    uint64_t now = 0, wonAt = 0, saveAt = 0, firstChange = 0;
    int64_t noticeUntil = -1;
    string notice;
    bool newBest = false;
    Game(const fs::path& folder, uint32_t seed, bool test = false)
        : profiles(folder, test), library(folder, test), prefs(library.options.data), rng(seed), demo(test) {
        player = prefs.player;
        mode = prefs.last[player];
    }
    Journal<Slot>& entry() { return library.games.at(player).at(mode); }
    Slot& slot() { return entry().data; }
    Round& round() { return slot().round; }
    void cue(Cue c) { sound.play(c, prefs.volume); }
    void message(const string& s, int duration = 1800) {
        notice = s;
        noticeUntil = now + duration;
        redraw = true;
    }
    void show(Page next) {
        page = next;
        redraw = true;
        noticeUntil = -1;
        if (next == Page::Pause) menu = 0;
        if (next == Page::Players) mode = prefs.last[player];
    }
    void changed() {
        entry().dirty = true;
        if (!saveAt) firstChange = now;
        saveAt = std::min(now + 850, firstChange + 3500);
        redraw = true;
    }
    bool flush() {
        saveAt = 0;
        if (!demo) failed = !library.flush();
        if (failed) {
            saveAt = now + 6000;
            firstChange = now;
        }
        redraw = true;
        return !failed;
    }
    bool checkpoint() {
        // Pause and exit also capture a moved cursor before the first flip.
        if (page == Page::Play && (round().started() || round().cursor != 0)) entry().dirty = true;
        return flush();
    }
    void quit() {
        if (checkpoint())
            running = false;
        else if (page != Page::SaveError) {
            errorReturn = page;
            show(Page::SaveError);
        }
    }
    void suspend(bool value) {
        if (suspended == value) return;
        suspended = value;
        if (value) {
            checkpoint();
            if (page == Page::Play) show(Page::Pause);
        }
        redraw = true;
    }
    void start(bool fresh = false) {
        auto& e = entry();
        if (!fresh && e.damaged && !e.exists()) {
            yes = false;
            confirmFrom = Page::Modes;
            show(Page::Confirm);
            return;
        }
        bool fallback = e.damaged && !fresh;
        if (fresh || !e.exists() || round().won(mode)) {
            round().deal(rng, mode);
            changed();
        }
        if (prefs.player != player || prefs.last[player] != mode || !library.options.exists()) {
            prefs.player = player;
            prefs.last[player] = mode;
            library.options.dirty = true;
            if (!saveAt) saveAt = now + 850;
        }
        animation = Motion{};
        newBest = false;
        show(Page::Play);
        if (fallback) message(tr("Из резервной копии"), 2600);
        cue(Cue::Click);
    }
    void finish() {
        const auto& s = slot();
        newBest = !s.wins || round().moves < s.bestMoves ||
                  (round().moves == s.bestMoves && round().elapsed < s.bestTime);
        slot().finish();
        changed();
        wonAt = now;
        show(Page::Victory);
        cue(Cue::Win);
        flush();
    }
    void choose(int pos) {
        if (page != Page::Play) return;
        int dest = memory ? -1 : hole(round().board);
        Change c = round().play(mode, pos);
        if (c == Change::None) {
            if (!memory) {
                animation.blocked = animation.clock;
                cue(Cue::Back);
            }
            return;
        }
        animation.start(c, pos, dest);
        changed();
        if (c == Change::Win)
            finish();
        else
            cue(memory ? Cue::Turn : Cue::Slide);
    }
    void navigate(Key key) {
        auto& g = round();
        int d = delta(key);
        bool horizontal = key == Left || key == Right;
        if constexpr (memory) {
            int w = columns(mode), h = sizeOf(mode) / w;
            int x = g.cursor % w, y = g.cursor / w;
            if (horizontal)
                x = wrap(x + d, w);
            else
                y = wrap(y + d, h);
            g.cursor = y * w + x;
            cue(Cue::Move);
        } else {
            if (prefs.moveTile) d = -d;
            int gap = hole(g.board);
            int next = gap + (horizontal ? 1 : 4) * d;
            choose(next);
        }
    }
    void advance(uint64_t ms) {
        if (suspended) return;
        now += ms;
        if (page == Page::Play || page == Page::Victory) animation.clock += ms;
        if (page == Page::Play) {
            auto& g = round();
            int a = g.first, b = g.second;
            auto before = g.elapsed;
            auto change = g.advance(mode, ms);
            if (before / 1000 != g.elapsed / 1000) redraw = true;
            if (before / 30000 != g.elapsed / 30000) changed();
            if (change != Change::None) {
                animation.start(change, a, b);
                if (change == Change::Win)
                    finish();
                else {
                    changed();
                    cue(change == Change::Match ? Cue::Match : Cue::Miss);
                }
            }
        }
        if (saveAt && now >= saveAt) flush();
    }
    void help() {
        previous = page;
        checkpoint();
        show(Page::Rules);
        cue(Cue::Click);
    }
    void pause() {
        checkpoint();
        show(Page::Pause);
        cue(Cue::Back);
    }
    void menuKey(Key k) {
        if (k == B || k == Start) {
            show(Page::Play);
            cue(Cue::Click);
            return;
        }
        if (k == Up || k == Down) {
            menu = wrap(menu + delta(k), menuQuit + 1);
            cue(Cue::Move);
            return;
        }
        if (k == Select) {
            help();
            return;
        }
        if (menu == menuVolume) {
            if (k == X) {
                if (!sound.ready() || std::string(SDL_GetCurrentAudioDriver()) == "alsa") {
                    sound.open(!sound.isDirect());
                    prefs.directAudio = sound.isDirect();
                }
                if (!prefs.volume) prefs.volume = 2;
            } else if (k == Left || k == Right)
                prefs.volume = std::clamp(prefs.volume + delta(k), 0, 5);
            else if (k == A)
                prefs.volume = (prefs.volume + 1) % 6;
            else
                return;
            library.options.dirty = true;
            saveAt = now + 850;
            if (!sound.ready()) sound.open(prefs.directAudio);
            cue(Cue::Test);
            return;
        }
        if (!memory && menu == menuControl && (k == Left || k == Right || k == A)) {
            prefs.moveTile = !prefs.moveTile;
            library.options.dirty = true;
            saveAt = now + 850;
            cue(Cue::Click);
            return;
        }
        if (k != A) return;
        cue(Cue::Click);
        switch (menu) {
        case 0:
            show(Page::Play);
            break;
        case 1:
            yes = false;
            confirmFrom = Page::Pause;
            show(Page::Confirm);
            break;
        case 2:
            checkpoint();
            show(Page::Modes);
            break;
        case 3:
            checkpoint();
            show(Page::Players);
            break;
        default:
            if (menu == menuQuit) quit();
        }
    }
    void press(Key k) {
        if (!running || suspended || k == NoKey) return;
        redraw = true;
        switch (page) {
        case Page::Players:
            if (editor.open) {
                editor.key(k, profiles, player);
                cue(Cue::Click);
                return;
            }
            if (k == X) {
                editor.start(profiles.items[player]);
                cue(Cue::Click);
                return;
            }
            if (k == Y) {
                profiles.cycle();
                cue(Cue::Click);
                return;
            }
            if (arrow(k)) {
                player = wrap(player + delta(k), 3);
                cue(Cue::Move);
            } else if (k == A || k == Start) {
                mode = prefs.last[player];
                show(Page::Modes);
                cue(Cue::Click);
            } else if (k == B)
                quit();
            else if (k == Select)
                help();
            break;
        case Page::Modes:
            if (arrow(k)) {
                mode = wrap(mode + delta(k), 4);
                cue(Cue::Move);
            } else if (k == A || k == Start)
                start();
            else if (k == B) {
                show(Page::Players);
                cue(Cue::Back);
            } else if (k == Select)
                help();
            else if (k == Y && entry().exists() && !round().won(mode)) {
                yes = false;
                confirmFrom = Page::Modes;
                show(Page::Confirm);
            }
            break;
        case Page::Play:
            if (arrow(k))
                navigate(k);
            else if (k == B || k == Start)
                pause();
            else if (k == Select)
                help();
            else if (k == A) {
                if (memory)
                    choose(round().cursor);
                else {
                    checkpoint();
                    show(Page::Sample);
                    cue(Cue::Click);
                }
            }
            break;
        case Page::Pause:
            menuKey(k);
            break;
        case Page::Confirm:
            if (k == B || k == Start || (!yes && k == A)) {
                show(confirmFrom);
                if (confirmFrom == Page::Pause) menu = 1;
                cue(Cue::Back);
            } else if (arrow(k)) {
                yes = !yes;
                cue(Cue::Move);
            } else if (k == A)
                start(true);
            break;
        case Page::Sample:
        case Page::Rules:
            if (k == B || k == Select || k == A || k == Start) {
                int selected = menu;
                show(page == Page::Sample ? Page::Play : previous);
                if (page == Page::Pause) menu = selected;
                cue(Cue::Back);
            }
            break;
        case Page::Victory:
            if (k == B) {
                show(Page::Modes);
                cue(Cue::Back);
            } else if (k == Select)
                help();
            else if (k == A && now - wonAt > 450)
                start(true);
            break;
        case Page::SaveError:
            if (k == A) quit();
            if (k == B) show(errorReturn);
            if (k == Y) running = false;
            break;
        }
    }
};
} // namespace pocket
