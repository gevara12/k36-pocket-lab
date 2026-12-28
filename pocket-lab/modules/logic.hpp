#pragma once
namespace pocket::lesson {
// Boolean equations determine all rows. A match on just the selected test
// input never substitutes for a complete truth-table comparison.
constexpr const char *namesGate[] = {"И",    "ИЛИ",  "XOR",  "НЕ И",   "НЕ ИЛИ",
                                     "XNOR", "НЕ A", "НЕ B", "A и ¬B", "¬A и B"};
inline bool gate(int code, bool a, bool b) {
    switch (code) {
    case 0:
        return a && b;
    case 1:
        return a || b;
    case 2:
        return a != b;
    case 3:
        return !(a && b);
    case 4:
        return !(a || b);
    case 5:
        return a == b;
    case 6:
        return !a;
    case 7:
        return !b;
    case 8:
        return a && !b;
    default:
        return !a && b;
    }
}
inline int parts(const Lab &r) {
    return r.mode == 0 ? 1 : r.mode == 2 && r.level >= 5 ? 4 : 2;
}
inline int rows(const Lab &r) {
    return r.mode == 0 || (r.mode == 2 && r.level < 5) ? 4 : 8;
}
constexpr const char *assignments[4][10] = {
    {"Свет только при двух единицах", "Сигнал от любой кнопки", "Ровно один датчик активен",
     "Выключить лишь при двух единицах", "Только если оба входа нулевые", "Сигнал при равных входах",
     "Инвертируй вход A, игнорируя B", "Инвертируй вход B, игнорируя A", "Вход A с запретом от B",
     "Вход B с запретом от A"},
    {"Свет · движение A или B, и темнота C", "Замок · оба ключа или допуск C",
     "Тревога · только один вход и охрана C", "Вал · кнопка A или B без стопа C",
     "Светофор · оба датчика и таймер C", "Выход · любой из трёх датчиков", "Запуск · равные A и B, ключ C",
     "Нечётное число активных входов", "Звонок · только A без B, либо C",
     "Дежурный свет · нет ни A, ни B, ни C"},
    {"Полусумматор · A + B", "Полувычитатель · A − B", "Обратная разность · B − A", "Сложи A и инверсию B",
     "Сложи две инверсии A и B", "Полный сумматор · A + B + C", "Вычитатель · A − B − C",
     "Вычитатель · B − A − C", "Сложи A, инверсию B и C", "Сложи инверсии A и B с C"},
    {"Память · запиши A, сохрани старший бит", "Задержка · сохрани два последних A",
     "Переключай младший бит по A", "Счётчик · плюс один каждый такт", "Счётчик · минус один каждый такт",
     "Разрешение · считай вверх по A", "Разрешение · считай вниз по A", "Два бита · запиши A и его инверсию",
     "Регистр · задержи инверсию A", "Делитель · чередуй младший и копируй его"}};
inline int inputs(const Lab &r, int t) {
    return (array<int, 10>{0x53, 0x6b, 0xa6, 0x67, 0xdc, 0xb3, 0x55, 0x99, 0xa7, 0xb6}[r.level] >> t) & 1;
}
inline int initial(const Lab &r) {
    return array<int, 10>{2, 0, 1, 0, 3, 1, 0, 1, 3, 0}[r.level];
}
constexpr const char *selectors[] = {"Хранить", "D = A", "D = ¬A", "T = A",  "T = 1",
                                     "D = Q",   "T = Q", "T = ¬Q", "T = AQ", "T = A¬Q"};
inline bool trigger(int n, bool q, bool a, bool low) {
    switch (n) {
    case 0:
        return q;
    case 1:
        return a;
    case 2:
        return !a;
    case 3:
        return q != a;
    case 4:
        return !q;
    case 5:
        return low;
    case 6:
        return q != low;
    case 7:
        return q == low;
    case 8:
        return q != (a && low);
    default:
        return q != (a && !low);
    }
}
inline int wantedState(int task, int q, int a) {
    switch (task) {
    case 0:
        return (q & 2) + a;
    case 1:
        return ((q & 1) << 1) + a;
    case 2:
        return q ^ a;
    case 3:
        return (q + 1) & 3;
    case 4:
        return (q + 3) & 3;
    case 5:
        return (q + a) & 3;
    case 6:
        return (q + 4 - a) & 3;
    case 7:
        return 2 - a;
    case 8:
        return 2 * (q & 1) + 1 - a;
    default:
        return 2 * (q & 1) + 1 - (q & 1);
    }
}
struct Reading {
    int a = 0, b = 0, c = 0, d = 0, e = 0, f = 0, h = 0, actual = 0, want = 0;
};
inline Reading read(const Lab &r, int t) {
    Reading z;
    if (r.mode == 3) {
        int q = initial(r), w = q;
        for (int i = 0; i <= t; ++i) {
            z.a = inputs(r, i);
            z.b = q & 1;
            z.c = q >> 1;
            z.d = trigger(r.s[0], z.b, z.a, z.b);
            z.e = trigger(r.s[1], z.c, z.a, z.b);
            q = z.d + 2 * z.e;
            w = wantedState(r.level, w, z.a);
        }
        z.actual = q;
        z.want = w;
        return z;
    }
    bool x = t & 1, y = t & 2, c = t & 4;
    z.a = x;
    z.b = y;
    z.c = c;
    z.d = gate(r.s[0], x, y);
    if (r.mode == 0) {
        z.actual = z.d;
        z.want = gate(r.level, x, y);
    }
    if (r.mode == 1) {
        z.actual = gate(r.s[1], z.d, c);
        z.want = array<bool, 10>{
            (x || y) && c, (x && y) || c, (x != y) && c, (x || y) && !c, x && y && c,
            x || y || c,   (x == y) && c, (x != y) != c, (x && !y) || c, !x && !y && !c}[r.level];
    }
    if (r.mode == 2) {
        z.e = gate(r.s[1], x, y);
        z.f = z.d;
        if (r.level >= 5) {
            z.f = gate(r.s[2], z.d, c);
            z.h = gate(r.s[3], z.d, c);
        }
        z.actual = z.f + 2 * (z.e || z.h);
        int result =
            array<int, 5>{int(x) + y, int(x) - y, int(y) - x, int(x) + !y, int(!x) + !y}[r.level % 5];
        if (r.level >= 5)
            result += (r.level == 6 || r.level == 7) ? -int(c) : int(c);
        z.want = wrap(result, 4);
    }
    return z;
}
inline int correct(const Lab &r) {
    int good = 0;
    for (int i = 0; i < rows(r); ++i) {
        auto z = read(r, i);
        good += z.actual == z.want;
    }
    return good;
}
inline bool pass(const Lab &r) {
    return correct(r) == rows(r);
}
inline void init(Lab &r) {
    for (int i = 0; i < parts(r); i++)
        r.s[i] = r.mode == 3 ? 0 : (r.level + 1 + i * 3) % 6;
    if (pass(r))
        r.s[0] = (r.s[0] + 1) % 10;
    if (pass(r)) {
        r.s[0] = 0;
        r.s[1] = 0;
        if (pass(r))
            r.s[1] = 1;
    }
    for (int n = 0; n < rows(r); n++) {
        auto z = read(r, n);
        if (z.actual != z.want) {
            r.s[4] = n;
            break;
        }
    }
}
inline bool valid(const Lab &r) {
    if (r.cursor < 0 || r.cursor >= parts(r) || r.s[4] < 0 || r.s[4] >= rows(r))
        return false;
    for (int i = 0; i < 4; i++)
        if (r.s[i] < 0 || r.s[i] >= 10)
            return false;
    return true;
}
inline Event key(Lab &r, Key k) {
    if (k == Left || k == Right) {
        r.cursor = wrap(r.cursor + delta(k), parts(r));
        return Event::Move;
    }
    if (k == Up || k == Down) {
        r.s[4] = wrap(r.s[4] + delta(k), rows(r));
        return Event::Move;
    }
    if (k == A || k == R1 || k == L1) {
        auto &code = r.s[r.cursor];
        code = wrap(code + delta(k), 10);
        return Event::Turn;
    }
    return Event::None;
}
inline string binary(int n, bool two) {
    return (two ? to_string(n >> 1) : "") + to_string(n & 1);
}
inline string instructions(int mode) {
    return array<string, 4>{
        tr("Стрелки ↑↓ выбирают строку таблицы. Твой выход должен совпасть с целью для каждого входа. Выбери "
        "операцию по A или L1. Символ ¬ означает НЕ."),
        tr("Выбери блок по ←→. Сначала объедини A с B, затем результат с C. Имена A и B внутри блока означают "
        "его верхний и нижний входы."),
        tr("В паре цифр справа сумма или разность, слева перенос или заём. Верхние блоки считают младший бит, "
        "нижние дают перенос. C входит со второй ступени."),
        tr("Смотри восемь тактов сверху вниз. Q означает старый младший бит. D записывает значение, T при "
        "единице меняет бит на обратный. Оба обновляются одновременно.")}[mode];
}
inline Report report(const Lab &r) {
    Report p;
    auto z = read(r, r.s[4]);
    p.goal = tr(assignments[r.mode][r.level]);
    int ok = correct(r);
    string a = binary(z.actual, r.mode > 1), b = binary(z.want, r.mode > 1);
    p.readout = tr("Совпало ") + to_string(ok) + " / " + to_string(rows(r)) + tr("     ·     Выход ") + a +
                tr("     ·     Цель ") + b;
    int first = 0;
    for (; first < rows(r); first++) {
        auto u = read(r, first);
        if (u.actual != u.want)
            break;
    }
    p.hint = tr("Проверь ") + string(r.mode == 3 ? tr("такт ") : tr("строку ")) + to_string(first + 1) +
             tr(". Измени блок и сравни выходы.");
    if (pass(r))
        p.hint = tr("Все выходы соответствуют цели.");
    p.action = tr("Блок");
    p.controls = tr("←→ блок    ↑↓ входы    A и L1 выбор операции");
    p.theory = instructions(r.mode);
    string base = "A = " + to_string(z.a) + ", B = " + to_string(z.b);
    if (r.mode == 3) {
        p.formula = tr("Начало ") + binary(initial(r), true) + tr("    Q — младший бит");
        p.analysis = tr("Такт ") + to_string(r.s[4] + 1) + tr(". До фронта ") + binary(z.b + 2 * z.c, true) +
                     tr(", вход A = ") + to_string(z.a) + tr(". После фронта ") + a +
                     tr(". Два бита хранят числа от 0 до 3. Счёт идёт по кругу.");
    } else {
        p.formula = base + (rows(r) > 4 ? ", C = " + to_string(z.c) : "") + "   →   " + a;
        if (r.mode == 0)
            p.analysis = tr("И требует двух единиц, ИЛИ хотя бы одной. XOR отмечает разные биты, XNOR "
                         "одинаковые. При выбранных входах блок даёт ") +
                         a + ".";
        else if (r.mode == 1)
            p.analysis = tr("Первый блок дал ") + to_string(z.d) + tr(". Второй принял это значение сверху и ") +
                         to_string(z.c) + tr(" снизу. Сравни итог ") + a + tr(" с требуемым ") + b +
                         tr(" во всех восьми строках.");
        else
            p.analysis = tr("Первый блок дал ") + to_string(z.d) + tr(". Младший бит на выходе ") +
                         to_string(z.actual & 1) + tr(", старший ") + to_string(z.actual >> 1) +
                         tr(". При вычитании старший бит показывает, понадобился ли заём.");
    }
    for (int i = 0; i < parts(r); ++i)
        p.knobs.push_back({r.mode == 3 ? (i ? tr("Старший") : tr("Младший")) : tr("Блок ") + to_string(1 + i),
                           r.mode == 3 ? tr(selectors[r.s[i]]) : tr(namesGate[r.s[i]])});
    return p;
}
#ifdef POCKET_QA
inline std::vector<Key> solution(const Lab &r) {
    Lab t = r;
    int n = parts(r);
    int sizes[] = {10, 10, 10, 10};
    for (int code = 0; code < (n == 1 ? 10 : n == 2 ? 100 : 10000); code++) {
        int d = code;
        for (int i = 0; i < n; i++) {
            t.s[i] = d % 10;
            d /= 10;
        }
        if (pass(t))
            return dialSolution(r, sizes, n, t.s.data());
    }
    return {};
}
#endif
} // namespace pocket::lesson
