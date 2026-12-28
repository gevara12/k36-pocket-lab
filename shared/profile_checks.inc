// Runs in each game, in each language, before the normal playthrough.
template <class Capture> static void checkProfiles(Game &g, const fs::path &root, Capture captureName) {
    auto locale = language;
    const auto player = g.player;
    const auto initial = g.profileName(player);
    require(g.page == Page::Players && !g.editor.open, "profile picker");
    g.press(Y);
    require(language == Language((int(locale) + 1) % 3), "language switch");
    g.press(Y);
    g.press(Y);
    require(language == locale, "language cycle");
    g.press(X);
    require(g.editor.open && g.editor.draft.empty(), "rename editor");
    captureName("keyboard");
    g.press(R1);
    g.press(L1);
    require(g.editor.cursor == 0, "shoulder buttons");
    if (locale == Language::Chinese) {
        for (char c : std::string("ming")) {
            const int index = c - 'a';
            for (int n = 0; n < 4 && g.editor.cursor / 10 != index / 10; ++n)
                g.press(Down);
            for (int n = 0; n < 10 && g.editor.cursor % 10 != index % 10; ++n)
                g.press(Right);
            require(g.editor.cursor == index, "pinyin letter");
            g.press(A);
        }
        require(g.editor.query == "ming" && g.editor.options.find(U'明') != std::u32string::npos,
                "Chinese name lookup");
        g.press(Y);
        g.press(Select);
        require(g.editor.first == 0, "candidate pages");
        captureName("pinyin");
        g.press(Down);
        g.press(Down);
        g.press(Down);
        require(g.editor.cursor >= 30, "candidate row");
    }
    g.press(A);
    auto typed = g.editor.draft;
    require(typed.size() == 1, "add a character");
    g.press(X);
    require(g.editor.draft.empty(), "erase");
    g.press(B);
    require(!g.editor.open && g.profileName(player) == initial, "cancel name");
    g.press(X);
    if (locale == Language::Chinese)
        g.press(Up);
    g.press(A);
    g.press(Start);
    require(g.page == Page::Players && !g.editor.open && g.profileName(player) != initial,
            "save name without starting");
    const auto custom = g.profileName(player);
    g.press(Y);
    require(g.profileName(player) == custom, "preserve name across languages");
    g.press(Y);
    g.press(Y);
    g.press(X);
    g.press(X);
    g.press(Start);
    require(!g.editor.open && g.profileName(player) == initial, "blank resets name");
    // Exercise real files without reading an inherited launcher directory.
    const auto path = root / "profile-check";
    auto book = [&] {
        ProfileBook copy({}, true);
        copy.temporary = false;
        copy.root = path;
        copy.read();
        return copy;
    };
    ProfileBook p = book();
    require(p.rename(0, U" Nova  ") && p.rename(1, U"Ёж") && p.rename(2, U"小明"), "store names");
    require(!p.rename(0, U"123456789") && !p.rename(0, U"bad/name"), "name validation");
    p.cycle();
    auto restored = book();
    require(language == Language((int(locale) + 1) % 3) && restored.name(0) == "Nova" &&
                restored.name(1) == "Ёж" && restored.name(2) == "小明",
            "reopen mixed profiles");
    std::ofstream(restored.file(restored.active), std::ios::binary) << "bad";
    auto recovered = book();
    require(language == locale && recovered.items == p.items, "profile rollback");
    auto blocked = root / "blocked-profiles";
    std::ofstream(blocked) << "x";
    recovered.root = blocked;
    require(!recovered.rename(1, U"New") && recovered.failed && recovered.name(1) == "Ёж",
            "failed rename leaves slot intact");
    language = locale;
}
