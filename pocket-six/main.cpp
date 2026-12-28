#include "input.hpp"
#include "view.hpp"
#include <csignal>
#include <chrono>
#ifdef POCKET_QA
#include "tests/interactive.hpp"
#endif

namespace pocket {
static volatile std::sig_atomic_t stop = 0;
static void terminate(int) {
    stop = 1;
}
static uint64_t ticks() {
    auto t = SDL_GetPerformanceCounter(), f = SDL_GetPerformanceFrequency();
    return (t / f) * 1000 + (t % f) * 1000 / f;
}
static void smoke(Game &g, View &v) {
    auto draw = [&] {
        v.render(g);
        SDL_RenderPresent(v.v.renderer);
    };
    draw();
    g.press(A);
    draw();
    for (int m = 0; m < 4; m++) {
        g.mode = m;
        g.press(A);
        draw();
        if constexpr (campaign) {
            g.level = 5;
            g.press(A);
            draw();
        }
        g.advance(850);
        draw();
        g.press(Left);
        g.press(A);
        draw();
        g.press(Start);
        draw();
        g.press(Select);
        draw();
        g.press(Right);
        draw();
        g.press(B);
        g.press(Down);
        g.press(A);
        draw();
        g.press(B);
        g.press(Down);
        g.press(A);
        draw();
        if constexpr (campaign)
            g.press(B);
        if (g.page != Page::Modes)
            throw std::runtime_error("Navigation in smoke test");
    }
    if (!g.sound.ready())
        throw std::runtime_error("Test audio unavailable");
    if (v.v.overflow)
        throw std::runtime_error("UI overflow");
    std::cerr << "PASS " << app << " resources, 4 modes, rules, pause, restart, audio\n";
}
static int frameDelay(const Game &g) {
    if (g.suspended)
        return 60;
    if (g.page == Page::Players || g.page == Page::Modes)
        return 45;
    if (g.page == Page::Victory && g.now - g.wonAt < 2350)
        return 25;
    if (g.page == Page::Play || g.page == Page::Victory) {
        if (g.age() < 275)
            return 17;
        if (fireflies || mirrors)
            return 33;
        return 58;
    }
    return 110;
}
static void play(Game &game, View &view, bool console, SDL_Window *window) {
    Language displayed = language;
    Pad pad;
    uint64_t prev = ticks(), nextFrame = prev;
    pad.poll(game, prev);
    while (game.running && !stop) {
        uint64_t t = ticks();
        game.advance(t - prev);
        prev = t;
        SDL_Event e;
        while (game.running && SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT)
                game.quit();
            if (e.type == SDL_JOYDEVICEADDED) {
                pad.nextScan = 0;
                pad.find(t);
            }
            if (e.type == SDL_JOYBUTTONDOWN || e.type == SDL_JOYBUTTONUP || e.type == SDL_JOYHATMOTION)
                pad.transition(game, e, t);
            if (e.type == SDL_KEYDOWN || e.type == SDL_KEYUP) {
#ifdef __APPLE__
                if (e.type == SDL_KEYDOWN && (e.key.keysym.mod & KMOD_GUI) &&
                    e.key.keysym.scancode == SDL_SCANCODE_Q) {
                    game.quit();
                    continue;
                }
#endif
                pad.keyboard(game, e.key, t);
            }
            if (!console && e.type == SDL_MOUSEBUTTONDOWN) {
                if (e.button.button == SDL_BUTTON_LEFT)
                    view.click(game, e.button.x, e.button.y);
                if (e.button.button == SDL_BUTTON_RIGHT)
                    game.press(B);
            }
            if (e.type == SDL_WINDOWEVENT) {
                auto kind = e.window.event;
                // KMS/DRM may lose keyboard focus while the pad remains active.
                if (kind == SDL_WINDOWEVENT_MINIMIZED || (!console && kind == SDL_WINDOWEVENT_FOCUS_LOST)) {
                    pad.reset();
                    game.suspend(true);
                }
                if (kind == SDL_WINDOWEVENT_RESTORED ||
                    (!console && kind == SDL_WINDOWEVENT_FOCUS_GAINED)) {
                    pad.reset();
                    game.suspend(false);
                }
                if (kind == SDL_WINDOWEVENT_EXPOSED || kind == SDL_WINDOWEVENT_SIZE_CHANGED)
                    game.redraw = true;
                if (kind == SDL_WINDOWEVENT_CLOSE)
                    game.quit();
            }
        }
        if (!game.running)
            break;
        pad.poll(game, t);
        if (game.redraw || t >= nextFrame) {
            if (displayed != language) {
                displayed = language;
                SDL_SetWindowTitle(window, tr(title));
            }
            view.render(game);
            SDL_RenderPresent(view.v.renderer);
            nextFrame = t + frameDelay(game);
        }
        const auto after = ticks();
        if (nextFrame > after)
            SDL_Delay(Uint32(std::min<uint64_t>(game.suspended ? 40 : 7, nextFrame - after)));
    }
    if (stop && game.running)
        game.checkpoint();
}
static int run(int argc, char **argv) {
    std::signal(SIGTERM, terminate);
    std::signal(SIGINT, terminate);
    SDL_SetHint(SDL_HINT_JOYSTICK_ALLOW_BACKGROUND_EVENTS, "1");
    SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "1");
    SDL_SetHint(SDL_HINT_RENDER_BATCHING, "1");
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_JOYSTICK | SDL_INIT_EVENTS | SDL_INIT_TIMER))
        throw std::runtime_error(SDL_GetError());
    string arg = argc > 1 ? argv[1] : "";
    bool test = arg == "--smoke";
    bool windowed = arg == "--window";
    uint32_t seed = uint32_t(SDL_GetPerformanceCounter()) ^
                    uint32_t(std::chrono::system_clock::now().time_since_epoch().count());
    int w = W, h = H;
