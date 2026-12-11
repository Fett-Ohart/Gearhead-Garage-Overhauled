#include "font.h"

#include <cstdlib>

namespace gh {

const char* BitmapFont::kAllChars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789~!@#$%^&*()_+|`-=\\{}:\"<>?[];',./";

bool BitmapFont::load(const AssetPack& pack, const std::string& rel, const std::string& chars, int space_width) {
    auto img = pack.load_image(rel);
    if (!img || img->width <= 0 || img->height <= 0) return false;
    rel_ = rel;
    height_ = img->height;
    space_ = space_width;
    const auto* px = img->rgba.data();
    auto at = [&](int x, int y) { return px + (size_t(y) * size_t(img->width) + size_t(x)) * 4; };
    const uint8_t* bg = at(0, 0);
    std::vector<bool> ink(size_t(img->width), false);
    for (int x = 0; x < img->width; ++x)
        for (int y = 0; y < img->height && !ink[size_t(x)]; ++y) {
            const uint8_t* p = at(x, y);
            int diff = std::abs(p[0] - bg[0]) + std::abs(p[1] - bg[1]) + std::abs(p[2] - bg[2]);
            ink[size_t(x)] = diff > 3 * 64;  // a quarter of full brightness, on any channel mix
        }
    size_t ci = 0;
    for (int x = 0; x < img->width && ci < chars.size();) {
        if (!ink[size_t(x)]) { ++x; continue; }
        int start = x;
        while (x < img->width && ink[size_t(x)]) ++x;
        auto c = static_cast<unsigned char>(chars[ci++]);
        // Keep the soft edge column either side.
        int l = start > 0 ? start - 1 : start, r = x < img->width ? x + 1 : x;
        glyphs_[c] = {l, r - l};
    }
    return ci == chars.size();
}

int BitmapFont::width(const std::string& text) const {
    int w = 0;
    for (unsigned char c : text) w += (c == ' ' || !glyphs_[c].w) ? space_ : glyphs_[c].w - 1 + gap_;
    return w;
}

int BitmapFont::draw(Draw2D& d, const std::string& text, float x, float y) const {
    float cx = x;
    for (unsigned char c : text) {
        const Glyph& g = glyphs_[c];
        if (c == ' ' || !g.w) { cx += float(space_); continue; }
        d.draw_part(rel_, SDL_FRect{float(g.x), 0, float(g.w), float(height_)}, cx, y, true);
        cx += float(g.w - 1 + gap_);
    }
    return int(cx - x);
}

std::string BitmapFont::fit(const std::string& text, int max_width) const {
    if (width(text) <= max_width) return text;
    std::string s = text;
    while (!s.empty() && width(s + "...") > max_width) s.pop_back();
    return s + "...";
}

}  // namespace gh
