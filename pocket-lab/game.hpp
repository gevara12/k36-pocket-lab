#pragma once
#include "saves.hpp"
#include "sound.hpp"

#include "../shared/profiles.hpp"
namespace pocket {
enum class Page { Players, Modes, Levels, Play, Pause, Rules, Meter, Confirm, Victory, SaveError, Project };
constexpr int menuVolume = 4, menuQuit = 5;
struct Game {
    ProfileBook profiles;
    NameEditor editor;
    std::string profileName(int i) const { return profiles.name(i); }

    Library library;
    Preferences &prefs;
    Sound sound;
    std::mt19937 rng;
    bool running = true, demo = false, suspended = false, yes = false, failed = false, redraw = true;
    Page page = Page::Players, errorReturn = Page::Players, previous = Page::Players,
         confirmFrom = Page::Modes;
    int player = 0, mode = 0, level = 0, menu = 0, helpPage = 0, meterPage = 0;
    uint64_t now = 0, wonAt = 0, saveAt = 0, firstChange = 0, scene = 0;
    int64_t noticeUntil = -1, lastAt = -2000;
    Event fx = Event::None;
    int oldCell = 0, focus = 0;
    string notice;
    bool newBest = false, practice = false;
    Round experiment;
    int prediction = 0;
    bool revealed = false;
#if GAME_ID == 2
    Studio studio;
    Journal<Portfolio> &projects() { return library.design.at(player); }
    void projectKey(Key k) {
        auto &file = projects();
        if (file.damaged && !file.exists()) {
            if (k == B || k == Start) {
                show(Page::Modes);
                return;
            }
            if (k != Y)
                return;
            file.data = Portfolio{};
            file.dirty = true;
            if (!flush())
                return;
        }
        auto result = studio.press(file.data, k);
        if (result == Event::Back) {
            flush();
            show(Page::Modes);
            cue(Cue::Back);
            return;
        }
        if (result != Event::None) {
            if (result == Event::Turn || result == Event::Pick || result == Event::Win) {
                file.dirty = true;
                if (!saveAt)
                    firstChange = now;
                saveAt = std::min(now + 700, firstChange + 3000);
                if (result == Event::Win)
                    flush();
            }
            cue(result == Event::Win    ? Cue::Win
                : result == Event::Miss ? Cue::Miss
                : result == Event::Turn ? Cue::Turn
                                        : Cue::Move);
        }
    }
#endif
    Game(const fs::path &folder, uint32_t seed, bool test = false)
        : profiles(folder, test), library(folder, test), prefs(library.options.data), rng(seed), demo(test) {
        player = prefs.player;
        mode = prefs.last[player];
    }
    Journal<Slot> &entry() { return library.games.at(player).at(mode); }
    Slot &slot() { return entry().data; }
    Stage &stage() { return slot().games.at(level); }
    Round &round() {
        if (practice)
            return experiment;
        return stage().round;
    }
    int64_t age() const { return int64_t(scene) - lastAt; }
    void cue(Cue c) { sound.play(c, prefs.volume); }
    void message(const string &s, int duration = 1800) {
        notice = s;
        noticeUntil = now + duration;
        redraw = true;
    }
    void show(Page next) {
        page = next;
        redraw = true;
        noticeUntil = -1;
        if (next == Page::Pause)
            menu = 0;
        if (next == Page::Players)
            mode = prefs.last[player];
    }
    void changed() {
        entry().dirty = true;
        if (!saveAt)
            firstChange = now;
        saveAt = std::min(now + 850, firstChange + 3500);
        redraw = true;
    }
    bool flush() {
        saveAt = 0;
        if (!demo)
            failed = !library.flush();
        if (failed) {
            saveAt = now + 6000;
            firstChange = now;
        }
        redraw = true;
        return !failed;
    }

