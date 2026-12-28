#pragma once
namespace pocket::lesson {
constexpr Color steel = 0x375978, iron = 0x142b47, brass = 0xe79037;

inline void harbour(View &ui, uint64_t ms) {
    auto &v = ui.v;
    v.box({8, 62, 624, 258}, 0x3c7190);
    for (int i = 0; i < 8; ++i)
        v.box({8, 96 + 23 * i, 624, 23}, 0xffb474, 18 + 17 * i);
    v.glow(549, 196, 80, 80, amber, 160);
    v.disk(549, 196, 32, 0xffdb92);
    for (int x : {48, 173, 394, 510}) {
        int y = 122 + (x % 67);
        int drift = int(6 * std::sin(ms * .0005 + x));
        v.box({x + drift, y, 70, 8}, light, 70, 4);
        v.box({x + drift + 15, y - 7, 32, 7}, light, 70, 4);
    }
    for (int i = 0; i < 18; ++i) {
        int h = 11 + (i * 37) % 41;
        int x = 8 + i * 34;
        v.box({x, 267 - h, 36, h}, 0x486179, 220);
        if (i % 4 == 0)
            v.box({x + 5, 243 - h, 7, 26}, 0x486179);
    }
    v.box({8, 267, 624, 53}, 0x256583);
    for (int i = 0; i < 14; ++i) {
        int dx = int(6 * std::sin(ms * .002 + i));
        v.box({25 + (i * 53) % 556 + dx, 269 + (i * 13) % 48, 28, 2}, aqua, 90, 1);
        v.box({522 + (i * 7) % 53 - dx, 269 + i * 3, 19, 2}, gold, 127, 1);
    }
    v.box({8, 294, 624, 26}, iron);
    v.box({8, 294, 624, 5}, steel);
    for (int i = 0; i < 12; ++i)
        v.box({23 + 51 * i, 303, 26, 7}, brass, 220, 2);
}
inline void tower(View &ui, int x, int y, int w) {
    auto &v = ui.v;
    v.box({x - w, y, 2 * w, 294 - y}, iron);
    for (int h = y; h < 268; h += 25) {
        ui.stroke(x - w + 2, h, x + w - 2, h + 22, 3, steel);
        ui.stroke(x + w - 2, h, x - w + 2, h + 22, 3, steel);
    }
    for (int side : {-1, 1})
        v.box({x + side * w - 2, y, 5, 294 - y}, amber);
    v.box({x - w - 10, 281, 2 * w + 21, 14}, steel, 255, 4);
    v.box({x - w - 7, 282, 2 * w + 15, 3}, gold);
}
inline void container(View &ui, int x, int y, int kg, bool active) {
    auto &v = ui.v;
    if (active)
        v.box({x - 34, y - 3, 68, 42}, light, 255, 6);
    v.box({x - 31, y, 62, 36}, 0x913f38, 255, 4);
    v.box({x - 29, y + 2, 58, 28}, 0xdd6044, 255, 2);
    for (int i = -2; i <= 2; ++i)
        v.box({x + 11 * i - 2, y + 3, 4, 25}, coral, 127, 2);
    v.box({x - 24, y + 7, 48, 22}, 0x542535, 250, 4);
    v.center(Tag, to_string(kg) + tr(" кг"), x, y + 17, light, 46);
}
inline void balanceScene(View &ui, const Lab &r, uint64_t ms) {
    auto &v = ui.v;
    auto b = balance(r);
    bool pans = r.mode == 0;
    int y = 139, pitch = pans ? 208 : 33;
    double tilt = std::clamp(.46 * b.difference() / (b.left * b.a + b.right * b.b), -.138, .138);
    auto px = [&](int i) { return 320 + int(std::round(pitch * i * std::cos(tilt))); };
    auto py = [&](int i) { return y + int(std::round(pitch * i * std::sin(tilt))); };
    int end = pans ? 1 : 8;
    tower(ui, 320, y, pans ? 26 : 15);
    for (int j = -end; j < end; ++j) {
        ui.stroke(px(j), py(j), px(j + 1), py(j + 1), 14, iron);
        ui.stroke(px(j), py(j) - 3, px(j + 1), py(j + 1) - 3, 6, gold);
        if (!pans)
            v.disk(px(j), py(j), 3, steel);
    }
    v.disk(px(end), py(end), 6, iron);
    v.disk(320, y, 17, iron);
    v.disk(320, y, 12, b.difference() ? amber : mint);
    v.disk(320, y, 6, steel);
    for (int i : {-b.a, b.b}) {
        bool left = i < 0;
        int x = px(i), top = py(i), tray = top + 102;
        int role = left ? 0 : 1;
        bool active = r.cursor == role;
        if (!pans) {
            ui.stroke(x, top, x, tray - 48, 3, iron);
            ui.stroke(x, tray - 48, x - 23, tray - 33, 3, iron);
            ui.stroke(x, tray - 48, x + 23, tray - 33, 3, iron);
            v.box({x - 23, top - 37, 46, 23}, iron, 255, 6);
            v.center(Tag, to_string(std::abs(i)) + tr(" м"), x, top - 26, active ? gold : light, 44);
            active = r.cursor == role + 2;
        } else {
            for (int side : {-1, 1})
                ui.stroke(x, top, x + side * 64, tray, 3, iron);
            active = left ? r.cursor < 2 : r.cursor == 2;
        }
        v.disk(x, top, 9, iron);
        v.disk(x, top, 5, !pans && r.cursor == role ? mint : gold);
        if (!left)
            container(ui, x, tray - 36, b.right, active);
        else if (!pans) {
            v.box({x - 31, tray - 35, 62, 35}, active ? light : iron, 255, 6);
            v.box({x - 28, tray - 32, 56, 28}, steel, 255, 4);
            v.center(Tag, to_string(b.left) + tr(" кг"), x, tray - 18, light, 53);
        } else {
            for (int type = 0; type < 2; ++type) {
                int n = r.s[type];
                int w = type ? 25 : 15;
                for (int k = 0; k < n; ++k) {
                    int gx = x + (type ? -32 : 23) + (k % 3 - 1) * w;
                    int gy = tray - 11 - 11 * (k / 3);
                    v.box({gx - w / 2, gy, w - 1, 11}, iron, 255, 3);
                    v.box({gx - w / 2 + 1, gy + 1, w - 3, 8}, type ? aqua : gold, 255, 2);
                    v.box({gx - 3, gy + 3, 6, 4}, iron, 128, 2);
                }
            }
        }
        v.box({x - (pans ? 69 : 33), tray, pans ? 138 : 66, 7}, active ? mint : iron, 255, 3);
        if (pans) {
            v.box({x - 39, tray + 8, 78, 25}, iron, 255, 5);
            v.center(Action, to_string(left ? b.left : b.right) + tr(" кг"), x, tray + 20, light, 74);
        }
    }
    v.box({205, 69, 230, 27}, iron, 240, 10);
    v.center(Tag,
             b.difference() == 0  ? tr("Равновесие")
             : b.difference() > 0 ? tr("Перевес слева")
                                  : tr("Перевес справа"),
             320, 82, b.difference() ? gold : mint, 224);
    v.disk(320, 271, 5, b.difference() ? coral : mint, 195 + int(60 * std::sin(ms * .004)));
}

inline void sheave(Canvas &v, int x, int y, int size, double angle) {
    v.disk(x, y, size + 1, light);
    v.disk(x, y, size, iron);
    v.disk(x, y, size - 3, brass);
    v.disk(x, y, 3, iron);
    v.disk(x + int(.53 * size * std::cos(angle)), y + int(.53 * size * std::sin(angle)), 2, light);
}
inline void hoistScene(View &ui, const Lab &r) {
    auto &v = ui.v;
    auto h = hoist(r);
    int cx = 362, first = cx - 10 * h.n, top = 110;
    double height = h.strong() ? h.height() : 0.;
    // Fit the full trial travel above the dock. The ruler and target share a scale.
    double scale = 92. / std::max(height, double(h.target));
    int y = 237 - int(std::round(scale * height));
    int mark = 237 - int(std::round(scale * h.target));
    tower(ui, 123, 82, 24);
    for (int i = 0; i < 11; ++i) {
        int x = 57 + 40 * i;
        ui.stroke(x, 91, x + 20, 71, 5, brass);
        ui.stroke(x + 20, 71, x + 40, 91, 5, brass);
    }
    v.box({54, 68, 447, 6}, gold);
    v.box({54, 88, 447, 7}, amber);
    v.box({84, 95, 78, 66}, iron, 255, 7);
    v.box({90, 101, 66, 43}, steel, 255, 5);
    int shaft = r.mode == 2 ? 17 : 13 + h.torque / 5;
    auto cable = [&](int x1, int y1, int x2, int y2) {
        ui.stroke(x1, y1, x2, y2, 5, iron);
        ui.stroke(x1, y1, x2, y2, 2, light);
    };
    cable(123, top - 10, first, top - 10);
    sheave(v, 123, top - 10 + shaft, shaft, h.strong() ? h.cable * .97 : 0.);
    int count = std::max(1, h.n / 2);
    for (int k = 0; k < count; ++k) {
        int x = first + 40 * k;
        cable(x + 10, top, x + 10, y);
        sheave(v, x, top, 10, (h.cable - 2 * k * height) * 1.2);
        if (h.n == 1)
            break;
        cable(x + 30, top, x + 30, y);
        sheave(v, x + 20, y, 10, -height * (h.n - 2 * k - 1) * 1.2);
    }
    if (h.n > 1) {
        v.box({first + 10, y - 3, h.n * 20 - 19, 6}, iron, 255, 3);
        v.disk(first + 20 * h.n - 10, 95, 5, iron);
    }
    ui.stroke(cx, y, cx - 26, y + 18, 3, iron);
    ui.stroke(cx, y, cx + 26, y + 18, 3, iron);
    v.disk(cx, y, 4, gold);
    container(ui, cx, y + 18, h.mass, r.lab && r.cursor == controlCount(r) - 1);
    v.box({289, 291, 146, 3}, gold);
    v.box({452, 142, 4, 149}, iron);
    for (int i = 0; i <= 10; ++i)
        v.box({450, 290 - 14 * i, i % 2 ? 10 : 16, 2}, iron);
    v.box({430, y + 52, 25, 4}, h.strong() ? light : coral);
    v.box({448, mark + 52, 24, 4}, mint);
    v.box({473, mark + 41, 79, 26}, iron, 255, 6);
    v.center(Tag, to_string(h.target) + tr(" м"), 512, mark + 53, mint, 75);
    v.box({22, 174, 204, 94}, iron, 244, 10);
    v.center(Tag, r.mode == 2 ? tr("Тяга на тросе") : tr("Тяга лебёдки"), 124, 192, light, 194);
    v.center(Stat, to_string(h.capacity()) + tr(" Н"), 124, 218, h.strong() ? mint : coral, 194);
    v.box({35, 234, 178, 7}, steel, 255, 3);
    v.box({35, 234, std::min(178, int(178 * h.pull() / h.capacity())), 7}, h.strong() ? mint : coral, 255, 3);
    v.center(Fine, h.strong() ? to_string(h.n) + " × " + num(h.pull()) + tr(" Н") : tr("Тяги мало"), 124, 253, light,
             189);
    v.box({485, 74, 133, 51}, iron, 245, 6);
    v.center(Fine, r.mode == 2 ? tr("Несущие ветви") : tr("Цена в монетах"), 551, 88, light, 128);
    if (r.mode == 2)
        v.center(Action, to_string(h.n), 551, 110, gold);
    else
        v.center(Tag, to_string(h.torque) + " + 4 × " + to_string(h.n) + " = " + to_string(h.price()), 551,
                 110, h.price() > h.limit ? coral : mint, 126);
}
inline void draw(View &ui, const Lab &r, uint64_t ms) {
    harbour(ui, ms);
    if (r.mode < 2)
        balanceScene(ui, r, ms);
    else
        hoistScene(ui, r);
}
} // namespace pocket::lesson
