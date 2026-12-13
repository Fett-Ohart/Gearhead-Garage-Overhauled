#include "font.h"

#include <algorithm>
#include <cmath>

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

std::vector<BitmapFont::Drawn>* BitmapFont::audit = nullptr;

float BitmapFont::size_of(const std::string& text, size_t& start) const {
    start = 0;
    if (text.size() >= 2 && text[0] == kSizeMark) {
        start = 2;
        return float(static_cast<unsigned char>(text[1]) - 100) / 100.0f;
    }
    return eff();
}

int BitmapFont::raw_width(const std::string& text, size_t start) const {
    int w = 0;
    for (size_t i = start; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        w += (c == ' ' || !glyphs_[c].w) ? space_ : glyphs_[c].w - 1 + gap_;
    }
    return w;
}

int BitmapFont::width(const std::string& text) const {
    size_t start = 0;
    const float k = size_of(text, start);
    const int w = raw_width(text, start);
    return k == 1.0f ? w : int(std::ceil(float(w) * k));
}

int BitmapFont::draw(Draw2D& d, const std::string& text, float x, float y) const {
    size_t start = 0;
    const float k = size_of(text, start);
    const float dy = (k - 1.0f) * float(height_) / 2;  // bigger letters grow up and down from the line's middle
    const float h = float(height_) * k;
    // A line of text moves as one piece on wide screens (its letters keep their spacing).
    const bool group = !d.raw() && !d.layout.grouped() && (d.layout.extra() > 0 || d.layout.skinned());
    if (group) {
        const float my = y + float(height_) / 2;
        const SDL_FPoint p = d.layout.map_pt(x, my);
        d.layout.push(p.x - x, p.y - my);
    }
    struct Pop { Draw2D& d; bool on; ~Pop() { if (on) d.layout.pop(); } } pop{d, group};
    float cx = x;
    for (size_t i = start; i < text.size(); ++i) {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        const Glyph& g = glyphs_[c];
        if (c == ' ' || !g.w) { cx += float(space_) * k; continue; }
        d.draw_part_scaled(rel_, SDL_FRect{float(g.x), 0, float(g.w), float(height_)}, cx, y - dy, k,
                           dark_ink_ ? Key::corner : Key::black);
        cx += float(g.w - 1 + gap_) * k;
    }
    if (audit && cx > x) {
        const float nw = float(raw_width(text, start));
        audit->push_back({text.substr(start), SDL_FRect{x, y, nw, float(height_)}, SDL_FRect{x, y - dy, cx - x, h}});
    }
    return int(cx - x);
}

std::string BitmapFont::fit(const std::string& text, int max_width) const {
    if (width(text) <= max_width) return text;
    const float k = eff();
    if (k > 1.0f && !text.empty() && text[0] != kSizeMark) {  // Large text: a smaller size before cutting
        const int w = raw_width(text, 0);
        if (w <= max_width) {
            const int pct = std::max(100, int(std::floor(float(max_width) / float(w) * 100.0f)));
            if (pct < int(k * 100.0f + 0.5f)) return std::string(1, kSizeMark) + char(100 + pct) + text;
        }
    }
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

void Fonts::set_scale(float k) {
    for (BitmapFont* f : {&standard, &tiny_white, &tiny_black, &dialog, &dialog_title, &signin}) f->set_scale(k);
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