    bool checkpoint() {
        if (!practice && page == Page::Play && round().seed)
            entry().dirty = true;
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
        if (suspended == value)
            return;
        suspended = value;
        if (value) {
            checkpoint();
            if (page == Page::Play)
                show(Page::Pause);
        }
        redraw = true;
    }
    void resetFx() {
        fx = Event::None;
        oldCell = focus = round().cursor;
        scene = 0;
        lastAt = -2000;
        newBest = false;
    }
    void confirm() {
        if (page == Page::Play)
            checkpoint();
        confirmFrom = page;
        yes = false;
        show(Page::Confirm);
        cue(Cue::Click);
    }
    void start(bool fresh = false) {
        if (!practice && !fresh && entry().damaged && !entry().exists()) {
            confirm();
            return;
        }
        const bool fallback = !practice && entry().damaged && !fresh;
        if (practice) {
#if GAME_ID == 2
            experiment.experiment(experiment.mode);
#else
            experiment.experiment(mode, experiment.level);
#endif
        } else {
            if (fresh || !stage().ongoing())
                round().deal(mode, level, rng());
            slot().last = level;
            changed();
        }
        if (prefs.player != player || prefs.last[player] != mode || !library.options.exists()) {
            prefs.player = player;
            prefs.last[player] = mode;
            library.options.dirty = true;
            if (!saveAt)
                saveAt = now + 850;
        }
        resetFx();
        show(Page::Play);
        if (fallback)
            message(tr("Из резервной копии"), 2600);
        cue(Cue::Click);
    }
    void finish() {
        newBest = stage().finish();
        if (campaign && level < stages - 1 && !slot().games[level + 1].wins)
            slot().last = level + 1;
        changed();
        wonAt = now;
        show(Page::Victory);
        cue(Cue::Win);
        flush();
    }
    void event(Event e, int before) {
        if (e == Event::None)
            return;
        fx = e;
        lastAt = scene;
        oldCell = before;
        focus = round().cursor;
        redraw = true;
        if (e == Event::Win) {
            finish();
            return;
        }
        if (!practice && e != Event::Move && e != Event::Blocked && e != Event::Wait && e != Event::Show)
            changed();
        switch (e) {
        case Event::Flash0:
        case Event::Flash1:
        case Event::Flash2:
        case Event::Flash3:
            cue(Cue(int(Cue::Gold) + (int(e) - int(Event::Flash0))));
            break;
        case Event::Move:
            cue(Cue::Move);
            break;
        case Event::Pick:
        case Event::Match:
            cue(Cue::Match);
            break;
        case Event::Miss:
            cue(Cue::Miss);
            break;
        case Event::Turn:
            cue(Cue::Turn);
            break;
        case Event::Slide:
            cue(Cue::Slide);
            break;
        case Event::Back:
        case Event::Blocked:
            cue(Cue::Back);
            break;
        case Event::Hint:
            cue(Cue::Click);
            break;
        default:
            break;
        }
    }
    void advance(uint64_t ms) {
        if (suspended)
            return;
        now += ms;
        if (page == Page::Play || page == Page::Victory)
            scene += ms;
        if (page == Page::Play) {
            Round &g = round();
            auto before = g.elapsed;
            g.elapsed = std::min(maxTime, before + std::min(ms, maxTime));
            if (before / 1000 != g.elapsed / 1000)
                redraw = true;
            if (!practice && before / 30000 != g.elapsed / 30000)
                changed();
            int cell = g.cursor;
            auto e = g.tick(int(std::min<uint64_t>(ms, 2000)));
            event(e, cell);
        }
        if (saveAt && now >= saveAt)
            flush();
    }
    void help() {
        previous = page;
        helpPage = 0;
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
                if (!prefs.volume)
                    prefs.volume = 2;
            } else if (k == Left || k == Right)
                prefs.volume = std::clamp(prefs.volume + delta(k), 0, 5);
            else if (k == A)
                prefs.volume = (prefs.volume + 1) % 6;
            else
                return;
            library.options.dirty = true;
            saveAt = now + 850;
            if (!sound.ready())
                sound.open(prefs.directAudio);
            cue(Cue::Test);
            return;
        }

