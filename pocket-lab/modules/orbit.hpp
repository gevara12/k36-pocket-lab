#pragma once
namespace pocket::lesson {
// Fictional bodies, distances in km and time in s. In-plane two-body motion.
// Impulsive transfers follow the classical two-tangent-ellipse model.
// NASA NTRS 19750071941, Earth Orbital Missions, §1.2.1.
constexpr double circle = 6.283185307179586;
constexpr double radius = 1800;
inline double positive(double x) {
    return x - circle * std::floor(x / circle);
}
struct Vec {
    double x = 0, y = 0;
    double norm() const { return std::hypot(x, y); }
    Vec rotate(double t) const {
        return {x * std::cos(t) - y * std::sin(t), x * std::sin(t) + y * std::cos(t)};
    }
};
struct Path {
    double mu, a, e, omega, motion, start, period, near, far, impact;
    Path(double gravity, double r, double vx, double vy) : mu(gravity) {
        double ex = r * vy * vy / mu - 1, ey = -r * vx * vy / mu;
        e = std::hypot(ex, ey);
        a = 1. / (2 / r - (vx * vx + vy * vy) / mu);
        if (!(a > 0 && e < 1))
            throw std::logic_error("Open path outside the simulator");
        near = a * (1 - e);
        far = a * (1 + e);
        motion = std::sqrt(mu / (a * a * a));
        period = circle / motion;
        if (e < 1e-10) {
            start = omega = 0;
        } else {
            omega = std::atan2(ey, ex);
            double initial = std::atan2(r * vx / std::sqrt(mu * a), 1 - r / a);
            start = positive(initial - e * std::sin(initial));
        }
        impact = period + 1;
        if (near < radius) {
            double E = circle - std::acos(std::clamp((1 - radius / a) / e, -1., 1.));
            impact = positive(E - e * std::sin(E) - start) / motion;
        }
    }
    Vec shape(double E) const {
        return Vec{a * (std::cos(E) - e), a * std::sqrt(1 - e * e) * std::sin(E)}.rotate(omega);
    }
    Vec position(double t) const {
        double M = positive(start + motion * t), E = M;
        for (int i = 0; i < 8; ++i)
            E -= (E - e * std::sin(E) - M) / (1 - e * std::cos(E));
        return shape(E);
    }
    bool unsafe() const { return near < radius; }
};
constexpr int options[][3] = {{12, 7, 1}, {13, 13, 1}, {11, 11, 1}, {11, 11, 16}};
inline int size(const Lab &r) {
    return r.mode == 3 ? 3 : 2;
}
inline array<int, 3> setting(const Lab &r) {
    int l = r.level;
    if (r.mode == 0)
        return {array<int, 10>{6, 8, 7, 9, 10, 8, 11, 10, 9, 11}[l],
                l < 4 ? 3 : array<int, 6>{4, 2, 1, 5, 0, 6}[l - 4], 0};
    if (r.mode == 1) {
        int k = 2 + (7 * l) % 11;
        return {k, 12 - k, 0};
    }
    return {1 + (l * 7 + 1) % 9, 1 + (l * 5 + 2) % 9, r.mode == 3 ? (l * 7 + 3) % 16 : 0};
}
inline double periodAt(double mu, double r) {
    return circle * r * std::sqrt(r / mu);
}
inline string km(double value) {
    return num(value, 0) + tr(" км");
}
inline string minutes(double sec) {
    return num(sec / 60, 1) + tr(" мин");
}
inline string velocity(double v) {
    return num(1000 * v, 1) + tr(" м/с");
}
struct Flight {
    double mu, r1, r2, v, v0, tilt, dv1 = 0, dv2 = 0, need = 0, wait = 0, phase = 0;
    double turn = 0, arrival = 0, drift = 0, distance = 0, closing = 0, budget = 0, desiredNear = 0,
           desiredFar = 0;
    Path path;
    explicit Flight(const Lab &r)
        : mu(32000 + 2500 * (r.level % 4)), r1(3600 + 200 * (r.level % 5)), r2(0), v(0), v0(0), tilt(0),
          path(mu, r1, 0, std::sqrt(mu / r1)) {
        int l = r.level;
        auto target = setting(r);
        if (!r.mode) {
            v0 = std::sqrt(mu / r1);
            auto trial = [&](int k, int u) {
                double a = (u - 3) * 5 * circle / 360, spd = v0 * (.76 + .04 * k);
                return Path(mu, r1, spd * std::sin(a), spd * std::cos(a));
            };
            tilt = (r.s[1] - 3) * 5;
            v = v0 * (.76 + .04 * r.s[0]);
            path = trial(r.s[0], r.s[1]);
            auto ideal = trial(target[0], target[1]);
            desiredNear = ideal.near;
            desiredFar = ideal.far;
        } else if (r.mode == 1) {
            r1 = 3400 + 150 * r.s[0];
            r2 = 3400 + 150 * target[0];
            v = std::sqrt(mu / (3400 + 150 * (12 - r.s[1])));
            v0 = std::sqrt(mu / r1);
            path = Path(mu, r1, 0, v);
            need = periodAt(mu, r2);
        } else {
            r1 = array<int, 10>{3000, 3400, 3800, 5400, 3200, 6100, 3600, 6500, 4100, 7200}[l];
            r2 = array<int, 10>{4200, 5100, 5700, 3400, 6400, 3500, 6600, 4100, 7100, 3900}[l];
            const double a = (r1 + r2) / 2;
            v0 = std::sqrt(mu / r1);
            double one = std::sqrt(mu * (2 / r1 - 1 / a)) - v0;
            double two = std::sqrt(mu / r2) - std::sqrt(mu * (2 / r2 - 1 / a));
            budget = std::abs(one) + std::abs(two);
            dv1 = one + .026 * (r.s[0] - target[0]);
            dv2 = two + .026 * (r.s[1] - target[1]);
            v = v0 + dv1;
            path = Path(mu, r1, 0, v);
            turn = 2 * path.a - r1;
            arrival = path.period * .5;
            drift = v * r1 / turn + dv2 - std::sqrt(mu / turn);
            double n1 = v0 / r1, n2 = std::sqrt(mu / r2) / r2;
            double dt = periodAt(mu, r1) / 16;
            wait = dt * r.s[2];
            double correctTime = periodAt(mu, a) / 2;
            phase = positive(circle / 2 - n2 * correctTime + (n1 - n2) * (dt * target[2] - wait));
            double alpha = phase + n2 * arrival;
            distance = std::hypot(turn + r2 * std::cos(alpha), r2 * std::sin(alpha));
            double tangential = v * r1 / turn + dv2, stationSpeed = n2 * r2;
            closing = std::hypot(stationSpeed * std::sin(alpha), tangential + stationSpeed * std::cos(alpha));
        }
    }
    bool ok(int mode) const {
        if (path.unsafe())
            return false;
        if (mode == 0)
            return std::abs(path.near - desiredNear) < .1 && std::abs(path.far - desiredFar) < .1;
        if (mode == 1)
            return path.e < .00001 && std::abs(path.period - need) < .1;
        return std::abs(turn - r2) < .1 && std::abs(drift) < .0001 &&
               std::abs(dv1) + std::abs(dv2) <= budget + .00001 &&
               (mode == 2 || (distance < .1 && closing < .0001));
    }
    Vec station(double t) const { return Vec{r2, 0}.rotate(phase + t * circle / periodAt(mu, r2)); }
};
inline bool pass(const Lab &r) {
    return Flight(r).ok(r.mode);
}
inline void init(Lab &r) {
    auto d = setting(r);
    for (int i = 0; i < size(r); i++) {
        int offset = (i && r.level < 2) ? 0 : (1 + (r.level + 2 * i) % 4);
        if (i == 2)
            offset = 2 + r.level % 5;
        r.s[i] = wrap(d[i] + offset, options[r.mode][i]);
    }
}
inline bool valid(const Lab &r) {
    for (int i = 0; i < 3; i++)
        if (r.s[i] < 0 || r.s[i] >= options[r.mode][i])
            return false;
    return r.cursor >= 0 && r.cursor < size(r) && r.s[3] >= 0 && r.s[3] < 2000000000;
}
inline Event key(Lab &r, Key k) {
    if (k == R1) {
        r.s[3] = int(r.elapsed % 2000000000);
        return Event::Show;
    }
    auto e = dialControl(r, k, size(r), options[r.mode]);
    if (e == Event::Turn)
        r.s[3] = int(r.elapsed % 2000000000);
    return e;
}
inline string instructions(int m) {
    return array<string, 4>{tr("Старт справа. Угол отсчитывается от касательной, положительный наклон направлен "
                            "от планеты. Подгони обе высоты. Орбита не должна пересекать поверхность."),
                            tr("Подбери высоту и скорость кругового полёта с заданным периодом. На круге "
                            "ближняя и дальняя высоты совпадают. На большем радиусе круговая скорость ниже."),
                            tr("Первый импульс переносит дальний или ближний край эллипса на целевой круг. "
                            "Второй выравнивает скорость. Знак минус означает торможение."),
                            tr("Для встречи с почтовой станцией подбери оба импульса, затем время ожидания. За "
                            "полёт станция тоже движется. R1 повторяет перелёт от первого импульса.")}[m];
}
inline Report report(const Lab &r) {
    Report p;
    Flight f(r);
    p.controls = tr("Стрелки выбирают    A и L1 меняют    R1 повтор");
    p.theory = instructions(r.mode);
    if (r.mode == 0) {
        p.goal = tr("Высоты орбиты от ") + km(f.desiredNear - radius) + tr(" до ") + km(f.desiredFar - radius);
        p.knobs = {{tr("Скорость"), velocity(f.v)}, {tr("Угол"), num(f.tilt) + "°"}};
        p.readout = tr("Высоты от ") + km(f.path.near - radius) + tr(" до ") + km(f.path.far - radius);
        p.hint = tr("Скорость меняет размер эллипса, угол влияет на вытянутость.");
        p.formula = "v² = μ × (2 / r − 1 / a)";
        p.analysis = tr("Параметр планеты μ = ") + num(f.mu) + tr(" км³/с². Радиус старта ") + km(f.r1) +
                     tr(". По скорости получили большую полуось a = ") + km(f.path.a) +
                     tr(". Высота отсчитывается от поверхности.");
    } else if (r.mode == 1) {
        p.goal = tr("Круговая орбита с периодом ") + minutes(f.need);
        p.knobs = {{tr("Высота"), km(f.r1 - radius)}, {tr("Скорость"), velocity(f.v)}};
        p.readout =
            tr("Период ") + minutes(f.path.period) + tr("    ·    Перепад высот ") + km(f.path.far - f.path.near);
        p.hint = f.path.e > 1.e-5 ? tr("Подбери скорость, чтобы перепад высот стал нулевым.")
                                  : tr("Для большего периода нужен больший радиус.");
        p.formula = "v = √(μ / r)     T = 2πr / v";
        p.analysis = tr("На расстоянии ") + km(f.r1) + tr(" от центра круговая скорость равна ") + velocity(f.v0) +
                     tr(". Период кругового движения здесь ") + minutes(periodAt(f.mu, f.r1)) +
                     tr(". Текущий период ") + minutes(f.path.period) + ".";
    } else {
        p.goal = string(r.mode == 3 ? tr("Стыковка") : tr("Круговой перелёт")) + tr("  ·  высота ") + km(f.r2 - radius);
        p.knobs = {{tr("Импульс 1"), velocity(f.dv1)}, {tr("Импульс 2"), velocity(f.dv2)}};
        if (r.mode == 3)
            p.knobs.push_back({pick("Launch delay", "До старта", "发射倒计时"), minutes(f.wait)});
        p.readout = r.mode == 2
                        ? tr("Запас Δv ") + velocity(f.budget) + tr("   ·   Расход ") +
                              velocity(std::abs(f.dv1) + std::abs(f.dv2))
                        : tr("На финише  ") + km(f.distance) + tr("   ·   Разность скоростей ") + velocity(f.closing);
        p.hint = std::abs(f.turn - f.r2) > .1 ? tr("Меняй первый импульс до совпадения высот.")
                 : std::abs(f.drift) > .0001  ? tr("Вторым импульсом убери разницу круговых скоростей.")
                                              : tr("Сдвинь время старта, пока станция не встретит корабль.");
        p.formula = "Δv = |Δv1| + |Δv2|";
        p.analysis = tr("Полуоборот до высоты ") + km(f.turn - radius) + tr(" занимает ") + minutes(f.arrival) +
                     tr(". На финише отличие от круговой скорости ") + velocity(f.drift) +
                     tr(". Импульсы мгновенные, сопротивления нет.");
    }
    if (f.path.unsafe())
        p.readout = tr("Траектория пересекает поверхность");
    return p;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &r) {
    auto d = setting(r);
    return dialSolution(r, options[r.mode], size(r), d.data());
}
#endif
} // namespace pocket::lesson
