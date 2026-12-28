#pragma once
#include "rules.hpp"
#include "shapes.hpp"
#include <SDL.h>
#include <stb/stb_image.h>
#include <cmath>
#include <map>
#include <memory>
#include <stdexcept>
#include <unordered_map>
#include <vector>

extern "C" const unsigned char pocket_start[], pocket_end[];
namespace pocket {
using Color = uint32_t;
constexpr int W = 640, H = 480;
constexpr double pi = 3.141592653589793;
struct Palette {
    Color night, deep, cloth, ink, quiet, rule;
};
constexpr Palette theme[] = {{0x0d243f, 0x07182f, 0x214262, 0x122844, 0xa8d4e2, 0x557f9b},
                             {0x3b2028, 0x25131e, 0x653840, 0x331e24, 0xeac4a4, 0xba826a},
                             {0x102e3d, 0x081e2c, 0x204858, 0x163543, 0xb0d9df, 0x638997},
                             {0x103630, 0x092520, 0x265248, 0x173931, 0xadd4be, 0x669781},
                             {0x233723, 0x122a22, 0x3a5540, 0x1b3328, 0xc5deb3, 0x82a078},
                             {0x281f47, 0x17132d, 0x453469, 0x25183c, 0xcebef3, 0x8771ac}};
constexpr int themeId =
    electrician ? 2 : array<int, 17>{0, 1, 2, 2, 5, 1, 0, 5, 2, 4, 3, 0, 3, 1, 2, 0, 5}[gameId - 6];
constexpr Color night = theme[themeId].night, deep = theme[themeId].deep, cloth = theme[themeId].cloth,
                ink = theme[themeId].ink, quiet = theme[themeId].quiet, rule = theme[themeId].rule;
constexpr Color light = 0xfff3d6, gold = 0xffcb68, amber = 0xffb34b, coral = 0xffa183, paper = 0xffecc3,
                mint = 0x86ebbf, aqua = 0x78e4ef;
enum Font { Fine, Read, Tag, Body, Action, Stat, Serif, Head, Number, Logo, FontCount };
enum Align { LeftAligned, Centered, RightAligned };
using Rect = SDL_Rect;
using Texture = std::unique_ptr<SDL_Texture, decltype(&SDL_DestroyTexture)>;
struct Bitmap {
    Texture texture{nullptr, SDL_DestroyTexture};
    int w = 0, h = 0;
    void upload(SDL_Renderer *r, const uint8_t *pixels, int width, int height) {
        w = width;
        h = height;
        texture.reset(SDL_CreateTexture(r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, w, h));
        if (!texture || SDL_SetTextureBlendMode(texture.get(), SDL_BLENDMODE_BLEND) ||
            SDL_SetTextureScaleMode(texture.get(), SDL_ScaleModeLinear) ||
            SDL_UpdateTexture(texture.get(), nullptr, pixels, w * 4))
            throw std::runtime_error(SDL_GetError());
    }
};
struct Chunk {
    const uint8_t *p = nullptr;
    size_t length = 0;
    Chunk take(size_t n) {
        if (!n || n > length)
            throw std::runtime_error("Invalid embedded artwork");
        Chunk part{p, n};
        p += n;
        length -= n;
        return part;
    }
    int u16() {
        auto a = take(2).p;
        return a[0] | (a[1] << 8);
    }
    uint32_t u32() {
        uint32_t lo = u16();
        return lo | (uint32_t(u16()) << 16);
    }
    Chunk blob() { return take(u32()); }
    void png(SDL_Renderer *r, Bitmap &dst, bool alpha = false) {
        auto b = blob();
        int w = 0, h = 0, n = 0;
        auto *p = stbi_load_from_memory(b.p, int(b.length), &w, &h, &n, alpha ? 1 : 4);
        if (!p)
            throw std::runtime_error(stbi_failure_reason());
        std::unique_ptr<uint8_t, decltype(&stbi_image_free)> pixels(p, stbi_image_free);
        if (alpha) {
            std::vector<uint8_t> rgba(w * h * 4, 255);
            for (int k = 0; k < w * h; ++k)
                rgba[k * 4 + 3] = p[k];
            dst.upload(r, rgba.data(), w, h);
        } else
            dst.upload(r, p, w, h);
    }
};
struct Glyph {
    Rect src;
    int left, top, advance;
};
struct Face {
    int size = 0;
    Bitmap atlas;
    std::unordered_map<uint32_t, Glyph> glyphs;
    const Glyph &at(uint32_t cp) const {
        auto it = glyphs.find(cp);
        if (it == glyphs.end())
            throw std::runtime_error("Missing glyph " + to_string(cp) + " at " + to_string(size));
        return it->second;
    }
};
inline uint32_t codepoint(const string &text, size_t &i) {
    unsigned char a = text.at(i++);
    if (a < 128)
        return a;
    int n = a < 224 ? 1 : a < 240 ? 2 : 3;
    uint32_t value = a & ((1 << (6 - n)) - 1);
    while (n-- && i < text.size())
        value = (value << 6) | (text[i++] & 63);
    return value;
}
inline void tint(SDL_Texture *t, Color c, int a = 255) {
    SDL_SetTextureColorMod(t, c >> 16, c >> 8, c);
    SDL_SetTextureAlphaMod(t, a);
}
struct Canvas {
    SDL_Renderer *renderer;
    SmoothShapes shapes;
    Bitmap cover, portraits, icons, downFade, sideFade, halo;
    array<Face, FontCount> fonts;
    array<Chunk, 4> atlas{};
    float scale = 1;
    int raster = 0, density = 0, levels = 0;
    int overflow = 0;
    explicit Canvas(SDL_Renderer *r) : renderer(r), shapes(r) {
        SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
        Chunk pack{pocket_start, uintptr_t(pocket_end) - uintptr_t(pocket_start)};
        pack.png(r, cover);
        pack.png(r, portraits);
        pack.png(r, icons);
        // One continuous ramp avoids hairlines between strips at fractional
        // logical scales on the SDL software renderer.
        array<uint8_t, 256 * 4> ramp{};
        for (int i = 0; i < 256; ++i) {
            ramp[4 * i] = night >> 16;
            ramp[4 * i + 1] = (night >> 8) & 255;
            ramp[4 * i + 2] = night & 255;
            ramp[4 * i + 3] = i;
        }
        downFade.upload(r, ramp.data(), 1, 256);
        for (int i = 0; i < 256; ++i) {
            ramp[4 * i] = deep >> 16;
            ramp[4 * i + 1] = (deep >> 8) & 255;
            ramp[4 * i + 2] = deep & 255;
            ramp[4 * i + 3] = 255 - i;
        }
        sideFade.upload(r, ramp.data(), 256, 1);
        // One smooth radial texture for pooled light and soft contact shadows.
        std::vector<uint8_t> falloff(160 * 160 * 4, 255);
        for (int y = 0; y < 160; y++)
            for (int x = 0; x < 160; x++) {
                double distance = std::hypot(x - 79.5, y - 79.5) / 80.;
                double t = std::max(0., 1. - distance * distance);
                falloff[4 * (x + y * 160) + 3] = uint8_t(255 * t * t * t);
            }
        halo.upload(r, falloff.data(), 160, 160);
        levels = pack.u32();
        if (levels < 1 || levels > 4)
            throw std::runtime_error("Missing font sizes");
        for (int i = 0; i < levels; ++i)
            atlas[i] = pack.blob();
        readHan(pack);
        if (pack.length)
            throw std::runtime_error("Unexpected data in artwork");
        begin();
    }
    void begin() {
        float sx, sy;
        SDL_RenderGetScale(renderer, &sx, &sy);
        scale = std::max(.01f, std::min(sx, sy));
        density = std::clamp(int(std::ceil(scale - .001f)), 1, 4);
        shapes.setScale(scale, density);
        const int next = std::min(levels, density);
        if (next == raster)
            return;
        Chunk data = atlas.at(next - 1);
        raster = next;
        for (auto &face : fonts) {
            face.size = data.u16();
            int total = data.u16();
            face.glyphs.clear();
            for (int i = 0; i < total; ++i) {
                int key = data.u16();
                Rect src{data.u16(), data.u16(), data.u16(), data.u16()};
                face.glyphs.emplace(key, Glyph{src, int16_t(data.u16()), int16_t(data.u16()), data.u16()});
            }
            data.png(renderer, face.atlas, true);
        }
        if (data.length)
            throw std::runtime_error("Invalid font table");
    }
    void box(Rect dst, Color c, int a = 255, int r = 0) {
        if (dst.w <= 0 || dst.h <= 0 || a <= 0)
            return;
        int rad = std::min({dst.w / 2, dst.h / 2, r});
        if (rad > 0) {
            shapes.rounded(dst.x, dst.y, dst.w, dst.h, rad, c, a);
            return;
        }
        SDL_SetRenderDrawColor(renderer, c >> 16, c >> 8, c, a);
        SDL_RenderFillRect(renderer, &dst);
    }
    void disk(int x, int y, int radius, Color c, int a = 255) { shapes.dot(x, y, radius, c, a); }
    void gem(int x, int y, int radius, Color c, int a = 255) { shapes.dot(x, y, radius, c, a, true); }
    void image(const Bitmap &bitmap, Rect dst, Rect src = {}, int alpha = 255) {
        if (dst.w <= 0 || dst.h <= 0)
            return;
        auto *t = bitmap.texture.get();
        SDL_SetTextureAlphaMod(t, alpha);
        if (SDL_RenderCopy(renderer, t, src.w ? &src : nullptr, &dst))
            throw std::runtime_error(SDL_GetError());
    }
    void glow(int x, int y, int rx, int ry, Color c, int opacity) {
        tint(halo.texture.get(), c, opacity);
        image(halo, {x - rx, y - ry, rx * 2, ry * 2}, {}, opacity);
    }
    void background(int shade) {
        image(cover, {0, 0, W, H});
        if (shade)
            box({0, 0, W, H}, deep, shade);
    }
    void player(int n, int x, int y, int radius) {
        disk(x, y, radius, 0xb4834d);
        disk(x, y, radius - 1, paper);
        int d = portraits.h;
        int s = radius * 2 - (radius > 18 ? 5 : 2);
        image(portraits, {x - s / 2, y - s / 2, s, s}, {n * d, 0, d, d});
    }
    void icon(int n, int x, int y, int side, int alpha = 255) {
        int d = icons.h;
        image(icons, {x - side / 2, y - side / 2, side, side}, {(n - 22) * d, 0, d, d}, alpha);
    }
#include "../shared/text.inc"
    void center(Font f, const string &s, int x, int y, Color c, int maxWidth = 0) {
        text(f, s, x, y, c, Centered, maxWidth);
    }
    void right(Font f, const string &s, int x, int y, Color c, int maxWidth = 0) {
        text(f, s, x, y, c, RightAligned, maxWidth);
    }
    void ornament(int x, int y, int half, Color c) {
        box({x - half, y, half - 10, 1}, c, 175);
        box({x + 11, y, half - 10, 1}, c, 175);
        gem(x, y, 4, c);
        gem(x - half, y, 2, c);
        gem(x + half, y, 2, c);
    }
};
} // namespace pocket
