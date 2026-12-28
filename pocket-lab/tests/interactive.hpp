#pragma once
#include <cassert>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#include <stb/stb_image_write.h>
#pragma GCC diagnostic pop

namespace pocket {
static void require(bool check, const string &message) {
    if (!check)
        throw std::runtime_error("QA: " + message + " / " + SDL_GetError());
}
static void capture(SDL_Renderer *r, const fs::path &target) {
    int w, h;
    require(!SDL_GetRendererOutputSize(r, &w, &h), "renderer size");
    std::vector<Uint8> pixels(size_t(w) * h * 4);
    require(!SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_RGBA32, pixels.data(), 4 * w), "read pixels");
    require(stbi_write_png(target.string().c_str(), w, h, 4, pixels.data(), 4 * w), "write screenshot");
}
static void enter(Game &g) {
    g.press(A);
    g.press(A);
    if (campaign)
        g.press(A);
    require(g.page == Page::Play, "enter play");
}
static void persistence(const fs::path &root) {
    auto saves = root / "progress";
    Game g(saves, 44);
    g.press(Down);
    enter(g);
    auto &r = g.round();
    g.press(A);
    g.advance(342);
    auto snapshot = encode(g.slot(), g.entry().id, 1);
    g.press(Start);
    g.advance(100000);
    require(g.page == Page::Pause && r.elapsed == 342, "pause clock");
    g.quit();
    Game restored(saves, 56);
    require(restored.player == 1 && restored.mode == 0, "last player");
    enter(restored);
    require(snapshot == encode(restored.slot(), restored.entry().id, 1), "resume exact state");
    restored.advance(30100);
    restored.advance(900);
    require(restored.entry().serial >= 2, "periodic checkpoint");
    restored.suspend(true);
    restored.advance(5000);
    restored.suspend(false);
    require(restored.page == Page::Pause && restored.round().elapsed == 31342, "suspend");
    restored.press(Down);
    restored.press(A);
    restored.press(B);
    require(restored.page == Page::Pause && restored.menu == 1, "cancel restart");
    restored.press(A);
    restored.press(Right);
    restored.press(A);
    require(restored.page == Page::Play && !restored.round().moves, "confirm restart");
    restored.press(Start);
    for (int i = 0; i < 3; i++)
        restored.press(Down);
    restored.press(A);
    require(restored.page == Page::Players, "player picker");
    restored.press(Down);
    enter(restored);
    require(restored.player == 2 && restored.entry().serial == 0, "separate profile");
    restored.quit();
#if GAME_ID == 2
    Game lab(root / "lab", 4);
    lab.press(Down);
    lab.press(A);
    lab.press(Down);
    lab.press(X);
    lab.press(R1);
    lab.press(A);
    lab.quit();
    Game again(root / "lab", 5);
    require(again.player == 1 && again.mode == 1 && !again.entry().exists(),
            "lab remembers player without changing puzzles");
#endif
    auto path = root / "not-directory";
    std::ofstream(path) << "read only";
    Game failure(path, 5);
    enter(failure);
    failure.press(Select);
    failure.quit();
    require(failure.page == Page::SaveError && failure.running, "failed save");
    failure.press(B);
    require(failure.page == Page::Rules, "return to rules");
    failure.press(B);
    require(failure.page == Page::Play, "rules after failed save");
    fs::remove(path);
    failure.quit();
    require(!failure.running && failure.entry().serial == 1, "retry");
}
static void transient(const fs::path &root) {
    auto dir = root / "io";
    Journal<Preferences> prefs;
    prefs.load(dir / "options", 255);
    prefs.dirty = true;
    require(prefs.save(), "first generation");
    prefs.data.volume = 5;
    prefs.dirty = true;
    require(prefs.save(), "second generation");
    fs::rename(prefs.file(1), dir / "hidden");
    fs::create_directory(prefs.file(1));
    Journal<Preferences> partial;
    partial.load(dir / "options", 255);
    require(partial.serial == 1 && partial.unreadable, "intermittent read");
    fs::remove(prefs.file(1));
    fs::rename(dir / "hidden", prefs.file(1));
    partial.dirty = true;
    require(!partial.save(), "prevent stale overwrite");
    prefs.load(dir / "options", 255);
    require(prefs.data.volume == 5 && prefs.serial == 2, "newer state intact");
}
static void padTest() {
    Game g({}, 44, true);
    int id = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 4, 17, 1);
    require(id >= 0, "attach controller");
    {
        Pad pad;
        pad.poll(g, 0);
        require(pad.joystick != nullptr, "open virtual gamepad");
        // Two edges between polls must produce exactly one action. An
        // unrelated controller should not affect the player picker.
        auto quick = [&](Key button, SDL_JoystickID which) {
            SDL_Event e{};
            e.jbutton.which = which;
            e.jbutton.button = button;
            e.type = SDL_JOYBUTTONDOWN;
            e.jbutton.state = SDL_PRESSED;
            pad.transition(g, e, 2);
            e.type = SDL_JOYBUTTONUP;
            e.jbutton.state = SDL_RELEASED;
            pad.transition(g, e, 2);
            pad.poll(g, 3);
        };
        SDL_JoystickID selected = SDL_JoystickInstanceID(pad.joystick);
        quick(Down, selected + 1);
        require(g.player == 0, "ignore other controller");
        quick(Down, selected);
        require(g.player == 1, "press and release inside one frame");
        quick(Up, selected);
        require(g.player == 0, "no duplicate presses after event queue");
        auto button = [&](Key key, bool value, uint64_t time) {
            require(!SDL_JoystickSetVirtualButton(pad.joystick, key, value), "raw button");
            SDL_JoystickUpdate();
            pad.poll(g, time);
        };
        button(Down, true, 11);
        button(Down, false, 21);
        require(g.player == 1, "button 9");
        SDL_JoystickSetVirtualAxis(pad.joystick, 0, 26000);
        SDL_JoystickUpdate();
        pad.poll(g, 38);
        require(g.player == 2, "analog axis");
        SDL_JoystickSetVirtualAxis(pad.joystick, 0, 0);
        SDL_JoystickUpdate();
        pad.poll(g, 45);
        SDL_JoystickSetVirtualHat(pad.joystick, 0, SDL_HAT_LEFT);
        SDL_JoystickUpdate();
        pad.poll(g, 56);
        require(g.player == 1, "direction hat");
        SDL_JoystickSetVirtualHat(pad.joystick, 0, 0);
        SDL_JoystickUpdate();
        pad.poll(g, 72);
        button(A, true, 89);
        button(A, false, 90);
        button(A, true, 100);
        button(A, false, 110);
        if (campaign) {
            button(A, true, 115);
            button(A, false, 120);
        }
        require(g.page == Page::Play, "start on pad");
        button(Start, true, 130);
        button(Select, true, 160);
        button(Start, false, 400);
        button(Select, false, 410);
        require(g.running && g.page == Page::Play, "short chord ignored");
        button(Start, true, 430);
        button(Start, false, 450);
        require(g.page == Page::Pause, "start release");
        button(B, true, 500);
        button(B, false, 510);
        require(g.page == Page::Play, "B resumes");
        button(Select, true, 600);
        button(Start, true, 630);
        pad.poll(g, 1179);
        require(g.running, "early exit");
        pad.poll(g, 1180);
        require(!g.running, "550 ms exit");
    }
    SDL_JoystickDetachVirtual(id);
}
static void stress() {
    std::mt19937 noise(1119);
    Game g({}, 150, true);
    for (int i = 0; i < 24000; ++i) {
        if (!g.running) {
            g.running = true;
            g.practice = false;
            g.show(Page::Players);
        }
        if (i % 120 == 0) {
            g.player = noise() % 3;
            g.mode = noise() % 4;
            g.level = noise() % stages;
            g.practice = false;
            g.start(true);
        }
        g.advance(noise() % 1100);
        const Key keys[] = {A, A, A, B, Left, Right, Up, Down, Up, Down, Start, Select, Y, X, L1, R1};
        g.press(keys[noise() % std::size(keys)]);
        require(g.prefs.valid(0) && g.player >= 0 && g.player < 3 && g.mode >= 0 && g.mode < 4 &&
                    g.level >= 0 && g.level < stages,
                "navigation");
        if ((i % 85) == 0)
            for (int p = 0; p < 3; p++)
                for (int m = 0; m < 4; m++) {
                    const auto &e = g.library.games[p][m];
                    require(!e.exists() || e.data.valid(m), "valid game after random input " + to_string(i));
                }
    }
    require(keyFrom(SDL_SCANCODE_KP_ENTER) == A && keyFrom(SDL_SCANCODE_RETURN) == A &&
                keyFrom(SDL_SCANCODE_ESCAPE) == B && keyFrom(SDL_SCANCODE_SPACE) == Start &&
                keyFrom(SDL_SCANCODE_TAB) == Select && keyFrom(SDL_SCANCODE_Q) == L1 &&
                keyFrom(SDL_SCANCODE_LEFT) == Left,
            "keyboard mapping");
}
#if GAME_ID == 2
template <class Draw> void testProjects(Game &g, Draw draw, const fs::path &root) {
    using S = Studio;
    {
        const auto &j = flat::jobs[1];
        auto d = flat::example(1);
        auto b = flat::calculate(j, d);
        d.limit[flat::lines] = 1;
        d.limit[1] = 0;
        flat::Supply partial(j, d, b, 0);
        require(partial.active(0) && !partial.active(1) && partial.feeder == 90,
                "only powered branches count");
        d.limit[flat::lines] = 0;
        require(!flat::Supply(j, d, b, 0).powered, "disabled feeder");
        require(flat::amps(1151) == pick("5.004 A", "5,004 А", "5.004 A") &&
                flat::amps(1150) == pick("5 A", "5 А", "5 A"), "limit rounding");
    }
    g.show(Page::Modes);
    g.press(Y);
    auto &a = g.studio;
    auto &book = g.projects().data;
    require(g.page == Page::Project && a.page == S::Jobs, "apartment picker");
    draw("projects");
    g.press(Select);
    for (int i = 0; i < 4; i++) {
        draw("studio-guide-" + to_string(i));
        g.press(Right);
    }
    g.press(B);
    for (int i = 0; i < flat::projects; ++i) {
        bool full = i == 11;
        a.level = i;
        g.press(A);
        require(a.page == S::Plan, "plan");
        g.press(Y);
        require(a.page == S::Review, "reject unplugged devices");
        draw("studio-hint", full);
        g.press(A);
        require(a.page == S::Room && a.editing, "focus faulty item");
        g.press(B);
        g.press(B);
        auto &d = book.plans[i];
        const auto layout = flat::example(i);
        const auto &j = a.job();
        for (int room = 0; room < 6; room++) {
            if (!j.count[room])
                continue;
            for (int col = 0; col < 3 && a.room % 3 != room % 3; col++)
                g.press(Right);
            if (a.room / 3 != room / 3)
                g.press(Down);
            if (a.room != room) {
                for (int col = 0; col < 3 && a.room % 3 != room % 3; col++)
                    g.press(Right);
            }
            require(a.room == room, "navigate to room " + to_string(i) + " " + to_string(room));
            g.press(A);
            g.press(A);
            for (int k = 0; k < j.count[room]; k++) {
                int z = 3 * room + k;
                require(a.index() == z, "room cursor");
                for (int n = 0; n < layout.wiring[z]; n++)
                    g.press(Right);
                if (k + 1 < j.count[room])
                    g.press(Down);
            }
            draw("edit-" + to_string(room), full && room == 3);
            g.press(B);
            g.press(B);
        }
        require(d.wiring == layout.wiring, "all assignments");
        draw("floor", full);
        g.press(R1);
        draw("floor-medium", full);
        g.press(R1);
        draw("floor-close", full);
        g.press(L1);
        g.press(L1);
        g.press(X);
        require(a.page == S::Shield, "shield");
        g.press(Y);
        require(a.page == S::Review, "reject zero limit");
        draw("underload", full);
        g.press(B);
        for (int row = 0; row <= j.size(); ++row) {
            require(a.row == row, "switchboard cursor");
            int k = a.bus();
            for (int n = 0; n < layout.limit[k]; n++)
                g.press(A);
            if (row != j.size())
                g.press(Down);
        }
        require(d.limit == layout.limit, "current limits");
        for (int t = 0; t < j.scenarios; ++t) {
            draw("shield-" + to_string(t), full);
            g.press(R1);
        }
        if (full) {
            auto b = flat::calculate(j, d);
            require(b[flat::lines].peak() == 7438 && b[flat::lines].when() == 1, "independent peak");
            auto fault = d;
            fault.wiring[0] = fault.wiring[3];
            require(!flat::audit(i, fault).ok(), "lack of redundancy");
            fault = d;
            fault.limit[flat::lines]++;
            require(!flat::audit(i, fault).ok(), "oversized limit");
            fault = d;
            fault.wiring[10] = fault.wiring[4];
            require(!flat::audit(i, fault).ok(), "crossed group");
        }
        g.press(X);
        draw("panel", full);
        g.press(A);
        require(a.trip == a.bus(), "isolation");
        draw("isolation", full);
        g.press(Right);
        g.press(Right);
        draw("circuit-zoom", full);
        g.press(B);
        require(a.trip == -1 && d.wiring == layout.wiring, "release isolation");
        g.press(B);
        g.press(A);
        g.press(Up);
        g.press(Left);
        draw("room", full);
        if (full) {
            for (int z = 0; z < 6; z++) {
                a.room = z;
                for (int t = 0; t < 4; t++) {
                    draw("circuit-" + to_string(z) + "-" + to_string(t), z == 5 && t == 3);
                    g.press(R1);
                }
            }
        }
        g.press(B);
        g.press(Y);
        require(a.page == S::Complete && d.done && book.valid(0),
                "apartment passed " + to_string(i) + " " + flat::audit(i, d).title);
        draw("delivered", full);
        g.press(B);
        require(a.page == S::Jobs, "project roll");
    }
    auto before = encode(book, 128, 100);
    Portfolio decoded;
    uint64_t serial = 0;
    require(decode(before, 128, decoded, serial) && encode(decoded, 128, serial) == before,
            "apartment saves");
    g.press(X);
    g.press(A);
    g.press(A);
    g.press(R1);
    g.press(A);
    g.press(R1);
    g.press(A);
    draw("apartment-lab");
    require(a.freePlay() && book.plans[12].adjust[0] == 1 && book.plans[12].shift[0] == 1, "free edit");
    g.press(Start);
    g.press(Down);
    g.press(A);
    g.press(Y);
    require(a.page == S::Plan && book.plans[12].adjust[0] == 0, "reset free play");
    g.press(B);
    g.press(B);
    require(g.page == Page::Modes, "leave project");
    Game another(root / "studio", 12);
    another.press(A);
    another.press(Y);
    another.press(A);
    another.press(A);
    another.press(A);
    another.press(A);
    another.quit();
    Game back(root / "studio", 25);
    require(back.projects().data.plans[0].wiring[0] == 1, "saved after real quit");
    back.press(Down);
    require(!back.projects().data.plans[0].wiring[0], "independent project profile");
    std::mt19937 rng(105);
    for (int i = 0; i < 18000; i++) {
        if (i % 100 == 0) {
            g.show(Page::Modes);
            g.press(Y);
            a.level = rng() % 12;
            g.press(i % 300 ? A : X);
        }
        if (g.page == Page::Modes) {
            g.press(Y);
        }
        g.press(array<Key, 13>{A, B, A, X, Y, Left, Right, Up, Down, Start, Select, L1, R1}[rng() % 13]);
        if (i % 70 == 0) {
            require(book.valid(0), "studio fuzz");
            draw("more", false);
        }
    }
    std::cerr << "PASS 12 apartments, free model, zoom, routing, power, breaker test, 18000 inputs\n";
}
#endif
#include "../../shared/profile_checks.inc"
static void exercise(Game &g, View &view, const fs::path &root) {
    require(g.sound.ready(), "sound");
    fs::create_directories(root);
    int overflow = 0;
    const bool captureFrames = std::getenv("QA_SKIP_SHOTS") == nullptr;
    auto draw = [&](const string &name, bool captureFile = true) {
        view.render(g);
        if (view.v.overflow)
            std::cerr << " at screen " << name << "\n";
        overflow += view.v.overflow;
        view.v.overflow = 0;
        if (captureFile && captureFrames)
            capture(view.v.renderer, root / (name + ".png"));
        SDL_RenderPresent(view.v.renderer);
    };
    draw("players");
    checkProfiles(g, root, draw);
    g.press(Select);
    draw("rules");
    g.press(Right);
    draw("guide");
    {
        g.press(Right);
        draw("formulae");
    }
    g.press(B);
    draw("players", false);
    require(view.click(g, 91, 212) && g.page == Page::Modes, "mouse selects player");
    draw("modes");
#if GAME_ID == 2
    g.press(X);
    require(g.practice, "lab");
    for (int j = 0; j < 3; ++j) {
        draw("lab-" + to_string(j));
        g.press(X);
        draw("instruments-" + to_string(j));
        g.press(Right);
        draw("algebra-" + to_string(j));
        g.press(Right);
        draw("compare-" + to_string(j));
        g.press(B);
        g.press(A);
        g.press(A);
        draw("lamp-out-" + to_string(j));
        g.press(X);
        g.press(Left);
        draw("compare-out-" + to_string(j));
        g.press(B);
        g.press(Y);
    }
    g.press(B);
    require(!g.practice && g.page == Page::Modes && !g.entry().exists(), "isolated lab");
    draw("modes", false);
#endif
    require(view.click(g, 133, 144), "mouse selects mode");
    if (campaign) {
        require(g.page == Page::Levels, "levels");
        draw("levels");
        require(view.click(g, 82, 188), "mouse selects level");
    }
    require(g.page == Page::Play, "first level");
    draw("first");
    g.press(Start);
    draw("pause");
    g.press(Down);
    g.press(A);
    draw("confirm");
    g.press(B);
    g.menu = menuVolume;
    g.press(Right);
    require(g.prefs.volume == 4, "sound");
    draw("volume");
    g.press(B);
    const bool small = std::getenv("QA_SMALL") != nullptr;
    for (int m = 0; m < 4; m++) {
        g.practice = false;
        g.mode = m;
        g.level = 0;
        g.show(Page::Modes);
        string id = to_string(m);
        g.press(Select);
        g.press(Right);
        draw("guide-" + id, !small);
        g.press(B);
#if GAME_ID != 2
        g.press(X);
        require(g.practice && g.round().lab, "free play");
        for (int i = 0; i < 10; i++) {
            require(g.round().level == i, "next example");
            g.advance(1111);
            draw("lab-" + id, !i && !small);
            if (i == 6) {
                draw("lab-" + id + "-advanced", !small);
                g.press(X);
                g.press(Right);
                draw("lab-" + id + "-explanation", !small);
                g.press(B);
            }
            g.press(A);
            g.press(Down);
            g.press(L1);
            g.press(Y);
        }
        g.press(B);
        require(!g.practice && g.page == Page::Modes, "return to chapters");
#endif
        g.press(A);
        require(g.page == Page::Levels, "pick chapter");
        for (int level = 0; level < 10; level++) {
            g.level = level;
            string key = id + "-" + to_string(level);
            draw("list-" + key, false);
            g.press(A);
            g.advance(1155);
            require(g.page == Page::Play && g.round().valid(), "initial state " + key);
            auto &r = g.round();
            draw("task-" + key, !small && (level == 0 || level == 6 || level == 9));
            g.press(Y);
            require(g.page == Page::Play && g.fx == Event::Miss, "challenge begins unsolved " + key);
            draw("assist-" + key, false);
            g.press(X);
            require(g.page == Page::Meter, "meter");
            draw("analysis-" + key, !small && level == 6);
            g.press(Right);
            draw("math-" + key, !small && level == 6);
#if GAME_ID != 2
            g.press(Right);
            draw("quiz-" + key, false);
            g.press(Down);
            g.press(A);
            require(g.revealed, "predict");
            draw("forecast-" + id, !small && level == 0);
#endif
            g.press(B);
            require(g.page == Page::Play, "back to board");
#if GAME_ID == 2
            for (int c = 0; c < wires; ++c) {
                if (r.dial[r.cursor] != r.board().goal[r.cursor] && r.active(r.cursor)) {
                    for (int j = 0; j < 4 && r.dial[r.cursor] != r.board().goal[r.cursor]; j++)
                        g.press(A);
                }
                g.press(R1);
            }
            require(r.matches(r.measure()), "match circuit " + key);
#else
            auto path = lesson::solution(r);
            require(!path.empty() && path.size() < 500, "solution bounds " + key);
            for (Key button : path) {
                g.press(button);
                g.advance(19);
                require(g.page == Page::Play && r.valid(), "key sequence " + key);
            }
            require(lesson::pass(r), "solved through keys " + key);
#endif
            g.advance(540);
            draw("ready-" + key, !small && level == 6);
#if GAME_ID == 13
            auto sample = lesson::waveform(r, 44100);
            auto loud = *std::max_element(sample.begin(), sample.end());
            require(loud < 12000, "bounded measurement level");
            if (m == 2 && level == 1)
                require(loud == 0, "cancellation with opposite phase");
            else
                require(loud > 100, "audible experiment");
            g.press(R1);
#endif
#if GAME_ID == 19
            auto z = lesson::Run(r);
            // Independent minimum over (position, collected letters) including
            // revisits. The witness must attain it with the course constraints.
            array<unsigned, 48> letter{};
            unsigned mask = 1;
            for (int k = 0; k < 48; k++)
                if (lesson::tile(r, k) == '+') {
                    letter[k] = mask;
                    mask <<= 1;
                }
            require(mask <= 256, "board letters");
            std::vector<int> distance(48 * mask, -1), open{z.frames[0].cell};
            distance[open[0]] = 0;
            for (size_t i = 0; i < open.size(); ++i) {
                int node = open[i], cell = node % 48;
                for (int d = 0; d < 4; d++) {
                    int next = lesson::next(cell, d);
                    if (lesson::tile(r, next) == '#')
                        continue;
                    int state = int(((node / 48) | letter[next]) * 48 + next);
                    if (distance[state] < 0) {
                        distance[state] = distance[node] + 1;
                        open.push_back(state);
                    }
                }
            }
            require(z.steps == distance[(mask - 1) * 48 + z.post] && lesson::star(m, level, z.steps),
                    "attainable minimum");
            if (m == 3 && level >= 6)
                require(z.usedMemory && z.memory >= 1 && z.memory <= 4, "variable used");
            if (m == 3 && level == 9)
                require(z.memory == 3 && z.decremented, "variable persisted across calls");
            g.press(R1);
            require(lesson::frame(r, z) == 0, "trace begins");
            g.advance(100);
            draw("motion-start", !small && m == 3 && level == 6);
            g.advance(1260);
            draw("motion-mid", !small && m == 3 && level == 6);
            g.advance(100000);
            require(lesson::frame(r, z) == z.n && z.pos() == z.post, "trace ends at mailbox");
            draw("motion-end", !small && m == 3 && level == 6);
            g.press(R1);
#endif
            g.press(X);
            g.press(Right);
            draw("worked-" + key, false);
            g.press(B);
            g.press(Y);
            require(g.page == Page::Victory && g.slot().valid(m), "completed " + key);
            draw("won-" + key, !small && level == 6);
            g.advance(560);
            g.press(B);
            require(g.page == Page::Levels, "return from victory");
        }
        require(g.slot().completed() == 10, "progress");
#if GAME_ID == 19
        for (int j = 0; j < 10; j++)
            require(lesson::star(m, j, g.slot().games[j].bestMoves), "saved star");
        draw("distance-" + to_string(m), !small);
#endif
        auto bytes = encode(g.slot(), m, 88);
        Slot slot;
        uint64_t sequence = 0;
        require(decode(bytes, m, slot, sequence) && sequence == 88 && encode(slot, m, 88) == bytes,
                "journal roundtrip");
        bytes[bytes.size() - 1] ^= 1;
        require(!decode(bytes, m, slot, sequence), "bad checksum");
    }
#if GAME_ID == 2
    testProjects(g, draw, root);
#endif
#if GAME_ID == 6 || GAME_ID == 8 || GAME_ID == 9
    for (int mode = 0; mode < 4; mode++)
        for (int level = 0; level < 10; level++) {
            Round r;
            r.deal(mode, level, 4);
            for (int i = 0; i < lesson::controlCount(r); i++) {
                int count = lesson::choices(r, i);
                r.cursor = i;
                if (coarseStep(count)) {
                    r.s[i] = 0;
                    r.key(Up);
                    require(r.s[i] == coarseStep(count) && r.cursor == i, "increment large scale");
                    r.key(Down);
                    r.key(Down);
                    require(r.s[i] == 0 && r.cursor == i, "scale lower stop");
                    r.s[i] = count - 1;
                    r.key(Up);
                    require(r.s[i] == count - 1, "scale upper stop");
                }
            }
        }
#endif
#if GAME_ID == 7
    for (int mode = 0; mode < 4; mode++)
        for (int level = 0; level < 10; level++) {
            Round r;
            r.experiment(mode, level);
            for (int i = 0; i < 64; i++) {
                r.key(i % 3 == 0 ? Right : A);
                auto tr = lesson::setup(r);
                require(std::abs(tr.speed() * tr.outputTorque() - tr.rpm) < 1.e-9,
                        "ideal gear power conserved");
            }
        }
#endif
#if GAME_ID == 8
    for (int l = 6; l < 10; l++)
        for (int value = 0; value < 256; value++) {
            Round r;
            r.experiment(0, l);
            for (int p = 0; p < 4; p++)
                r.s[p] = (value >> (2 * p)) & 3;
            auto hull = lesson::vessel(r);
            lesson::Trim t(r);
            double a = t.supported(hull.mass, -1), b = t.supported(hull.mass, 1);
            require(a >= 0 && b >= 0 && std::abs(a + b - hull.mass) < 1.e-8, "buoyancy loads");
            require(std::abs(4 * (a - b) - t.moment()) < 1.e-8, "raft moments");
        }
#endif
#if GAME_ID == 11
    // With two equal rooms the doorway only redistributes energy. A closed
    // door gives the independent single-room solution on each side.
    for (int i = 5; i < 10; ++i)
        for (int left = 0; left <= 12; ++left)
            for (int right = 0; right <= 12; ++right) {
                Round r;
                r.experiment(3, i);
                r.s[0] = left;
                r.s[1] = right;
                r.s[2] = 0;
                const auto shut = lesson::forecast(r);
                r.s[2] = 1;
                const auto opened = lesson::forecast(r);
                const auto weather = lesson::winters[i];
                for (int t = 1; t <= lesson::ticks(r); ++t) {
                    require(std::abs((shut.t[t] + shut.right[t]) - (opened.t[t] + opened.right[t])) < 1.e-8,
                            "heat redistribution");
                    for (int k = 0; k < 2; ++k) {
                        const auto &temps = k ? shut.right : shut.t;
                        double air = t <= weather.hoursPerShift ? weather.day : weather.night;
                        double equilibrium = air + .5 * r.s[k] / shut.loss;
                        require(std::abs(temps[t] - (equilibrium + (temps[t - 1] - equilibrium) *
                                                                       std::exp(-shut.loss))) < 1.e-8,
                                "independent heater");
                    }
                }
            }
#endif
#if GAME_ID == 12
    for (int m = 0; m < 4; m++)
        for (int l = 0; l < 10; l++) {
            Round r;
            r.deal(m, l, 42);
            for (int i = 0; i < lesson::options[m][0]; i++)
                for (int j = 0; j < lesson::options[m][1]; j++) {
                    r.s[0] = i;
                    r.s[1] = j;
                    lesson::Flight f(r);
                    auto p = f.path.position(0.);
                    require(std::abs(p.x - f.r1) < 1.e-6 && std::abs(p.y) < 1.e-6, "initial orbit position");
                    require(std::abs(f.path.position(f.path.period).norm() - f.r1) < 1.e-5,
                            "closed Kepler orbit");
                    if (f.path.unsafe())
                        require(std::abs(f.path.position(f.path.impact).norm() - lesson::radius) < .001,
                                "surface collision");
                    if (m >= 2)
                        require(std::abs(f.path.position(f.arrival).norm() - f.turn) < 1.e-5,
                                "turning radius");
                }
        }
#endif
#if GAME_ID == 18
    // Verify that eight visible test steps actually distinguish every wrong
    // state transition. In particular, two alternating states can hide a bug.
    for (int level = 0; level < 10; ++level) {
        Round r;
        r.deal(3, level, 1);
        for (int lo = 0; lo < 10; ++lo)
            for (int hi = 0; hi < 10; ++hi) {
                r.s[0] = lo;
                r.s[1] = hi;
                bool complete = true;
                for (int q = 0; q < 4; ++q)
                    for (int a = 0; a < 2; ++a) {
                        int next =
                            lesson::trigger(lo, q & 1, a, q & 1) + 2 * lesson::trigger(hi, q >> 1, a, q & 1);
                        if (next != lesson::wantedState(level, q, a))
                            complete = false;
                    }
                require(complete == lesson::pass(r), "incomplete state machine test");
            }
    }
#endif
#if GAME_ID == 20
    for (int m = 0; m < 4; m++)
        for (int l = 0; l < 10; l++) {
            Round r;
            r.deal(m, l, 1);
            auto &f = lesson::frameFor(r);
            for (int k = 1; k < f.n; k++) {
                auto &q = f.force[k];
                require(std::abs(q[f.count]) < 1e-8 && std::abs(q[f.count + 1] + q[f.count + 2] - 1) < 1e-8,
                        "sum of reactions");
                require(std::abs(f.n * q[f.count + 2] - k) < 1e-8, "balance of moments");
                for (int node = 0; node <= f.n * 2; node++) {
                    double fx = 0, fy = node == k     ? -1.
                                        : node == 0   ? q[f.count + 1]
                                        : node == f.n ? q[f.count + 2]
                                                      : 0.;
                    for (int b = 0; b < f.count; b++) {
                        auto edge = f.bars[b];
                        if (edge.a != node && edge.b != node)
                            continue;
                        auto p0 = f.points[node], p1 = f.points[edge.a + edge.b - node];
                        fx += q[b] * (p1.x - p0.x) / edge.span;
                        fy += q[b] * (p1.y - p0.y) / edge.span;
                    }
                    require(std::hypot(fx, fy) < 1.e-8, "joint equilibrium");
                }
            }
        }
#endif
    transient(root);
    persistence(root);
    padTest();
    stress();
    require(!overflow, "overflow " + to_string(overflow));
    std::cerr << "PASS " << app
              << " playthroughs 40/40, virtual controller, mouse, saves, rollback, 24000 random inputs, no "
                 "text overflow\n";
}
} // namespace pocket