#ifdef POCKET_QA
    test = true;
    seed = 2741;
    if (argc > 3) {
        w = std::stoi(argv[3]);
        h = w * 3 / 4;
    }
#endif
    fs::path folder = "saves";
#ifdef __APPLE__
    windowed = true;
    if (!test) {
        std::unique_ptr<char, decltype(&SDL_free)> root(SDL_GetPrefPath("", app), SDL_free);
        if (!root)
            throw std::runtime_error("Application Support unavailable");
        folder = fs::path(root.get()) / "saves";
        SDL_Rect bounds{};
        if (!SDL_GetDisplayUsableBounds(0, &bounds) && bounds.w >= 980 && bounds.h >= 780) {
            w = 960;
            h = 720;
        }
    }
#endif
    Uint32 flags = windowed ? SDL_WINDOW_SHOWN | SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_RESIZABLE
                            : SDL_WINDOW_FULLSCREEN_DESKTOP;
    if (test)
        flags = SDL_WINDOW_HIDDEN;
    using Window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>;
    Window window(SDL_CreateWindow(tr(title), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, w, h, flags),
                  SDL_DestroyWindow);
    if (!window)
        throw std::runtime_error(SDL_GetError());
    if (!test && windowed)
        SDL_SetWindowMinimumSize(window.get(), 640, 480);
    auto *r = test ? nullptr : SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_ACCELERATED);
    if (!r)
        r = SDL_CreateRenderer(window.get(), -1, SDL_RENDERER_SOFTWARE);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(r, SDL_DestroyRenderer);
    if (!r || SDL_RenderSetLogicalSize(r, W, H))
        throw std::runtime_error(SDL_GetError());
    bool console = SDL_strcasecmp(SDL_GetCurrentVideoDriver(), "kmsdrm") == 0;
    if (console)
        SDL_ShowCursor(SDL_DISABLE);
    SDL_RendererInfo ri{};
    SDL_GetRendererInfo(r, &ri);
    SDL_version version;
    SDL_GetVersion(&version);
    SDL_GetRendererOutputSize(r, &w, &h);
    std::cerr << tr(title) << " 1.0.0 SDL " << int(version.major) << "." << int(version.minor) << "."
              << int(version.patch) << " " << SDL_GetCurrentVideoDriver() << " " << ri.name << " " << w
              << "x" << h << "\n";
    Game game(folder, seed, test);
    View view(r);
    view.render(game);
    SDL_RenderPresent(r);
    SDL_SetWindowTitle(window.get(), tr(title));
    if (game.sound.open(game.prefs.directAudio))
        game.cue(Cue::Click);
#ifdef POCKET_QA
    if (arg == "--test" && argc >= 3) {
        exercise(game, view, argv[2]);
        return 0;
    }
#endif
    if (test)
        smoke(game, view);
    else
        play(game, view, console, window.get());
    return 0;
}
} // namespace pocket
int main(int argc, char **argv) {
    int result = 1;
    try {
        result = pocket::run(argc, argv);
    } catch (const std::exception &e) {
        std::cerr << pocket::app << ": " << e.what() << std::endl;
    }
    SDL_Quit();
    return result;
}
