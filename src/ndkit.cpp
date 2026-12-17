#include "ndkit.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "assets.h"

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-parameter"
#endif
#include <stb/stb_truetype.h>
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace gh::nd {

struct Kit::FontData {
    std::vector<uint8_t> bytes;
    stbtt_fontinfo info{};
    bool ok = false;
};

namespace {

const char* const kFontFiles[int(Face::kCount)] = {
    "ui/nd/fonts/BlackOpsOne-Regular.ttf",       // plate: plates, card titles, part names, badge names
    "ui/nd/fonts/Oswald.ttf",                     // label: plain labels, numbers, the top bar
    "ui/nd/fonts/Caveat.ttf",                     // hand: handwriting on paper
    "ui/nd/fonts/SpecialElite-Regular.ttf",       // type: typewriter (work order headings)
    "ui/nd/fonts/ArchitectsDaughter-Regular.ttf", // chalk: the chalkboard lines
    "ui/nd/fonts/PermanentMarker-Regular.ttf",    // marker: the chalkboard heading, map place names
};

// A small seeded noise, so the kit's textures are the same every run.
struct Rng {
    uint32_t s;
    float next() {
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return float(s & 0xFFFFFF) / float(0xFFFFFF);
    }
};

unsigned next_cp(const std::string& s, size_t& i) {
    const unsigned char c = static_cast<unsigned char>(s[i]);
    unsigned cp = c;
    int extra = 0;
    if (c >= 0xF0) { cp = c & 0x07; extra = 3; }
    else if (c >= 0xE0) { cp = c & 0x0F; extra = 2; }
    else if (c >= 0xC0) { cp = c & 0x1F; extra = 1; }
    ++i;
    for (int k = 0; k < extra && i < s.size(); ++k, ++i) cp = (cp << 6) | (static_cast<unsigned char>(s[i]) & 0x3F);
    return cp;
}

SDL_FColor fc(SDL_Color c) { return {c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f}; }
SDL_Color mix(SDL_Color a, SDL_Color b, float t) {
    auto l = [&](Uint8 x, Uint8 y) { return Uint8(std::clamp(float(x) + (float(y) - float(x)) * t, 0.0f, 255.0f)); };
    return {l(a.r, b.r), l(a.g, b.g), l(a.b, b.b), l(a.a, b.a)};
}

}  // namespace

Kit::Kit() = default;
Kit::~Kit() { release(); }

void Kit::drop_glyphs() {
    glyphs_.clear();
    for (SDL_Texture* t : pages_) SDL_DestroyTexture(t);
    pages_.clear();
    page_x_ = page_y_ = page_row_ = 0;
}

void Kit::release() {
    glyphs_.clear();
    for (SDL_Texture* t : pages_) SDL_DestroyTexture(t);
    pages_.clear();
    page_x_ = page_y_ = page_row_ = 0;
    for (auto& [k, t] : icons_) if (t) SDL_DestroyTexture(t);
    icons_.clear();
    for (SDL_Texture** t : {&steel_, &paper_, &chalk_, &wood_})
        if (*t) { SDL_DestroyTexture(*t); *t = nullptr; }
    ready_ = false;
}

SDL_Texture* Kit::make_texture(int w, int h, const std::vector<uint8_t>& rgba, bool blend) {
    SDL_Texture* t = SDL_CreateTexture(r_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, w, h);
    if (!t) return nullptr;
    SDL_UpdateTexture(t, nullptr, rgba.data(), w * 4);
    SDL_SetTextureBlendMode(t, blend ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
    return t;
}

bool Kit::init(SDL_Renderer* r, const AssetPack& pack) {
    release();
    r_ = r;
    fonts_.clear();
    bool all = true;
    for (int i = 0; i < int(Face::kCount); ++i) {
        auto f = std::make_unique<FontData>();
        if (auto b = pack.read_bytes(kFontFiles[i])) {
            f->bytes = std::move(*b);
            f->ok = stbtt_InitFont(&f->info, f->bytes.data(), stbtt_GetFontOffsetForIndex(f->bytes.data(), 0)) != 0;
        }
        all = all && f->ok;
        fonts_.push_back(std::move(f));
    }
    for (const auto& name : pack.list("ui/nd/icons")) {
        if (name.size() < 5 || name.substr(name.size() - 4) != ".png") continue;
        if (auto img = pack.load_image("ui/nd/icons/" + name))
            icons_[name.substr(0, name.size() - 4)] = make_texture(img->width, img->height, img->rgba, true);
    }
    for (const char* logo : {"logo_header", "logo_signin"})  // the game's wordmark, when the art ships (else text)
        if (auto img = pack.load_image(std::string("ui/nd/") + logo + ".png"))
            icons_[logo] = make_texture(img->width, img->height, img->rgba, true);
    // the kit's textures, made here (seeded, so every run looks the same)
    const int N = 512;
    std::vector<uint8_t> px(size_t(N) * N * 4);
    {   // brushed dark steel: long horizontal streaks, a few scratches
        Rng g{12345};
        std::vector<float> row(N);
        for (int y = 0; y < N; ++y) {
            const float band = (g.next() - 0.5f) * 10;
            for (int x = 0; x < N; ++x) {
                const float v = 66 + band + (g.next() - 0.5f) * 7 + 4 * std::sin(float(x) * 0.013f + float(y) * 0.002f);
                row[size_t(x)] = v;
            }
            for (int x = 0; x < N; ++x) {
                const float v = (row[size_t(x)] + row[size_t((x + 1) % N)] + row[size_t((x + 2) % N)]) / 3;
                uint8_t* p = &px[(size_t(y) * N + size_t(x)) * 4];
                p[0] = uint8_t(std::clamp(v, 0.0f, 255.0f));
                p[1] = uint8_t(std::clamp(v + 1, 0.0f, 255.0f));
                p[2] = uint8_t(std::clamp(v + 3, 0.0f, 255.0f));
                p[3] = 255;
            }
        }
        for (int k = 0; k < 60; ++k) {  // scratches
            float x = g.next() * N, y = g.next() * N;
            const float a = (g.next() - 0.5f) * 1.2f, len = 20 + g.next() * 70, lift = 18 + g.next() * 22;
            for (float t = 0; t < len; t += 0.7f) {
                const int ix = (int(x + std::cos(a) * t) % N + N) % N, iy = (int(y + std::sin(a) * t) % N + N) % N;
                uint8_t* p = &px[(size_t(iy) * N + size_t(ix)) * 4];
                for (int c = 0; c < 3; ++c) p[c] = uint8_t(std::min(255.0f, float(p[c]) + lift));
            }
        }
        steel_ = make_texture(N, N, px, false);
    }
    {   // paper: warm cream with soft fibers
        Rng g{777};
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                const float n = (g.next() - 0.5f) * 10 + 3 * std::sin(float(x) * 0.05f + float(y) * 0.11f);
                uint8_t* p = &px[(size_t(y) * N + size_t(x)) * 4];
                p[0] = uint8_t(std::clamp(246 + n, 0.0f, 255.0f));
                p[1] = uint8_t(std::clamp(238 + n, 0.0f, 255.0f));
                p[2] = uint8_t(std::clamp(216 + n * 1.2f, 0.0f, 255.0f));
                p[3] = 255;
            }
        paper_ = make_texture(N, N, px, false);
    }
    {   // chalkboard: deep green with chalk dust smudges
        Rng g{4242};
        std::vector<float> smudge(size_t(N) * N, 0);
        for (int k = 0; k < 40; ++k) {
            const float cx = g.next() * N, cy = g.next() * N, rr = 20 + g.next() * 60, a = 4 + g.next() * 8;
            for (int y = std::max(0, int(cy - rr)); y < std::min(N, int(cy + rr)); ++y)
                for (int x = std::max(0, int(cx - rr)); x < std::min(N, int(cx + rr)); ++x) {
                    const float d = std::hypot(float(x) - cx, float(y) - cy) / rr;
                    if (d < 1) smudge[size_t(y) * N + size_t(x)] += a * (1 - d);
                }
        }
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                const float n = (g.next() - 0.5f) * 6 + smudge[size_t(y) * N + size_t(x)];
                uint8_t* p = &px[(size_t(y) * N + size_t(x)) * 4];
                p[0] = uint8_t(std::clamp(38 + n, 0.0f, 255.0f));
                p[1] = uint8_t(std::clamp(56 + n, 0.0f, 255.0f));
                p[2] = uint8_t(std::clamp(44 + n, 0.0f, 255.0f));
                p[3] = 255;
            }
        chalk_ = make_texture(N, N, px, false);
    }
    {   // wood: warm brown grain (frames, the map board)
        Rng g{99};
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                const float grain = 12 * std::sin(float(y) * 0.35f + 6 * std::sin(float(x) * 0.012f + float(y) * 0.01f)) + (g.next() - 0.5f) * 8;
                uint8_t* p = &px[(size_t(y) * N + size_t(x)) * 4];
                p[0] = uint8_t(std::clamp(122 + grain, 0.0f, 255.0f));
                p[1] = uint8_t(std::clamp(80 + grain * 0.7f, 0.0f, 255.0f));
                p[2] = uint8_t(std::clamp(46 + grain * 0.4f, 0.0f, 255.0f));
                p[3] = 255;
            }
        wood_ = make_texture(N, N, px, false);
    }
    ready_ = all && steel_ && paper_ && chalk_;
    return ready_;
}

