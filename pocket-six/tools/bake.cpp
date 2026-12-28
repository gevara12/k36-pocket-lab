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
// Each game uses a small atlas. The first 24 frames are game figures.
// The observation games also use frames 24..47 from the cabinet.
static void icons(std::ofstream& out, int side, bool items) {
    Bitmap atlas(6 * side, (items ? 8 : 4) * side);
    for (int k = 0; k <= (items ? 1 : 0); k++) {
        Bitmap sheet(k ? "art/curios.png" : "art/critters.png");
        if (sheet.w != 1536 || sheet.h != 1024) throw std::runtime_error("Unexpected atlas dimensions");
        for (int i = 0; i < 24; i++) {
            int x = i % 6, y = i / 6;
            int a = x * 256, b = y * 256, u = a + 256, v = b + 256;
            if (!k && i == 4) v = 268;
            if (!k && i == 10) b = 268;
            if (k) {
                // Uneven gutters between the hand-painted objects.
                constexpr int left[4][7] = {{0, 251, 531, 782, 1004, 1305, 1536},
                                            {0, 257, 527, 772, 1006, 1290, 1536},
                                            {0, 265, 476, 773, 1034, 1294, 1536},
                                            {0, 240, 507, 760, 990, 1260, 1536}};
                constexpr int ys[5] = {0, 261, 516, 750, 1024};
                a = left[y][x];
                u = left[y][x + 1];
                b = ys[y];
                v = ys[y + 1];
            }
            int lo = u, top = v, hi = a, bottom = b;
            for (int iy = b; iy < v; ++iy)
                for (int ix = a; ix < u; ++ix)
                    if (sheet.data[4 * (ix + iy * sheet.w) + 3] >= 80) {
                        lo = std::min(lo, ix);
                        top = std::min(top, iy);
                        hi = std::max(hi, ix + 1);
                        bottom = std::max(bottom, iy + 1);
                    }
            if (lo >= hi || top >= bottom) throw std::runtime_error("Empty sprite");
            lo = std::max(a, lo - 2);
            top = std::max(b, top - 2);
            hi = std::min(u, hi + 2);
            bottom = std::min(v, bottom + 2);
            int w = hi - lo, h = bottom - top;
            double scale = (side - 4.) / std::max(w, h);
            int dw = int(w * scale + .5), dh = int(h * scale + .5);
            atlas.draw(sheet, {lo, top, w, h},
                       {x * side + (side - dw) / 2, (y + 4 * k) * side + (side - dh) / 2, dw, dh});
        }
    }
    atlas.write(out);
}
static void desktopIcon(int n, const string& file) {
    Bitmap src("art/apps.png"), dst(1024, 1024);
    if (src.w != 1536 || src.h != 1024) throw std::runtime_error("Bad app icon grid");
    dst.draw(src, {std::array<int, 3>{10, 515, 1021}[n % 3], n < 3 ? 9 : 511, 505, 505},
             {74, 74, 876, 876});
    if (!stbi_write_png(file.c_str(), 1024, 1024, 4, dst.data.data(), 4096))
        throw std::runtime_error("App icon");
}
int main(int argc, char** argv) {
    if (argc != 5) return 2;
    const string game = argv[1], target = argv[2], directory = argv[3];
    const bool mac = target == "mac";
    const string path = directory + "/" + game + "-" + target + ".art";
    std::ofstream out(path, std::ios::binary);
    out.exceptions(std::ios::badbit | std::ios::failbit);
    Bitmap cover(("art/" + game + ".png").c_str());
    Bitmap art(mac ? 1448 : 640, mac ? 1086 : 480);
    art.draw(cover, {0, 0, cover.w, cover.h}, {0, 0, art.w, art.h});
    art.write(out);
    avatars(out, mac ? 196 : 52);
    icons(out, mac ? 226 : 112, game == "changes" || game == "oddity");
    if (mac) desktopIcon(std::stoi(argv[4]), directory + "/" + game + "-icon.png");
    std::cout << "Packed " << path << " " << out.tellp() << " bytes\n";
}
