#pragma once
namespace pocket::lesson {
// Ideal standing waves and interference, dimensions use SI. The listening test
// uses the very same coefficients as the traces. OpenStax Physics 14.4.
constexpr double tau = 6.283185307179586;
constexpr int options[][4] = {{17, 8, 3, 3}, {24, 3, 2, 1}, {4, 4, 12, 5}, {18, 2, 4, 1}};
constexpr const char *media[] = {"Воздух", "Вода", "Газ"};
struct Measurement {
    double length = 0, tension = 0, mass = 0, speed = 340, frequency = 0, delay = 0;
    double first = 1, second = 0, phase = 0, amplitude = 1;
    int harmonic = 1, distance = 0, echoes = 0;
    bool closed = false;
    explicit Measurement(int m, const int *d) {
        if (m == 0) {
            length = (20 + 5 * d[0]) * .01;
            tension = (3 + d[1]) * (3 + d[1]);
            mass = (d[2] + 1) * (d[2] + 1) * .001;
            speed = std::sqrt(tension / mass);
            harmonic = 1 + d[3];
            frequency = harmonic * speed / (length * 2);
        } else if (m == 1) {
            distance = (1 + d[0]) * 5;
            speed = array<int, 3>{340, 1480, 250}[d[1]];
            echoes = 1 + d[2];
            delay = 2 * distance / speed;
            frequency = 715;
        } else if (m == 2) {
            first = (d[0] + 1) * .25;
            second = (d[1] + 1) * .25;
            phase = tau * d[2] / 12;
            amplitude = std::sqrt(
                std::max(0., first * first + second * second + 2 * first * second * std::cos(phase)));
            frequency = 180 + 80 * d[3];
        } else {
            length = (5 + d[0]) * 0.05;
            closed = d[1];
            harmonic = closed ? 2 * d[2] + 1 : d[2] + 1;
            frequency = speed * harmonic / (length * (closed ? 4 : 2));
        }
    }
    double sum(double phi) const { return first * std::sin(phi) + second * std::sin(phi + phase); }
};
inline Measurement measure(const Lab &r) {
    return Measurement(r.mode, r.s.data());
}
inline array<int, 4> target(const Lab &r) {
    int l = r.level;
    switch (r.mode) {
    case 0:
        return {array<int, 10>{8, 6, 11, 2, 14, 9, 6, 4, 1, 12}[l], (3 * l + 1) % 8, l < 3 ? 0 : l % 3,
                l < 4 ? 0 : l % 3};
    case 1:
        return {(7 * l + 3) % 24, l % 3, l / 6, 0};
    case 2:
        return {array<int, 10>{1, 2, 3, 0, 2, 3, 1, 0, 3, 3}[l],
                array<int, 10>{1, 2, 3, 2, 1, 1, 2, 2, 0, 2}[l],
                array<int, 10>{0, 6, 3, 0, 6, 4, 2, 5, 1, 8}[l], l % 5};
    default:
        return {(7 * l + 6) % 18, l % 2, l < 3 ? 0 : (l % 4), 0};
    }
}
inline Measurement goal(const Lab &r) {
    return Measurement(r.mode, target(r).data());
}
inline string hz(double f) {
    return num(f, 1) + tr(" Гц");
}
inline string cm(double l) {
    return num(l * 100, 0) + tr(" см");
}
inline string msText(double t) {
    return num(t * 1000, 1) + tr(" мс");
}
inline bool pass(const Lab &r) {
    auto a = measure(r), b = goal(r);
    if (r.mode == 1)
        return b.speed == a.speed && std::abs(a.delay - b.delay) < .00001 && a.echoes == b.echoes;
    if (r.mode == 2)
        return std::abs(a.amplitude - b.amplitude) < .0001 && a.frequency == b.frequency &&
               a.first == b.first;
    return std::abs(a.frequency - b.frequency) < .0001 && a.harmonic == b.harmonic && a.closed == b.closed;
}
inline void init(Lab &r) {
    auto d = target(r);
    for (int i = 0; i < 4; i++)
        r.s[i] = d[i];
    if (r.mode == 2) {
        r.s[2] = wrap(d[2] + 3, 12);
        if (r.level > 2)
            r.s[1] = (d[1] + 2) % 4;
        if (r.level > 5)
            r.s[3] = (d[3] + 2) % 5;
        if (pass(r))
            r.s[2] = wrap(d[2] + 1, 12);
    } else {
        r.s[0] = wrap(d[0] + 3 + r.level, options[r.mode][0]);
        if (r.level >= 3)
            r.s[1] = wrap(d[1] + 1, options[r.mode][1]);
        if (r.level >= 6)
            r.s[2] = wrap(d[2] + 1, options[r.mode][2]);
        if (r.mode == 0 && r.level > 7)
            r.s[3] = 0;
    }
    if (pass(r))
        r.s[0] = wrap(r.s[0] + 1, options[r.mode][0]);
}
inline bool valid(const Lab &r) {
    for (int i = 0; i < 4; i++)
        if (r.s[i] < 0 || r.s[i] >= options[r.mode][i])
            return false;
    return r.cursor >= 0 && r.cursor < 4 - (options[r.mode][3] == 1);
}
inline Event key(Lab &r, Key k) {
    if (k == R1)
        return Event::Show;
    return dialControl(r, k, 4 - (options[r.mode][3] == 1), options[r.mode]);
}
inline string instructions(int m) {
    return array<string, 4>{
        tr("Укороти струну или увеличь натяжение для высокого тона. Номер гармоники задаёт число петель. "
        "Подбери частоту и гармонику. Нажми R1, чтобы услышать тон."),
        tr("Задано время первого эха. Выбери среду и расстояние до стены, затем число возвратов. R1 подаёт "
        "короткий импульс и его отражения."),
        tr("Частоты двух волн равны. Сохрани амплитуду A, указанную у цели. Меняй B и сдвиг фазы. Сумму можно "
        "прослушать по R1. Противофаза может дать тишину."),
        tr("Подбери тип трубы, длину и гармонику. На рисунке показано смещение воздуха. В трубе с одним "
        "закрытым концом бывают только нечётные гармоники. R1 подаёт тон.")}[m];
}
inline Report report(const Lab &r) {
    Measurement a = measure(r), b = goal(r);
    Report p;
    p.theory = instructions(r.mode);
    p.controls = tr("Стрелки выбирают    A и L1 меняют    R1 слушать");
    if (r.mode == 0) {
        p.goal = tr("Настрой ") + hz(b.frequency) + tr("  ·  гармоника ") + to_string(b.harmonic);
        p.readout = hz(a.frequency) + tr("    ·    Скорость волны ") + num(a.speed, 1) + tr(" м/с");
        p.hint = a.harmonic != b.harmonic    ? tr("Сначала выбери номер гармоники.")
                 : a.frequency < b.frequency ? tr("Повысь натяжение или укороти струну.")
                                             : tr("Удлини струну или сделай её тяжелее.");
        p.formula = "f = n × √(T / μ) / (2L)";
        p.analysis = tr("При натяжении ") + num(a.tension) + tr(" Н и массе метра ") + num(a.mass * 1000) +
                     tr(" г волна бежит со скоростью ") + num(a.speed, 1) +
                     tr(" м/с. В длине струны укладывается полуволн ") + to_string(a.harmonic) + ".";
        p.knobs = {{tr("Длина"), cm(a.length)},
                   {tr("Натяжение"), num(a.tension) + tr(" Н")},
                   {tr("Масса 1 м"), num(a.mass * 1000) + tr(" г")},
                   {tr("Гармоника"), to_string(a.harmonic)}};
    } else if (r.mode == 1) {
        p.goal = string(tr(media[target(r)[1]])) + tr("  ·  первое эхо ") + msText(b.delay) + tr("  ·  возвраты ") +
                 to_string(b.echoes);
        p.readout = tr("Первое эхо ") + msText(a.delay) + tr("    ·    Скорость ") + num(a.speed, 0) + tr(" м/с");
        p.hint = a.speed != b.speed     ? tr("Выбери среду из условия.")
                 : a.echoes != b.echoes ? tr("Проверь число отражений.")
                                        : tr("За время эха звук идёт до стены и обратно.");
        p.formula = "d = v × t / 2";
        p.analysis = tr("В модели скорость ") + num(a.speed) + tr(" м/с. Путь туда и обратно равен ") +
                     to_string(2 * a.distance) + tr(" м. Первый отклик придёт через ") + msText(a.delay) +
                     tr(". Повторный отклик слабее первого.");
        p.knobs = {{tr("До стены"), to_string(a.distance) + tr(" м")},
                   {tr("Среда"), tr(media[r.s[1]])},
                   {tr("Возвраты"), to_string(a.echoes)}};
    } else if (r.mode == 2) {
        p.goal = tr("Сумма ") + num(b.amplitude, 3) + "  ·  A = " + num(b.first) + "  ·  " + hz(b.frequency);
        p.readout = tr("Амплитуда суммы ") + num(a.amplitude, 3) + "     ·     " +
                    (a.amplitude < .001 ? tr("Тишина") : hz(a.frequency));
        p.hint = a.first != b.first           ? tr("Проверь амплитуду A.")
                 : a.frequency != b.frequency ? tr("Совмести частоту с целью.")
                                              : tr("0° усиливает, 180° даёт разность амплитуд.");
        p.formula = "R² = A² + B² + 2AB × cos(φ)";
        p.analysis = tr("При сдвиге ") + to_string(30 * r.s[2]) + tr("° сумма имеет амплитуду ") +
                     num(a.amplitude, 3) +
                     tr(". При равных амплитудах противоположные отклонения могут полностью погасить звук.");
        p.knobs = {{tr("Волна A"), num(a.first)},
                   {tr("Волна B"), num(a.second)},
                   {tr("Фаза"), to_string(30 * r.s[2]) + "°"},
                   {tr("Частота"), hz(a.frequency)}};
    } else {
        p.goal = string(b.closed ? tr("Закрыт один торец") : tr("Оба торца открыты")) + "  ·  " + hz(b.frequency) +
                 "  ·  n = " + to_string(b.harmonic);
        p.readout =
            hz(a.frequency) + tr("   ·   Длина волны ") + cm(a.speed / a.frequency) + tr("   ·   v = 340 м/с");
        p.hint = a.closed != b.closed       ? tr("Измени тип трубы.")
                 : a.harmonic != b.harmonic ? tr("Проверь номер гармоники n.")
                                            : tr("Короткая труба звучит выше длинной.");
        p.formula = a.closed ? "f = n × v / (4L),   n = 1, 3, 5…" : "f = n × v / (2L),   n = 1, 2, 3…";
        p.analysis = tr("Длина ") + cm(a.length) + tr(", гармоника ") + to_string(a.harmonic) +
                     tr(". Идеальная частота ") + hz(a.frequency) +
                     tr(". Воздух у закрытой стенки неподвижен, у открытого конца смещение максимально.");
        p.knobs = {{tr("Длина"), cm(a.length)},
                   {tr("Торцы"), a.closed ? tr("Один закрыт") : tr("Открыты")},
                   {tr("Гармоника n"), to_string(a.harmonic)}};
    }
    return p;
}
// Isolated measurements for the headphones/speaker. No note sequences.
inline std::vector<int16_t> waveform(const Lab &r, int sampleRate) {
    auto a = measure(r);
    double seconds = r.mode == 1 ? a.delay * a.echoes + .16 : .83;
    int frames = int(seconds * sampleRate);
    std::vector<int16_t> out(frames * 2);
    for (int i = 0; i < frames; ++i) {
        double t = double(i) / sampleRate, value = 0;
        if (r.mode == 1) {
            for (int n = 0; n <= a.echoes; n++) {
                double relative = t - n * a.delay;
                if (relative >= 0 && relative < .034)
                    value += std::pow(.58, n) * std::sin(tau * a.frequency * relative) *
                             std::sin(tau * .5 * relative / .034);
            }
        } else {
            double env = std::min({1., t * 70, (seconds - t) * 24});
            if (r.mode == 0)
                env *= std::exp(-1.75 * t);
            value = env * a.sum(tau * a.frequency * t);
        }
        out[i * 2] = out[i * 2 + 1] = int16_t(std::lround(5200 * value));
    }
    return out;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &r) {
    auto d = target(r);
    return dialSolution(r, options[r.mode], r.mode == 1 || r.mode == 3 ? 3 : 4, d.data());
}
#endif
} // namespace pocket::lesson
