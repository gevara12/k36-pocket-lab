#pragma once
namespace pocket {
inline void View::rules(Game &g) {
    modal({27, 14, 586, 408});
    int page = g.helpPage;
    v.center(Head,
             page == 0     ? tr("Как играть")
             : page == 2   ? tr("Измерения")
             : electrician ? tr("Опыты")
                           : tr("Подсказки"),
             320, 53, light);
    v.ornament(320, 88, 237, gold);
    auto row = [&](int i, const string &a, const string &b) {
        int cy = 126 + i * 77;
        v.disk(72, cy + 9, 16, gold);
        v.center(Action, to_string(i + 1), 72, cy + 9, ink);
        v.text(Action, a, 104, cy - 4, light, LeftAligned, 484);
        v.text(Body, b, 104, cy + 24, quiet, LeftAligned, 483);
    };
    string a = keyName(A);
#ifdef __APPLE__
    string shoulders = tr("Q и E");
#else
    string shoulders = tr("L1 и R1");
#endif
    if (!page) {
        row(0, tr("Собери цепь без свободных концов."), tr("Стрелки выбирают деталь. ") + a + tr(" меняет её."));
        row(1, tr("Зажги только указанные лампы."), tr("Поверни провода, замкни нужные выключатели."));
        row(2, tr("X откроет показания приборов."), tr("Когда цель достигнута, нажми Y для проверки."));
    } else if (page == 1) {
        row(0, tr("На экране «Цепи» нажми X для опытов."), tr("Y меняет схему. ") + shoulders + tr(" выбирают детали."));
        row(1, a + tr(" меняет напряжение батареи."), tr("На лампе меняй сопротивление или сними её."));
        row(2, tr("Разомкни выключатель в одной из ветвей."), tr("В приборах листай расчёты и сравнение стрелками."));
    } else {
        row(0, tr("Для лампы ток I = U / R, мощность P = U × I."),
            tr("Яркость зависит от мощности. Сопротивление задано."));
        row(1, tr("В последовательной цепи ток одинаков."), tr("В параллельных ветвях одинаково напряжение."));
        row(2, tr("В режиме «Подбери ток» меняй лампы."), a + tr(" задаёт 6, 12 или 24 Ом. Открой X и нажми →."));
    }
    v.center(Tag, tr("На экране «Цепи» кнопка Y открывает проект квартиры."), 320, 372, gold, 544);
    footer({{Left, tr("Страница")}, {A, tr("Понятно")}, {B, tr("Назад")}});
}
} // namespace pocket