// ---- text ----

float Kit::ascent(Face f, int px) {
    const FontData& fd = *fonts_[size_t(f)];
    if (!fd.ok) return 0;
    int a = 0, d = 0, g = 0;
    stbtt_GetFontVMetrics(&fd.info, &a, &d, &g);
    const float s = stbtt_ScaleForPixelHeight(&fd.info, float(px));
    // center the letters' body in the line: the font's ascent less half the slack
    return float(a) * s - (float(a - d) * s - float(px)) * 0.5f;
}

Kit::Glyph& Kit::glyph(Face f, int px, unsigned cp) {
    auto key = std::make_tuple(int(f), px, cp);
    auto it = glyphs_.find(key);
    if (it != glyphs_.end()) return it->second;
    Glyph g;
    const FontData& fd = *fonts_[size_t(f)];
    if (fd.ok) {
        const float s = stbtt_ScaleForPixelHeight(&fd.info, float(px));
        int adv = 0, lsb = 0;
        stbtt_GetCodepointHMetrics(&fd.info, int(cp), &adv, &lsb);
        g.advance = float(adv) * s;
        int w = 0, h = 0, xo = 0, yo = 0;
        unsigned char* bm = stbtt_GetCodepointBitmap(&fd.info, s, s, int(cp), &w, &h, &xo, &yo);
        if (bm && w > 0 && h > 0 && w + 2 <= kPage && h + 2 <= kPage) {
            // a 1 pixel clear border round each glyph so linear filtering never picks up its neighbor
            const int bw = w + 2, bh = h + 2;
            std::vector<uint8_t> rgba(size_t(bw) * size_t(bh) * 4, 0);
            for (int yy = 0; yy < h; ++yy)
                for (int xx = 0; xx < w; ++xx) {
                    uint8_t* o = &rgba[(size_t(yy + 1) * size_t(bw) + size_t(xx + 1)) * 4];
                    o[0] = o[1] = o[2] = 255;
                    o[3] = bm[yy * w + xx];
                }
            if (page_x_ + bw > kPage) { page_x_ = 0; page_y_ += page_row_; page_row_ = 0; }
            if (pages_.empty() || page_y_ + bh > kPage) {
                SDL_Texture* t = SDL_CreateTexture(r_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, kPage, kPage);
                if (t) {
                    std::vector<uint8_t> clear(size_t(kPage) * kPage * 4, 0);
                    SDL_UpdateTexture(t, nullptr, clear.data(), kPage * 4);
                    SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
                    SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
                    pages_.push_back(t);
                }
                page_x_ = page_y_ = page_row_ = 0;
            }
            if (!pages_.empty()) {
                const SDL_Rect at{page_x_, page_y_, bw, bh};
                SDL_UpdateTexture(pages_.back(), &at, rgba.data(), bw * 4);
                g.t = pages_.back();
                g.src = {float(page_x_ + 1), float(page_y_ + 1), float(w), float(h)};
                page_x_ += bw;
                page_row_ = std::max(page_row_, bh);
            }
            g.w = w; g.h = h; g.xoff = xo; g.yoff = yo;
        }
        if (bm) stbtt_FreeBitmap(bm, nullptr);
    }
    return glyphs_.emplace(key, g).first->second;
}

