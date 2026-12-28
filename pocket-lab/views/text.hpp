#pragma once
namespace pocket {
inline string portableKeys(string text) {
#ifdef __APPLE__
    for (auto pair : {std::make_pair("L1", "Q"), std::make_pair("R1", "E"), std::make_pair("SELECT", "Tab"),
                      std::make_pair("START", tr("Пробел"))}) {
        size_t i = 0;
        while ((i = text.find(pair.first, i)) != string::npos) {
            text.replace(i, std::strlen(pair.first), pair.second);
            i += std::strlen(pair.second);
        }
    }
#endif
    return text;
}
inline void View::paragraph(const string &text, int x, int y, int width, int rows, Color color, Font face,
                            int gap) {
    auto portable = portableKeys(text);
    std::istringstream in(portable);
    string word, line;
    int row = 0;
    auto push = [&] {
        if (row < rows)
            v.text(face, line, x, y + gap * row, color, LeftAligned, width);
        ++row;
        line.clear();
    };
    if (language == Language::Chinese) {
        // Break Chinese at characters, keeping Latin words and numbers intact.
        string token;
        auto put = [&]() {
            if (token.empty())
                return;
            bool endMark = token == "。" || token == "，" || token == "？" || token == "！" ||
                           token == "、" || token == "）" || token == "：";
            if (!line.empty() && v.width(face, line + token) > width && !endMark)
                push();
            if (!line.empty() || token != " ")
                line += token;
            token.clear();
        };
        for (size_t at = 0; at < portable.size();) {
            size_t start = at;
            auto cp = codepoint(portable, at);
            bool split = cjkGlyph(cp) || cp == ' ';
            if (split)
                put();
            token += portable.substr(start, at - start);
            if (split)
                put();
        }
        put();
    } else
        while (in >> word) {
            string next = line.empty() ? word : line + " " + word;
            if (!line.empty() && v.width(face, next) > width)
                push();
            if (!line.empty())
                line += " ";
            line += word;
        }
    if (!line.empty())
        push();
    if (row > rows) {
        ++v.overflow;
#ifdef POCKET_QA
        std::cerr << "Paragraph " << row << "/" << rows << " " << text << "\n";
#endif
    }
}
} // namespace pocket
