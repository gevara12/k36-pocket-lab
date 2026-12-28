// Compile artwork into density-specific textures. The release embeds these
// and the type atlases in read-only executable storage, without loose assets.
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#define STBI_ONLY_PNG
#define STB_IMAGE_IMPLEMENTATION
#include <stb/stb_image.h>
#define STB_IMAGE_RESIZE_IMPLEMENTATION
#include <stb/stb_image_resize.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb/stb_image_write.h>

using std::string;
using Byte = unsigned char;
struct Rect {
    int x, y, w, h;
};
struct Bitmap {
    int w, h;
    std::vector<Byte> data;
    Bitmap(int width, int height) : w(width), h(height), data(w * h * 4) {}
    explicit Bitmap(const char* name) {
        int n = 0;
        Byte* pixels = stbi_load(name, &w, &h, &n, 4);
        if (!pixels) throw std::runtime_error(string(name) + " " + stbi_failure_reason());
        data.assign(pixels, pixels + w * h * 4);
        stbi_image_free(pixels);
    }
    void draw(const Bitmap& from, Rect src, Rect dest) {
        auto fits = [](Rect r, const Bitmap& img) {
            return r.x >= 0 && r.y >= 0 && r.w > 0 && r.h > 0 && r.x + r.w <= img.w && r.y + r.h <= img.h;
        };
        if (!fits(src, from) || !fits(dest, *this)) throw std::runtime_error("Atlas outside texture");
        auto* p = from.data.data() + 4 * (src.x + src.y * from.w);
        auto* q = data.data() + 4 * (dest.x + dest.y * w);
        if (!stbir_resize_uint8_srgb(p, src.w, src.h, from.w * 4, q, dest.w, dest.h, w * 4, 4, 3, 0))
            throw std::runtime_error("Texture scaling failed");
    }
    void write(std::ofstream& out) {
        int length = 0;
        Byte* png = stbi_write_png_to_mem(data.data(), w * 4, w, h, 4, &length);
        if (!png || !length) throw std::runtime_error("Cannot pack artwork");
        uint32_t n = length;
        out.write(reinterpret_cast<const char*>(&n), sizeof(n));
        out.write(reinterpret_cast<char*>(png), length);
        std::free(png);
    }
};
static void avatars(std::ofstream& out, int size) {
    Bitmap portraits(3 * size, size), pig("art/piglet.png"), icons("art/icons.png");
    portraits.draw(pig, {0, 0, pig.w, pig.h}, {0, 0, size, size});
    int d = icons.w / 4;
    portraits.draw(icons, {0, 0, d, d}, {size, 0, size, size});
    portraits.draw(icons, {2 * d, 3 * d, d, d}, {size * 2, 0, size, size});
    portraits.write(out);
}
static void icons(std::ofstream& out, int size, bool memory) {
    Bitmap sprites("art/faces.png");
    if (sprites.w != 1536 || sprites.h != 1024) throw std::runtime_error("Unexpected sprite sheet");
    // Hand-registered UV bounds: a few ears and whiskers cross ideal grid lines.
    static constexpr Rect bounds[] = {
        {2, 36, 279, 216},     {282, 36, 229, 216},   {522, 29, 247, 229},   {777, 38, 240, 214},
        {1026, 62, 235, 183},  {1268, 22, 265, 254},  {40, 264, 207, 245},   {259, 282, 263, 221},
        {522, 304, 238, 190},  {765, 298, 256, 203},  {1025, 284, 245, 216}, {1272, 282, 256, 228},
        {34, 521, 216, 243},   {293, 514, 205, 247},  {517, 527, 238, 230},  {790, 511, 201, 254},
        {1014, 551, 253, 185}, {1288, 532, 220, 216}, {10, 783, 258, 218},   {270, 775, 238, 229},
        {520, 776, 235, 222},  {763, 773, 239, 232},  {1011, 781, 254, 219}, {1275, 767, 246, 242}};
    Bitmap atlas(size * 6, size * (memory ? 4 : 1));
    for (int i = memory ? 0 : 18; i < 24; ++i) {
        const auto b = bounds[i];
        if (b.x + b.w > sprites.w || b.y + b.h > sprites.h) throw std::runtime_error("Bad sprite bounds");
        double scale = (size - 4.) / std::max(b.w, b.h);
        int w = int(b.w * scale + .5), h = int(b.h * scale + .5);
        atlas.draw(sprites, b,
                   {i % 6 * size + (size - w) / 2, (memory ? i / 6 : 0) * size + (size - h) / 2, w, h});
    }
    atlas.write(out);
}
int main(int argc, char** argv) {
    if (argc != 4) return 2;
    const bool memory = string(argv[1]) == "memoriki", mac = string(argv[2]) == "mac";
    std::ofstream out(argv[3], std::ios::binary);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    Bitmap cover(memory ? "art/woodland.png" : "art/coast.png");
    Bitmap art(mac ? 1448 : 640, mac ? 1086 : 480);
    art.draw(cover, {0, 0, cover.w, cover.h}, {0, 0, art.w, art.h});
    art.write(out);
    avatars(out, mac ? 196 : 52);
    icons(out, mac ? 272 : 82, memory);
    std::cout << "Packed " << argv[3] << " " << out.tellp() << " bytes\n";
}