float Kit::kern(Face f, int px, unsigned a, unsigned b) {
    const FontData& fd = *fonts_[size_t(f)];
    if (!fd.ok || !a) return 0;
    return float(stbtt_GetCodepointKernAdvance(&fd.info, int(a), int(b))) * stbtt_ScaleForPixelHeight(&fd.info, float(px));
}

float Kit::text_w(Face f, float size, const std::string& s) {
    size = scaled(f, size);
    const int px = std::max(4, int(std::lround(size * px_)));
    float w = 0;
    unsigned prev = 0;
    for (size_t i = 0; i < s.size();) {
        const unsigned cp = next_cp(s, i);
        w += kern(f, px, prev, cp) + glyph(f, px, cp).advance;
        prev = cp;
    }
    return w / px_;
}

void Kit::text(Face f, float size, float x, float y, const std::string& s, SDL_Color c, Align a) {
    if (s.empty() || !ready_) return;
    float w = a == Align::left ? 0 : text_w(f, size, s);
    size = scaled(f, size);
    const int px = std::max(4, int(std::lround(size * px_)));
    float pen = (a == Align::left ? x : a == Align::center ? x - w / 2 : x - w) * px_;
    const float base = y * px_ + ascent(f, px);
    unsigned prev = 0;
    for (size_t i = 0; i < s.size();) {
        const unsigned cp = next_cp(s, i);
        pen += kern(f, px, prev, cp);
        Glyph& g = glyph(f, px, cp);
        if (g.t) {
            SDL_SetTextureColorMod(g.t, c.r, c.g, c.b);
            SDL_SetTextureAlphaMod(g.t, c.a);
            SDL_FRect d{(std::round(pen) + float(g.xoff)) / px_, (std::round(base) + float(g.yoff)) / px_, float(g.w) / px_, float(g.h) / px_};
            SDL_RenderTexture(r_, g.t, &g.src, &d);
        }
        pen += g.advance;
        prev = cp;
    }
}

