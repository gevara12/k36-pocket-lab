#pragma once
#include "common.hpp"

namespace pocket {
// One ideal source, zero-ohm leads, open/closed switches and ohmic lamps.
// Meters use Kirchhoff's current law; the picture never decides the answer.
enum class Part : uint8_t { Empty, Lead, Lamp, Switch, Cell };
constexpr int wires = 49, pins = 4 * wires, maxBulbs = 6;
constexpr double epsilon = 1e-8;
constexpr array<double, 4> resistance{6., 12., 24., 0.};
inline const char *lampSymbol(int k) {
    const char *ru[] = {"А", "Б", "В", "Г", "Д", "Е"};
    constexpr const char *latin[] = {"A", "B", "C", "D", "E", "F"};
    return language == Language::Russian ? ru[k] : latin[k];
}
using Settings = array<uint8_t, wires>;
inline int rotateBits(int mask, int steps) {
    return ((mask << steps) | (mask >> (4 - steps))) & 15;
}
struct Element {
    Part part = Part::Empty;
    int ends = 0, bulb = -1, positive = 1;
    bool series() const { return part == Part::Lamp || part == Part::Cell || part == Part::Switch; }
    int mask(int v) const { return part == Part::Lead ? rotateBits(ends, v) : ends; }
};
struct Reading {
    double volts = 0, amps = 0, watts = 0;
    bool floating = false;
};
struct Meter {
    array<Reading, maxBulbs> lamp{};
    array<array<double, 4>, wires> flow{};
    double total = 0, ohms = 0;
    int lit = 0, loose = 0;
    bool fault = false;
};
struct Circuit {
    array<Element, wires> parts{};
    Settings goal{};
    array<int, 3> switches{};
    int rotation = 0;
    int bulbs = 0, source = 0, volts = 6, branches = 1, common = 0;
    int lampAt(int i) const {
        for (int j = 0; j < wires; ++j)
            if (parts[j].bulb == i)
                return j;
        return -1;
    }
    static int adjacent(int i, int d) {
        int x = i % 7 + (d == 1) - (d == 3), y = i / 7 + (d == 2) - (d == 0);
        return x < 0 || x >= 7 || y < 0 || y >= 7 ? -1 : x + 7 * y;
    }
    Meter read(const Settings &dial, int voltage) const {
        Meter meter;
        // Each connected conductor becomes one voltage node. Keep a spanning
        // forest of its segments to reconstruct signed current for the dots.
        array<int, pins> parent{}, head{}, tree{};
        array<int, pins * 2> link{}, to{};
        parent.fill(-1);
        head.fill(-1);
        int edges = 0;
        auto root = [&](int i) {
            while (parent[i] >= 0)
                i = parent[i];
            return i;
        };
        auto join = [&](int a, int b) {
            int u = root(a), v = root(b);
            if (u == v)
                return;
            if (parent[u] > parent[v])
                std::swap(u, v);
            parent[u] += parent[v];
            parent[v] = u;
            to[edges] = b;
            link[edges] = head[a];
            head[a] = edges++;
            to[edges] = a;
            link[edges] = head[b];
            head[b] = edges++;
        };
        int plus = source * 4 + parts[source].positive, minus = source * 4 + (parts[source].positive ^ 2);
        array<int, maxBulbs> first{}, second{};
        array<double, maxBulbs> g{};
        for (int i = 0; i < wires; ++i) {
            const auto &e = parts[i];
            int mask = e.mask(dial[i]), firstPin = -1;
            for (int d = 0; d < 4; ++d)
                if (mask & (1 << d)) {
                    int j = adjacent(i, d);
                    if (j < 0 || !(parts[j].mask(dial[j]) & (1 << (d ^ 2))))
                        ++meter.loose;
                    else if (i < j)
                        join(4 * i + d, 4 * j + (d ^ 2));
                    if (firstPin < 0)
                        firstPin = 4 * i + d;
                    else if (e.part == Part::Lead || (e.part == Part::Switch && dial[i]))
                        join(firstPin, 4 * i + d);
                }
            if (e.part == Part::Lamp) {
                int b = e.bulb;
                first[b] = firstPin;
                second[b] = firstPin ^ 2;
                if (dial[i] < 3)
                    g[b] = 1. / resistance[dial[i]];
            }
        }
        if (root(plus) == root(minus)) {
            meter.fault = true;
            return meter;
        }
        // Ignore floating islands. Only accessible nets enter the small
        // nodal matrix, so an unplugged branch cannot make it singular.
        array<int, pins> index{};
        index.fill(-1);
        index[root(minus)] = 0;
        index[root(plus)] = 1;
        int n = 2;
        for (int pass = 0; pass < bulbs; ++pass)
            for (int b = 0; b < bulbs; ++b)
                if (g[b]) {
                    int &u = index[root(first[b])];
                    int &v = index[root(second[b])];
                    if (u >= 0 && v < 0)
                        v = n++;
                    if (v >= 0 && u < 0)
                        u = n++;
                }
        constexpr int maxNodes = 2 + maxBulbs;
        double matrix[maxNodes][maxNodes + 1]{};
        matrix[0][0] = matrix[1][1] = 1.;
        matrix[1][n] = voltage;
        for (int b = 0; b < bulbs; ++b)
            if (g[b]) {
                int u = index[root(first[b])], v = index[root(second[b])];
                if (u >= 2) {
                    matrix[u][u] += g[b];
                    matrix[u][v] -= g[b];
                }
                if (v >= 2) {
                    matrix[v][v] += g[b];
                    matrix[v][u] -= g[b];
                }
            }
        for (int i = 0; i < n; ++i) {
            int best = i;
            for (int j = i + 1; j < n; ++j)
                if (std::abs(matrix[j][i]) > std::abs(matrix[best][i]))
                    best = j;
            if (best != i)
                for (int j = i; j <= n; ++j)
                    std::swap(matrix[best][j], matrix[i][j]);
            double p = matrix[i][i];
            if (std::abs(p) < epsilon)
                throw std::runtime_error("Floating network");
            for (int j = i; j <= n; ++j)
                matrix[i][j] /= p;
            for (int j = 0; j < n; ++j)
                if (i != j) {
                    double t = matrix[j][i];
                    for (int k = i; k <= n; ++k)
                        matrix[j][k] -= matrix[i][k] * t;
                }
        }
        array<double, pins> injection{};
        for (int b = 0; b < bulbs; ++b) {
            auto &val = meter.lamp[b];
            int u = index[root(first[b])], v = index[root(second[b])];
            if (u < 0 || v < 0) {
                val.floating = true;
                continue;
            }
            double dv = matrix[u][n] - matrix[v][n], i = dv * g[b];
            val.volts = std::abs(dv);
            val.amps = std::abs(i);
            val.watts = dv * i;
            if (val.amps > epsilon)
                meter.lit |= 1 << b;
            if (u == 1)
                meter.total += i;
            if (v == 1)
                meter.total -= i;
            injection[first[b]] -= i;
            injection[second[b]] += i;
        }
        if (meter.total <= epsilon) {
            meter.total = 0;
            return meter;
        }
        meter.ohms = voltage / meter.total;
        injection[plus] += meter.total;
        injection[minus] -= meter.total;
        // Walk each tree from its leaves. Positive means outward through a pin.
        tree.fill(-1);
        array<int, pins> order{};
        int count = 0;
        for (int pin = 0; pin < pins; ++pin)
            if (head[pin] >= 0 && tree[pin] < 0) {
                int i = count;
                order[count++] = pin;
                tree[pin] = pin;
                for (; i < count; ++i)
                    for (int j = head[order[i]]; j >= 0; j = link[j]) {
                        int at = to[j];
                        if (tree[at] >= 0)
                            continue;
                        tree[at] = order[i];
                        order[count++] = at;
                    }
            }
        for (int i = count - 1; i >= 0; --i) {
            int a = order[i], b = tree[a];
            if (a == b)
                continue;
            injection[b] += injection[a];
            if (a / 4 == b / 4)
                continue;
            meter.flow[a / 4][a % 4] = injection[a];
            meter.flow[b / 4][b % 4] = -injection[a];
        }
        return meter;
    }
};
} // namespace pocket
