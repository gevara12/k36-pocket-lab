#pragma once
#include <SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>

namespace pocket {
enum class Cue { Move, Click, Back, Turn, Slide, Match, Miss, Win, Test, Gold, Aqua, Red, Lilac, Count };

// Short, original UI effects. Keep them in memory so a read error on the SD
// card or a missing sound device never prevents the first frame.
class Sound {
    static constexpr int rate = 44100;
    SDL_AudioDeviceID device = 0;
    using Wave = std::vector<int16_t>;
    std::array<Wave, int(Cue::Count)> effects;
    Wave mix;
    bool direct = false;
    static Wave make(Cue which) {
        struct Spec {
            double length, frequency, ring, noise;
        };
        static constexpr Spec voices[] = {{.047, 751, 73, .10}, {.095, 540, 32, .09}, {.08, 340, 32, .08},
                                          {.14, 255, 40, .50},  {.13, 145, 40, .42},  {.30, 904, 15, .02},
                                          {.17, 220, 25, .16},  {.62, 1110, 7, .04},  {.30, 785, 12, .03},
                                          {.24, 393, 12, .015}, {.24, 548, 13, .02},  {.24, 750, 13, .015},
                                          {.24, 998, 14, .015}};
        auto s = voices[int(which)];
        unsigned seed = 0xa1432;
        double low = 0;
        Wave wave;
        int frames = int(s.length * rate);
        wave.reserve(frames * 2);
        for (int i = 0; i < frames; ++i) {
            double t = double(i) / rate;
            seed = seed * 1664525u + 1013904223u;
            double noise = (seed >> 8) / 8388608. - 1;
            low += (noise - low) * .38;
            double x = 6.28318530718 * t * s.frequency;
            double tone = std::sin(x) * .66 + std::sin(x * 1.98) * .20 + std::sin(x * 3.76) * .08;
            double edge = std::min({1., t * 520., (frames - i) / 480.});
            double v = (tone * (1 - s.noise) + low * s.noise) * std::exp(-t * s.ring);
            if (which == Cue::Turn || which == Cue::Slide) {
                double hit = std::max(0., t - .075);
                v += .21 * low * std::sin(3.14159 * t / s.length);
                if (hit > 0)
                    v += .51 * std::sin(s.frequency * 9 * hit) * std::exp(-hit * 75);
            }
            if (which == Cue::Win)
                v += .28 * std::sin(1.51 * x) * std::exp(-t * 4.5);
            const auto sample = int16_t(std::clamp(v * edge * 18500., -32767., 32767.));
            wave.push_back(sample);
            wave.push_back(sample);
        }
        return wave;
    }

  public:
    Sound() {
        for (size_t i = 0; i < effects.size(); ++i)
            effects[i] = make(Cue(i));
    }
    ~Sound() { close(); }
    void close() {
        if (device)
            SDL_CloseAudioDevice(device);
        device = 0;
    }
    bool ready() const { return device != 0; }
    bool isDirect() const { return direct; }
    bool open(bool preferDirect) {
        close();
        direct = false;
        if (!SDL_WasInit(SDL_INIT_AUDIO) && SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
            std::cerr << "Audio unavailable: " << SDL_GetError() << std::endl;
            return false;
        }
        SDL_AudioSpec want{};
        want.freq = rate;
        want.channels = 2;
        want.samples = SDL_strcmp(SDL_GetCurrentAudioDriver(), "alsa") == 0 ? 1024 : 512;
        want.format = AUDIO_S16SYS;
        const bool alsa = std::string(SDL_GetCurrentAudioDriver()) == "alsa";
        const char *paths[] = {preferDirect ? "plughw:0,0" : "default",
                               preferDirect ? "default" : "plughw:0,0", "sysdefault"};
        for (auto pcm : paths) {
            if (alsa)
                SDL_setenv("AUDIODEV", pcm, 1);
            device = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
            if (device) {
                direct = alsa && std::string(pcm) == "plughw:0,0";
                std::cerr << "Audio " << SDL_GetCurrentAudioDriver() << " " << (alsa ? pcm : "system")
                          << " stereo " << rate << std::endl;
                SDL_PauseAudioDevice(device, 0);
                return true;
            }
            std::cerr << "Audio " << pcm << " unavailable: " << SDL_GetError() << std::endl;
            if (!alsa)
                break;
        }
        return false;
    }
    void listen(const Wave &src, int volume) {
        if (!device)
            return;
        SDL_ClearQueuedAudio(device);
        if (!volume)
            return;
        mix.resize(src.size());
        for (size_t i = 0; i < src.size(); i++)
            mix[i] = int16_t(src[i] * volume / 5);
        if (SDL_QueueAudio(device, mix.data(), uint32_t(mix.size() * 2)))
            std::cerr << "Measurement audio: " << SDL_GetError() << std::endl;
    }
    void play(Cue cue, int volume) {
        if (!device)
            return;
        if (!volume) {
            SDL_ClearQueuedAudio(device);
            return;
        }
        // Cursor feedback should not truncate a pair confirmation.
        const auto waiting = SDL_GetQueuedAudioSize(device);
        if (cue == Cue::Move && waiting > rate / 12)
            return;
        if (waiting > rate / 8 || cue == Cue::Test || cue >= Cue::Gold)
            SDL_ClearQueuedAudio(device);
        const auto &src = effects.at(int(cue));
        mix.resize(src.size());
        for (size_t i = 0; i < src.size(); ++i)
            mix[i] = int16_t(src[i] * volume / 5);
        if (SDL_QueueAudio(device, mix.data(), uint32_t(mix.size() * 2)))
            std::cerr << "Audio queue: " << SDL_GetError() << std::endl;
    }
};
} // namespace pocket