float Kit::text_fit(Face f, float size, float x, float y, float w, const std::string& s, SDL_Color c, Align a) {
    float sz = size;
    const float tw = text_w(f, size, s);
    if (tw > w && tw > 0) sz = std::max(size * 0.6f, size * w / tw);
    text(f, sz, x, y + (size - sz) / 2, s, c, a);
    return sz;
}

void Kit::arc_text(Face f, float size, float cx, float cy, float r, const std::string& s, SDL_Color c) {
    if (s.empty() || !ready_) return;
    const int px = std::max(4, int(std::lround(size * px_)));
    const float total = text_w(f, size, s);
    const float asc = ascent(f, px) / px_;
    // along the bottom of the circle, read left to right, each letter's top toward the center
    float at = -total / 2;
    unsigned prev = 0;
    for (size_t i = 0; i < s.size();) {
        const unsigned cp = next_cp(s, i);
        at += kern(f, px, prev, cp) / px_;
        Glyph& g = glyph(f, px, cp);
        const float adv = g.advance / px_;
        const float th = (at + adv / 2) / r;  // radians from straight below, + to the right
        const float gx = cx + std::sin(th) * r, gy = cy + std::cos(th) * r;
        if (g.t) {
            SDL_SetTextureColorMod(g.t, c.r, c.g, c.b);
            SDL_SetTextureAlphaMod(g.t, c.a);
            // upright, the line's top at (gx, gy); then turned about that point
            const SDL_FRect d{gx - adv / 2 + float(g.xoff) / px_, gy + asc + float(g.yoff) / px_, float(g.w) / px_, float(g.h) / px_};
            const SDL_FPoint pivot{gx - d.x, gy - d.y};
            SDL_RenderTextureRotated(r_, g.t, &g.src, &d, double(-th * 180.0f / 3.14159265f), &pivot, SDL_FLIP_NONE);
        }
        at += adv;
        prev = cp;
    }
}

float Kit::wrap(Face f, float size, float x, float y, float w, const std::string& s, SDL_Color c, int max_lines, float line_gap) {
    std::vector<std::string> lines;
    std::string cur;
    size_t i = 0;
    while (i <= s.size()) {
        size_t j = s.find_first_of(" \n", i);
        if (j == std::string::npos) j = s.size();
        const std::string word = s.substr(i, j - i);
        const std::string tryl = cur.empty() ? word : cur + " " + word;
        if (!cur.empty() && text_w(f, size, tryl) > w) { lines.push_back(cur); cur = word; }
        else cur = tryl;
        if (j < s.size() && s[j] == '\n') { lines.push_back(cur); cur.clear(); }
        i = j + 1;
    }
    if (!cur.empty()) lines.push_back(cur);
    float yy = y;
    for (size_t k = 0; k < lines.size() && int(k) < max_lines; ++k) {
        std::string l = lines[k];
        if (int(k) == max_lines - 1 && k + 1 < lines.size()) {
            while (!l.empty() && text_w(f, size, l + "...") > w) l.pop_back();
            l += "...";
        }
        text(f, size, x, yy, l, c);
        yy += scaled(f, size) * line_gap;
    }
    return yy - y;
}

// ---- shapes ----

void Kit::geometry(const std::vector<SDL_Vertex>& v, const std::vector<int>& idx, SDL_Texture* t) {
    if (v.empty()) return;
    SDL_RenderGeometry(r_, t, v.data(), int(v.size()), idx.empty() ? nullptr : idx.data(), int(idx.size()));
}

void Kit::image(SDL_Texture* t, SDL_FRect r, Uint8 alpha) {
    if (!t) return;
    SDL_SetTextureAlphaMod(t, alpha);
    SDL_RenderTexture(r_, t, nullptr, &r);
    SDL_SetTextureAlphaMod(t, 255);
}

