#pragma once
#include <cassert>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#include <stb/stb_image_write.h>
#pragma GCC diagnostic pop

namespace pocket {
static void require(bool check, const string& message) {
    if (!check) throw std::runtime_error("QA: " + message + " / " + SDL_GetError());
}
static void capture(SDL_Renderer* r, const fs::path& target) {
    int w, h;
    require(!SDL_GetRendererOutputSize(r, &w, &h), "renderer size");
    std::vector<Uint8> pixels(size_t(w) * h * 4);
    require(!SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_RGBA32, pixels.data(), 4 * w),
            "read pixels");
    require(stbi_write_png(target.string().c_str(), w, h, 4, pixels.data(), 4 * w), "write screenshot");
}
// Record the input positions of the chosen shuffle to replay a complete
// solution on the controller, including the full 256-slide classic puzzle.
static std::vector<int> solution(std::mt19937 rng, int mode, const Board& targetBoard) {
    for (int attempt = 0; attempt < 64; attempt++) {
        Board b = goal();
        int gap = 15, prev = -1;
        std::vector<int> trace;
        for (int i = 0; i < shuffleSteps[mode]; i++) {
            std::vector<int> candidates;
            for (int j : {gap - 4, gap + 4, gap - 1, gap + 1})
                if (j != prev && adjacent(gap, j)) candidates.push_back(j);
            int pos = candidates[randomIndex(rng, candidates.size())];
            trace.push_back(gap);
            std::swap(b[gap], b[pos]);
            prev = gap;
            gap = pos;
        }
        if (b == goal()) {
            trace.push_back(15);
            std::swap(b[11], b[15]);
        }
        if (b == targetBoard) {
            std::reverse(trace.begin(), trace.end());
            return trace;
        }
    }
    throw std::runtime_error("QA: shuffle diverged");
}
static Key pointing(int from, int to, bool inverse) {
    int d = inverse ? from - to : to - from;
    return d == -1 ? Left : d == 1 ? Right : d == -4 ? Up : Down;
}
static void visit(Game& g, int index) {
    int w = columns(g.mode);
    for (int n = 0; n < 16 && g.round().cursor != index; ++n) {
        if (g.round().cursor % w != index % w)
            g.press(Right);
        else
            g.press(Down);
    }
    require(g.round().cursor == index, "card cursor");
    g.press(A);
}
static void finishRound(Game& g, int mode, std::mt19937 before) {
    if (memory) {
        Round& r = g.round();
        for (int i = 0; i < sizeOf(mode); ++i) {
            if (r.found(i)) continue;
            int other = i + 1;
            while (r.board[i] / 2 != r.board.at(other) / 2)
                ++other;
            visit(g, i);
            g.advance(316);
            visit(g, other);
            g.advance(compareMs);
        }
    } else {
        auto moves = solution(before, mode, g.round().board);
        for (auto pos : moves) {
            if (g.page == Page::Victory) break;
            int from = hole(g.round().board);
            g.press(pointing(from, pos, g.prefs.moveTile));
            require(hole(g.round().board) == pos, "D-pad slide");
            g.advance(223);
        }
    }
    require(g.page == Page::Victory && g.slot().wins && g.slot().valid(mode), "playthrough");
}
static void persistence(const fs::path& root) {
    fs::path saves = root / "progress";
    Game g(saves, 44);
    g.press(Down);
    g.press(A);
    g.press(A);
    auto& r = g.round();
    if (memory) {
        g.press(A);
        g.press(Right);
        g.press(A);
    } else
        g.press(hole(r.board) < 4 ? Down : Up);
    g.advance(342);
    auto snapshot = encode(g.slot(), g.entry().id, 1);
    g.press(Start);
    g.advance(100000);
    require(g.page == Page::Pause && r.elapsed == 342, "pause freezes clock");
    g.quit();
    Game restored(saves, 56);
    require(restored.player == 1 && restored.mode == defaultMode, "last player and mode");
    restored.press(A);
    restored.press(A);
    require(snapshot == encode(restored.slot(), restored.entry().id, 1), "resume exact state");
    restored.advance(30100);
    restored.advance(900); // allow the coalesced write to run
    require(restored.entry().serial >= 2, "periodic checkpoint");
    restored.suspend(true);
    restored.advance(5000);
    restored.suspend(false);
    require(restored.page == Page::Pause && restored.round().elapsed == 31342, "suspend clock");
    restored.press(Down);
    restored.press(A);
    restored.press(B);
    require(restored.page == Page::Pause && restored.round().moves == 1, "cancel restart");
    restored.press(A);
    restored.press(Right);
    restored.press(A);
    require(restored.page == Page::Play && !restored.round().started(), "confirm restart");
    restored.press(Start);
    restored.press(Down);
    restored.press(Down);
    restored.press(Down);
    restored.press(A);
    require(restored.page == Page::Players, "switch players");
    restored.press(Down);
    restored.press(A);
    restored.press(A);
    require(restored.player == 2 && restored.entry().serial == 0, "independent player");
    restored.quit();
    // Inject a genuine unwritable path without needing elevated test permissions.
    auto path = root / "not-directory";
    std::ofstream(path) << "read only";
    Game failure(path, 5);
    failure.press(A);
    failure.press(A);
    failure.press(Select);
    failure.quit();
    require(failure.page == Page::SaveError && failure.running, "error on manual exit");
    failure.press(B);
    require(failure.page == Page::Rules, "return to rules");
    failure.press(B);
    require(failure.page == Page::Play, "rules still close after failed save");
    fs::remove(path);
    failure.quit();
    require(!failure.running && failure.entry().serial == 1, "successful retry");
}
static void transient(const fs::path& root) {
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
    int id = SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER, 4, 16, 1);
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
        require(g.page == Page::Play, "two presses of A");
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
    std::mt19937 noise(1098);
    Game g({}, 82, true);
    for (int i = 0; i < 24000; ++i) {
        if (!g.running) {
            g.running = true;
            g.show(Page::Players);
        }
        if (i % 120 == 0) {
            g.player = randomIndex(noise, 3);
            g.mode = randomIndex(noise, 4);
            g.start(true);
        }
        g.advance(randomIndex(noise, 1200));
        const Key keys[] = {A, A, B, Left, Right, Up, Down, Up, Down, Start, Select, Y};
        g.press(keys[randomIndex(noise, int(std::size(keys)))]);
        require(g.prefs.valid() && g.player >= 0 && g.player < 3 && g.mode >= 0 && g.mode < 4,
                "navigation stress");
        for (int p = 0; p < 3; ++p)
            for (int m = 0; m < 4; ++m) {
                const auto& e = g.library.games[p][m];
                require(!e.exists() || e.data.valid(m), "valid game after random event");
            }
    }
    // Prove that all keys still work with either keyboard layout selected.
    require(keyFrom(SDL_SCANCODE_KP_ENTER) == A && keyFrom(SDL_SCANCODE_RETURN) == A &&
                keyFrom(SDL_SCANCODE_ESCAPE) == B && keyFrom(SDL_SCANCODE_SPACE) == Start &&
                keyFrom(SDL_SCANCODE_TAB) == Select && keyFrom(SDL_SCANCODE_LEFT) == Left,
            "keyboard mapping");
}
#include "../../shared/profile_checks.inc"
static void exercise(Game& g, View& view, const fs::path& root) {
    require(g.sound.ready(), "sound");
    fs::create_directories(root);
    auto shot = [&](const string& name) {
        view.render(g);
        require(!view.v.overflow, "tight type at " + name);
        view.v.overflow = 0;
        capture(view.v.renderer, root / (name + ".png"));
        SDL_RenderPresent(view.v.renderer);
    };
    shot("players");
    checkProfiles(g, root, shot);
    g.press(Select);
    shot("rules");
    g.press(B);
    view.render(g);
    require(view.click(g, 91, 212) && g.page == Page::Modes, "mouse selects player");
    shot("modes");
    int row = 115 + g.mode * 78;
    require(view.click(g, 140, row + 23) && g.page == Page::Play, "mouse selects mode");
    shot("first");
    auto cell = [&](int n) {
        Rect r = Layout(g.mode).cell(n);
        require(view.click(g, r.x + r.w / 2, r.y + r.h / 2), "tap board");
    };
    if (memory) {
        cell(0);
        g.advance(80);
        shot("turn");
        g.advance(260);
        int i = 1;
        while (g.round().board[0] / 2 == g.round().board[i] / 2)
            ++i;
        cell(i);
        g.advance(340);
        shot("miss");
        g.press(Right);
        g.press(A);
        require(g.round().moves == 1 && g.round().second == i, "third flip blocked");
        g.advance(380);
        g.advance(370);
        require(!g.round().exposed(0) && !g.round().exposed(i), "cards return");
        int last = -1;
        for (int k = 0; k < 3; ++k) {
            int a = 0, b = 0;
            while (g.round().found(a))
                a++;
            b = a + 1;
            while (g.round().board[a] / 2 != g.round().board[b] / 2)
                b++;
            visit(g, a);
            g.advance(1435);
            visit(g, b);
            g.advance(1345);
            last = b;
        }
        require(g.round().found(last), "matched pair");
        for (int k = 0; k < 12; k++)
            if (!g.round().found(k)) {
                visit(g, k);
                break;
            }
        g.advance(639);
        shot("board");
    } else {
        int gap = hole(g.round().board);
        cell(gap < 4 ? gap + 4 : gap - 4);
        g.advance(47);
        shot("slide");
        g.advance(1600);
        for (int k = 0; k < 12; ++k) {
            gap = hole(g.round().board);
            g.press(gap % 4 < 3 ? Right : gap >= 4 ? Up : Left);
            g.advance(1431);
        }
        shot("board");
        g.press(A);
        auto t = g.round().elapsed;
        g.advance(6000);
        require(g.page == Page::Sample && g.round().elapsed == t, "sample stops clock");
        shot("sample");
        g.press(B);
    }
    g.press(Start);
    shot("pause");
    g.press(Up);
    shot("quit-row");
    require(g.menu == menuQuit && g.menu != menuControl, "quit must never be a control row");
    require(view.hits.size() == size_t(menuQuit + 1 + 2 + 3), "menu rows, audio arrows, footer");
    g.press(Down);
    g.press(Down);
    g.press(A);
    shot("confirm");
    g.press(B);
    g.menu = menuVolume;
    g.press(Right);
    require(g.prefs.volume == 4, "volume");
    shot("sound");
    if (!memory) {
        g.press(Down);
        g.press(Right);
        require(g.prefs.moveTile, "direction option");
        shot("control");
    }
    g.press(B);
    for (int mode = 0; mode < 4; ++mode) {
        g.mode = mode;
        auto rng = g.rng;
        g.start(true);
        g.advance(1200);
        shot("mode-" + to_string(mode));
        finishRound(g, mode, rng);
        g.advance(737);
        shot("won-" + to_string(mode));
        auto count = g.round().moves;
        g.press(Left);
        g.press(Right);
        require(g.round().moves == count, "victory board locked");
        g.press(B);
        require(g.page == Page::Modes, "B to modes");
    }
    shot("records");
    g.show(Page::SaveError);
    shot("save-error");
    g.show(Page::Players);
    g.press(Down);
    shot("second-player");
    g.sound.close(); // The dummy SDL backend permits only one open output.
    persistence(root);
    transient(root);
    padTest();
    stress();
    std::cout << "PASS " << app
              << " playthroughs, 24000 random inputs, controller, mouse, save/reload, clock, SD I/O "
                 "retry, quit\n";
}
} // namespace pocket
