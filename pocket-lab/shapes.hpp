#pragma once
#include <SDL.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <memory>
#include <stdexcept>
#include <vector>

// Keep a small alpha mask per radius, shared by every tint and panel size.
// Corners sample their own physical pixels, only the flat middles stretch.
class SmoothShapes {
    using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
    SDL_Renderer *renderer;
    enum Kind { Corner, Circle, Diamond };
    std::map<std::pair<Kind, int>, Texture> masks;
    Texture chevron{nullptr, SDL_DestroyTexture};
    int density = 1;
    float scale = 1;

    static Uint8 coverage(int x, int y, int diameter, bool diamond) {
        const double radius = diameter * .5;
        const double dx = std::abs(x + .5 - radius), dy = std::abs(y + .5 - radius);
        const auto inside = [=](double u, double v) {
            return diamond ? std::abs(u) + std::abs(v) <= radius : u * u + v * v <= radius * radius;
        };
        if (inside(dx + .5, dy + .5))
            return 255;
        if (!inside(std::max(0., dx - .5), std::max(0., dy - .5)))
            return 0;
        // Only pixels straddling the edge need subpixel samples.
        int count = 0;
        for (int j = 0; j < 8; j++)
            for (int i = 0; i < 8; i++)
                count += inside(dx + (i - 3.5) / 8., dy + (j - 3.5) / 8.);
        return Uint8((count * 255 + 32) / 64);
    }
    SDL_Texture *mask(Kind kind, int diameter) {
        const auto key = std::make_pair(kind, diameter);
        auto old = masks.find(key);
        if (old != masks.end())
            return old->second.get();
        const int gap = kind == Corner ? 2 : 0, size = diameter + gap;
        std::vector<Uint8> rgba(size * size * 4, 255);
        // Reflect one quadrant. White RGB even at alpha zero avoids dark fringes.
        const int half = (diameter + 1) / 2;
        for (int y = 0; y < half; ++y)
            for (int x = 0; x < half; ++x) {
                const Uint8 a = coverage(x, y, diameter, kind == Diamond);
                for (int row : {y, size - 1 - y})
                    for (int col : {x, size - 1 - x})
                        rgba[(row * size + col) * 4 + 3] = a;
            }
        Texture tex(SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, size, size),
                    SDL_DestroyTexture);
        if (!tex || SDL_UpdateTexture(tex.get(), nullptr, rgba.data(), size * 4) ||
            SDL_SetTextureBlendMode(tex.get(), SDL_BLENDMODE_BLEND) ||
            SDL_SetTextureScaleMode(tex.get(), SDL_ScaleModeLinear))
            throw std::runtime_error(SDL_GetError());
        return masks.emplace(key, std::move(tex)).first->second.get();
    }
    static SDL_Color tint(Uint32 rgb, int a) {
        return {Uint8(rgb >> 16), Uint8(rgb >> 8), Uint8(rgb), Uint8(a)};
    }

  public:
    explicit SmoothShapes(SDL_Renderer *r) : renderer(r) {}
    void setScale(float factor, int next) {
        scale = factor;
        if (next == density)
            return;
        masks.clear();
        chevron.reset();
        density = next;
    }
    void direction(int x, int y, double radians, Uint32 rgb) {
        // Rasterize the two round-capped strokes once at output density.
        // Rotating this small mask also preserves the edge on Retina screens.
        const int samples = std::max(2, density), side = 22 * samples;
        if (!chevron) {
            std::vector<Uint8> pixels(side * side * 4, 255);
            for (int j = 0; j < side; ++j)
                for (int i = 0; i < side; ++i) {
                    double dx = (i + .5) / samples - 11. - 4., dy = std::abs((j + .5) / samples - 11.);
                    double t = std::clamp((-dx * 8 + dy * 6.5) / (64 + 6.5 * 6.5), 0., 1.);
                    double dist = std::hypot(dx + 8 * t, dy - 6.5 * t);
                    pixels[(j * side + i) * 4 + 3] =
                        Uint8(255 * std::clamp((1.45 - dist) * samples + .5, 0., 1.));
                }
            chevron.reset(
                SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, side, side));
            if (!chevron || SDL_UpdateTexture(chevron.get(), nullptr, pixels.data(), side * 4) ||
                SDL_SetTextureBlendMode(chevron.get(), SDL_BLENDMODE_BLEND) ||
                SDL_SetTextureScaleMode(chevron.get(), SDL_ScaleModeLinear))
                throw std::runtime_error(SDL_GetError());
        }
        SDL_FRect rect{float(x) - 10.5f, float(y) - 10.5f, 22, 22};
        auto c = tint(rgb, 255);
        SDL_SetTextureColorMod(chevron.get(), c.r, c.g, c.b);
        if (SDL_RenderCopyExF(renderer, chevron.get(), nullptr, &rect, radians * 180. / 3.141592653589793,
                              nullptr, SDL_FLIP_NONE))
            throw std::runtime_error(SDL_GetError());
    }
    void dot(int x, int y, int radius, Uint32 rgb, int a, bool diamond = false) {
        if (radius < 0 || !a)
            return;
        const int size = 2 * radius + 1;
        SDL_Rect dst{x - radius, y - radius, size, size};
        auto c = tint(rgb, a);
        SDL_Texture *tex = mask(diamond ? Diamond : Circle, size * density);
        SDL_SetTextureColorMod(tex, c.r, c.g, c.b);
        SDL_SetTextureAlphaMod(tex, c.a);
        if (SDL_RenderCopy(renderer, tex, nullptr, &dst))
            throw std::runtime_error(SDL_GetError());
    }
    void rounded(int x, int y, int w, int h, int r, Uint32 rgb, int alpha) {
        // The software renderer truncates origin and size separately.
        // Share rounded boundaries in device pixels to avoid transparent
        // lines between pieces on fractional scales and double-blended seams.
        auto edges = [&](int pos, int span) {
            int start = int(std::round(pos * scale)), end = int(std::round((pos + span) * scale));
            int cap = std::min(int(std::round(r * scale)), (end - start) / 2);
            return std::array<int, 4>{start, start + cap, end - cap, end};
        };
        auto xs = edges(x, w), ys = edges(y, h);
        int physical = std::clamp(int(std::round(r * scale)), 1, 4 * r);
        auto *tex = mask(Corner, physical * 2);
        const int uv[]{0, physical, physical + 2, physical * 2 + 2};
        auto color = tint(rgb, alpha);
        SDL_SetTextureColorMod(tex, color.r, color.g, color.b);
        SDL_SetTextureAlphaMod(tex, color.a);
        auto logical = [&](int px) {
            float v = px / scale;
            return v * scale < px ? std::nextafter(v, INFINITY) : v;
        };
        for (int j = 0; j < 3; ++j)
            for (int i = 0; i < 3; ++i) {
                int width = xs[i + 1] - xs[i], height = ys[j + 1] - ys[j];
                if (width <= 0 || height <= 0)
                    continue;
                SDL_Rect src{uv[i], uv[j], uv[i + 1] - uv[i], uv[j + 1] - uv[j]};
                SDL_FRect dst{logical(xs[i]), logical(ys[j]), logical(width), logical(height)};
                if (SDL_RenderCopyF(renderer, tex, &src, &dst))
                    throw std::runtime_error(SDL_GetError());
            }
    }
};
