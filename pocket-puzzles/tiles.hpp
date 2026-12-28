#pragma once
#include "canvas.hpp"
#include "game.hpp"
#include <tuple>

namespace pocket {
struct Layout {
    int cols, rows, w, h, gap, x, y;
    explicit Layout(int mode) {
        cols = columns(mode);
        rows = sizeOf(mode) / cols;
        gap = memory ? (cols == 6 ? 8 : 11) : 6;
        w = memory ? (cols == 6 ? 60 : 92) : 92;
        h = memory ? (rows == 3 ? 116 : (rows == 4 && cols == 6 ? 84 : w)) : 92;
        x = 218 - (cols * w + (cols - 1) * gap) / 2;
        y = 219 - (rows * h + (rows - 1) * gap) / 2;
    }
    Rect cell(int i) const { return {x + i % cols * (w + gap), y + i / cols * (h + gap), w, h}; }
};
inline Color blend(Color a, Color b, float t) {
    t = std::clamp(t, 0.f, 1.f);
    auto component = [&](int shift) {
        return uint32_t(.5f + ((a >> shift) & 255) * (1 - t) + ((b >> shift) & 255) * t) << shift;
    };
    return component(0) | component(8) | component(16);
}
enum class Finish { Back, Focus, Face, Found, Wood, Movable, Complete };
struct Paint {
    Color top, bottom, side, outline;
};
constexpr Paint paints[] = {
    {0x268981, 0x0e5b5a, 0x093739, 0x92ccaa}, {0xffd879, 0xf0a139, 0xa54f1b, 0x9c5621},
    {0xfff9df, 0xffe8b9, 0xb67e49, 0xd5aa66}, {0xd2efb7, 0x9dd8b1, 0x327568, 0x4c9c77},
    {0xffedd0, 0xefd0a5, 0xb37842, 0xd7a669}, {0xffdf84, 0xffb647, 0xc56925, 0xc77e37},
    {0xe7efc1, 0xb8deb5, 0x5a997f, 0x79ad85}};

// Reusable antialiased tile textures are built only when size or style changes.
// Lighting, bevel, wood grain and the foil stamp use local tile coordinates.
class Tiles {
    std::map<std::tuple<Finish, int, int>, Bitmap> cache;
    int density = 0;
    static double field(double dx, double dy, double w, double h, double r) {
        double x = std::abs(dx) - w + r, y = std::abs(dy) - h + r;
        return std::min(std::max(x, y), 0.) + std::hypot(std::max(x, 0.), std::max(y, 0.)) - r;
    }
    static float stamp(double x, double y, double d) {
        // A four-point star and a ring of seed shapes.
        double u = std::abs(x), v = std::abs(y);
        double l = std::sqrt(u) + std::sqrt(v);
        double star = (std::sqrt(.271) - l) * .55;
        double ring = .008 - std::abs(std::hypot(u, v) - .311);
        double jewel = .029 - std::hypot(u - .21, v - .21);
        double tick = .014 - std::hypot(u - .208, v - .086);
        double tick2 = .014 - std::hypot(v - .208, u - .086);
        double line = std::max({star, ring, jewel, tick, tick2});
        return std::clamp(float(line * d + .5), 0.f, 1.f);
    }
    static void paint(Bitmap& dst, SDL_Renderer* renderer, Finish style, int w, int h, int density) {
        auto p = paints[int(style)];
        bool back = style == Finish::Back || style == Finish::Focus;
        bool wood = style >= Finish::Wood;
        const double rad = w >= 80 ? 12. : 8., lip = wood ? 5. : 3.;
        int W = w * density, H = h * density;
        std::vector<uint8_t> pixels(W * H * 4);
        double step = 1. / density;
        unsigned noise = 734;
        for (int row = 0; row < H; ++row)
            for (int col = 0; col < W; ++col) {
                double x = (col + .5) * step - w * .5, y = (row + .5) * step - h * .5;
                double frontY = y + lip * .5, frontH = (h - lip) * .5;
                double outer = field(x, y, w * .5, h * .5, rad);
                double top = field(x, frontY, w * .5, frontH, rad);
                double t = (frontY + frontH) / (2 * frontH);
                double bend = std::sin(x * .102 + y * .042);
                double grain =
                    wood ? (.019 * std::sin(y * 1.68 + bend) + .039 * std::sin(y * .39 + bend)) : 0;
                noise = noise * 1664525u + 1013904223u;
                float random = (float(noise >> 8) / 16777216.f - .5f) * .08f;
                Color c = blend(p.top, p.bottom, float(t + grain * 2) + random);
                auto aa = [&](double f) { return std::clamp(float(f * density + .5), 0.f, 1.f); };
                c = blend(c, 0xffffff, aa(top + 1.55) * (t < .48 ? .54f : .15f));
                c = blend(c, p.outline,
                          aa((back ? .64 : .5) - std::abs(top + (back ? 4.2 : 3.3))) *
                              (back ? .85f : .48f));
                if (back) {
                    double u = x / w, v = frontY / w;
                    float foil = stamp(u, v, W);
                    double cx = std::abs(x) - (w * .5 - 10), cy = std::abs(frontY) - (frontH - 10);
                    float corner = aa(1.7 - std::abs(cx) - std::abs(cy));
                    Color accent = style == Finish::Back ? 0xffdf91 : 0x884324;
                    c = blend(c, accent, std::max(foil, corner));
                }
                c = blend(c, p.side, aa(top));
                uint8_t* q = pixels.data() + 4 * (row * W + col);
                q[0] = c >> 16;
                q[1] = c >> 8;
                q[2] = c;
                q[3] = uint8_t(aa(-outer) * 255 + .5);
            }
        dst.upload(renderer, pixels.data(), W, H);
    }

