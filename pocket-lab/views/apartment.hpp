#pragma once
namespace pocket {
namespace flat {
constexpr Color cable[] = {0xffca59, 0x64dfd4, 0x7bb9ff, 0xff9982, 0xc69af9, 0xade184, 0xf9a0c5, 0xf6dfae};
inline string period(const Job &j, int time) {
    return j.scenarios == 1 ? tr("Все включены") : tr(times[time]);
}
inline string scheduleText(int mask) {
    string s;
    for (int t = 0; t < 4; t++)
        s += string((mask & (1 << t)) ? array<const char *, 4>{tr("У"), tr("Д"), pick("E","В","晚"), pick("N","Н","夜")}[t] : "·");
    return s;
}
inline void furniture(Canvas &v, int n, int x, int y, int a) {
    auto box = [&](int dx, int dy, int w, int h, Color c, int rad = 3) {
        v.box({x + dx, y + dy, w, h}, c, a, rad);
    };
    auto disk = [&](int dx, int dy, int r, Color c) { v.disk(x + dx, y + dy, r, c, a); };
    constexpr Color wood = 0xc9905c;
    box(-32, 15, 68, 5, deep);
    switch (n) {
    case 0: // couch
        box(-31, -13, 62, 27, 0x6d5679, 7);
        for (int i = -1; i <= 1; i++)
            box(i * 17 - 8, -10, 16, 17, 0xbc96c8);
        box(-33, 2, 66, 11, 0x876098);
        box(-26, 1, 52, 9, 0xe2bcce);
        break;
    case 1:
    case 2:
        box(-29, -14, 58, 30, wood, 6);
        box(-26, -11, 52, 21, paper);
        box(-22, -11, 13, 10, light);
        box(-7, -12, 32, 22, n == 1 ? 0x77adce : 0x79c7a1);
        box(-5, -8, 28, 3, light);
        box(-27, 11, 54, 5, 0x926848);
        break;
    case 3:
        box(-34, -12, 68, 27, wood);
        box(-34, -13, 68, 9, paper);
        box(-30, -10, 27, 24, 0x27566e);
        for (int i = 0; i < 2; i++)
            disk(-23 + 13 * i, -5, 4, quiet);
        box(-27, 2, 21, 9, deep);
        box(3, -10, 24, 9, quiet);
        box(5, -9, 19, 6, 0x5991b8);
        break;
    case 4:
        box(-33, -14, 64, 28, wood);
        for (int i = 0; i < 3; i++) {
            box(-30 + 20 * i, -11, 18, 23, 0xae734d);
            disk(-17 + 20 * i, 0, 2, paper);
        }
        break;
    case 5:
        box(-32, -11, 63, 26, 0xbed8df, 9);
        box(-30, -14, 59, 22, light, 10);
        box(-25, -10, 50, 15, 0x83d6f4, 8);
        disk(18, -5, 3, quiet);
        break;
    }
}
// Small original appliance glyphs drawn on the schematic, not menu controls.
inline void symbol(Canvas &v, int id, int x, int y, Color c) {
    if (id % 3 == 0) {
        v.glow(x, y - 3, 24, 24, c, 60);
        v.disk(x, y - 3, 11, c);
        v.disk(x, y - 3, 8, night);
        for (int a : {-1, 1})
            for (int j = 0; j < 5; ++j)
                v.box({x + a * j - 1, y - 4 - j, 2, 3}, c);
        v.box({x - 6, y + 9, 12, 3}, c);
        v.box({x - 4, y + 13, 8, 2}, c);
    } else {
        v.box({x - 13, y - 13, 26, 26}, c, 255, 6);
        v.disk(x, y, 10, night);
        v.disk(x - 4, y, 2, c);
        v.disk(x + 4, y, 2, c);
    }
}
inline void renderMap(View &u, const Studio &a, const Design &d) {
    auto &v = u.v;
    const auto &j = a.job();
    int w = array<int, 3>{204, 269, 352}[a.zoom], h = array<int, 3>{137, 178, 230}[a.zoom];
    int ox = std::clamp(320 - (a.room % 3) * w - w / 2, 626 - 3 * w, 14);
    int oy = std::clamp(207 - (a.room / 3) * h - h / 2, 344 - 2 * h, 70);
    Rect clip{10, 66, 620, 283};
    SDL_RenderSetClipRect(v.renderer, &clip);
    for (int i = 0; i < locations; i++) {
        int x = ox + i % 3 * w, y = oy + i / 3 * h;
        bool sel = i == a.room;
        v.box({x + 3, y + 6, w - 4, h - 3}, 0x030d18, 255, 8);
        v.box({x, y, w - 4, h - 5}, sel ? gold : rule, j.count[i] ? 255 : 80, 6);
        v.box({x + 3, y + 3, w - 10, h - 11},
              j.count[i] ? array<Color, 6>{0x294f55, 0x3e4864, 0x354e52, 0x5c493f, 0x4b444b, 0x284b67}[i]
                         : night,
              255, 4);
        if (!j.count[i]) {
            v.center(Tag, tr(rooms[i]), x + w / 2, y + h / 2, rule, w - 20);
            continue;
        }
        for (int k = 1; k < w / 19; k++)
            v.box({x + 5 + k * 18, y + 5, 1, h - 15}, 0xf4e6cc, 15);
        v.box({x + 7, y + 7, w - 18, 28}, sel ? gold : night, 250, 4);
        v.text(Tag, to_string(i + 1) + "  " + tr(rooms[i]), x + 15, y + 21, sel ? ink : light, LeftAligned,
               w - 65);
        int n = 0;
        for (int m = 0; m < j.count[i]; m++)
            n += d.line(i * 3 + m) >= 0;
        v.right(Fine, to_string(n) + "/" + to_string(j.count[i]), x + w - 19, y + 21, sel ? ink : mint, 39);
        furniture(v, i, x + w / 2, y + 39 + (h - 86) / 2, 255);
        int branch = y + h - 52;
        for (int m = 0; m < j.count[i]; m++) {
            int idx = 3 * i + m, g = d.line(idx), px = x + (2 * m + 1) * (w - 4) / (2 * j.count[i]);
            Color c = g >= 0 ? cable[g] : quiet;
            v.box({px - 1, branch, 2, 17}, c);
            v.disk(px, branch, 4, c);
            v.box({px - 24, y + h - 38, 48, 24}, g < 0 ? night : c, 255, 5);
            v.center(Tag, label(g), px, y + h - 26, g < 0 ? coral : ink, 43);
        }
    }
    SDL_RenderSetClipRect(v.renderer, nullptr);
    int wired = 0, total = 0;
    for (int i = 0; i < nodes; ++i)
        if (j.exists(i)) {
            ++total;
            wired += d.wiring[i] > 0;
        }
    v.text(Action, tr(rooms[a.room]), 18, 371, light);
    v.center(Tag, tr("Точек ") + to_string(wired) + " / " + to_string(total), 303, 371, quiet);
    v.right(Tag, tr("Масштаб ") + to_string(array<int, 3>{100, 132, 172}[a.zoom]) + "%", 621, 371, gold);
    v.center(Tag, portableKeys(tr("Стрелки выбирают комнату    L1 и R1 меняют масштаб")), 320, 410, quiet, 607);
    u.footer({{A, tr("Комната")}, {X, tr("Щиток")}, {Y, tr("Проверить")}, {Select, tr("Помощь")}, {B, tr("Назад")}});
}
// One row per load. Repeated feed identifiers share a junction on the left,
// and the return conductor is common on the right. Each timestamp changes
// the switch position, independently of whether the board can supply it.
inline void roomCircuit(View &u, const Studio &a, const Design &d, const Board &b) {
    auto &v = u.v;
    const Job &j = a.job();
    const Supply supply(j, d, b, a.time);
    const int count = j.count[a.room], base = a.room * 3;
    int requested = 0, actual = 0;
    array<int, 3> order = {base, base + 1, base + 2};
    // Keep the display order stable except when contacts need to be adjacent.
    if (count == 3 && d.line(base) >= 0 && d.line(base) == d.line(base + 2) &&
        d.line(base) != d.line(base + 1))
        std::swap(order[1], order[2]);
    v.box({12, 68, 616, 272}, cloth, 255, 13);
    v.text(Stat, tr(rooms[a.room]), 30, 95, light);
    v.right(Tag, period(j, a.time), 607, 94, aqua);
    int y0 = 218 - 35 * (count - 1);
    v.box({584, y0 - 1, 4, 70 * (count - 1) + 3}, quiet);
    for (int row = 0; row < count; row++) {
        int i = order[row], g = d.line(i), y = y0 + row * 70;
        bool switchOn = inUse(j, d, i, a.time), wired = g >= 0, powered = supply.active(g),
             on = powered && switchOn;
        if (switchOn)
            requested += d.watts(i);
        if (on)
            actual += d.watts(i);
        Color paint = wired ? cable[g] : quiet;
        Color source = powered ? paint : rule;
        Color sink = on ? paint : rule;
        if (!wired || row == 0 || d.line(order[row - 1]) != g) {
            int last = row;
            while (wired && last + 1 < count && d.line(order[last + 1]) == g)
                ++last;
            int cy = y + 35 * (last - row);
            v.box({23, cy - 22, 72, 44}, wired ? paint : deep, 255, 9);
            v.center(Action, wired ? label(g) : "—", 59, cy - 8, wired ? ink : light, 65);
            v.center(Fine, wired ? card(d.limit[g]) : tr("Линия"), 59, cy + 10, wired ? ink : quiet, 64);
            if (wired) {
                v.box({95, cy - 1, 18, 3}, source);
                v.box({111, y, 3, 70 * (last - row) + 2}, source);
            }
        }
        if (wired) {
            v.box({112, y - 1, 28, 3}, source);
            v.disk(112, y, 4, source);
        }
        v.disk(141, y, 4, paint);
        v.disk(166, y, 4, paint);
        u.stroke(141, y, 166, y - (switchOn ? 0 : 15), 3, switchOn ? paint : quiet);
        v.box({169, y - 1, 22, 3}, sink);
        v.box({544, y - 1, 42, 3}, sink);
        v.disk(586, y, 5, on ? mint : quiet);
        v.box({189, y - 29, 356, 58}, on ? paint : deep, 255, 8);
        v.box({191, y - 27, 352, 54}, night, 255, 7);
        symbol(v, i, 216, y, on ? gold : quiet);
        v.text(Action, tr(loads[i].name), 240, y - 10, on ? light : quiet, LeftAligned, 161);
        v.text(Fine,
               !wired      ? tr("Нет линии")
               : !switchOn ? tr("Выключено")
               : on        ? tr("Работает")
                           : tr("Нет питания"),
               240, y + 11,
               !wired ? coral
               : on   ? mint
                      : quiet,
               LeftAligned, 161);
        v.right(Tag, power(d.watts(i)), 531, y - 10, light, 117);
        v.right(Fine, amps(on ? d.watts(i) : 0), 531, y + 11, on ? mint : quiet, 117);
    }
    v.center(Action, tr("Нужно ") + power(requested) + tr("    ·    Потребление ") + power(actual), 320, 363,
             actual == requested ? mint : gold, 610);
    v.center(Tag, portableKeys(tr("Стрелки меняют комнату    L1 и R1 смену    A линии")), 320, 407, quiet, 604);
    u.footer({{A, tr("Изменить")}, {X, tr("Щиток")}, {Y, tr("Проверить")}, {B, tr("План")}});
}
inline void renderRoom(View &u, const Studio &a, const Design &d, const Board &b) {
    auto &v = u.v;
    const auto &j = a.job();
    if (!a.editing)
        return roomCircuit(u, a, d, b);
    int n = j.count[a.room];
    Supply supply(j, d, b, a.time);
    v.box({13, 70, 614, 262}, cloth, 255, 13);
    v.text(Stat, tr(rooms[a.room]), 32, 95, light);
    v.right(Tag, period(j, a.time), 602, 95, aqua);

    for (int k = 0; k < n; k++) {
        int i = 3 * a.room + k, g = d.line(i);
        int y = 150 + k * 65;
        bool active = a.item == k;
        bool correct = g >= 0 && (a.freePlay() || j.family(g) == j.role(i));
        Color c = g < 0 ? quiet : cable[g];
        bool on = supply.active(g) && inUse(j, d, i, a.time);
        v.box({66, y - 28, 540, 57}, active ? gold : deep, 255, 8);
        v.box({68, y - 26, 536, 53}, night, 255, 7);
        v.box({49, y - 2, 30, 4}, c);
        v.disk(43, y, 13, c);
        v.center(Fine, label(g), 43, y, ink);
        symbol(v, i, 94, y, on ? gold : quiet);
        v.text(Action, tr(loads[i].name), 121, y - 10, active ? gold : light, LeftAligned, 154);
        v.text(Fine, j.scenarios == 1 ? tr("Включено") : scheduleText(d.schedule(i)), 121, y + 12, quiet);
        v.center(Tag, power(d.watts(i)), 333, y - 10, active && a.editField == 1 ? gold : light, 114);
        v.center(Fine, amps(d.watts(i)), 333, y + 12, quiet, 110);
        v.box({408, y - 17, 67, 34}, g < 0 ? cloth : c, 255, 9);
        v.center(Action, label(g), 441, y, g < 0 ? light : ink);
        v.text(Tag, a.freePlay() ? (g < 0 ? tr("Свободно") : tr(families[j.family(g)])) : tr(families[j.role(i)]), 487,
               y - 10, correct ? mint : coral, LeftAligned, 111);
        v.text(Fine,
               g < 0                     ? tr("Без линии")
               : !correct                ? tr("Смени линию")
               : !inUse(j, d, i, a.time) ? tr("Ожидание")
               : on                      ? tr("Работает")
                                         : tr("Нет тока"),
               487, y + 12, quiet, LeftAligned, 111);
    }
    if (n < 3)
        v.center(Read,
                 n == 1 ? tr("Выбери люстру. Подключи её к Л1 и открой щиток.")
                        : tr("Цвет и номер показывают линию на щитке."),
                 320, 286, quiet, 547);
    {
        if (a.freePlay())
            v.center(Action,
                     array<string, 3>{tr("Выбор линии"), tr("Мощность прибора"),
                                      tr("Смены · утро, день, вечер, ночь")}[a.editField],
                     320, 357, gold, 590);
        else {
            int type = j.role(a.index()), start = j.first(type);
            string text = string(tr("Группа «")) + tr(families[type]) + "»     ";
            for (int i = 0; i < j.groups[type]; i++)
                text += label(i + start) + "   ";
            v.center(Action, text, 320, 359, gold, 594);
        }
        v.center(Tag,
                 portableKeys(a.freePlay() ? tr("↑↓ прибор   ←→ значение   L1 и R1 параметр")
                                           : tr("↑↓ выбери прибор     ←→ назначь линию    B к комнатам")),
                 320, 406, quiet, 597);
    }
    u.footer({{A, tr("Сменить")}, {X, tr("Щиток")}, {Y, tr("Проверить")}, {B, tr("Готово")}});
}

inline void renderShield(View &u, const Studio &a, const Design &d, const Board &b) {
    auto &v = u.v;
    const auto &j = a.job();
    v.text(Tag, tr("Линия"), 22, 79, quiet);
    v.center(Tag, period(j, a.time), 252, 79, quiet, 131);
    v.center(Tag, tr("Пик"), 392, 79, quiet);
    v.center(Tag, tr("Лимит"), 506, 79, gold);
    v.center(Fine, tr("Потолок"), 586, 79, quiet);
    for (int row = 0; row <= j.size(); row++) {
        int g = row ? row - 1 : lines;
        const Demand &demand = b[g];
        int peak = demand.peak(), limit = d.limit[g];
        bool selected = a.row == row;
        Color fg = peak > cards[limit] * volts              ? coral
                   : demand.need() == limit && demand.count ? mint
                                                            : quiet;
        int y = 106 + 29 * row;
        v.box({10, y - 13, 620, 27}, selected ? cloth : row % 2 ? night : deep, 255, 5);
        if (selected)
            v.box({10, y - 12, 4, 25}, gold);
        v.box({21, y - 8, 7, 16}, row ? cable[g] : gold, 255, 2);
        v.text(Tag, row ? label(g) + "  " + tr(families[j.family(g)]) : tr("Общий ввод"), 36, y, light, LeftAligned,
               143);
        v.center(Tag, power(demand.value[a.time]), 252, y, quiet, 125);
        v.center(Tag, power(peak), 392, y, fg, 106);
        v.box({467, y - 11, 79, 22}, selected ? gold : cloth, 255, 6);
        v.center(Tag, card(limit), 506, y, selected ? ink : light, 72);
        v.center(Fine, to_string(a.freePlay() ? 80 : ceiling(j, g)) + tr(" А"), 585, y, quiet, 68);
    }
    if (j.size() < 7) {
        int y = 147 + 29 * j.size();
        v.text(Tag, tr("Задай каждому выходу и вводу наименьший подходящий лимит."), 19, y, gold, LeftAligned,
               597);
        v.text(Read, tr("Подели пиковую мощность на 230 В. Проверь все смены."), 19, y + 25, light, LeftAligned,
               596);
    }
    int g = a.bus();
    const Demand &demand = b[g];
    int peak = demand.peak();
    string peakText = period(j, demand.when()) + "   " + power(peak) + tr(" / 230 В ≈ ") + amps(peak);
    v.text(Tag, peakText, 15, 376, light, LeftAligned, 403);
    v.right(Tag,
            j.budget ? tr("Смета ") + to_string(d.totalCost(j)) + " / " + to_string(budget(a.level))
                     : tr("Точек ") + to_string(demand.count),
            621, 376, j.budget && d.totalCost(j) > budget(a.level) ? coral : gold, 180);
    v.center(Tag, portableKeys(tr("↑↓ строка    ←→ лимит    L1 и R1 смена    SELECT помощь")), 320, 411, quiet,
             613);
    u.footer({{A, tr("Лимит")}, {X, tr("Схема")}, {Y, tr("Проверить")}, {B, tr("План")}});
}
inline void renderDiagram(View &u, const Studio &a, const Design &d, const Board &b) {
    auto &v = u.v;
    const auto &j = a.job();
    // Snap the viewport to complete rows, including the first and last labels.
    int gap = array<int, 3>{34, 54, 88}[a.zoom], x0 = 142;
    int visible = std::min(j.size(), array<int, 3>{8, 5, 3}[a.zoom]);
    int start = std::clamp(a.row - 1 - visible / 2, 0, j.size() - visible), end = start + visible;
    int top = 211 - (visible - 1) * gap / 2;
    const Supply supply(j, d, b, a.time, a.trip);
    bool powered = supply.powered;
    int mainW = supply.feeder;
    Rect clip{10, 65, 620, 292};
    SDL_RenderSetClipRect(v.renderer, &clip);
    v.box({20, 134, 105, 152}, cloth, 255, 12);
    v.center(Tag, tr("Ввод"), 72, 157, a.bus() == lines ? gold : quiet);
    v.center(Action, tr("230 В"), 72, 184, light);
    v.center(Tag, amps(powered ? mainW : 0), 72, 214, powered ? mint : coral, 98);
    v.center(Tag, card(d.limit[lines]), 72, 248, gold);
    v.center(Fine,
             a.trip == lines ? tr("Разрыв")
             : powered       ? tr("Питание")
                             : tr("Отключён"),
             72, 269, powered ? mint : coral, 94);
    Color rail = powered ? mint : rule;
    v.box({124, 209, 20, 4}, rail);
    int railStart = start ? 74 : top, railEnd = end < j.size() ? 348 : top + (visible - 1) * gap;
    v.box({x0 - 1, railStart, 4, railEnd - railStart + 3}, rail);
    if (start)
        v.center(Tag, "↑", x0, 75, light);
    if (end < j.size())
        v.center(Tag, "↓", x0, 347, light);
    if (visible < j.size())
        v.center(Fine, label(start) + " – " + label(end - 1), 72, 110, quiet, 115);
    v.center(Fine, array<string, 3>{"100%", "160%", "260%"}[a.zoom], 72, 311, quiet);
    for (int g = start; g < end; g++) {
        int y = top + (g - start) * gap;
        int demand = b[g].value[a.time];
        bool closed = supply.closed[g];
        Color c = closed && powered ? cable[g] : rule;
        if (g == a.bus())
            v.box({153, y - gap / 2 + 1, 469, gap - 2}, cloth, 255, 6);
        v.disk(x0, y, 4, rail);
        v.box({x0, y - 1, 24, 3}, rail);
        u.stroke(166, y, 192, y - (closed ? 0 : 11), 3, closed ? gold : coral);
        v.disk(166, y, 4, gold);
        v.disk(192, y, 4, gold);
        v.box({195, y - 1, 22, 3}, c);
        v.box({216, y - 13, 125, 26}, cable[g], 255, 5);
        v.text(Tag, label(g), 223, y, ink);
        v.right(Tag, card(d.limit[g]), 330, y, ink, 72);
        v.center(Tag, closed && powered ? amps(demand) : tr("0 А"), 386, y,
                 demand > volts * cards[d.limit[g]] ? coral : light, 75);
        int count = b[g].count;
        if (!count) {
            v.center(Fine, tr("Нет приборов"), 523, y, quiet);
            continue;
        }
        int slot = 0;
        for (int i = 0; i < nodes; i++)
            if (d.line(i) == g) {
                int x = 432 + (2 * slot + 1) * 182 / (2 * count);
                ++slot;
                bool on = inUse(j, d, i, a.time) && closed && powered;
                // Each numbered contact is a side branch of the shared feeder.
                // A straight chain of load symbols would imply series wiring.
                int feed = y - 11, point = y + 4;
                if (slot == 1) {
                    v.box({426, feed, 2, y - feed + 1}, c);
                    v.box({426, feed - 1, 7 + (2 * count - 1) * 182 / (2 * count), 2}, c);
                }
                v.box({x - 1, feed, 2, point - feed}, c);
                v.disk(x, feed, 2, c);
                if (count <= 6) {
                    v.disk(x, point, 10, night);
                    v.disk(x, point, 8, on ? cable[g] : rule);
                    v.center(Fine, to_string(i / 3 + 1), x, point, on ? ink : light);
                } else
                    v.disk(x, point, 4, on ? cable[g] : rule);
                if (gap > 48 && count <= 4)
                    v.center(Fine, to_string(d.watts(i)), x, y + (gap > 65 ? 24 : 19), quiet, 178 / count);
                if (gap > 65 && count <= 3) {
                    const char *abbr[nodes] = {pick("Lamp","Люстра","吊灯"), tr("ТВ"),   tr("Тепло"),  tr("Свет"), tr("Бра"),    tr("Утюг"),
                                                      pick("Light","Плафон","顶灯"), tr("ПК"),   tr("Печать"), tr("Свет"), tr("Чай"),    tr("Печь"),
                                                      tr("Свет"),   tr("Сеть"), tr("Уборка"), tr("Свет"), tr("Стирка"), tr("Бак")};
                    v.center(Fine, abbr[i], x, y - 27, light, 176 / count);
                }
            }
    }
    SDL_RenderSetClipRect(v.renderer, nullptr);
    int g = a.bus();
    string info = g == lines ? tr("Общий ввод") : label(g) + " · " + tr(families[j.family(g)]);
    v.text(Tag, info + "   ·   " + period(j, a.time), 15, 377, light, LeftAligned, 386);
    v.right(Tag,
            a.trip < 0        ? tr("Цифра = № комнаты")
            : a.trip == lines ? tr("Ввод отключён")
                              : label(a.trip) + tr(" отключена"),
            620, 377, a.trip < 0 ? quiet : coral, 210);
    v.center(Tag,
             portableKeys(a.zoom ? tr("↑↓ линия    ←→ масштаб    L1 и R1 смена    Вт под точками")
                                 : tr("↑↓ линия    ←→ масштаб    L1 и R1 смена    A разрыв цепи")),
             320, 410, quiet, 615);
    u.footer({{A, a.trip == g ? tr("Включить") : tr("Отключить")}, {X, tr("Щиток")}, {Y, tr("Проверить")}, {B, tr("Назад")}});
}
inline void guide(View &u, int page) {
    auto &v = u.v;
    const char *titles[] = {tr("С чего начать"), tr("Считаем ток"), tr("Смена и резерв"), tr("Границы модели")};
    const char *body[4][3] = {
        {tr("На плане выбери комнату стрелками и открой её кнопкой A. В комнате стрелки ведут к соседям. L1 и "
         "R1 увеличивают план или уменьшают его."),
         tr("Ещё раз A откроет редактирование. Стрелки ↑↓ выбирают прибор, ←→ назначают линию нужной группы. "
         "Нажми B, чтобы снова листать комнаты."),
         tr("По X открой щиток. Задай лимиты всех линий и ввода. Y проверит весь проект и подскажет, где искать "
         "ошибку.")},
        {tr("В учебной сети у всех приборов 230 В. Сложи мощности работающих приборов на линии. Ток равен сумме "
         "ватт, делённой на 230 В."),
         tr("Пример. Две лампы по 60 Вт дают 120 Вт. Получится около 0,52 А. Выбери самую маленькую карточку, "
         "которая покрывает пик."),
         tr("Ввод учитывает все включённые приборы. Подбери карточку и для него. Смета в жетонах равна сумме "
         "лимитов линий без ввода.")},
        {tr("L1 и R1 в щитке меняют время. Для каждой линии важна её самая тяжёлая смена. У разных линий пики "
         "бывают в разное время."),
         tr("Займи все линии. Если групп света две, люстра в гостиной и свет в спальне должны быть на разных "
         "линиях. Проверяй группу у каждого прибора."),
         tr("Из щитка нажми X для общей схемы. Цифры у точек обозначают номера комнат. Кнопка A временно "
         "отключает выбранную линию или весь ввод.")},
        {tr("Это учебная модель с постоянным напряжением и только активной нагрузкой. Лимиты и цены заданы для "
         "игры. Они не определяют выбор защиты."),
         tr("Здесь нет расчёта проводки, пусковых токов, утечек и коротких замыканий. Проект не подходит для "
         "монтажа реального щита."),
         tr("В свободном проекте меняй мощность и смены через L1 и R1 в редакторе. Можно смешивать группы. При "
         "проверке временные разрывы сбрасываются.")}};
    u.modal({16, 10, 608, 415});
    v.center(Head, titles[page], 320, 48, gold, 574);
    for (int i = 0; i < 3; i++) {
        int y = 93 + 104 * i;
        v.disk(47, y, 12, mint);
        v.center(Tag, to_string(i + 1), 47, y, ink);
        u.paragraph(body[page][i], 72, y, 525, 4, i == 1 ? mint : light, Body, 23);
    }
    v.center(Tag, to_string(page + 1) + " / 4", 320, 402, quiet);
    u.footer({{Left, tr("Страница")}, {A, tr("Понятно")}, {B, tr("Назад")}});
}
} // namespace flat
inline void View::project(Game &g) {
    using namespace flat;
    using S = Studio;
    auto &a = g.studio;
    auto &journal = g.projects();
    auto &book = journal.data;
    const auto &j = a.job();
    const auto &d = book.plans[a.level];
    const auto b = calculate(j, d);
    v.box({0, 0, 640, 480}, deep);
    if (journal.damaged && !journal.exists()) {
        modal({37, 77, 566, 265});
        v.center(Head, tr("Сбой чтения проекта"), 320, 136, coral, 492);
        paragraph(tr("Обе копии недоступны. Нажми B для выхода или Y для создания нового журнала проектов. "
                  "Старые задачи о лампах сохранятся."),
                  74, 198, 492, 4);
        footer({{B, tr("Назад")}, {Y, tr("Новый журнал")}});
        return;
    }
    if (a.page == S::Guide) {
        guide(*this, a.help);
        return;
    }
    if (a.page == S::Jobs) {
        v.background(182);
        v.player(g.player, 36, 33, 18);
        v.text(Action, g.profileName(g.player), 64, 34, gold);
        v.right(Head, tr("Квартира"), 617, 33, light, 397);
        int total = 0;
        for (int i = 0; i < projects; i++) {
            const auto &spec = jobs[i];
            bool on = a.level == i;
            auto &save = book.plans[i];
            total += save.done;
            int x = 15 + i % 3 * 205, y = 68 + i / 3 * 63;
            v.box({x, y, 199, 57}, on ? gold : night, 255, 8);
            v.text(Fine, "№ " + to_string(i + 1), x + 11, y + 15, on ? ink : quiet);
            v.right(Fine,
                    save.done    ? tr("✓ Готово")
                    : save.moves ? tr("В работе")
                                 : to_string(spec.size()) +
                                       (spec.size() == 1 ? pick(" circuit", " линия", " 条回路") : tr(" лин.")),
                    x + 185, y + 15,
                    on          ? ink
                    : save.done ? mint
                                : quiet,
                    122);
            v.text(Tag, tr(spec.title), x + 10, y + 38, on ? ink : light, LeftAligned, 180);
            clickable({x, y, 199, 57}, Target::Job, i);
        }
        v.box({14, 326, 610, 100}, night, 255, 10);
        v.center(Tag, tr(j.goal), 320, 349, light, 584);
        v.center(Tag,
                 tr("Готово ") + to_string(total) + tr(" / 12    ·    Смены ") + to_string(j.scenarios) +
                     tr("    ·    230 В"),
                 320, 379, gold, 576);
        v.center(Fine, tr("Учебная модель. Для реального монтажа не подходит."), 320, 407, quiet, 553);
        footer({{A, tr("Проект")}, {X, tr("Свободно")}, {Select, tr("Помощь")}, {B, tr("Назад")}});
        return;
    }
    if (a.page == S::Rest || a.page == S::Reset) {
        modal({68, 55, 504, 324});
        if (a.page == S::Reset) {
            v.center(Head, tr("Начать заново?"), 320, 129, light);
            v.center(Body, tr("Сбросится только этот проект."), 320, 193, quiet);
            v.center(Action, tr("Рекорд сохранится."), 320, 247, mint);
            footer({{Y, tr("Сбросить")}, {B, tr("Отмена")}});
        } else {
            v.center(Head, tr("Пауза"), 320, 102, gold);
            for (int i = 0; i < 3; i++) {
                v.box({103, 149 + 65 * i, 434, 53}, i == a.opt ? gold : cloth, 255, 8);
                v.center(Action, array<string, 3>{tr("Продолжить"), tr("Сбросить проект"), tr("К проектам")}[i], 320,
                         176 + i * 65, i == a.opt ? ink : light);
            }
            footer({{Up, tr("Выбор")}, {A, tr("Выбрать")}, {B, tr("Назад")}});
        }
        return;
    }
    if (a.page == S::Review || a.page == S::Complete) {
        bool done = a.page == S::Complete;
        auto issue = audit(a.level, d);
        modal({20, 18, 600, 395});
        v.center(Head, done ? tr("Проверка пройдена") : issue.title, 320, 72, done ? mint : coral, 550);
        v.ornament(320, 111, 235, gold);
        if (done) {
            v.center(Stat, tr(j.title), 320, 149, light, 541);
            v.center(Action, tr("Пик ввода    ") + power(b[lines].peak()) + "   ·   " + amps(b[lines].peak()),
                     320, 199, gold, 536);
            paragraph(tr("По всем сменам проверены мощности и лимиты. На схеме по X можно отключить одну из "
                      "ветвей и увидеть, что останется включённым."),
                      58, 241, 529, 4, light);
            v.center(Tag,
                     tr("Точек ") + to_string(b[lines].count) + tr("     ·     Ходов ") + to_string(d.moves) +
                         (a.freePlay() ? string() : tr("     ·     Лучший результат ") + to_string(d.best)),
                     320, 369, quiet, 534);
            footer({{A, a.level < projects - 1 ? tr("Дальше") : tr("Проекты")}, {X, tr("Схема")}, {B, tr("К проектам")}});
        } else {
            paragraph(issue.detail, 55, 151, 530, 3, light, Action, 26);
            string tip =
                issue.node >= 0
                    ? tr("Выбери нужный выход щитка. Стрелки ←→ меняют номер линии, ↑↓ выбирают другой прибор.")
                : issue.time >= 0
                    ? period(j, issue.time) + tr(". Найди наименьший лимит, который покрывает пиковый ток. Если "
                                              "потолок ниже пика, измени распределение.")
                    : tr("Проверь назначение приборов и линии щитка. Кнопка SELECT открывает справку.");
            paragraph(tip, 55, 243, 530, 4, quiet);
            v.center(Tag, issue.node >= 0 ? tr("Перейти к прибору") : tr("Перейти к щитку"), 320, 371, gold);
            footer({{A, tr("Исправить")}, {Select, tr("Помощь")}, {B, tr("Назад")}});
        }
        return;
    }
    v.box({0, 0, 640, 60}, night);
    string page = a.page == S::Plan     ? tr("План квартиры")
                  : a.page == S::Room   ? tr("Комнаты")
                  : a.page == S::Shield ? tr("Щиток")
                                        : tr("Общая схема");
    v.text(Action, page, 16, 17, gold);
    v.right(Tag, g.failed ? tr("Ошибка сохранения") : tr(j.title), 622, 17, g.failed ? coral : light, 352);
    v.center(Read, tr(j.goal), 320, 43, quiet, 603);
    if (a.page == S::Plan)
        renderMap(*this, a, d);
    if (a.page == S::Room)
        renderRoom(*this, a, d, b);
    if (a.page == S::Shield)
        renderShield(*this, a, d, b);
    if (a.page == S::Diagram)
        renderDiagram(*this, a, d, b);
}
} // namespace pocket
