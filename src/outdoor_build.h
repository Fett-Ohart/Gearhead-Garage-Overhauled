// Small helpers for the outdoor props made from code (car lot dressing, auction stage dressing): a mesh
// builder and procedural textures in the same calm, low-poly style as the Workshop bay (src/bay.cpp keeps
// its own copy so the two can change apart).
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

#include "model.h"

namespace gh::outdoor {

struct Rng {
    uint32_t s;
    float next() {  // 0..1
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return float(s & 0xffffff) / float(0x1000000);
    }
};

// Smooth value noise on a wrapping grid of cells x cells, sampled at u,v in 0..1.
struct Noise {
    int cells;
    std::vector<float> v;
    Noise(int c, uint32_t seed) : cells(c), v(size_t(c * c)) {
        Rng r{seed};
        for (auto& x : v) x = r.next();
    }
    float at(float u, float w) const {
        float x = u * cells, y = w * cells;
        int x0 = int(std::floor(x)), y0 = int(std::floor(y));
        float fx = x - x0, fy = y - y0;
        fx = fx * fx * (3 - 2 * fx);
        fy = fy * fy * (3 - 2 * fy);
        auto g = [&](int i, int j) { return v[size_t(((j % cells + cells) % cells) * cells + ((i % cells + cells) % cells))]; };
        float a = g(x0, y0) + (g(x0 + 1, y0) - g(x0, y0)) * fx;
        float b = g(x0, y0 + 1) + (g(x0 + 1, y0 + 1) - g(x0, y0 + 1)) * fx;
        return a + (b - a) * fy;
    }
};

inline Image blank(int w, int h, uint8_t alpha = 255) {
    Image im;
    im.width = w;
    im.height = h;
    im.rgba.assign(size_t(w) * size_t(h) * 4, 255);
    for (size_t i = 3; i < im.rgba.size(); i += 4) im.rgba[i] = alpha;
    return im;
}

inline void put(Image& im, int x, int y, float r, float g, float b, float a = 1) {
    if (x < 0 || y < 0 || x >= im.width || y >= im.height) return;
    auto c = [](float f) { return uint8_t(std::clamp(f, 0.0f, 1.0f) * 255.0f + 0.5f); };
    uint8_t* p = &im.rgba[(size_t(y) * size_t(im.width) + size_t(x)) * 4];
    p[0] = c(r); p[1] = c(g); p[2] = c(b); p[3] = c(a);
}

// 5 x 7 capitals, digits and a few marks, for painted signs and numbers (no font file needed).
// Each glyph: 7 rows of 5 bits, top row first, high bit on the left.
inline const uint8_t* glyph(char ch) {
    static const struct { char c; uint8_t rows[7]; } kFont[] = {
        {'A', {14, 17, 17, 31, 17, 17, 17}}, {'B', {30, 17, 17, 30, 17, 17, 30}}, {'C', {14, 17, 16, 16, 16, 17, 14}},
        {'D', {30, 17, 17, 17, 17, 17, 30}}, {'E', {31, 16, 16, 30, 16, 16, 31}}, {'F', {31, 16, 16, 30, 16, 16, 16}},
        {'G', {14, 17, 16, 23, 17, 17, 15}}, {'H', {17, 17, 17, 31, 17, 17, 17}}, {'I', {14, 4, 4, 4, 4, 4, 14}},
        {'J', {7, 2, 2, 2, 2, 18, 12}},      {'K', {17, 18, 20, 24, 20, 18, 17}}, {'L', {16, 16, 16, 16, 16, 16, 31}},
        {'M', {17, 27, 21, 21, 17, 17, 17}}, {'N', {17, 17, 25, 21, 19, 17, 17}}, {'O', {14, 17, 17, 17, 17, 17, 14}},
        {'P', {30, 17, 17, 30, 16, 16, 16}}, {'Q', {14, 17, 17, 17, 21, 18, 13}}, {'R', {30, 17, 17, 30, 20, 18, 17}},
        {'S', {15, 16, 16, 14, 1, 1, 30}},   {'T', {31, 4, 4, 4, 4, 4, 4}},       {'U', {17, 17, 17, 17, 17, 17, 14}},
        {'V', {17, 17, 17, 17, 17, 10, 4}},  {'W', {17, 17, 17, 21, 21, 21, 10}}, {'X', {17, 17, 10, 4, 10, 17, 17}},
        {'Y', {17, 17, 10, 4, 4, 4, 4}},     {'Z', {31, 1, 2, 4, 8, 16, 31}},     {'0', {14, 17, 19, 21, 25, 17, 14}},
        {'1', {4, 12, 4, 4, 4, 4, 14}},      {'2', {14, 17, 1, 2, 4, 8, 31}},     {'3', {30, 1, 1, 14, 1, 1, 30}},
        {'4', {2, 6, 10, 18, 31, 2, 2}},     {'5', {31, 16, 30, 1, 1, 17, 14}},   {'6', {6, 8, 16, 30, 17, 17, 14}},
        {'7', {31, 1, 2, 4, 8, 8, 8}},       {'8', {14, 17, 17, 14, 17, 17, 14}}, {'9', {14, 17, 17, 15, 1, 2, 12}},
        {'\'', {4, 4, 8, 0, 0, 0, 0}},       {'.', {0, 0, 0, 0, 0, 12, 12}},      {'-', {0, 0, 0, 31, 0, 0, 0}},
        {'!', {4, 4, 4, 4, 4, 0, 4}},        {'&', {12, 18, 20, 8, 21, 18, 13}},  {'#', {10, 10, 31, 10, 31, 10, 10}},
        {'$', {4, 15, 20, 14, 5, 30, 4}},    {'?', {14, 17, 1, 2, 4, 0, 4}},      {' ', {0, 0, 0, 0, 0, 0, 0}},
    };
    char u = ch >= 'a' && ch <= 'z' ? char(ch - 32) : ch;
    for (const auto& g : kFont)
        if (g.c == u) return g.rows;
    return nullptr;
}

inline bool has_glyph(char ch) { return glyph(ch) != nullptr; }

// Paints text into im with its top left at (x, y), each font pixel px x px, a little ragged like brush paint.
inline void paint_text(Image& im, const std::string& text, int x, int y, int px, float r, float g, float b, uint32_t seed = 1) {
    Rng rng{seed};
    for (char ch : text) {
        if (const uint8_t* rows = glyph(ch))
            for (int j = 0; j < 7; ++j)
                for (int i = 0; i < 5; ++i)
                    if (rows[j] & (16 >> i))
                        for (int yy = 0; yy < px; ++yy)
                            for (int xx = 0; xx < px; ++xx) {
                                float k = 0.9f + 0.1f * rng.next();
                                put(im, x + i * px + xx, y + j * px + yy, r * k, g * k, b * k, 1);
                            }
        x += 6 * px;
    }
}

// Like paint_text but with soft, rounded edges (brush paint rather than pixels): the letters are drawn into a
// mask, blurred, and the colour laid on by the mask (transparent images get the mask as their alpha).
inline void paint_text_soft(Image& im, const std::string& text, int x, int y, int px, float r, float g, float b, int blur = 0) {
    const int w = im.width, h = im.height;
    std::vector<float> mask(size_t(w) * size_t(h), 0.0f), tmp(mask.size());
    int cx = x;
    for (char ch : text) {
        if (const uint8_t* rows = glyph(ch))
            for (int j = 0; j < 7; ++j)
                for (int i = 0; i < 5; ++i)
                    if (rows[j] & (16 >> i))
                        for (int yy = 0; yy < px; ++yy)
                            for (int xx = 0; xx < px; ++xx) {
                                int X = cx + i * px + xx, Y = y + j * px + yy;
                                if (X >= 0 && Y >= 0 && X < w && Y < h) mask[size_t(Y) * w + X] = 1;
                            }
        cx += 6 * px;
    }
    if (blur <= 0) blur = std::max(1, px / 3);
    for (int pass = 0; pass < 2; ++pass) {  // box blur, twice, across then down
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i) {
                float s = 0; int n = 0;
                for (int k = -blur; k <= blur; ++k) { int X = i + k; if (X >= 0 && X < w) { s += mask[size_t(j) * w + X]; ++n; } }
                tmp[size_t(j) * w + i] = s / float(n);
            }
        for (int j = 0; j < h; ++j)
            for (int i = 0; i < w; ++i) {
                float s = 0; int n = 0;
                for (int k = -blur; k <= blur; ++k) { int Y = j + k; if (Y >= 0 && Y < h) { s += tmp[size_t(Y) * w + i]; ++n; } }
                mask[size_t(j) * w + i] = s / float(n);
            }
    }
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            float m = std::clamp((mask[size_t(j) * w + i] - 0.25f) * 2.0f, 0.0f, 1.0f);  // firm the edge back up
            if (m <= 0) continue;
            uint8_t* p = &im.rgba[(size_t(j) * size_t(w) + size_t(i)) * 4];
            float a = p[3] / 255.0f;
            float nr = p[0] / 255.0f * (1 - m) + r * m, ng = p[1] / 255.0f * (1 - m) + g * m, nb = p[2] / 255.0f * (1 - m) + b * m;
            if (a < 0.5f) { nr = r; ng = g; nb = b; }  // transparent: take the paint colour, alpha from the mask
            put(im, i, j, nr, ng, nb, std::max(a, m > 0.5f ? 1.0f : 0.0f));
        }
}