void Kit::fill(SDL_FRect r, SDL_Color c) {
    SDL_SetRenderDrawBlendMode(r_, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r_, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(r_, &r);
}

void Kit::frame(SDL_FRect r, SDL_Color c, float w) {
    fill({r.x, r.y, r.w, w}, c);
    fill({r.x, r.y + r.h - w, r.w, w}, c);
    fill({r.x, r.y + w, w, r.h - 2 * w}, c);
    fill({r.x + r.w - w, r.y + w, w, r.h - 2 * w}, c);
}

void Kit::round_path(SDL_FRect r, float rad, std::vector<SDL_FPoint>& out) const {
    out.clear();
    rad = std::max(0.0f, std::min(rad, std::min(r.w, r.h) / 2));
    const int seg = rad <= 0 ? 0 : 6;
    const SDL_FPoint cs[4] = {{r.x + r.w - rad, r.y + rad}, {r.x + r.w - rad, r.y + r.h - rad}, {r.x + rad, r.y + r.h - rad}, {r.x + rad, r.y + rad}};
    for (int k = 0; k < 4; ++k) {
        const float a0 = -3.14159265f / 2 + float(k) * 3.14159265f / 2;
        for (int s = 0; s <= seg; ++s) {
            const float a = a0 + (seg ? float(s) / float(seg) : 0) * 3.14159265f / 2;
            out.push_back({cs[k].x + std::cos(a) * rad, cs[k].y + std::sin(a) * rad});
        }
    }
}

void Kit::round_fill(SDL_FRect r, float rad, SDL_Color top, SDL_Color bottom) {
    std::vector<SDL_FPoint> p;
    round_path(r, rad, p);
    std::vector<SDL_Vertex> v;
    std::vector<int> idx;
    const SDL_Color mid = mix(top, bottom, 0.5f);
    v.push_back({{r.x + r.w / 2, r.y + r.h / 2}, fc(mid), {0, 0}});
    for (const auto& q : p) v.push_back({q, fc(mix(top, bottom, r.h > 0 ? (q.y - r.y) / r.h : 0)), {0, 0}});
    for (int i = 0; i < int(p.size()); ++i) { idx.push_back(0); idx.push_back(1 + i); idx.push_back(1 + (i + 1) % int(p.size())); }
    geometry(v, idx);
}

void Kit::round_frame(SDL_FRect r, float rad, SDL_Color c, float w) {
    std::vector<SDL_FPoint> o, in;
    round_path(r, rad, o);
    round_path({r.x + w, r.y + w, r.w - 2 * w, r.h - 2 * w}, std::max(0.0f, rad - w), in);
    if (o.size() != in.size()) return;
    std::vector<SDL_Vertex> v;
    std::vector<int> idx;
    for (size_t i = 0; i < o.size(); ++i) { v.push_back({o[i], fc(c), {0, 0}}); v.push_back({in[i], fc(c), {0, 0}}); }
    const int n = int(o.size());
    for (int i = 0; i < n; ++i) {
        const int a = 2 * i, b = 2 * ((i + 1) % n);
        idx.insert(idx.end(), {a, a + 1, b, b, a + 1, b + 1});
    }
    geometry(v, idx);
}

void Kit::disc(float cx, float cy, float rr, SDL_Color c) { round_fill({cx - rr, cy - rr, 2 * rr, 2 * rr}, rr, c); }

void Kit::ring(float cx, float cy, float rr, float w, SDL_Color c) { round_frame({cx - rr, cy - rr, 2 * rr, 2 * rr}, rr, c, w); }

void Kit::line(float x0, float y0, float x1, float y1, float w, SDL_Color c) {
    const float dx = x1 - x0, dy = y1 - y0, len = std::hypot(dx, dy);
    if (len <= 0) return;
    const float nx = -dy / len * w / 2, ny = dx / len * w / 2;
    std::vector<SDL_Vertex> v = {{{x0 + nx, y0 + ny}, fc(c), {0, 0}}, {{x1 + nx, y1 + ny}, fc(c), {0, 0}},
                                 {{x1 - nx, y1 - ny}, fc(c), {0, 0}}, {{x0 - nx, y0 - ny}, fc(c), {0, 0}}};
    geometry(v, {0, 1, 2, 0, 2, 3});
}

void Kit::poly(const std::vector<SDL_FPoint>& pts, SDL_Color c) {
    if (pts.size() < 3) return;
    std::vector<SDL_Vertex> v;
    std::vector<int> idx;
    for (const auto& p : pts) v.push_back({p, fc(c), {0, 0}});
    for (int i = 1; i + 1 < int(pts.size()); ++i) { idx.push_back(0); idx.push_back(i); idx.push_back(i + 1); }
    geometry(v, idx);
}

void Kit::polyline(const std::vector<SDL_FPoint>& pts, float w, SDL_Color c) {
    for (size_t i = 0; i + 1 < pts.size(); ++i) line(pts[i].x, pts[i].y, pts[i + 1].x, pts[i + 1].y, w, c);
    for (size_t i = 1; i + 1 < pts.size(); ++i) disc(pts[i].x, pts[i].y, w / 2, c);
}

void Kit::wood(SDL_FRect r) {
    if (wood_) {
        SDL_FRect src{0, 0, std::min(512.0f, r.w * 2), std::min(512.0f, r.h * 2)};
        SDL_RenderTexture(r_, wood_, &src, &r);
    } else {
        fill(r, {122, 80, 46, 255});
    }
}

void Kit::shadow(SDL_FRect r, float rad, float spread, Uint8 alpha) {
    for (int k = 3; k >= 1; --k) {
        const float g = spread * float(k) / 3;
        round_fill({r.x - g + spread * 0.4f, r.y - g + spread * 0.6f, r.w + 2 * g, r.h + 2 * g}, rad + g, SDL_Color{0, 0, 0, Uint8(alpha / 4)});
    }
}

void Kit::steel(SDL_FRect r, float rad, SDL_Color tint) {
    if (!steel_) { round_fill(r, rad, {70, 70, 72, 255}); return; }
    std::vector<SDL_FPoint> p;
    round_path(r, rad, p);
    // texture spread over the box keeping its grain the same size: 512 texels = 300 canvas units
    const float k = 1.0f / 300.0f;
    std::vector<SDL_Vertex> v;
    std::vector<int> idx;
    const SDL_FColor col = fc(tint);
    auto uv = [&](SDL_FPoint q) { return SDL_FPoint{std::fmod((q.x - r.x) * k, 1.0f) * 0.999f, std::fmod((q.y - r.y) * k, 1.0f) * 0.999f}; };
    // boxes bigger than the texture: draw the inside in texture-sized tiles, then the round rim
    if (r.w * k > 0.99f || r.h * k > 0.99f) {
        for (float y = r.y; y < r.y + r.h; y += 299)
            for (float x = r.x; x < r.x + r.w; x += 299) {
                const float w = std::min(299.0f, r.x + r.w - x), h = std::min(299.0f, r.y + r.h - y);
                SDL_FRect src{0, 0, w * k * 512, h * k * 512}, dst{x, y, w, h};
                SDL_SetTextureColorMod(steel_, tint.r, tint.g, tint.b);
                SDL_RenderTexture(r_, steel_, &src, &dst);
            }
        SDL_SetTextureColorMod(steel_, 255, 255, 255);
        return;
    }
    v.push_back({{r.x + r.w / 2, r.y + r.h / 2}, col, uv({r.x + r.w / 2, r.y + r.h / 2})});
    for (const auto& q : p) v.push_back({q, col, uv(q)});
    for (int i = 0; i < int(p.size()); ++i) { idx.push_back(0); idx.push_back(1 + i); idx.push_back(1 + (i + 1) % int(p.size())); }
    geometry(v, idx, steel_);
}

void Kit::bolt(float x, float y, float rr) {
    disc(x, y + 0.4f, rr + 0.5f, {0, 0, 0, 120});
    round_fill({x - rr, y - rr, 2 * rr, 2 * rr}, rr, {190, 192, 196, 255}, {96, 98, 102, 255});
    line(x - rr * 0.6f, y - rr * 0.6f, x + rr * 0.6f, y + rr * 0.6f, 0.6f, {60, 60, 64, 255});
}

void Kit::panel(SDL_FRect r, bool bolts) {
    round_fill({r.x - 1, r.y - 1, r.w + 2, r.h + 2}, 4, {16, 16, 18, 255});
    steel(r, 3);
    round_frame(r, 3, {255, 255, 255, 34}, 1);
    fill({r.x + 3, r.y + r.h - 1.5f, r.w - 6, 1}, {0, 0, 0, 90});
    if (bolts) {
        bolt(r.x + 4, r.y + 4, 1.6f); bolt(r.x + r.w - 4, r.y + 4, 1.6f);
        bolt(r.x + 4, r.y + r.h - 4, 1.6f); bolt(r.x + r.w - 4, r.y + r.h - 4, 1.6f);
    }
}

void Kit::inset(SDL_FRect r, float rad) {
    round_fill({r.x - 1.5f, r.y - 1.5f, r.w + 3, r.h + 3}, rad + 1, {24, 22, 20, 255}, {78, 76, 74, 255});
    round_fill(r, rad, {14, 14, 15, 255});
}

void Kit::plate(SDL_FRect r, const std::string& label, PlateKind k, bool hot, bool down, bool disabled, float text_size) {
    SDL_Color top, bot, edge, ink;
    switch (k) {
    case PlateKind::gold: top = {248, 205, 84, 255}; bot = {214, 158, 36, 255}; edge = {120, 84, 14, 255}; ink = kInk; break;
    case PlateKind::red: top = {214, 70, 58, 255}; bot = {160, 36, 30, 255}; edge = {80, 16, 12, 255}; ink = kCream; break;
    case PlateKind::dark: top = {58, 58, 60, 255}; bot = {34, 34, 36, 255}; edge = {10, 10, 10, 255}; ink = kSteelText; break;
    default: top = {176, 180, 184, 255}; bot = {120, 124, 130, 255}; edge = {50, 52, 56, 255}; ink = {44, 44, 48, 255}; break;
    }
    if (disabled) { top = mix(top, {58, 58, 60, 255}, 0.75f); bot = mix(bot, {42, 42, 44, 255}, 0.75f); ink = {150, 148, 142, 255}; }
    if (down) std::swap(top, bot);
    round_fill({r.x - 0.6f, r.y - 0.6f, r.w + 1.2f, r.h + 1.8f}, 3, {0, 0, 0, 150});
    round_fill(r, 2.5f, top, bot);
    round_frame(r, 2.5f, edge, 0.8f);
    fill({r.x + 2, r.y + 1.2f, r.w - 4, 0.8f}, {255, 255, 255, Uint8(disabled ? 20 : 70)});
    if (hot && !disabled) round_frame({r.x - 1.6f, r.y - 1.6f, r.w + 3.2f, r.h + 3.2f}, 3.5f, kGold, 1.2f);
    if (r.w > 30 && r.h > 12) {
        const float br = 1.0f;
        bolt(r.x + 3, r.y + 3, br); bolt(r.x + r.w - 3, r.y + 3, br);
        bolt(r.x + 3, r.y + r.h - 3, br); bolt(r.x + r.w - 3, r.y + r.h - 3, br);
    }
    if (!label.empty()) {
        const float ts = text_size > 0 ? text_size : std::min(r.h * 0.52f, 11.0f);
        const float y = r.y + (r.h - ts) / 2 + (down ? 0.6f : 0);
        if (k == PlateKind::gold || k == PlateKind::gray) text_fit(Face::plate, ts, r.x + r.w / 2, y + 0.5f, r.w - 8, label, {255, 255, 255, 70}, Align::center);
        text_fit(Face::plate, ts, r.x + r.w / 2, y, r.w - 8, label, ink, Align::center);
    }
}

void Kit::paper(SDL_FRect r, bool tape, float tilt_px) {
    (void)tilt_px;
    shadow(r, 1, 3, 110);
    if (paper_) {
        SDL_FRect src{0, 0, std::min(512.0f, r.w * 1.7f), std::min(512.0f, r.h * 1.7f)};
        SDL_RenderTexture(r_, paper_, &src, &r);
    } else {
        fill(r, kPaper);
    }
    fill({r.x, r.y + r.h - 1, r.w, 1}, {0, 0, 0, 40});
    if (tape) {
        const SDL_FRect t{r.x + r.w / 2 - 16, r.y - 4, 32, 9};
        round_fill(t, 1, {200, 204, 206, 210}, {170, 174, 178, 210});
    }
}

void Kit::tag(SDL_FRect r) {
    paper(r, false);
    disc(r.x + r.w - 9, r.y + 9, 3.2f, kInk);
}

void Kit::chalkboard(SDL_FRect r) {
    shadow(r, 2, 3, 100);
    if (wood_) {
        SDL_FRect src{0, 0, std::min(512.0f, r.w * 2), std::min(512.0f, r.h * 2)};
        SDL_RenderTexture(r_, wood_, &src, &r);
    } else {
        fill(r, {122, 80, 46, 255});
    }
    frame(r, {60, 36, 18, 255}, 0.8f);
    const SDL_FRect in{r.x + 4, r.y + 4, r.w - 8, r.h - 8};
    if (chalk_) {
        SDL_FRect src{0, 0, std::min(512.0f, in.w * 1.5f), std::min(512.0f, in.h * 1.5f)};
        SDL_RenderTexture(r_, chalk_, &src, &in);
    } else {
        fill(in, {38, 56, 44, 255});
    }
    frame(in, {0, 0, 0, 120}, 0.8f);
}

bool Kit::icon(const std::string& id, SDL_FRect r, Uint8 alpha) {
    auto it = icons_.find(id);
    if (it == icons_.end() || !it->second) return false;
    SDL_SetTextureAlphaMod(it->second, alpha);
    SDL_RenderTexture(r_, it->second, nullptr, &r);
    return true;
}

bool Kit::fit_icon(const std::string& id, SDL_FRect box, Align a) {
    auto it = icons_.find(id);
    if (it == icons_.end() || !it->second) return false;
    float tw = 0, th = 0;
    SDL_GetTextureSize(it->second, &tw, &th);
    if (tw <= 0 || th <= 0) return false;
    const float k = std::min(box.w / tw, box.h / th), w = tw * k, h = th * k;
    const float x = a == Align::left ? box.x : a == Align::center ? box.x + (box.w - w) / 2 : box.x + box.w - w;
    const SDL_FRect r{x, box.y + (box.h - h) / 2, w, h};
    SDL_SetTextureAlphaMod(it->second, 255);
    SDL_RenderTexture(r_, it->second, nullptr, &r);
    return true;
}

void Kit::badge(float cx, float cy, float rr, const std::string& ic, const std::string& label, bool hot, bool down, bool disabled, bool lit) {
    disc(cx + 0.6f, cy + 1.2f, rr + 1.5f, {0, 0, 0, 120});
    round_fill({cx - rr - 1.6f, cy - rr - 1.6f, 2 * rr + 3.2f, 2 * rr + 3.2f}, rr + 1.6f, {40, 38, 34, 255});
    const SDL_Color ringc = disabled ? SDL_Color{90, 84, 70, 255} : hot || lit ? SDL_Color{255, 214, 90, 255} : SDL_Color{196, 150, 48, 255};
    ring(cx, cy, rr + 1.2f, 1.8f, ringc);
    round_fill({cx - rr, cy - rr, 2 * rr, 2 * rr}, rr, down ? SDL_Color{28, 26, 24, 255} : SDL_Color{74, 70, 64, 255}, {30, 28, 26, 255});
    ring(cx, cy, rr - 1.5f, 0.6f, {0, 0, 0, 90});
    const float s = rr * 1.5f;
    icon(ic, {cx - s / 2, cy - s / 2 + (down ? 0.6f : 0), s, s}, disabled ? 90 : 255);
    if (!label.empty()) {
        const SDL_Color lc = disabled ? SDL_Color{110, 104, 90, 255} : hot ? SDL_Color{255, 222, 120, 255} : kGold;
        arc_text(Face::plate, std::max(5.0f, rr * 0.47f), cx + 0.4f, cy + 0.5f, rr + 2.8f, label, {0, 0, 0, 170});
        arc_text(Face::plate, std::max(5.0f, rr * 0.47f), cx, cy, rr + 2.8f, label, lc);
    }
}

void Kit::slot(SDL_FRect r, const std::string& ic, const std::string& label, bool hot, bool disabled, int count) {
    round_fill({r.x - 1, r.y - 1, r.w + 2, r.h + 2}, 3, {10, 10, 10, 255});
    steel(r, 2.5f, hot ? SDL_Color{255, 230, 170, 255} : SDL_Color{200, 200, 205, 255});
    round_frame(r, 2.5f, hot ? kGold : SDL_Color{120, 122, 126, 255}, hot ? 1.6f : 0.7f);
    bolt(r.x + 3.5f, r.y + 3.5f, 1.1f); bolt(r.x + r.w - 3.5f, r.y + 3.5f, 1.1f);
    bolt(r.x + 3.5f, r.y + r.h - 3.5f, 1.1f); bolt(r.x + r.w - 3.5f, r.y + r.h - 3.5f, 1.1f);
    const float s = std::min(r.w * 0.62f, r.h * 0.42f);
    icon(ic, {r.x + r.w / 2 - s / 2, r.y + r.h * 0.36f - s / 2, s, s}, disabled ? 80 : 255);
    if (count >= 0) {
        disc(r.x + r.w / 2 + s * 0.45f, r.y + r.h * 0.36f - s * 0.45f, 4.2f, kRed);
        text(Face::label, 6.5f, r.x + r.w / 2 + s * 0.45f, r.y + r.h * 0.36f - s * 0.45f - 3.6f, std::to_string(count), kWhite, Align::center);
    }
    text_fit(Face::plate, 7.0f, r.x + r.w / 2, r.y + r.h * 0.72f, r.w - 4, label,
             disabled ? SDL_Color{110, 110, 112, 255} : hot ? kGold : SDL_Color{200, 200, 204, 255}, Align::center);
}

void Kit::bar(SDL_FRect r, float frac, SDL_Color c) {
    round_fill(r, r.h / 2, {20, 20, 20, 255});
    frac = std::clamp(frac, 0.0f, 1.0f);
    if (frac > 0) round_fill({r.x, r.y, std::max(r.h, r.w * frac), r.h}, r.h / 2, mix(c, {255, 255, 255, 255}, 0.18f), c);
}

void Kit::gold_edge_tab(SDL_FRect r, bool open, bool hot) {
    round_fill(r, 3, hot ? SDL_Color{255, 214, 90, 255} : SDL_Color{224, 170, 44, 255}, {170, 120, 20, 255});
    round_frame(r, 3, {90, 60, 10, 255}, 0.7f);
    const float cx = r.x + r.w / 2;
    for (int k = 0; k < 3; ++k) {
        const float y = r.y + r.h / 2 - 9 + float(k) * 7;
        const float d = open ? 2.4f : -2.4f;
        line(cx - d, y, cx + d, y + 2.6f, 1.2f, kInk);
        line(cx + d, y + 2.6f, cx - d, y + 5.2f, 1.2f, kInk);
    }
}

void Kit::stars(float x, float y, float size, float value, int n) {
    for (int i = 0; i < n; ++i) {
        const float v = std::clamp(value - float(i), 0.0f, 1.0f);
        text(Face::label, size, x + float(i) * size * 0.9f, y, "\xE2\x98\x85", {80, 80, 80, 255});  // star outline stand-in
        if (v > 0) {
            const char* s = "\xE2\x98\x85";
            text(Face::label, size, x + float(i) * size * 0.9f, y, s, v >= 0.75f ? kGold : SDL_Color{200, 150, 40, 200});
        }
    }
}

}  // namespace gh::nd
