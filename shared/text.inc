// CJK characters use a shared atlas, scaled to the selected line height.
// Western glyphs keep their hinted pixel sizes, even in mixed equations.
Face han;
void readHan(Chunk &data) {
    han.size = data.u16();
    int total = data.u16();
    for (int i = 0; i < total; ++i) {
        auto key = data.u16();
        Rect src{data.u16(), data.u16(), data.u16(), data.u16()};
        han.glyphs.emplace(key, Glyph{src, int16_t(data.u16()), int16_t(data.u16()), data.u16()});
    }
    data.png(renderer, han.atlas, true);
}
int hanSize(Font f) const {
    return std::max(15, fonts[f].size);
}
int width(Font f, const string &str) const {
    int n = 0;
    for (size_t i = 0; i < str.size();) {
        uint32_t cp = codepoint(str, i);
        if (cjkGlyph(cp))
            n += 64 * hanSize(f);
        else
            n += fonts[f].at(cp).advance;
    }
    return (n + 32) / 64;
}
void text(Font f, const string &s, int x, int y, Color c, Align align = LeftAligned, int maxWidth = 0,
          int a = 255) {
    const auto &face = fonts[f];
#ifdef POCKET_QA
    if (language != Language::Russian && s.find_first_of("\xD0\xD1") != string::npos && s != "АБВ" &&
        s != "Проб." && s.size() > 2)
        std::cerr << "Check locale: " << s << "\n";
#endif
    auto *latin = face.atlas.texture.get();
    auto *east = han.atlas.texture.get();
    tint(latin, c, a);
    bool tinted = false;
    int w = width(f, s);
    float fit = maxWidth > 0 && w > maxWidth ? float(maxWidth) / w : 1.f;
    if (fit < .80f) {
        ++overflow;
#ifdef POCKET_QA
        std::cerr << "Overflow " << s << " (" << w << "/" << maxWidth << ")\n";
#endif
    }
    const float left = x - (align == Centered       ? .5f
                            : align == RightAligned ? 1.f
                                                    : 0.f) *
                               std::round(w * fit);
    float pen = 0;
    for (size_t i = 0; i < s.size();) {
        uint32_t cp = codepoint(s, i);
        bool useHan = cjkGlyph(cp);
        if (useHan && !tinted) {
            tint(east, c, a);
            tinted = true;
        }
        const Glyph &g = (useHan ? han : face).at(cp);
        if (cp != ' ') {
            float xx = std::round((left + pen * fit) * scale) / scale;
            float u = useHan ? float(hanSize(f)) / han.size : 1.f / raster;
            float base =
                std::round((y + (useHan ? hanSize(f) * .365f : face.size * .355f)) * scale) / scale;
            SDL_FRect dst{xx + g.left * u * fit, base + g.top * u, g.src.w * u * fit, g.src.h * u};
            if (SDL_RenderCopyF(renderer, useHan ? east : latin, &g.src, &dst))
                throw std::runtime_error(SDL_GetError());
        }
        pen += useHan ? hanSize(f) : float(g.advance) / 64;
    }
}