  public:
    const Bitmap& get(Canvas& v, Finish style, int w, int h) {
        if (v.density != density) {
            cache.clear();
            density = v.density;
        }
        auto [it, added] = cache.try_emplace(std::make_tuple(style, w, h));
        if (added) paint(it->second, v.renderer, style, w, h, density);
        return it->second;
    }
    // A real Y-axis rotation in perspective, with a shared projection for
    // the printed face and the card. Front and back meet edge-on.
    void turn(Canvas& v, const Bitmap& tex, Rect cell, double angle, int face = -1) {
        int side = cell.w - (cell.w >= 80 ? 16 : 10);
        double cs = std::cos(angle), sn = std::sin(angle);
        if (std::abs(cs) < .025) {
            if (face < 0) v.box({cell.x + cell.w / 2 - 1, cell.y, 3, cell.h}, paper, 250, 1);
            return;
        }
        if (std::abs(sn) < .001) {
            if (face < 0)
                v.image(tex, cell);
            else
                v.icon(face, cell.x + cell.w / 2, cell.y + cell.h / 2 - 1, side);
            return;
        }
        SDL_Vertex quad[4];
        const int tris[] = {0, 1, 2, 0, 2, 3};
        Uint8 lightness = Uint8(255 - 62 * std::abs(sn));
        for (int i = 0; i < 4; i++) {
            int u = i == 1 || i == 2, t = i >= 2;
            double dx = (u - .5) * (face < 0 ? cell.w : side),
                   dy = (t - .5) * (face < 0 ? cell.h : side) - (face < 0 ? 0 : 1);
            double k = 1. / (1. + dx * sn * (cs > 0 ? 1 : -1) / (cell.w * 5.5));
            float x = float(cell.x + cell.w * .5 + dx * std::abs(cs) * k);
            float y = float(cell.y + cell.h * .5 + dy * k);
            const float s = face < 0 ? float(u) : (face % 6 + u) / 6.f;
            const float z = face < 0 ? float(t) : (face / 6 + t) / 4.f;
            quad[i] = {{x, y}, {lightness, lightness, lightness, 255}, {s, z}};
        }
        if (SDL_RenderGeometry(v.renderer, tex.texture.get(), quad, 4, tris, 6)) {
            // Some minimal SDL drivers expose only rectangular texture copies.
            int width = std::max(1, int((face < 0 ? cell.w : side) * std::abs(cs)));
            int height = face < 0 ? cell.h : side;
            Rect dst{cell.x + (cell.w - width) / 2, cell.y + (cell.h - height) / 2, width, height};
            if (face < 0)
                v.image(tex, dst);
            else
                v.sprite(face, cell.x + cell.w / 2, cell.y + cell.h / 2 - 1, width, height);
        }
    }
    void cards(Canvas& v, Game& game) {
        const auto& g = game.round();
        const auto& a = game.animation;
        Layout layout(game.mode);
        for (int i = 0; i < sizeOf(game.mode); ++i) {
            Rect q = layout.cell(i);
            bool focus = g.cursor == i && game.page != Page::Victory;
            bool up = g.exposed(i), found = g.found(i);
            double angle = 0;
            int64_t elapsed = int64_t(a.clock) - (up ? a.turned[i] : a.closed[i]);
            int flip = up ? 300 : 235;
            if (elapsed >= 0 && elapsed < flip) {
                double p = double(elapsed) / flip;
                angle = pi * p * p * (3 - 2 * p);
                if (p < .5) up = !up;
            }
            if (found && a.change == Change::Match && a.age() < 360 && (i == a.first || i == a.second))
                q.y -= int(5 * std::sin(pi * a.age() / 360.));
            if (focus) {
                int radius = q.w >= 80 ? 16 : 12;
                v.box({q.x - 4, q.y - 5, q.w + 8, q.h + 8}, 0xffefb1, 255, radius);
                v.box({q.x - 2, q.y - 3, q.w + 4, q.h + 4}, 0xd97330, 255, radius - 2);
                --q.y;
            }
            int shadowW = std::max(3, int(q.w * std::abs(std::cos(angle))));
            v.box({q.x + (q.w - shadowW) / 2, q.y + 3, shadowW, q.h}, 0x001b1f, 119, 9);
            Finish f =
                up ? (found ? Finish::Found : Finish::Face) : (focus ? Finish::Focus : Finish::Back);
            turn(v, get(v, f, q.w, q.h), q, angle);
            if (up) turn(v, v.icons, q, angle, g.board[i] / 2);
            if (found) {
                int x = q.x + q.w - 11, y = q.y + q.h - 13;
                v.disk(x, y, 8, 0x187455);
                v.center(Fine, "✓", x, y - 1, 0xfffce1);
            }
        }
    }
    void fifteen(Canvas& v, Game& game, bool sample) {
        Layout layout(game.mode);
        const auto& a = game.animation;
        bool victory = game.page == Page::Victory;
        const auto& board = sample ? goal() : game.round().board;
        int gap = hole(board);
        v.box({10, 15, 416, 415}, 0x030c1b, 147, 23);
        v.box({10, 11, 416, 415}, 0x8c512f, 255, 22);
        v.box({10, 9, 416, 414}, 0xf4c079, 255, 22);
        v.box({12, 11, 412, 411}, 0xbb7541, 255, 21);
        v.box({15, 14, 406, 405}, 0x794125, 255, 18);
        v.box({17, 16, 402, 401}, 0x1a2536, 255, 16);
        v.box({18, 20, 400, 397}, 0x263951, 255, 14);
        auto draw = [&](int i, Rect q) {
            bool movable = adjacent(i, gap) && !sample && !victory;
            Finish f = movable ? Finish::Movable : victory ? Finish::Complete : Finish::Wood;
            v.box({q.x, q.y + 3, q.w, q.h}, 0x000817, 136, 12);
            v.image(get(v, f, q.w, q.h), q);
            string digit = to_string(board[i]);
            v.center(Number, digit, q.x + q.w / 2, q.y + q.h / 2 - 2, 0xfff7da);
            v.center(Number, digit, q.x + q.w / 2, q.y + q.h / 2 - 4, movable ? 0x733512 : 0x1b3656);
        };
        Rect empty = layout.cell(gap);
        if (!sample && !victory) {
            int x = empty.x + empty.w / 2, y = empty.y + empty.h / 2;
            bool no = int64_t(a.clock) - a.blocked < 130;
            for (int k = 0; k < 4; ++k) {
                int d = array<int, 4>{1, 4, -1, -4}[k];
                if (!adjacent(gap, gap + d)) continue;
                int dx = array<int, 4>{1, 0, -1, 0}[k], dy = array<int, 4>{0, 1, 0, -1}[k];
                double theta = k * pi / 2 + (game.prefs.moveTile ? pi : 0);
                v.shapes.direction(x + 22 * dx, y + 22 * dy, theta, no ? coral : gold);
            }
            v.gem(x, y, 4, no ? coral : gold);
        } else if (victory)
            v.icon(23, empty.x + 46, empty.y + 45, 60, 235);
        bool sliding = !sample && a.to >= 0 && a.age() < 118;
        for (int i = 0; i < 16; ++i)
            if (board[i] && (!sliding || i != a.to)) draw(i, layout.cell(i));
        if (sliding) {
            Rect from = layout.cell(a.from), to = layout.cell(a.to);
            double t = std::clamp(a.age() / 118., 0., 1.);
            t = t * (2. - t);
            to.x = std::lround(from.x + (to.x - from.x) * t);
            to.y = std::lround(from.y + (to.y - from.y) * t);
            draw(a.to, to);
        }
    }
};
} // namespace pocket
