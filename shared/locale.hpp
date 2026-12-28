#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>
#include <cstdlib>

namespace pocket {
enum class Language : uint8_t { English, Russian, Chinese };
inline Language language = Language::English;
inline const char *pick(const char *en, const char *ru, const char *zh) {
    return language == Language::English ? en : language == Language::Russian ? ru : zh;
}
inline bool isHan(uint32_t cp) {
    return 0x4e00 <= cp && cp <= 0x9fff;
}
inline bool cjkGlyph(uint32_t cp) {
    return isHan(cp) || (cp >= 0x3000 && cp < 0x3040) || (cp >= 0xff00 && cp <= 0xffef);
}
inline std::string codeToUtf8(uint32_t cp) {
    std::string s;
    if (cp < 128)
        s += char(cp);
    else {
        if (cp < 2048)
            s += char(0xc0 | (cp >> 6));
        else {
            s += char(0xe0 | (cp >> 12));
            s += char(0x80 | ((cp >> 6) & 63));
        }
        s += char(0x80 | (cp & 63));
    }
    return s;
}
struct Phrase {
    const char *source, *en, *zh;
};
#include "dictionary.inc"
// The original UTF-8 text doubles as a stable translation key. Plain numeric
// or scientific labels in mixed tables can intentionally be language-neutral.
inline const char *tr(const char *key) {
    if (language == Language::Russian)
        return key;
    const std::string_view src(key);
    auto p = std::lower_bound(std::begin(phrases), std::end(phrases), src,
                              [](const Phrase &a, std::string_view b) { return a.source < b; });
    if (p != std::end(phrases) && src == p->source)
        return language == Language::Chinese ? p->zh : p->en;
#ifdef POCKET_QA
    if (src.find_first_of("\xD0\xD1") != std::string_view::npos)
        throw std::runtime_error(std::string("Missing key: ") + key);
#endif
    return key;
}
} // namespace pocket
