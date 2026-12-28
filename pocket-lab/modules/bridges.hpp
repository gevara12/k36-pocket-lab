#pragma once
namespace pocket::lesson {
// Statically determinate pin-jointed Warren trusses. Every path has exactly
// 2J − 3 bars, plus 3 support reactions. Solve the two equilibrium equations
// at each joint for every possible truck location in one elimination. See
// D. Roylance, "Trusses", MIT 3.11. This is a game, not a design calculation.
constexpr int maxSpans = 6, maxJoints = 13, maxBars = 23, unknowns = 26;
struct Joint {
    double x = 0, y = 0;
};
struct Member {
    int a = 0, b = 0;
    double span = 0;
};
struct Stock {
    const char *name;
    int tension, compression, price;
};
constexpr Stock stock[] = {{"Пропуск", 0, 0, 0},
                           {"Дерево", 8, 11, 4},
                           {"Сталь", 24, 27, 10},
                           {"Трос", 26, 0, 3},
                           {"Двойная", 64, 64, 17}};
struct Frame {
    int n = 0, count = 0, baseLoad = 0;
    array<Joint, maxJoints> points{};
    array<Member, maxBars> bars{};
    array<array<double, unknowns>, maxSpans> force{};
    int options() const { return 3 * n - 1; }
    void add(int a, int b) {
        auto u = points[a], v = points[b];
        bars[count++] = {a, b, std::hypot(u.x - v.x, u.y - v.y)};
    }
    void build(int mode, int level) {
        n = array<int, 10>{2, 3, 3, 4, 4, 4, 5, 5, 6, 6}[level];
        int direction = mode == 2 ? -1 : mode == 3 && level % 3 == 2 ? -1 : 1;
        baseLoad = mode == 0 ? 3 + level / 3 : 6 + level + mode * 2;
        for (int i = 0; i <= n; i++)
            points[i] = {double(i), 0};
        for (int i = 0; i < n; i++) {
            double arc = 1 - std::pow((2. * i + 1) / n - 1, 2);
            double height = .77 + .1 * ((level + mode) % 4) + (level >= 4 ? .25 * arc : 0.);
            points[n + 1 + i] = {i + .5, direction * height};
        }
        for (int i = 0; i < n; i++) {
            int tip = n + 1 + i;
            add(i, tip);
            add(tip, i + 1);
            if (i + 1 < n)
                add(tip, tip + 1);
        }
        for (int i = 0; i < n; i++)
            add(i, i + 1);
        int dim = 2 * (2 * n + 1);
        double matrix[unknowns][unknowns + maxSpans]{};
        for (int i = 0; i < count; i++) {
            auto e = bars[i];
            double x = (points[e.b].x - points[e.a].x) / e.span;
            double y = (points[e.b].y - points[e.a].y) / e.span;
            matrix[e.a * 2][i] = x;
            matrix[e.a * 2 + 1][i] = y;
            matrix[e.b * 2][i] = -x;
            matrix[e.b * 2 + 1][i] = -y;
        }
        matrix[0][count] = 1;
        matrix[1][count + 1] = 1;
        matrix[2 * n + 1][count + 2] = 1;
        for (int s = 1; s < n; ++s)
            matrix[s * 2 + 1][dim + s] = 1;
        for (int k = 0; k < dim; k++) {
            int pivot = k;
            for (int i = k + 1; i < dim; i++)
                if (std::abs(matrix[i][k]) > std::abs(matrix[pivot][k]))
                    pivot = i;
            if (std::abs(matrix[pivot][k]) < 1e-10)
                throw std::runtime_error("Singular truss");
            for (int j = k; j < dim + n; j++)
                std::swap(matrix[k][j], matrix[pivot][j]);
            double val = matrix[k][k];
            for (int j = k; j < dim + n; j++)
                matrix[k][j] /= val;
            for (int i = 0; i < dim; i++)
                if (i != k) {
                    double v = matrix[i][k];
                    for (int j = k; j < dim + n; j++)
                        matrix[i][j] -= v * matrix[k][j];
                }
        }
        for (int s = 1; s < n; s++)
            for (int i = 0; i < dim; ++i)
                force[s][i] = matrix[i][dim + s];
    }
};
inline const Frame &frameFor(const Lab &r) {
    static const auto all = []() {
        array<Frame, 40> list{};
        for (int i = 0; i < 40; i++)
            list[i].build(i / 10, i % 10);
        return list;
    }();
    return all[r.mode * 10 + r.level];
}
inline int materialCount(const Lab &r) {
    return r.lab ? 5 : array<int, 4>{2, 3, 5, 5}[r.mode];
}
inline int load(const Lab &r) {
    return r.lab ? 2 + 2 * r.s[20] : frameFor(r).baseLoad;
}
struct Stress {
    double pull = 0, push = 0;
    int pullAt = 1, pushAt = 1;
    bool ok(int type) const {
        return type > 0 && pull < stock[type].tension + 1e-7 && push < stock[type].compression + 1e-7;
    }
};
inline Stress extremes(const Frame &frame, int idx, int weight) {
    Stress s;
    for (int k = 1; k < frame.n; k++) {
        double f = frame.force[k][idx] * weight;
        if (f > s.pull) {
            s.pull = f;
            s.pullAt = k;
        }
        if (-f > s.push) {
            s.push = -f;
            s.pushAt = k;
        }
    }
    return s;
}
inline int cost(const Frame &f, int i, int type) {
    return int(std::ceil(f.bars[i].span * stock[type].price - 1.e-6));
}
inline int choice(const Frame &f, int i, int w, int end) {
    auto test = extremes(f, i, w);
    int best = 0;
    for (int t = 1; t < end; t++)
        if (test.ok(t) && (!best || cost(f, i, t) < cost(f, i, best)))
            best = t;
    return best;
}
struct Verdict {
    int missing = 0, fail = 0, first = -1, bill = 0, limit = 0, ropes = 0;
    explicit Verdict(const Lab &r) {
        const Frame &f = frameFor(r);
        for (int i = 0; i < f.options(); i++) {
            int t = r.s[i];
            if (t == 3)
                ++ropes;
            if (!extremes(f, i, load(r)).ok(t)) {
                if (first < 0)
                    first = i;
                if (!t)
                    missing++;
                else
                    fail++;
            }
            bill += cost(f, i, t);
            limit += cost(f, i, choice(f, i, load(r), materialCount(r)));
        }
        if (r.mode == 2)
            limit += 2;
    }
    bool success(const Lab &r) const {
        return first < 0 && (r.mode < 2 || r.lab || bill <= limit) && (r.mode != 2 || r.lab || ropes > 0);
    }
};
inline bool pass(const Lab &r) {
    return Verdict(r).success(r);
}
inline void init(Lab &r) {
    auto &f = frameFor(r);
    r.s[20] = (f.baseLoad - 2) / 2;
    r.s[21] = f.n / 2;
    int gaps = std::min(f.options(), 1 + r.level / 2 + r.mode);
    for (int i = 0; i < f.options(); i++)
        r.s[i] = std::max(1, choice(f, i, load(r), materialCount(r)));
    for (int k = 0; k < gaps; k++) {
        int p = wrap(3 * r.level + 5 * k + 1, f.options());
        while (!r.s[p])
            p = (p + 1) % f.options();
        r.s[p] = 0;
        if (!k)
            r.cursor = p;
    }
    if (r.lab)
        for (int i = 0; i < f.options(); i++)
            r.s[i] = 1;
}
inline bool valid(const Lab &r) {
    const auto &f = frameFor(r);
    for (int i = 0; i < f.options(); i++)
        if (r.s[i] < 0 || r.s[i] >= materialCount(r))
            return false;
    return r.cursor >= 0 && r.cursor < f.options() + int(r.lab) && r.s[20] >= 0 && r.s[20] < 12 &&
           r.s[21] > 0 && r.s[21] < f.n;
}
inline Event key(Lab &r, Key k) {
    const auto &f = frameFor(r);
    if (k == Left || k == Right) {
        r.cursor = wrap(r.cursor + delta(k), f.options() + int(r.lab));
        return Event::Move;
    }
    if (k == R1) {
        r.s[21] = 1 + r.s[21] % (f.n - 1);
        return Event::Move;
    }
    if (k == Up || k == Down || k == L1 || k == A) {
        int pos = r.cursor == f.options() ? 20 : r.cursor;
        int n = pos == 20 ? 12 : materialCount(r);
        r.s[pos] = wrap(r.s[pos] + delta(k), n);
        return Event::Turn;
    }
    return Event::None;
}
inline string kn(double x) {
    // Preserve the side of a limit even when the nearest tenth hides a small overload.
    double boundary = std::round(x);
    if (x > boundary + 1e-7 && x < boundary + .05) {
        if (x < boundary + .0005)
            return ">" + num(boundary, 0) + tr(" кН");
        return num(x, 3) + tr(" кН");
    }
    return num(x, 1) + tr(" кН");
}
inline string instructions(int m) {
    return array<string, 4>{
        tr("Жёлтый номер указывает на стержень. Заполни пустые места деревом по A. Настил уже собран. Узлы "
        "могут поворачиваться, поэтому мосту нужны треугольники."),
        tr("Грузовик нагружает узлы по очереди. Знак плюс означает растяжение, минус сжатие. Поставь дерево или "
        "сталь. Сравни пики и пределы для каждой детали."),
        tr("Трос работает только на растяжение. Если в любой из позиций требуется сжатие, вместо него нужен "
        "стержень. Используй трос и уложись в смету."),
        tr("Цена зависит от материала и длины. Подбери самую дешёвую подходящую деталь на каждое место. Все "
        "позиции машины проверяются сразу. Настил в смету не входит.")}[m];
}
inline Report report(const Lab &r) {
    Report p;
    const auto &f = frameFor(r);
    Verdict v(r);
    int idx = std::min(r.cursor, f.options() - 1);
    auto s = extremes(f, idx, load(r));
    p.goal = array<string, 4>{tr("Замкни треугольники"), tr("Удержи машину на всём пути"),
                              tr("Задействуй трос и уложись в смету"), tr("Собери самый экономный мост")}[r.mode];
    p.goal += "  ·  " + kn(load(r));
    p.controls =
        r.lab ? tr("←→ деталь и груз   A материал   R1 машина") : tr("←→ деталь   A и L1 материал   R1 машина");
    p.action = r.cursor < f.options() ? tr("Материал") : tr("Вес");
    p.readout = tr("Пусто ") + to_string(v.missing) + tr("   ·   Слабо ") + to_string(v.fail) + tr("   ·   Цена ") +
                to_string(v.bill);
    if (r.mode >= 2 && !r.lab)
        p.readout += " / " + to_string(v.limit);
    if (v.first >= 0) {
        int id = v.first;
        auto stress = extremes(f, id, load(r));
        int t = r.s[id];
        string lead = "№ " + to_string(id + 1) + "   ";
        p.hint = lead +
                 (t == 0 ? tr("Поставь стержень на место пропуска.")
                  : stress.push > stock[t].compression + 1e-7
                      ? tr("Нужно сжатие ") + kn(stress.push) + tr(" у узла ") + to_string(stress.pushAt) + "."
                      : tr("Нужно растяжение ") + kn(stress.pull) + tr(" у узла ") + to_string(stress.pullAt) + ".");
    } else if (!v.ropes && r.mode == 2)
        p.hint = tr("Найди деталь без сжатия и поставь трос.");
    else
        p.hint = tr("Сравни цены. Сталь и двойная балка дороже дерева и троса.");
    p.theory = instructions(r.mode);
    p.formula = tr("Узел в покое    ΣFx = 0    ΣFy = 0");
    p.analysis = tr("Для детали № ") + to_string(idx + 1) + tr(" пики за путь равны ") + kn(s.pull) +
                 tr(" на растяжение и ") + kn(s.push) +
                 tr(" на сжатие. Учебная модель без веса моста, ударов и потери устойчивости.");
    return p;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &r) {
    const auto &f = frameFor(r);
    int n = materialCount(r), pos = r.cursor;
    std::vector<Key> keys;
    for (int z = 0; z < f.options(); z++) {
        int best = choice(f, pos, load(r), n);
        if (!best)
            throw std::runtime_error("No stock for member " + to_string(pos));
        for (int j = 0; j < wrap(best - r.s[pos], n); ++j)
            keys.push_back(A);
        if (z < f.options() - 1)
            keys.push_back(Right);
        pos = wrap(pos + 1, f.options());
    }
    return keys;
}
#endif
} // namespace pocket::lesson