inline int text_width(const std::string& text, int px) { return int(text.size()) * 6 * px - px; }

struct Builder {
    struct Piece {
        DrawPart part;
        std::vector<Vertex> v;
    };
    std::vector<Piece> pieces;
    Piece* cur = nullptr;

    void begin(const std::string& node, float r, float g, float b, int tex = -1) {
        pieces.emplace_back();
        cur = &pieces.back();
        cur->part.node = node;
        cur->part.color[0] = r; cur->part.color[1] = g; cur->part.color[2] = b; cur->part.color[3] = 1;
        cur->part.texture = tex;
        cur->part.rubber = true;  // no shiny highlight on walls and props
    }
    void shiny() { cur->part.rubber = false; }
    void glow() { cur->part.glow = true; }
    void vert(Vec3 p, Vec3 n, float u, float w) {
        Vertex x;
        x.pos[0] = p.x; x.pos[1] = p.y; x.pos[2] = p.z;
        x.normal[0] = n.x; x.normal[1] = n.y; x.normal[2] = n.z;
        x.uv[0] = u; x.uv[1] = w;
        cur->v.push_back(x);
    }
    // Quad a-b-c-d (in order around); uv: a=(u0,v0) b=(u1,v0) c=(u1,v1) d=(u0,v1).
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) {
        Vec3 n = normalize(cross(b - a, d - a));
        vert(a, n, u0, v0); vert(b, n, u1, v0); vert(c, n, u1, v1);
        vert(a, n, u0, v0); vert(c, n, u1, v1); vert(d, n, u0, v1);
    }
    void box(Vec3 lo, Vec3 hi) {
        Vec3 p[8] = {{lo.x, lo.y, lo.z}, {hi.x, lo.y, lo.z}, {hi.x, hi.y, lo.z}, {lo.x, hi.y, lo.z},
                     {lo.x, lo.y, hi.z}, {hi.x, lo.y, hi.z}, {hi.x, hi.y, hi.z}, {lo.x, hi.y, hi.z}};
        quad(p[0], p[1], p[2], p[3]); quad(p[5], p[4], p[7], p[6]);
        quad(p[4], p[0], p[3], p[7]); quad(p[1], p[5], p[6], p[2]);
        quad(p[3], p[2], p[6], p[7]); quad(p[4], p[5], p[1], p[0]);
    }
    // Upright cylinder (or a ring when inner > 0) standing on base.
    void cylinder(Vec3 base, float r, float h, int segs, float inner = 0) {
        for (int i = 0; i < segs; ++i) {
            float a0 = 6.2831853f * i / segs, a1 = 6.2831853f * (i + 1) / segs;
            Vec3 d0{std::cos(a0), 0, std::sin(a0)}, d1{std::cos(a1), 0, std::sin(a1)};
            Vec3 b0 = base + d0 * r, b1 = base + d1 * r, t0 = b0 + Vec3{0, h, 0}, t1 = b1 + Vec3{0, h, 0};
            vert(b0, d0, 0, 1); vert(b1, d1, 0, 1); vert(t1, d1, 0, 0);
            vert(b0, d0, 0, 1); vert(t1, d1, 0, 0); vert(t0, d0, 0, 0);
            Vec3 top = base + Vec3{0, h, 0};
            if (inner > 0) {
                Vec3 i0 = top + d0 * inner, i1 = top + d1 * inner;
                quad(t0, i0, i1, t1);
            } else {
                vert(top, {0, 1, 0}, 0.5f, 0.5f);
                vert(t1, {0, 1, 0}, 0.5f + 0.5f * d1.x, 0.5f + 0.5f * d1.z);
                vert(t0, {0, 1, 0}, 0.5f + 0.5f * d0.x, 0.5f + 0.5f * d0.z);
            }
        }
    }
    Model finish(const std::string& name) {
        Model m;
        m.name = name;
        for (auto& p : pieces) {
            if (p.v.empty()) continue;
            p.part.first = uint32_t(m.vertices.size());
            p.part.count = uint32_t(p.v.size());
            m.vertices.insert(m.vertices.end(), p.v.begin(), p.v.end());
            m.parts.push_back(p.part);
        }
        for (const auto& v : m.vertices) {
            m.min.x = std::min(m.min.x, v.pos[0]); m.min.y = std::min(m.min.y, v.pos[1]); m.min.z = std::min(m.min.z, v.pos[2]);
            m.max.x = std::max(m.max.x, v.pos[0]); m.max.y = std::max(m.max.y, v.pos[1]); m.max.z = std::max(m.max.z, v.pos[2]);
        }
        return m;
    }
};

}  // namespace gh::outdoor
