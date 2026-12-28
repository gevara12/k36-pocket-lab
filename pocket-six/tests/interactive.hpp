#pragma once
#include <cassert>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#include <stb/stb_image_write.h>
#pragma GCC diagnostic pop

#include "autoplay.hpp"
namespace pocket {
static void require(bool check, const string& message) {
    if (!check) throw std::runtime_error("QA: " + message + " / " + SDL_GetError());
}
static void capture(SDL_Renderer* r, const fs::path& target) {
    int w, h;
    require(!SDL_GetRendererOutputSize(r, &w, &h), "renderer size");
    std::vector<Uint8> pixels(size_t(w) * h * 4);
    require(!SDL_RenderReadPixels(r, nullptr, SDL_PIXELFORMAT_RGBA32, pixels.data(), 4 * w), "read pixels");
    require(stbi_write_png(target.string().c_str(), w, h, 4, pixels.data(), 4 * w), "write screenshot");
}
static void enter(Game& g) {
    g.press(A);
    g.press(A);
    if (campaign) g.press(A);
    require(g.page == Page::Play, "enter play");
}
static void persistence(const fs::path& root) {
    auto saves = root / "progress";
    Game g(saves, 44);
    g.press(Down);
    enter(g);
    auto& r = g.round();
    if (sokoban)
        g.press(Right);
    else if (mirrors)
        g.press(Left);
    else if (oddity)
        g.press(Down);
    else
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
#if GAME_ID == 3
    Game quick(root / "quick", 4);
    enter(quick);
    quick.press(Right);
    quick.advance(1200);
    quick.advance(13800);
    quick.press(Y);
    require(quick.page == Page::Confirm, "quick restart");
    quick.quit();
    Game resume(root / "quick", 99);
    enter(resume);
    require(resume.round().elapsed == 15000 && resume.round().moves == 1, "exit from confirmation");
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
                    const auto& e = g.library.games[p][m];
                    require(!e.exists() || e.data.valid(m),
                            "valid game after random input " + to_string(i));
                }
    }
    require(keyFrom(SDL_SCANCODE_KP_ENTER) == A && keyFrom(SDL_SCANCODE_RETURN) == A &&
                keyFrom(SDL_SCANCODE_ESCAPE) == B && keyFrom(SDL_SCANCODE_SPACE) == Start &&
                keyFrom(SDL_SCANCODE_TAB) == Select && keyFrom(SDL_SCANCODE_Q) == L1 &&
                keyFrom(SDL_SCANCODE_LEFT) == Left,
            "keyboard mapping");
}
#include "../../shared/profile_checks.inc"
static void exercise(Game& g, View& view, const fs::path& root) {
    require(g.sound.ready(), "sound");
    fs::create_directories(root);
    int overflow = 0;
    auto draw = [&](const string& name, bool captureFile = true) {
        view.render(g);
        if (view.v.overflow) std::cerr << " at screen " << name << "\n";
        overflow += view.v.overflow;
        view.v.overflow = 0;
        if (captureFile) capture(view.v.renderer, root / (name + ".png"));
        SDL_RenderPresent(view.v.renderer);
    };
    draw("players");
    checkProfiles(g, root, draw);
    g.press(Select);
    draw("rules");
    g.press(Right);
    draw("guide");
    g.press(B);
    draw("players", false);
    require(view.click(g, 91, 212) && g.page == Page::Modes, "mouse selects player");
    draw("modes");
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
    for (int m = 0; m < 4; m++) {
        for (int l = 0; l < stages; ++l) {
            g.mode = m;
            g.level = l;
            g.start(true);
            g.advance(750);
            if (l == 0) draw("mode-" + to_string(m));
            if (l == 6) draw("more-" + to_string(m));
            draw("board", false);
#if GAME_ID == 0
            while (g.round().phase != Round::Listen)
                g.advance(140);
            draw("repeat-" + to_string(m));
#elif GAME_ID == 1
            g.press(A);
            g.advance(175);
            draw("curtain", m == 0);
            g.advance(531);
            draw("search-" + to_string(m));
            g.press(X);
            draw("review-" + to_string(m));
            g.press(X);
#elif GAME_ID == 3
            g.press(A);
            draw("warnings-" + to_string(m), l == 4);
            g.press(A);
#endif
            auto send = [&](Key k) {
                g.press(k);
                g.advance(5);
            };
            clearStage(g.round(), send, [&](int dt) { g.advance(dt); });
            require(g.page == Page::Victory && g.stage().wins && g.slot().valid(m), "victory");
            g.advance(714);
            draw("won-" + to_string(m), l == stages - 1);
            auto moves = g.round().moves;
            g.press(Left);
            g.press(Right);
            require(g.round().moves == moves, "won board is locked");
            g.press(B);
            require(g.page == (campaign ? Page::Levels : Page::Modes), "back from victory");
        }
        if (campaign) {
            draw("complete-" + to_string(m));
            g.press(B);
        }
    }
    draw("records");
    g.show(Page::SaveError);
    draw("error");
    g.show(Page::Players);
    g.press(Down);
    draw("next");
    g.sound.close();
    persistence(root);
    transient(root);
    padTest();
    stress();
    require(overflow == 0, "layout overflow " + to_string(overflow));
    std::cout << "PASS " << app
              << " playthroughs, 24000 random inputs, virtual pad, mouse, saves, clock, SD retry, quit\n";
}
} // namespace pocket
