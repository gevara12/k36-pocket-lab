#pragma once

namespace pocket::lesson {
// Each card is a complete hypothesis. The instrument can only observe the ports.
struct Pair {
    int left, right;
};
constexpr Pair gears[] = {{12, 24}, {24, 12}, {24, 24}, {12, 12}, {24, 36}, {36, 24},
                          {36, 12}, {12, 36}, {48, 12}, {24, 48}, {48, 24}, {12, 48}};
struct Network {
    int a, b;
    bool parallel;
};
constexpr Network circuits[] = {{2, 4, false}, {4, 2, false}, {3, 3, false}, {2, 6, true},
                                {6, 2, true},  {4, 4, true},  {3, 6, true},  {6, 6, false},
                                {4, 8, false}, {8, 4, false}, {6, 3, true},  {2, 2, true}};
constexpr int instance[4][10] = {{1, 0, 3, 5, 4, 7, 8, 10, 9, 11},
                                 {0, 1, 2, 4, 5, 6, 7, 8, 10, 11},
                                 {0, 1, 2, 4, 3, 6, 5, 9, 7, 11},
                                 {2, 1, 0, 4, 5, 3, 7, 9, 10, 11}};
inline int variants(const Lab &r) {
    return std::min(12, 4 + r.level);
}
inline int device(const Lab &r) {
    return instance[r.mode][r.level];
}
inline int ports(const Lab &r) {
    return r.mode < 2 ? 6 : 8;
}
inline int limit(const Lab &r) {
    return r.mode == 2 ? 4 : 2;
}
inline int challenge(const Lab &r) {
    // Prediction is always made for an input other than the recorded ones.
    if (r.mode == 0)
        return 4 + r.level % 2;
    if (r.mode == 1)
        return 3 + r.level % 3;
    if (r.mode == 2)
        return r.level == 7 ? 0 : (r.level * 5 + 3) % 8;
    return r.level % 2 ? 7 : 0;
}
inline bool gate(int op, bool a, bool b) {
    switch (op) {
    case 0:
        return a && b;
    case 1:
        return a || b;
    case 2:
        return a != b;
    default:
        return !(a && b);
    }
}
inline int ruleValue(int model, int x) {
    switch (model) {
    case 0:
        return x + 2;
    case 1:
        return 2 * x;
    case 2:
        return x * x;
    case 3:
        return 2 - x;
    case 4:
        return std::abs(x) + 2;
    case 5:
        return x * x + 2;
    case 6:
        return 2 * std::abs(x);
    case 7:
        return x * x - 2;
    case 8:
        return (x + 1) * (x + 1);
    case 9:
        return std::abs(x + 2);
    case 10:
        return 2 * x + 2;
    default:
        return std::abs(x - 2);
    }
}
// Return hundredths to compare all observations exactly. Voltages and tooth
// counts were selected so none of the possible readings require rounding.
inline int signal(int mode, int model, int port) {
    if (mode == 0) {
        auto gear = gears[model];
        int input = 3 * (1 + port / 2);
        int shaft = 100 * input * 24 / gear.left;
        return port % 2 ? shaft * 24 / gear.right : -shaft;
    }
    if (mode == 1) {
        auto c = circuits[model];
        int voltage = port < 3 ? 12 : 24;
        int source = 100 * voltage;
        if (port % 3 == 1)
            return source / c.a;
        if (port % 3 == 2)
            return source / c.b;
        if (c.parallel)
            return source / c.a + source / c.b;
        return source / (c.a + c.b);
    }
    if (mode == 2) {
        bool wire = gate(model / 4, port & 4, port & 2);
        return 100 * gate(model % 4, wire, port & 1);
    }
    return 100 * ruleValue(model, port - 3);
}
inline string inputText(int mode, int port) {
    if (mode == 0)
        return string(port % 2 ? "II × " : "I × ") + to_string(3 * (1 + port / 2));
    if (mode == 1) {
        constexpr const char *branch[] = {"AB", "A", "B"};
        return string(branch[port % 3]) + (port < 3 ? tr(" 12 В") : tr(" 24 В"));
    }
    if (mode == 2)
        return to_string(port >> 2) + to_string((port >> 1) & 1) + to_string(port & 1);
    return "x = " + to_string(port - 3);
}
inline string valueText(int mode, int v) {
    return num(v / 100.) + (mode == 0 ? tr(" об.") : mode == 1 ? tr(" А") : "");
}
inline string card(int mode, int model) {
    if (mode == 0)
        return to_string(gears[model].left) + " → " + to_string(gears[model].right);
    if (mode == 1) {
        auto c = circuits[model];
        return to_string(c.a) + (c.parallel ? tr(" пар ") : tr(" посл ")) + to_string(c.b);
    }
    if (mode == 2) {
        const char *names[] = {tr("И"), tr("ИЛИ"), "XOR", tr("НЕ И")};
        return string(names[model / 4]) + " → " + names[model % 4];
    }
    constexpr const char *rules[] = {"x + 2", "2x",     "x²",       "2 − x",   "|x| + 2", "x² + 2",
                                     "2|x|",  "x² − 2", "(x + 1)²", "|x + 2|", "2x + 2",  "|x − 2|"};
    return rules[model];
}

enum Memory { portIndex, modelIndex, predictionIndex, used, history };
struct Outcomes {
    array<int, 12> values{};
    int n = 0;
};
inline Outcomes possible(const Lab &r) {
    Outcomes result;
    for (int i = 0; i < variants(r); ++i) {
        int y = signal(r.mode, i, challenge(r));
        auto end = result.values.begin() + result.n;
        if (std::find(result.values.begin(), end, y) == end)
            result.values[result.n++] = y;
    }
    return result;
}
inline void init(Lab &r) {
    r.s.fill(0);
    r.cursor = 0;
    if (r.s[portIndex] == challenge(r))
        ++r.s[portIndex];
}
inline bool tested(const Lab &r, int input) {
    for (int i = 0; i < r.s[used]; ++i)
        if (r.s[history + i] == input)
            return true;
    return false;
}
inline bool valid(const Lab &r) {
    auto &s = r.s;
    if (r.cursor < 0 || r.cursor > 4 || s[portIndex] < 0 || s[portIndex] >= ports(r) ||
        s[portIndex] == challenge(r) || s[modelIndex] < 0 || s[modelIndex] >= variants(r) ||
        s[predictionIndex] < 0 || s[predictionIndex] >= possible(r).n || s[used] < 0 || s[used] > limit(r))
        return false;
    for (int i = 0; i < s[used]; ++i) {
        int probe = s[history + i];
        if (probe < 0 || probe >= ports(r) || probe == challenge(r))
            return false;
        for (int j = 0; j < i; ++j)
            if (s[history + j] == probe)
                return false;
    }
    for (int i = history + s[used]; i < 96; ++i)
        if (s[i])
            return false;
    return true;
}
inline Event key(Lab &r, Key k) {
    if (arrow(k)) {
        r.cursor = wrap(r.cursor + delta(k), 5);
        return Event::Move;
    }
    if (k != A && k != R1 && k != L1)
        return Event::None;
    auto &s = r.s;
    if (r.cursor == 0) {
        do {
            s[portIndex] = wrap(s[portIndex] + delta(k), ports(r));
        } while (s[portIndex] == challenge(r));
    } else if (r.cursor == 1) {
        if (s[used] >= limit(r) || tested(r, s[portIndex]))
            return Event::Blocked;
        s[history + s[used]] = s[portIndex];
        ++s[used];
    } else if (r.cursor == 2) {
        s[modelIndex] = wrap(s[modelIndex] + delta(k), variants(r));
    } else if (r.cursor == 3) {
        s[predictionIndex] = wrap(s[predictionIndex] + delta(k), possible(r).n);
    } else {
        if (!s[used])
            return Event::Blocked;
        s[used] = 0;
        std::fill(s.begin() + history, s.end(), 0);
    }
    return Event::Turn;
}
inline bool consistent(const Lab &r, int model) {
    for (int i = 0; i < r.s[used]; ++i) {
        int port = r.s[history + i];
        if (signal(r.mode, model, port) != signal(r.mode, device(r), port))
            return false;
    }
    return true;
}
inline int remaining(const Lab &r) {
    int count = 0;
    for (int i = 0; i < variants(r); ++i)
        count += consistent(r, i);
    return count;
}
inline bool predicted(const Lab &r) {
    return possible(r).values[r.s[predictionIndex]] == signal(r.mode, device(r), challenge(r));
}
inline bool pass(const Lab &r) {
    return !r.lab && remaining(r) == 1 && consistent(r, r.s[modelIndex]) && predicted(r);
}
inline string instructions(int mode) {
    const string common = tr("Выбери вход и нажми «Проба». Найди единственную версию и дай прогноз для "
                          "контроля. Сброс очищает журнал. ");
    if (mode == 0)
        return common + tr("I и II обозначают валы. Знак минус означает обратный ход.");
    if (mode == 1)
        return common + tr("АВ — вся сеть. А и В можно проверять по отдельности.");
    if (mode == 2)
        return common + tr("Первые два бита идут на первые ворота. Третий идёт на вторые.");
    return common + tr("Меняй знак входа. Вертикальные черты означают модуль.");
}
inline Report report(const Lab &r) {
    Report q;
    int m = r.mode;
    auto &s = r.s;
    auto options = possible(r);
    int control = challenge(r);
    int y = options.values[s[predictionIndex]];
    q.goal = tr("Найди устройство и предскажи ответ на контроль");
    q.readout = "№ " + to_string(r.level + 1) + tr("   Контроль   ") + inputText(m, control) + " → " +
                valueText(m, y) + tr("   •   Пробы ") + to_string(s[used]) + tr(" из ") + to_string(limit(r));
    if (m == 0) {
        q.theory = tr("На каждой ступени ведущее колесо имеет 24 зуба. Карточка задаёт числа зубьев двух "
                   "ведомых колёс. Каждое зацепление обращает ход. Валы I и II дают разные подсказки.");
        q.formula = "I = −x × 24/a     II = −I × 24/b";
    } else if (m == 1) {
        q.theory = tr("В цепочке сопротивления складываются. В параллельных ветвях токи складываются. Вход AB "
                   "проверяет всю сеть. A и B проверяют каждый резистор отдельно.");
        q.formula = tr("I = U/R     посл • A+B     пар • A×B/(A+B)");
    } else if (m == 2) {
        q.theory = tr("И даёт 1 при двух единицах, ИЛИ при любой единице, XOR при разных битах. НЕ И меняет "
                   "ответ И на обратный. Подбери входы, которые различат похожие пары ворот.");
        q.formula = tr("Выход = вторые ворота(первые(a,b), c)");
    } else {
        q.theory = tr("Несколько правил могут давать один ответ. Квадрат и модуль скрывают знак аргумента. "
                   "Проверяй точки, где подозреваемые правила расходятся сильнее всего.");
        q.formula = tr("Для каждого наблюдения должно быть y = f(x)");
    }
    if (!s[used])
        q.hint = tr("Выбери вход и запусти пробу. Сравни отклик с версиями.");
    else if (remaining(r) > 1)
        q.hint = s[used] == limit(r) ? tr("Сбрось журнал и выбери входы, где версии расходятся.")
                                     : tr("Несколько версий подходят. Проведи ещё одну пробу.");
    else if (!consistent(r, s[modelIndex]))
        q.hint = tr("Сверь колонку «Версия» с показаниями ящика.");
    else
        q.hint = tr("Подставь контрольный вход в найденное правило.");
    int sample = s[used] ? s[history + s[used] - 1] : s[portIndex];
    string result = valueText(m, signal(m, s[modelIndex], sample));
    q.analysis = tr("Версия ") + card(m, s[modelIndex]) + tr(" для входа ") + inputText(m, sample) + tr(" даёт ") +
                 result +
                 tr(". Совпадение в одной точке ещё не доказывает правило. Вывод ограничен набором карточек.");
    q.knobs = {{tr("Вход"), inputText(m, s[portIndex])},
               {tr("Проба"), tested(r, s[portIndex]) ? tr("Была") : tr("Пуск")},
               {tr("Версия"), "№ " + to_string(s[modelIndex] + 1)},
               {tr("Прогноз"), valueText(m, y)},
               {tr("Журнал"), tr("Сброс")}};
    q.action = tr("Выбрать");
    return q;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &initial) {
    Lab r = initial;
    std::vector<Key> keys;
    auto press = [&](Key k) {
        key(r, k);
        keys.push_back(k);
    };
    auto select = [&](int pos) {
        while (r.cursor != pos)
            press(Right);
    };
    // Choose the available probe eliminating the largest number of rivals.
    while (remaining(r) > 1 && r.s[used] < limit(r)) {
        int best = -1, count = remaining(r);
        for (int i = 0; i < ports(r); ++i) {
            if (tested(r, i) || i == challenge(r))
                continue;
            Lab probe = r;
            probe.s[history + probe.s[used]] = i;
            ++probe.s[used];
            int n = remaining(probe);
            if (n < count) {
                best = i;
                count = n;
            }
        }
        if (best < 0)
            break;
        select(0);
        while (r.s[portIndex] != best)
            press(A);
        select(1);
        press(A);
    }
    select(2);
    for (int i = 0; i < variants(r) && !consistent(r, r.s[modelIndex]); ++i)
        press(A);
    select(3);
    for (int i = 0; i < possible(r).n && !predicted(r); ++i)
        press(A);
    return keys;
}
#endif
} // namespace pocket::lesson
