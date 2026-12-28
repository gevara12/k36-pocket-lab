#pragma once
#include <array>
#include <filesystem>
#include <string>
#include <string_view>
#include <vector>
#include "locale.hpp"

namespace pocket {
struct Syllable {
    const char *spelling;
    const char32_t *characters;
};
#include "pinyin.inc"
inline bool validLetter(uint32_t code) {
    if (code < 128)
        return (code >= 'A' && code <= 'Z') || (code >= 'a' && code <= 'z') ||
               (code >= '0' && code <= '9') || code == ' ' || code == '-' || code == '_' || code == '.';
    if ((code >= 0x410 && code <= 0x44f) || code == 0x401 || code == 0x451)
        return true;
    return isHan(code) &&
           std::binary_search(std::begin(nameCharacters), std::end(nameCharacters) - 1, char32_t(code));
}
inline std::string showLetters(const std::u32string &s) {
    std::string result;
    for (auto c : s)
        result += codeToUtf8(c);
    return result;
}
// A profile is just a label for a numbered slot. Each of the 25 executables
// reads this separate, versioned record. No save data depends on a name.
struct ProfileBook {
    static constexpr int capacity = 8;
    static constexpr uint32_t tag = 0x31424c50; // PLB1
    using Items = std::array<std::u32string, 3>;
    Items items{};
    fs::path root;
    uint64_t revision = 0;
    int active = -1;
    bool temporary = false, failed = false;
    fs::path file(int bank) const { return root / (bank ? "players.b" : "players.a"); }
    explicit ProfileBook(const fs::path &folder, bool demo) : temporary(demo) {
        const char *dir = std::getenv("POCKET_PROFILE_DIR");
        root = (dir && *dir) ? fs::path(dir) : folder;
        language = Language::English;
        if (!temporary)
            read();
#ifdef POCKET_QA
        if (auto lang = std::getenv("POCKET_TEST_LANGUAGE")) {
            if (std::string_view(lang) == "ru")
                language = Language::Russian;
            if (std::string_view(lang) == "zh")
                language = Language::Chinese;
        }
#endif
    }
    std::string name(int slot) const {
        return items.at(slot).empty() ? pick("Player ", "Игрок ", "玩家 ") + std::to_string(slot + 1)
                                      : showLetters(items[slot]);
    }
    void read() {
        for (int bank : {0, 1}) {
            try {
                auto path = file(bank);
                if (!fs::exists(path))
                    continue;
                auto size = fs::file_size(path);
                if (size < 20 || size > 128)
                    continue;
                Bytes bytes(size);
                if (!std::ifstream(path, std::ios::binary)
                         .read(reinterpret_cast<char *>(bytes.data()), size))
                    continue;
                Reader tail{bytes, bytes.size() - 4};
                if (tail.get(4) != checkBytes(bytes, bytes.size() - 4))
                    continue;
                Reader r{bytes};
                if (r.get(4) != tag)
                    continue;
                uint64_t rev = r.get(8), loc = r.get();
                if (rev <= revision || rev > 0x7fffffffffffffffULL || loc > 2)
                    continue;
                Items fresh;
                for (auto &s : fresh) {
                    auto n = r.get();
                    if (n > capacity)
                        throw std::out_of_range("name size");
                    for (uint64_t j = 0; j < n; ++j) {
                        auto cp = r.get(2);
                        if (!validLetter(cp))
                            throw std::out_of_range("character");
                        s += char32_t(cp);
                    }
                }
                if (r.pos != size - 4)
                    continue;
                items = fresh;
                revision = rev;
                active = bank;
                language = Language(loc);
            } catch (const std::exception &) {
                // A valid alternate generation can still be used.
            }
        }
    }
    bool save() {
        failed = false;
        if (temporary)
            return true;
        try {
            Writer w;
            w.put(tag, 4);
            w.put(revision + 1, 8);
            w.put(uint8_t(language));
            for (const auto &s : items) {
                if (s.size() > capacity)
                    throw std::runtime_error("name");
                w.put(s.size());
                for (auto c : s) {
                    if (!validLetter(c))
                        throw std::runtime_error("character");
                    w.put(c, 2);
                }
            }
            w.put(checkBytes(w.data, w.data.size()), 4);
            int next = active == 0 ? 1 : 0;
            commit(file(next), w.data);
            active = next;
            ++revision;
            return true;
        } catch (const std::exception &) {
            failed = true;
            return false;
        }
    }
    void cycle() {
        language = Language((int(language) + 1) % 3);
        save();
    }
    bool rename(int player, std::u32string s) {
        if (s.size() > capacity || !std::all_of(s.begin(), s.end(), validLetter))
            return false;
        while (!s.empty() && s.back() == ' ')
            s.pop_back();
        auto from = s.find_first_not_of(U' ');
        if (from != std::u32string::npos)
            s.erase(0, from);
        auto previous = items.at(player);
        items[player] = s;
        if (save())
            return true;
        items[player] = previous;
        return false;
    }
};

struct NameEditor {
    enum Layout { Latin, Cyrillic, Digits, Chinese, LayoutCount };
    bool open = false, upper = true;
    int cursor = 0, first = 0;
    Layout layout = Latin;
    std::u32string draft, options;
    std::string query;
    static constexpr int columns = 10;
    static constexpr int rows = 4;
    void start(const std::u32string &old) {
        *this = NameEditor{};
        open = true;
        draft = old;
        layout = language == Language::Russian ? Cyrillic : language == Language::Chinese ? Chinese : Latin;
        upper = old.empty();
        refresh();
    }
    void refresh() {
        first = 0;
        options.clear();
        if (layout != Chinese)
            return;
        if (query.empty()) {
            options = U"星月小明天龙云海阳风";
            return;
        }
        for (const auto &syll : pinyin)
            if (query == syll.spelling)
                options += syll.characters;
        for (const auto &syll : pinyin)
            if (std::string_view(syll.spelling).find(query) == 0 && query != syll.spelling)
                options += syll.characters;
    }
    void append(char32_t cp) {
        if (!validLetter(cp) || draft.size() >= ProfileBook::capacity)
            return;
        if (cp == ' ' && (draft.empty() || draft.back() == ' '))
            return;
        draft += cp;
        upper = cp == ' ';
    }
    char32_t symbol(int i) const {
        if (i < 0 || i >= columns * rows)
            return 0;
        if (layout == Chinese) {
            if (i < 26)
                return U'a' + i;
            if (i >= 30 && first + i - 30 < int(options.size()))
                return options[first + i - 30];
            return 0;
        }
        std::u32string_view list;
        if (layout == Latin)
            list = upper ? U"ABCDEFGHIJKLMNOPQRSTUVWXYZ-_. 1234567890"
                         : U"abcdefghijklmnopqrstuvwxyz-_. 1234567890";
        if (layout == Cyrillic)
            list =
                upper ? U"АБВГДЕЁЖЗИЙКЛМНОПРСТУФХЦЧШЩЪЫЬЭЮЯ-_. " : U"абвгдеёжзийклмнопрстуфхцчшщъыьэюя-_. ";
        if (layout == Digits)
            list = U"1234567890-_. ";
        return size_t(i) < list.size() ? list[i] : 0;
    }
    void select() {
        char32_t c = symbol(cursor);
        if (!c)
            return;
        if (layout == Chinese && cursor < 26) {
            query += char(c);
            refresh();
            if (options.empty()) {
                query.pop_back();
                refresh();
            }
            return;
        }
        append(c);
        if (layout == Chinese) {
            query.clear();
            refresh();
            cursor = 0;
        }
    }
    void key(Key key, ProfileBook &book, int player) {
        if (!open)
            return;
        if (key == B) {
            open = false;
            return;
        }
        if (key == Start) {
            if (book.rename(player, draft))
                open = false;
            return;
        }
        if (key == X) {
            if (!query.empty()) {
                query.pop_back();
                refresh();
            } else if (!draft.empty())
                draft.pop_back();
            upper = draft.empty();
            return;
        }
        if (key == L1 || key == R1) {
            layout = Layout(wrap(int(layout) + delta(key), LayoutCount));
            cursor = 0;
            query.clear();
            refresh();
            return;
        }
        if (key == Y || key == Select) {
            if (layout == Chinese) {
                int page =
                    wrap(first / 10 + (key == Y ? 1 : -1), std::max(1, (int(options.size()) + 9) / 10));
                first = 10 * page;
                if (!symbol(cursor))
                    cursor = 30;
            } else
                upper = !upper;
            return;
        }
        if (key == A) {
            select();
            return;
        }
        if (!arrow(key))
            return;
        int row = cursor / columns, col = cursor % columns;
        if (key == Left || key == Right) {
            for (int count = 0; count < columns; ++count) {
                col = wrap(col + delta(key), columns);
                if (symbol(row * columns + col))
                    break;
            }
        } else {
            for (int count = 0; count < rows; ++count) {
                row = wrap(row + delta(key), rows);
                if (symbol(row * columns))
                    break;
            }
            while (col > 0 && !symbol(row * columns + col))
                --col;
        }
        cursor = row * columns + col;
    }
};
} // namespace pocket
