#pragma once
#include "../shared/locale.hpp"
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstdlib>
#include <cmath>
#include <random>
#include <string>
#include <string_view>
#include <vector>
#include <stdexcept>

#include <iomanip>
#include <sstream>
#include <utility>
#include <numeric>
#include <limits>

#ifndef GAME_ID
#error Define GAME_ID for one of the games in catalog.sh
#endif
namespace pocket {
using std::array;
using std::string;
using std::to_string;
constexpr int gameId = GAME_ID;
constexpr bool electrician = gameId == 2;
constexpr bool campaign = true;
constexpr int stages = 10;
constexpr uint64_t maxTime = 9999999999ull;
constexpr uint32_t maxMoves = 9999999;
#if GAME_ID == 2
constexpr auto title = "Электрик", app = "Electrician", chapter = "Цепи";
constexpr const char *chapters[4] = {"Последовательно", "Параллельно", "Смешанные цепи", "Подбери ток"};
constexpr const char *captions[4] = {"Один путь для тока", "Независимые ветви", "Общий участок и ветви",
                                     "Сопротивление и ток"};
#elif GAME_ID == 6
constexpr auto title = "Портовый кран", app = "Crane", chapter = "Крановщик";
constexpr const char *chapters[4] = {"На весах", "Рычаги", "Полиспаст", "Погрузка"};
constexpr const char *captions[4] = {"Уравновесь груз", "Плечо и сила", "Сила и длина троса",
                                     "Лебёдка и бюджет"};
#elif GAME_ID == 7
constexpr auto title = "Часовщик", app = "Clockwork", chapter = "Мастерская";
constexpr const char *chapters[4] = {"Пара колёс", "Направление", "Ремни", "Редуктор"};
constexpr const char *captions[4] = {"Зубья и скорость", "Соседние шестерни", "Прямой или крестом",
                                     "Две ступени передачи"};
#elif GAME_ID == 8
constexpr auto title = "Капитан Архимед", app = "Buoyancy", chapter = "Верфь";
constexpr const char *chapters[4] = {"Плот", "Погружение", "Балласт", "Спасатели"};
constexpr const char *captions[4] = {"Масса и объём", "Осадка в разной воде", "Нейтральная плавучесть",
                                     "Груз и равновесие"};
#elif GAME_ID == 9
constexpr auto title = "Водопроводчик", app = "Water", chapter = "Водоканал";
constexpr const char *chapters[4] = {"Башня", "Два бака", "Трубопровод", "Гидропресс"};
constexpr const char *captions[4] = {"Напор у дома", "Общий уровень", "Поток и сопротивление",
                                     "Площадь поршня"};
#elif GAME_ID == 10
constexpr auto title = "Солнечный луч", app = "Optics", chapter = "Оптика";
constexpr const char *chapters[4] = {"У берега", "Линза", "Палитра", "Телескоп"};
constexpr const char *captions[4] = {"Свет на границе сред", "Собери изображение", "Смешай цветные лучи",
                                     "Пара линз"};
#elif GAME_ID == 11
constexpr auto title = "Тёплый дом", app = "Homeheat", chapter = "Микроклимат";
constexpr const char *chapters[4] = {"Кружка чая", "Утепление", "Солнце", "Зимовка"};
constexpr const char *captions[4] = {"Остывание и нагрев", "Стены и окна", "Тень и вентиляция",
                                     "Тепло и расход энергии"};
#elif GAME_ID == 12
constexpr auto title = "Космическая почта", app = "Orbit", chapter = "Орбиты";
constexpr const char *chapters[4] = {"Старт", "На орбите", "Переход", "Стыковка"};
constexpr const char *captions[4] = {"Импульс и притяжение", "Высота и скорость", "Экономь топливо",
                                     "Выбери момент старта"};
#elif GAME_ID == 13
constexpr auto title = "Мастер звука", app = "Acoustics", chapter = "Акустика";
constexpr const char *chapters[4] = {"Струна", "Эхо", "Две волны", "Резонатор"};
constexpr const char *captions[4] = {"Длина и натяжение", "Измерь расстояние", "Фаза и амплитуда",
                                     "Настрой трубу"};
#elif GAME_ID == 14
constexpr auto title = "Фабрика молекул", app = "Molecules", chapter = "Молекулы";
constexpr const char *chapters[4] = {"Атомы", "Связи", "Уравнения", "Запасы"};
constexpr const char *captions[4] = {"Собери состав", "Проверь валентность", "Баланс атомов",
                                     "Лимит и остаток"};
#elif GAME_ID == 15
constexpr auto title = "Сад Менделя", app = "Garden", chapter = "Оранжерея";
constexpr const char *chapters[4] = {"Лепестки", "Потомство", "Родословная", "Два признака"};
constexpr const char *captions[4] = {"Окраска и аллели", "Решётка Пеннета", "Восстанови генотип",
                                     "Независимые признаки"};
#elif GAME_ID == 16
constexpr auto title = "Живой остров", app = "Island", chapter = "Экосистема";
constexpr const char *chapters[4] = {"Луг", "Стадо", "Хищники", "Сто лет"};
constexpr const char *captions[4] = {"Вода и растения", "Пастбище и травоядные", "Пищевая сеть",
                                     "Устойчивая популяция"};
#elif GAME_ID == 17
constexpr auto title = "Планета погоды", app = "Weather", chapter = "Метеостанция";
constexpr const char *chapters[4] = {"Облако", "Ветер", "Перевал", "Побережье"};
constexpr const char *captions[4] = {"Точка росы", "Давление и поток", "Осадки в горах", "Море и суша"};
#elif GAME_ID == 18
constexpr auto title = "Логические ворота", app = "Logic", chapter = "Схемы";
constexpr const char *chapters[4] = {"Вентиль", "Автоматика", "Сложение", "Память"};
constexpr const char *captions[4] = {"Таблица истинности", "Несколько условий", "Сумма и перенос",
                                     "Триггер и счётчик"};
#elif GAME_ID == 19
constexpr auto title = "Робот-почтальон", app = "Postbot", chapter = "Маршруты";
constexpr const char *chapters[4] = {"Первые письма", "Циклы", "Развилки", "Процедуры"};
constexpr const char *captions[4] = {"Команды по клеткам", "Повторяй узор", "Проверяй путь",
                                     "Вызов подпрограммы"};
#elif GAME_ID == 20
constexpr auto title = "Строитель мостов", app = "Bridges", chapter = "Переправы";
constexpr const char *chapters[4] = {"Ферма", "Под нагрузкой", "Тросы", "Смета"};
constexpr const char *captions[4] = {"Жёсткие треугольники", "Сжатие и растяжение", "Тяги и подпорки",
                                     "Прочность и цена"};
#elif GAME_ID == 21
constexpr auto title = "Остров вероятностей", app = "Chance", chapter = "Вероятности";
constexpr const char *chapters[4] = {"Кости", "Двери и приз", "Совпадения", "Случайный путь"};
constexpr const char *captions[4] = {"Суммы и шансы", "Менять ли дверь", "Дни рождения", "Шаги и ожидание"};
#elif GAME_ID == 22
constexpr auto title = "Чёрный ящик", app = "Blackbox", chapter = "Гипотезы";
constexpr const char *chapters[4] = {"Механизм", "Сеть", "Логика", "Функция"};
constexpr const char *captions[4] = {"Передаточное отношение", "Ток и напряжение", "Двоичные входы",
                                     "Найди правило"};
#else
#error Unknown K36 game
#endif
inline string modeTitle(int m) {
    return tr(chapters[m]);
}
inline string num(double value, int digits = 2) {
    if (!std::isfinite(value))
        return "—";
    const double epsilon = 0.5 * std::pow(10., -digits);
    if (std::fabs(value) < epsilon)
        return "0";
    std::ostringstream out;
    out.imbue(std::locale::classic());
    out << std::fixed << std::setprecision(digits) << value;
    string s = out.str();
    if (digits > 0) {
        while (!s.empty() && s.back() == '0')
            s.pop_back();
        if (!s.empty() && s.back() == '.')
            s.pop_back();
    }
    if(language == Language::Russian) std::replace(s.begin(), s.end(), '.', ',');
    return s;
}
inline int wrap(int n, int base) {
    return (n % base + base) % base;
}
inline string duration(uint64_t ms) {
    int s = int(ms / 1000);
    auto two = [](int i) { return (i < 10 ? "0" : "") + to_string(i); };
    return (s >= 3600 ? to_string(s / 3600) + ":" + two(s / 60 % 60) : to_string(s / 60)) + ":" + two(s % 60);
}
// The first fourteen values are physical button indices on the K36.
enum Key { B, A, X, Y, L1, R1, L2, R2, Up, Down, Left, Right, Select, Start, NoKey };
inline bool arrow(Key k) {
    return k >= Up && k <= Right;
}
inline int delta(Key k) {
    return (k == Up || k == Left || k == L1) ? -1 : 1;
}
inline int step(int pos, Key k, int cols, int rows) {
    int x = pos % cols, y = pos / cols;
    if (k == Up || k == Down)
        y = wrap(y + delta(k), rows);
    if (k == Left || k == Right)
        x = wrap(x + delta(k), cols);
    return y * cols + x;
}
enum class Event {
    None,
    Move,
    Pick,
    Blocked,
    Turn,
    Slide,
    Match,
    Miss,
    Win,
    Flash0,
    Flash1,
    Flash2,
    Flash3,
    Wait,
    Back,
    Show,
    Hint
};
struct BaseRound {
    uint32_t seed = 0, moves = 0;
    uint64_t elapsed = 0;
    int level = 0, mode = 0, cursor = 0;
    bool won = false;
    template <class C> void core(C &c) {
        c(seed);
        c(moves);
        c(elapsed);
        c(level);
        c(mode);
        c(cursor);
        c(won);
    }
    void count() {
        if (moves < maxMoves)
            ++moves;
    }
    Event win() {
        won = true;
        return Event::Win;
    }
    Event tick(int) { return Event::None; }
    void init(int m, int l, uint32_t s) {
        level = l;
        mode = m;
        seed = s ? s : 1;
    }
    bool soundState(int m, int l) const {
        return seed && mode == m && level == l && moves <= maxMoves && elapsed <= maxTime && (!won || moves);
    }
};
// Stable across the macOS and Linux standard libraries, including restored rounds.
struct Random {
    uint32_t state;
    explicit Random(uint32_t s) : state(s ? s : 1) {}
    int next(int n) {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return int((uint64_t(state) * uint32_t(n)) >> 32);
    }
    template <class T> void shuffle(T &a, int n) {
        for (int i = n - 1; i > 0; --i)
            std::swap(a[i], a[next(i + 1)]);
    }
};
} // namespace pocket