        if (k != A)
            return;
        if (menu == 1) {
            confirm();
            return;
        }
        if (menu == menuQuit) {
            quit();
            return;
        }
        if (menu == 0)
            show(Page::Play);
        if (menu == 2 || menu == 3) {
            checkpoint();
            const bool levels = campaign && !practice;
            practice = false;
            show(menu == 3 ? Page::Players : levels ? Page::Levels : Page::Modes);
        }
        cue(Cue::Click);
    }
    void playing(Key k) {
        if (k == Start) {
            pause();
            return;
        }
        if (k == Select) {
            help();
            return;
        }
        if (k == X) {
            checkpoint();
            meterPage = prediction = 0;
            revealed = false;
            show(Page::Meter);
            cue(Cue::Click);
            return;
        }
        if (practice && k == B) {
            practice = false;
            show(Page::Modes);
            cue(Cue::Back);
            return;
        }

        if (k == B) {
            pause();
            return;
        }
#if GAME_ID == 13
        if (k == R1) {
            sound.listen(lesson::waveform(round(), 44100), prefs.volume);
            if (!sound.ready())
                message(tr("Аудио недоступно"));
            else if (!prefs.volume)
                message(tr("Звук выключен в меню паузы"));
        }
#endif
        int from = round().cursor;
        auto e = round().key(k);
        event(e, from);
    }
    void choose(int pos) {
        if (page != Page::Play)
            return;
#if GAME_ID == 2
        if (pos < 0 || pos >= wires)
            return;
#else
        if (pos < 0 || size_t(pos) >= lesson::report(round()).knobs.size())
            return;
#endif
        round().cursor = pos;
        press(A);
    }
    void press(Key k) {
        if (!running || suspended || k == NoKey)
            return;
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
                mode = prefs.last[player];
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
            } else if (k == A || k == Start) {
                level = slot().last;
                if (campaign) {
                    show(Page::Levels);
                    cue(Cue::Click);
                } else
                    start();
            } else if (k == B) {
                show(Page::Players);
                cue(Cue::Back);
            } else if (k == Select)
                help();
            else if (k == X) {
                practice = true;
                experiment.mode = mode % 3;
                experiment.level = 0;
                start();
            }
#if GAME_ID == 2
            else if (k == Y) {
                prefs.player = player;
                library.options.dirty = true;
                studio = {};
                studio.level = projects().data.last;
                show(Page::Project);
                cue(Cue::Click);
                flush();
            }
#endif
            break;
        case Page::Levels:
            if (arrow(k)) {
                level = step(level, k, 5, 2);
                cue(Cue::Move);
            } else if (k == A || k == Start)
                start();
            else if (k == B) {
                show(Page::Modes);
                cue(Cue::Back);
            } else if (k == Select)
                help();
            else if (k == Y && stage().ongoing())
                confirm();
            break;
        case Page::Play:
            playing(k);
            break;
        case Page::Pause:
            menuKey(k);
            break;
        case Page::Confirm:
            if (k == B || k == Start || (k == A && !yes)) {
                show(confirmFrom);
                if (confirmFrom == Page::Pause)
                    menu = 1;
                cue(Cue::Back);
            } else if (arrow(k)) {
                yes = !yes;
                cue(Cue::Move);
            } else if (k == A)
                start(true);
            break;
        case Page::Rules:
            if (k == Left || k == Right) {
                helpPage = wrap(helpPage + delta(k), 3);
                cue(Cue::Move);
            } else if (k == B || k == Select || k == A || k == Start) {
                int selected = menu;
                show(previous);
                if (page == Page::Pause)
                    menu = selected;
                cue(Cue::Back);
            }
            break;
        case Page::Project:
#if GAME_ID == 2
            projectKey(k);
#endif
            break;
        case Page::Meter:
#if GAME_ID != 2
            if (meterPage == 2 && !revealed && (k == Up || k == Down || k == A)) {
                if (k == A) {
                    revealed = true;
                    cue(prediction == forecast(mode).answer ? Cue::Match : Cue::Miss);
                } else {
                    prediction = wrap(prediction + delta(k), 3);
                    cue(Cue::Move);
                }
                break;
            }
#endif
            if (k == Left || k == Right) {
#if GAME_ID == 2
                meterPage = wrap(meterPage + delta(k), round().board().bulbs >= 2 ? 3 : 2);
#else
                meterPage = wrap(meterPage + delta(k), 3);
#endif
                cue(Cue::Move);
            } else if (k == X || k == B || k == A || k == Start) {
                show(Page::Play);
                cue(Cue::Back);
            } else if (k == Select)
                help();
            break;
        case Page::Victory:
            if (k == B) {
                show(campaign ? Page::Levels : Page::Modes);
                cue(Cue::Back);
            } else if (k == Select)
                help();
            else if ((k == A || k == Y) && now - wonAt > 430) {
                if (k == A && campaign) {
                    if (level + 1 < stages) {
                        ++level;
                        start();
                    } else {
                        show(Page::Modes);
                        cue(Cue::Click);
                    }
                } else
                    start(true);
            }
            break;
        case Page::SaveError:
            if (k == A)
                quit();
            if (k == B)
                show(errorReturn);
            if (k == Y)
                running = false;
            break;
        }
    }
};
} // namespace pocket
