#pragma once
namespace pocket::lesson {
struct Border {
    double index;
    bool out;
    double angle;
};
struct LensJob {
    int distance, focus, image;
    double size;
};
struct Device {
    int spacing;
    double gain;
    int object;
};
constexpr Border borders[] = {{1.33, false, 22.1}, {1.33, false, 35.2}, {1.33, true, 27.1}, {1.33, true, 0},
                              {1.5, true, 59.4},   {1.6, false, 34.5},  {1.6, true, 0}};
constexpr double turns[] = {26.1, 34.4, 44.9};
constexpr LensJob benches[] = {{20, 10, 20, 1},  {30, 10, 15, .5}, {30, 15, 30, 1},  {10, 10, 30, 2},
                               {15, 15, 60, 3},  {20, 10, 40, 1},  {20, 10, 30, .5}, {30, 15, -30, 3},
                               {35, 15, -60, 4}, {25, 10, -60, 3}};
using Beam = array<int, 3>;
struct Mixer {
    Beam a, b, c, goal;
};
constexpr Beam redLamp{10, 0, 0}, greenLamp{0, 10, 0}, blueLamp{0, 0, 10};
constexpr Mixer palettes[] = {
    {redLamp, greenLamp, blueLamp, {100, 100, 0}},   {redLamp, greenLamp, blueLamp, {0, 100, 100}},
    {redLamp, greenLamp, blueLamp, {100, 0, 100}},   {redLamp, greenLamp, blueLamp, {100, 100, 100}},
    {redLamp, greenLamp, blueLamp, {90, 40, 10}},    {redLamp, greenLamp, blueLamp, {20, 60, 80}},
    {{5, 2, 1}, {1, 5, 2}, {2, 1, 5}, {44, 27, 17}}, {{4, 0, 3}, {3, 5, 0}, {0, 2, 5}, {30, 38, 29}},
    {{5, 4, 0}, {0, 3, 4}, {3, 0, 5}, {22, 23, 40}}, {{4, 0, 4}, {4, 4, 0}, {0, 4, 4}, {28, 32, 36}}};
constexpr Device devices[] = {{30, 2, 0}, {50, 4, 0}, {45, 2, 0},  {60, 5, 0}, {15, 4, 0},
                              {40, 5, 0}, {45, 4, 0}, {17, 10, 6}, {0, 10, 8}, {45, 20, 10}};
inline bool prism(const Lab &r) {
    return !r.mode && r.level >= 7;
}
inline bool magnifier(const Lab &r) {
    return r.mode == 1 && r.level >= 7;
}
inline bool microscope(const Lab &r) {
    return r.mode == 3 && r.level >= 7;
}
inline bool galilean(const Lab &r) {
    return r.mode == 3 && r.level >= 4 && r.level < 7;
}
inline int rows(const Lab &r) {
    if (!r.mode)
        return prism(r) || r.level == 4 || r.level == 5 || r.lab ? 2 : 1;
    if (r.mode == 1)
        return magnifier(r) ? 2 : r.lab || r.level >= 5 ? 3 : r.level >= 3 ? 2 : 1;
    if (r.mode == 2)
        return 3;
    return r.lab || r.level >= 2 ? 3 : r.level ? 2 : 1;
}
inline int limit(const Lab &r, int j) {
    if (!r.mode)
        return prism(r) ? (j ? 5 : 11) : (j ? 2 : 16);
    if (r.mode == 1) {
        if (magnifier(r))
            return j ? 5 : 10;
        return array<int, 3>{19, 10, 5}[j];
    }
    if (r.mode == 2)
        return 10;
    if (microscope(r))
        return array<int, 3>{90, 3, 6}[j];
    return array<int, 3>{30, 6, 8}[j];
}
inline void init(Lab &r) {
    r.cursor = 0;
    r.s.fill(0);
    if (!r.mode && !prism(r) && rows(r) == 1) {
        auto b = borders[r.level];
        r.s[1] = b.index == 1.33 ? 0 : b.index == 1.5 ? 1 : 2;
    }
    if (r.mode == 1 && !magnifier(r)) {
        auto c = benches[r.level];
        r.s[1] = (60 - c.distance) / 5;
        r.s[2] = c.focus / 5 - 1;
    }
    if (r.mode == 3) {
        if (rows(r) == 1)
            r.s[1] = 3;
        if (rows(r) < 3)
            r.s[2] = r.level ? 4 : 0;
    }
}
inline bool valid(const Lab &r) {
    if (r.cursor < 0 || r.cursor >= rows(r))
        return false;
    Lab base = r;
    init(base);
    for (int j = 0; j < rows(r); ++j)
        if (r.s[j] < 0 || r.s[j] > limit(r, j))
            return false;
    for (int j = rows(r); j < int(r.s.size()); ++j)
        if (r.s[j] != base.s[j])
            return false;
    return true;
}
inline Event key(Lab &r, Key k) {
    if (k == Up || k == Down) {
        if (rows(r) == 1)
            return Event::Blocked;
        r.cursor = wrap(r.cursor + delta(k), rows(r));
        return Event::Move;
    }
    if (k == Left || k == Right || k == A || k == L1 || k == R1) {
        int &value = r.s[r.cursor];
        int step = k == L1 || k == R1 ? 5 : 1;
        int next = value + delta(k) * step;
        if (k == A)
            next = wrap(next, limit(r, r.cursor) + 1);
        next = std::clamp(next, 0, limit(r, r.cursor));
        if (next == value)
            return Event::Blocked;
        value = next;
        return Event::Turn;
    }
    return Event::None;
}
constexpr double rad = 3.141592653589793 / 180.;
inline double incidence(const Lab &r) {
    return (prism(r) ? 10 : 0) + 5 * r.s[0];
}
inline double material(const Lab &r) {
    return array<double, 3>{1.33, 1.5, 1.6}[r.s[1]];
}
inline int apex(const Lab &r) {
    return 40 + 5 * r.s[1];
}
struct Refraction {
    double first, second, emergence, deviation;
    bool reflected;
};
inline Refraction bend(const Lab &r, double n) {
    double incoming = incidence(r);
    if (!prism(r)) {
        double ratio = borders[r.level].out ? n : 1 / n;
        double sine = ratio * std::sin(incoming * rad);
        double angle = sine > 1 ? 0 : std::asin(sine) / rad;
        return {angle, 0, angle, 0, sine > 1};
    }
    double first = std::asin(std::sin(incoming * rad) / n) / rad;
    double second = apex(r) - first;
    double sine = n * std::sin(second * rad);
    if (sine > 1)
        return {first, second, 0, 0, true};
    double out = std::asin(sine) / rad;
    return {first, second, out, incoming + out - apex(r), false};
}
struct Lens {
    int distance, focus, screen;
    double image, gain;
    bool parallel() const { return distance == focus; }
};
inline Lens lens(const Lab &r) {
    int d = magnifier(r) ? 60 - 5 * r.s[0] : 60 - 5 * r.s[1];
    int f = magnifier(r) ? 5 + 5 * r.s[1] : 5 + 5 * r.s[2];
    double image = d == f ? 0 : d * f / double(d - f);
    return {d, f, 5 + 5 * r.s[0], image, -image / d};
}
inline Beam mix(const Lab &r) {
    auto c = palettes[r.level];
    Beam output{};
    for (int j = 0; j < 3; ++j)
        output[j] = std::min(100, r.s[0] * c.a[j] + r.s[1] * c.b[j] + r.s[2] * c.c[j]);
    return output;
}
inline string rgb(Beam b) {
    return to_string(b[0]) + " · " + to_string(b[1]) + " · " + to_string(b[2]);
}
struct Instrument {
    double objective, eye, length, plane, gain;
    bool focused() const { return std::abs(length - plane - eye) < .001; }
};
inline Instrument scope(const Lab &r) {
    if (microscope(r)) {
        double f = 2 + r.s[2], d = devices[r.level].object;
        double eye = 2.5 * (1 + r.s[1]);
        if (f >= d)
            return {f, eye, 5 + .5 * r.s[0], 0, 0};
        double image = f * d / (d - f);
        return {f, eye, 5 + .5 * r.s[0], image, image / d * 25 / eye};
    }
    double f = 20 + 5 * r.s[2], eye = (galilean(r) ? -1 : 1) * (2.5 + 2.5 * r.s[1]);
    return {f, eye, 5 + 2.5 * r.s[0], f, std::abs(f / eye)};
}
inline string cm(double n) {
    return num(n, 1) + tr(" см");
}
inline string angleText(double n) {
    return num(n, 1) + "°";
}
inline string label(const Lab &r, int j) {
    if (!r.mode)
        return j ? (prism(r) ? tr("Призма") : tr("Среда")) : tr("Падение");
    if (r.mode == 1)
        return array<string, 3>{tr("Экран"), tr("Свеча"), tr("Фокус")}[j + int(magnifier(r))];
    if (r.mode == 2)
        return string(tr("Луч ")) + char('A' + j);
    return array<string, 3>{tr("Труба"), tr("Окуляр"), tr("Объектив")}[j];
}
inline string setting(const Lab &r, int j) {
    if (!r.mode) {
        if (!j)
            return angleText(incidence(r));
        if (prism(r))
            return angleText(apex(r));
        return array<string, 3>{tr("вода"), tr("стекло"), tr("кристалл")}[r.s[1]];
    }
    if (r.mode == 1) {
        auto b = lens(r);
        return cm(array<int, 3>{b.screen, b.distance, b.focus}[j + int(magnifier(r))]);
    }
    if (r.mode == 2)
        return to_string(r.s[j]);
    auto o = scope(r);
    return cm(array<double, 3>{o.length, o.eye, o.objective}[j]);
}
inline bool pass(const Lab &r) {
    if (r.lab)
        return false;
    int i = r.level;
    if (!r.mode) {
        if (prism(r)) {
            auto g = bend(r, 1.519);
            return !bend(r, 1.528).reflected && std::round(g.deviation * 10) == std::round(turns[i - 7] * 10);
        }
        auto b = bend(r, material(r));
        if (!borders[i].angle) {
            double critical = std::asin(1 / material(r)) / rad;
            return b.reflected && incidence(r) - 5 <= critical;
        }
        return !b.reflected && std::round(10 * b.emergence) == std::round(10 * borders[i].angle);
    }
    if (r.mode == 1) {
        auto b = lens(r);
        auto target = benches[i];
        if (b.parallel() || std::abs(b.image - target.image) > .001)
            return false;
        if (!magnifier(r) && b.screen != target.image)
            return false;
        return i < 3 || std::abs(std::abs(b.gain) - target.size) < .001;
    }
    if (r.mode == 2)
        return mix(r) == palettes[i].goal;
    auto z = scope(r);
    auto c = devices[i];
    return z.focused() && z.plane > 0 && (!c.spacing || std::abs(z.length - c.spacing) < .001) &&
           std::abs(z.gain - c.gain) < .001;
}
inline string instructions(int mode) {
    return array<string, 4>{
        tr("Углы отсчитывай от нормали — прямой под 90° к границе. Тонкая линия показывает отражение. В призме "
        "белый луч делится на цвета. Угол отклонения считай от исходного луча."),
        tr("Свеча слева, экран справа. Сдвинь экран к пересечению лучей. В режиме лупы найди точку встречи их "
        "продолжений слева. Фокус и расстояния заданы в сантиметрах."),
        tr("Меняй яркость A, B, C. Три полоски показывают красный, зелёный и синий каналы. Совмести концы "
        "полосок с белыми метками. У каждого луча свой вклад в каналы."),
        tr("Поставь окуляр так, чтобы после него лучи шли параллельно. Большая линза слева — объектив. Для "
        "микроскопа учитывай расстояние от образца до объектива.")}[mode];
}
inline Report report(const Lab &r) {
    Report a;
    int i = r.level;
    a.controls = tr("↑↓ строка    ←→ настройка    A шаг    L1 R1 по 5");
    if (!r.mode && !prism(r)) {
        auto c = borders[i];
        double n = material(r);
        auto b = bend(r, n);
        double u = c.out ? n : 1, v = c.out ? 1 : n;
        a.goal = c.angle ? tr("Получить угол преломления ") + angleText(c.angle)
                         : tr("Первый шаг полного отражения из ") + string(i == 3 ? tr("воды") : tr("кристалла"));
        a.readout = tr("Падение ") + angleText(incidence(r)) + "   " +
                    (b.reflected ? tr("Полное отражение") : tr("Преломление ") + angleText(b.emergence));
        a.hint = b.reflected ? tr("Уменьши угол падения до границы выхода луча.")
                             : tr("Угол считают от нормали. Подвигай падающий луч.");
        a.theory = tr("Показатель преломления n задаёт замедление света в среде. При переходе в воздух из воды "
                   "или стекла луч может целиком отразиться обратно.");
        a.formula = tr("Закон Снеллиуса    n1 × sin α = n2 × sin β");
        double sine = u * std::sin(incidence(r) * rad) / v;
        a.analysis =
            tr("Для синуса выхода ") + num(u) + " × sin " + angleText(incidence(r)) + " / " + num(v) + " ≈ " +
            num(sine, 3) + ". " +
            (b.reflected ? tr("Это больше 1. Выхода нет. Граница гладкая, поглощение в среде не учитываем.")
                         : tr("Отсюда угол ") + angleText(b.emergence) +
                               tr(". Берём один цвет и гладкую границу без поглощения."));
    } else if (!r.mode) {
        auto g = bend(r, 1.519), red = bend(r, 1.514), blue = bend(r, 1.528);
        a.goal = tr("Выведи три луча. Отклони зелёный на ") + angleText(turns[i - 7]);
        a.readout = tr("Зелёный ") + (g.reflected ? string(tr("отражён")) : angleText(g.deviation)) + tr("    Разброс ") +
                    (blue.reflected ? string(tr("нет выхода")) : angleText(blue.deviation - red.deviation));
        a.hint = blue.reflected ? tr("Увеличь угол падения или сузь призму.")
                                : tr("Сравни отклонение при двух соседних углах призмы.");
        a.theory = tr("В призме луч дважды меняет направление. Синий свет в этом стекле замедляется сильнее "
                   "красного. Разное преломление цветов называют дисперсией.");
        a.formula = tr("Отклонение = падение + выход − угол призмы");
        if (g.reflected)
            a.analysis =
                tr("У второй грани 1,519 × sin ") + angleText(g.second) + " ≈ " +
                num(1.519 * std::sin(g.second * rad), 3) +
                tr(". Больше 1, луч отражается внутри. Для простоты следим только до первого отражения.");
        else
            a.analysis = tr("Для зелёного ") + angleText(incidence(r)) + " + " + angleText(g.emergence) + " − " +
                         angleText(apex(r)) + " ≈ " + angleText(g.deviation) +
                         tr(". Показатели стекла для трёх цветов от 1,514 до 1,528. Небольшие блики опущены.");
    } else if (r.mode == 1) {
        auto t = benches[i];
        auto b = lens(r);
        a.goal = magnifier(r) ? tr("Лупа. Образ слева в ") + cm(-t.image) : tr("Резкость на экране в ") + cm(t.image);
        if (i >= 3)
            a.goal += tr("   Размер ×") + num(t.size);
        a.readout = tr("Образ ");
        if (b.parallel())
            a.readout += tr("на бесконечности");
        else
            a.readout += (b.image > 0 ? tr("справа ") : tr("слева ")) + cm(std::abs(b.image)) + tr("    Размер ×") +
                         num(std::abs(b.gain));
        if (!magnifier(r))
            a.readout += tr("   Экран ") + cm(b.screen);
        a.hint = tr("Попробуй изменить расстояние между свечой и линзой.");
        if (!magnifier(r) && b.screen != t.image)
            a.hint = tr("Сначала подведи экран к нужной отметке.");
        else if (magnifier(r) && b.distance >= b.focus)
            a.hint = tr("Для лупы поставь свечу ближе фокуса.");
        else if (!magnifier(r) && b.image <= 0)
            a.hint = tr("Отодвинь предмет за фокус линзы.");
        else if (i > 4)
            a.hint = tr("Сравни отношение расстояний с нужным размером.");
        a.theory = tr("Собирающая линза сводит лучи от одной точки в другую. Если предмет ближе фокуса, "
                   "расходящиеся лучи кажутся идущими от увеличенного изображения за предметом.");
        a.formula = tr("1 / фокус = 1 / предмет + 1 / образ");
        a.analysis = "1 / " + to_string(b.focus) + " − 1 / " + to_string(b.distance) + " ≈ " +
                     num(1. / b.focus - 1. / b.distance, 4) + tr(" на см. ") +
                     (b.parallel() ? tr("Лучи параллельны. ") : tr("Образ на ") + cm(b.image) + ". ") +
                     tr("Берём тонкую линзу и лучи около оси. Минус означает образ слева.");
    } else if (r.mode == 2) {
        auto light = mix(r);
        a.goal = tr("Собери цвет RGB   ") + rgb(palettes[i].goal) + "%";
        a.readout = tr("Получилось RGB   ") + rgb(light) + tr("%    Шкала до 100%");
        int j = 0;
        while (j < 2 && light[j] == palettes[i].goal[j])
            ++j;
        a.hint =
            array<string, 3>{tr("Красный"), tr("Зелёный"), tr("Синий")}[j] + string(tr(" канал. ")) +
            (light[j] < palettes[i].goal[j] ? tr("Добавь свет этого цвета.") : tr("Убавь вклад одного из лучей."));
        a.theory = tr("Цветные источники складывают свет. Красный с зелёным даёт жёлтый. В поздних наборах одна "
                   "лампа сразу меняет несколько каналов. Следи за тремя шкалами.");
        a.formula = tr("Свет канала = вклад A + вклад B + вклад C");
        auto c = palettes[i];
        a.analysis = tr("Красный канал ") + to_string(c.a[0]) + " × " + to_string(r.s[0]) + " + " +
                     to_string(c.b[0]) + " × " + to_string(r.s[1]) + " + " + to_string(c.c[0]) + " × " +
                     to_string(r.s[2]) + " = " + to_string(light[0]) +
                     tr("%. Складываем линейные доли света. Цвет экрана приближён, фильтры заданы условно.");
    } else {
        auto c = devices[i];
        auto z = scope(r);
        a.goal = microscope(r) ? tr("Микроскоп") : galilean(r) ? tr("Труба Галилея") : tr("Труба Кеплера");
        a.goal += tr("   Фокус на ∞   ×") + num(c.gain);
        if (c.spacing)
            a.goal += tr("   Длина ") + cm(c.spacing);
        a.readout = z.plane ? tr("Нужна длина ") + cm(z.plane + z.eye) + tr("    При фокусе ×") + num(z.gain)
                            : tr("Нет действительного образа у объектива");
        a.hint = tr("Сначала подбери увеличение, затем длину трубы.");
        if (!z.plane)
            a.hint = tr("Сделай фокус объектива короче пути от образца.");
        else if (std::abs(z.gain - c.gain) < .001)
            a.hint = tr("Сдвинь окуляр до параллельности выходящих лучей.");
        else if (galilean(r))
            a.hint = tr("Бери длину фокуса окуляра по модулю для деления.");
        if (microscope(r)) {
            a.theory = tr("Объектив строит увеличенный образ рядом с окуляром. Окуляр служит лупой. Глаз "
                       "отдыхает, когда промежуточный образ попадает в передний фокус окуляра.");
            a.formula = tr("Увеличение = (образ / предмет) × (25 / окуляр)");
            a.analysis = z.plane
                             ? tr("При фокусировке (") + num(z.plane) + " / " + to_string(c.object) +
                                   ") × (25 / " + num(z.eye) + ") ≈ " + num(z.gain) +
                                   tr(". Все длины в см. Для глаза берём 25 см. Линзы тонкие, лучи близки к оси.")
                             : tr("Предмет в ") + to_string(c.object) + tr(" см от объектива при фокусе ") +
                                   num(z.objective) +
                                   tr(" см. Для промежуточного образа справа нужно большее расстояние. Модель "
                                   "тонких линз.");
        } else {
            a.theory = galilean(r)
                           ? tr("Окуляр с отрицательным фокусом перехватывает лучи до их пересечения. Труба "
                             "получается короче. Изображение далёкого предмета прямое.")
                           : tr("Дальний источник даёт почти параллельные лучи. Объектив строит образ у фокуса. "
                             "Окуляр снова делает лучи параллельными. Изображение перевёрнуто.");
            a.formula = tr("Длина = фокус объектива + фокус окуляра");
            a.analysis = tr("Для резкости ") + num(z.objective) + " + (" + num(z.eye) +
                         ") = " + cm(z.objective + z.eye) + tr(". Увеличение ") + num(z.objective) + " / " +
                         num(std::abs(z.eye)) + " = " + num(z.gain) +
                         tr(". Считаем тонкие линзы и далёкие звёзды. Искажения опущены.");
        }
    }
    return a;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &initial) {
    std::vector<Key> path;
    auto explore = [&](auto &self, Lab r, int row) -> bool {
        if (row == rows(r))
            return pass(r);
        if (row) {
            path.push_back(Down);
            key(r, Down);
        }
        auto start = path.size();
        for (int x = 0; x <= limit(r, row); ++x) {
            auto candidate = r;
            path.resize(start);
            while (candidate.s[row] != x) {
                Key k = candidate.s[row] < x ? Right : Left;
                key(candidate, k);
                path.push_back(k);
            }
            if (self(self, candidate, row + 1))
                return true;
        }
        return false;
    };
    if (!explore(explore, initial, 0))
        return {};
    return path;
}
#endif
} // namespace pocket::lesson
