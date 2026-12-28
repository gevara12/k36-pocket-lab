#pragma once
#include "game.hpp"

namespace pocket {
using Buttons = array<bool, int(NoKey)>;
inline Key keyFrom(SDL_Scancode sc) {
    switch (sc) {
    case SDL_SCANCODE_RETURN:
    case SDL_SCANCODE_KP_ENTER:
    case SDL_SCANCODE_A:
        return A;
    case SDL_SCANCODE_ESCAPE:
    case SDL_SCANCODE_B:
        return B;
    case SDL_SCANCODE_X:
        return X;
    case SDL_SCANCODE_Y:
        return Y;
    case SDL_SCANCODE_Q:
        return L1;
    case SDL_SCANCODE_E:
        return R1;
    case SDL_SCANCODE_UP:
        return Up;
    case SDL_SCANCODE_DOWN:
        return Down;
    case SDL_SCANCODE_LEFT:
        return Left;
    case SDL_SCANCODE_RIGHT:
        return Right;
    case SDL_SCANCODE_TAB:
        return Select;
    case SDL_SCANCODE_SPACE:
        return Start;
    default:
        return NoKey;
    }
}
struct Pad {
    SDL_Joystick *joystick = nullptr;
    Buttons keys{}, raw{}, held{};
    Uint8 hat = 0;
    uint64_t nextScan = 0, repeatAt = 0, comboAt = 0;
    bool combo = false, waiting = true;
    ~Pad() {
        if (joystick)
            SDL_JoystickClose(joystick);
    }
    void reset() {
        keys = {};
        raw = {};
        held = {};
        hat = 0;
        combo = false;
        waiting = true;
    }
    void find(uint64_t now) {
        if (joystick && SDL_JoystickGetAttached(joystick))
            return;
        if (joystick) {
            SDL_JoystickClose(joystick);
            joystick = nullptr;
            reset();
        }
        if (now < nextScan)
            return;
        nextScan = now + 1000;
        for (int i = 0; i < SDL_NumJoysticks(); ++i) {
            auto *p = SDL_JoystickOpen(i);
            if (!p)
                continue;
            if (SDL_JoystickNumButtons(p) >= 14 &&
                (SDL_JoystickNumAxes(p) >= 2 || SDL_JoystickNumHats(p) > 0)) {
                joystick = p;
                std::cerr << "Pad " << SDL_JoystickName(p) << " " << SDL_JoystickNumButtons(p) << " buttons, "
                          << SDL_JoystickNumAxes(p) << " axes\n";
                break;
            }
            SDL_JoystickClose(p);
        }
    }
    // Read sustained input once per frame. Button and hat transitions are
    // also dispatched from the queue below, even if both edges occurred
    // while a file was being committed to the SD card.
    void sample() {
        if (!joystick)
            return;
        for (int i = 0; i < int(NoKey); ++i)
            raw[i] = SDL_JoystickGetButton(joystick, i) != 0;
        if (SDL_JoystickNumHats(joystick))
            hat = SDL_JoystickGetHat(joystick, 0);
    }
    Buttons read() const {
        Buttons hit = keys;
        if (!joystick)
            return hit;
        for (int i = 0; i < int(NoKey); ++i)
            hit[i] |= raw[i];
        if (SDL_JoystickNumAxes(joystick) >= 2) {
            int x = SDL_JoystickGetAxis(joystick, 0), y = SDL_JoystickGetAxis(joystick, 1);
            if (std::max(std::abs(x), std::abs(y)) > 16384)
                hit[std::abs(x) > std::abs(y) ? (x < 0 ? Left : Right) : (y < 0 ? Up : Down)] = true;
        }
        if (SDL_JoystickNumHats(joystick)) {
            int h = hat;
            if (h & SDL_HAT_UP)
                hit[Up] = true;
            if (h & SDL_HAT_DOWN)
                hit[Down] = true;
            if (h & SDL_HAT_LEFT)
                hit[Left] = true;
            if (h & SDL_HAT_RIGHT)
                hit[Right] = true;
        }
        return hit;
    }
    void dispatch(Game &g, const Buttons &hit, uint64_t t) {
        if (g.suspended)
            return;
        if (waiting) {
            waiting = std::any_of(hit.begin(), hit.end(), [](bool b) { return b; });
            return;
        }
        // Start and Select are individual actions only when released alone.
        if (hit[Start] && hit[Select]) {
            if (!combo) {
                combo = true;
                comboAt = t;
            }
            if (t - comboAt >= 550 && g.page != Page::SaveError)
                g.quit();
        } else if (combo) {
            if (!hit[Start] && !hit[Select])
                combo = false;
        } else if (held[Start] && !hit[Start])
            g.press(Start);
        else if (held[Select] && !hit[Select])
            g.press(Select);
        else if (!hit[Start] && !hit[Select]) {
            bool accepted = false;
            for (Key k : {B, A, X, Y, L1, R1}) {
                if (hit[k] && !held[k]) {
                    g.press(k);
                    accepted = true;
                    break;
                }
            }
            if (!accepted) {
                for (Key k : {Up, Down, Left, Right}) {
                    if (!hit[k] || (held[k] && (t < repeatAt)))
                        continue;
                    g.press(k);
                    repeatAt = t + (held[k] ? 133 : 375);
                    break;
                }
            }
        }
        held = hit;
    }
    void keyboard(Game &g, const SDL_KeyboardEvent &event, uint64_t t) {
        if (event.repeat)
            return;
        auto k = keyFrom(event.keysym.scancode);
        if (k == NoKey)
            return;
        keys[k] = event.type == SDL_KEYDOWN;
        dispatch(g, read(), t);
    }
    void transition(Game &g, const SDL_Event &e, uint64_t t) {
        if (!joystick)
            return;
        SDL_JoystickID id = SDL_JoystickInstanceID(joystick);
        if (e.type == SDL_JOYBUTTONDOWN || e.type == SDL_JOYBUTTONUP) {
            if (e.jbutton.which != id || e.jbutton.button >= int(NoKey))
                return;
            raw[e.jbutton.button] = e.jbutton.state == SDL_PRESSED;
        } else if (e.type == SDL_JOYHATMOTION) {
            if (e.jhat.which != id || e.jhat.hat != 0)
                return;
            hat = e.jhat.value;
        } else
            return;
        dispatch(g, read(), t);
    }
    void poll(Game &g, uint64_t t) {
        find(t);
        sample();
        dispatch(g, read(), t);
    }
};
} // namespace pocket
