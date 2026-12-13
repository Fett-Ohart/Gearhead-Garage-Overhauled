#include "font.h"

#include <cstdlib>
#include <utility>

namespace gh {

const char* BitmapFont::kAllChars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789~!@#$%^&*()_+|`-=\\{}:\"<>?[];',./";

const char* BitmapFont::kSignInChars =
    "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789!$()-=\\:\"?,./";
const char* BitmapFont::kCashChars = "0123456789.$";

bool BitmapFont::load(const AssetPack& pack, const std::string& rel, const std::string& chars, int space_width,
                      bool dark_ink) {
    dark_ink_ = dark_ink;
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
            ink[size_t(x)] = diff > (dark_ink ? 120 : 3 * 64);  // dark ink on a light strip has less contrast
        }
    // Runs of ink columns; a glyph made of two parts (the '"' of DialogFont) shows up as two runs, so
    // join the closest neighbours until there is one run per character.
    std::vector<std::pair<int, int>> runs;  // [start, end)
    for (int x = 0; x < img->width;) {
        if (!ink[size_t(x)]) { ++x; continue; }
        int start = x;
        while (x < img->width && ink[size_t(x)]) ++x;
        runs.emplace_back(start, x);
    }
    while (runs.size() > chars.size() && runs.size() > 1) {
        size_t best = 0;
        for (size_t i = 1; i + 1 < runs.size(); ++i)
            if (runs[i + 1].first - runs[i].second < runs[best + 1].first - runs[best].second) best = i;
        runs[best].second = runs[best + 1].second;
        runs.erase(runs.begin() + long(best) + 1);
    }
    for (size_t ci = 0; ci < runs.size() && ci < chars.size(); ++ci) {
        auto c = static_cast<unsigned char>(chars[ci]);
        // Keep the soft edge column either side.
        int l = runs[ci].first > 0 ? runs[ci].first - 1 : runs[ci].first;
        int r = runs[ci].second < img->width ? runs[ci].second + 1 : runs[ci].second;
        glyphs_[c] = {l, r - l};
    }
    return runs.size() == chars.size();
}

int BitmapFont::width(const std::string& text) const {
    int w = 0;
    for (unsigned char c : text) w += (c == ' ' || !glyphs_[c].w) ? space_ : glyphs_[c].w - 1 + gap_;
    return w;
}

int BitmapFont::draw(Draw2D& d, const std::string& text, float x, float y) const {
    // A line of text moves as one piece on wide screens (its letters keep their spacing).
    const bool group = !d.raw() && !d.layout.grouped() && (d.layout.extra() > 0 || d.layout.skinned());
    if (group) {
        const float my = y + float(height_) / 2;
        const SDL_FPoint p = d.layout.map_pt(x, my);
        d.layout.push(p.x - x, p.y - my);
    }
    struct Pop { Draw2D& d; bool on; ~Pop() { if (on) d.layout.pop(); } } pop{d, group};
    float cx = x;
    for (unsigned char c : text) {
        const Glyph& g = glyphs_[c];
        if (c == ' ' || !g.w) { cx += float(space_); continue; }
        d.draw_part(rel_, SDL_FRect{float(g.x), 0, float(g.w), float(height_)}, cx, y, dark_ink_ ? Key::corner : Key::black);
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

bool Fonts::load(const AssetPack& pack) {
    const std::string dir = "gfx/Gfx24/fonts/";
    bool ok = true;
    ok &= standard.load(pack, dir + "standard.png", BitmapFont::kAllChars);
    ok &= tiny_white.load(pack, dir + "tinywhite.png", BitmapFont::kAllChars, 4);
    ok &= tiny_black.load(pack, dir + "tinyblack.png", BitmapFont::kAllChars, 4, true);
    ok &= dialog.load(pack, dir + "dialogfont.png", BitmapFont::kAllChars, 6, true);
    ok &= dialog_title.load(pack, dir + "dialogtitle.png", BitmapFont::kAllChars);
    ok &= signin.load(pack, dir + "signinfont.png", BitmapFont::kSignInChars, 8, true);
    ok &= cash.load(pack, dir + "cashfont.png", BitmapFont::kCashChars, 8);
    return ok;
}

std::vector<std::string> Fonts::wrap(const BitmapFont& f, const std::string& text, int max_width) {
    std::vector<std::string> lines;
    size_t start = 0;
    while (start <= text.size()) {
        size_t nl = text.find('\n', start);
        std::string para = text.substr(start, nl == std::string::npos ? std::string::npos : nl - start);
        std::string line;
        size_t i = 0;
        while (i < para.size()) {
            size_t sp = para.find(' ', i);
            std::string word = para.substr(i, sp == std::string::npos ? std::string::npos : sp - i);
            std::string trial = line.empty() ? word : line + " " + word;
            if (!line.empty() && f.width(trial) > max_width) {
                lines.push_back(line);
                line = word;
            } else {
                line = trial;
            }
            if (sp == std::string::npos) break;
            i = sp + 1;
        }
        lines.push_back(line);
        if (nl == std::string::npos) break;
        start = nl + 1;
    }
    return lines;
}

}  // namespace gh
