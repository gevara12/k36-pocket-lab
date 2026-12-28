// Shared by the three SDL views. Player rows keep the original touch coordinates.
void nameKeyboard(Game &g) {
    auto &e = g.editor;
    v.background(212);
    v.box({10, 10, 620, 415}, night, 245, 17);
    v.player(g.player, 53, 52, 25);
    v.text(Serif, pick("Player name", "Имя игрока", "玩家名称"), 92, 50, light, LeftAligned, 286);
    v.right(Tag, pick("Slot ", "Профиль ", "玩家 ") + to_string(g.player + 1), 602, 51, quiet);
    v.box({30, 91, 580, 65}, deep, 245, 10);
    v.text(Head, e.draft.empty() ? pick("Type a name", "Введи имя", "输入名字") : showLetters(e.draft), 49,
           123, e.draft.empty() ? quiet : gold, LeftAligned, 422);
    v.right(Tag, to_string(e.draft.size()) + " / " + to_string(ProfileBook::capacity), 587, 123, quiet);
    const char *tabs[] = {"ABC", "АБВ", "123", "拼音"};
    for (int i = 0; i < NameEditor::LayoutCount; ++i) {
        int xx = 118 + 134 * i;
        Rect tab{xx - 51, 169, 102, 32};
        v.box(tab, e.layout == i ? gold : cloth, 255, 8);
        v.center(Action, tabs[i], xx, 185, e.layout == i ? ink : light);
        clickable(tab, Target::Layout, i);
    }
    clickable({20, 163, 38, 44}, Target::Keycap, L1);
    clickable({581, 163, 40, 44}, Target::Keycap, R1);
    cap(L1, 20, 185);
    cap(R1, 581, 185);
    bool chinese = e.layout == NameEditor::Chinese;
    for (int i = 0; i < 40; ++i) {
        auto c = e.symbol(i);
        if (!c)
            continue;
        bool on = i == e.cursor;
        Rect r{29 + (i % 10) * 59, 216 + (i / 10) * 41, 53, 36};
        v.box(r, on ? gold : chinese && i >= 30 ? 0x17565f : cloth, 255, 7);
        v.center(c == ' ' ? Tag : Action, c == ' ' ? pick("Space", "Проб.", "空格") : codeToUtf8(c),
                 r.x + 26, r.y + 18,
                 on                   ? ink
                 : chinese && i >= 30 ? mint
                                      : light,
                 46);
        clickable(r, Target::GlyphKey, i);
    }
    if (chinese) {
        v.text(Action, e.query.empty() ? "…" : e.query, 386, 316, aqua, LeftAligned, 106);
        v.right(Tag, to_string(e.first / 10 + 1) + " / " + to_string((e.options.size() + 9) / 10), 601, 316,
                gold, 100);
    }
    string hint =
        g.profiles.failed ? pick("Cannot save. Check the card.", "Ошибка записи. Проверь карту.",
                                 "保存失败，请检查存储卡。")
        : chinese ? pick("Spell a syllable. Pick a character below. Y for more.",
                         "Набери слог и выбери иероглиф внизу. Y листает.",
                         "输入拼音，从下方选字。Y 下一页，SELECT 上一页。")
                  : pick("Save an empty name to restore the default.",
                         "Сохрани пустое имя, чтобы вернуть стандартное.", "留空保存即可恢复默认名字。");
    v.center(Tag, hint, 320, 400, g.profiles.failed ? coral : quiet, 567);
    footer({{A, pick("Add", "Ввод", "输入")},
            {X, pick("Erase", "Стереть", "删除")},
            {Y, chinese ? pick("Next", "Ещё", "翻页") : pick("Case", "Регистр", "大小写")},
            {Start, pick("Save", "ОК", "保存")},
            {B, pick("Cancel", "Отмена", "取消")}});
}
void players(Game &g) {
    if (g.editor.open) {
        nameKeyboard(g);
        return;
    }
    backdrop(g, false);
    auto line = [&](const string &part, int cy) {
        Font f = v.width(Logo, part) > 368 ? Head : Logo;
        v.center(f, part, 164, cy + 4, deep, 302);
        v.center(f, part, 163, cy, light, 302);
    };
    string label = tr(title);
    size_t best = string::npos;
    int narrow = 100000;
    for (auto p = label.find(' '); p != string::npos; p = label.find(' ', p + 1)) {
        int width = std::max(v.width(Logo, label.substr(0, p)), v.width(Logo, label.substr(p + 1)));
        if (width < narrow) {
            best = p;
            narrow = width;
        }
    }
    if (best != string::npos && v.width(Logo, label) > 314) {
        line(label.substr(0, best), 35);
        line(label.substr(best + 1), 81);
    } else
        line(label, 72);
    v.ornament(163, 117, 119, gold);
    v.center(Stat, pick("Who's playing?", "Кто играет?", "谁来玩？"), 163, 150, gold, 282);
    for (int i = 0; i < 3; ++i) {
        bool selected = i == g.player;
        Rect r{selected ? 22 : 29, 180 + 80 * i, selected ? 281 : 267, 68};
        ribbon(r, selected);
        v.player(i, r.x + 39, r.y + 34, 25);
        auto name = g.profileName(i);
        Font face = v.width(Serif, name) > 182 ? (v.width(Action, name) > 182 ? Tag : Action) : Serif;
        v.text(face, name, r.x + 77, r.y + 33, selected ? ink : light, LeftAligned, 158);
        clickable(r, Target::Player, i);
    }
    if (g.profiles.failed) {
        v.box({20, 394, 600, 40}, deep, 246, 9);
        v.center(Tag,
                 pick("Card read-only. Changes apply until exit.",
                      "Нет записи на карту. Настройки до выхода.", "存储卡无法写入，设置仅本次有效。"),
                 320, 414, coral, 580);
    }
    footer({{A, pick("Play", "Играть", "开始")},
            {X, pick("Rename", "Имя", "改名")},
            {Y, pick("English", "Русский", "简体中文")},
            {Select, pick("Help", "Помощь", "帮助")},
            {B, pick("Exit", "Выход", "退出")}});
}
