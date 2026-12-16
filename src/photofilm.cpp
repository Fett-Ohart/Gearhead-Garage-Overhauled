#include "photofilm.h"

#include <algorithm>
#include <cmath>
#include <vector>

namespace gh::photo {

namespace {
uint8_t c8(float v) { return uint8_t(std::clamp(v, 0.0f, 255.0f) + 0.5f); }

// one box blur pass over rows (dir 0) or columns (dir 1) of a copy, radius r
void box(std::vector<float>& px, int w, int h, int r, bool cols) {
    const int n = cols ? h : w, lines = cols ? w : h;
    std::vector<float> line(size_t(n) * 3), out(size_t(n) * 3);
    for (int l = 0; l < lines; ++l) {
        for (int i = 0; i < n; ++i) {
            const size_t at = cols ? (size_t(i) * size_t(w) + size_t(l)) * 3 : (size_t(l) * size_t(w) + size_t(i)) * 3;
            for (int c = 0; c < 3; ++c) line[size_t(i) * 3 + size_t(c)] = px[at + size_t(c)];
        }
        for (int c = 0; c < 3; ++c) {
            float sum = 0;
            for (int i = -r; i <= r; ++i) sum += line[size_t(std::clamp(i, 0, n - 1)) * 3 + size_t(c)];
            for (int i = 0; i < n; ++i) {
                out[size_t(i) * 3 + size_t(c)] = sum / float(2 * r + 1);
                sum += line[size_t(std::min(i + r + 1, n - 1)) * 3 + size_t(c)] - line[size_t(std::max(i - r, 0)) * 3 + size_t(c)];
            }
        }
        for (int i = 0; i < n; ++i) {
            const size_t at = cols ? (size_t(i) * size_t(w) + size_t(l)) * 3 : (size_t(l) * size_t(w) + size_t(i)) * 3;
            for (int c = 0; c < 3; ++c) px[at + size_t(c)] = out[size_t(i) * 3 + size_t(c)];
        }
    }
}
}  // namespace

void apply(uint8_t* rgba, int w, int h, int pitch, int film, int blur) {
    if (!rgba || w < 8 || h < 8 || (film <= kNone && blur <= 0)) return;
    if (blur > 0) {
        std::vector<float> soft(size_t(w) * size_t(h) * 3);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                for (int c = 0; c < 3; ++c) soft[(size_t(y) * size_t(w) + size_t(x)) * 3 + size_t(c)] = rgba[size_t(y) * size_t(pitch) + size_t(x) * 4 + size_t(c)];
        const int r = std::max(1, int(std::lround(float(w) * (blur >= 2 ? 0.006f : 0.003f))));
        for (int pass = 0; pass < 2; ++pass) { box(soft, w, h, r, false); box(soft, w, h, r, true); }
        for (int y = 0; y < h; ++y) {
            const float t = std::abs(float(y) / float(h - 1) - 0.55f);  // the sharp band sits a little low, on the car
            const float m = std::clamp((t - 0.16f) / 0.22f, 0.0f, 1.0f);
            if (m <= 0) continue;
            for (int x = 0; x < w; ++x)
                for (int c = 0; c < 3; ++c) {
                    uint8_t& p = rgba[size_t(y) * size_t(pitch) + size_t(x) * 4 + size_t(c)];
                    p = c8(float(p) * (1 - m) + soft[(size_t(y) * size_t(w) + size_t(x)) * 3 + size_t(c)] * m);
                }
        }
    }
    if (film <= kNone) return;
    const float cx = float(w) / 2, cy = float(h) / 2, rr = std::sqrt(cx * cx + cy * cy);
    uint32_t seed = 12345u;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            uint8_t* p = rgba + size_t(y) * size_t(pitch) + size_t(x) * 4;
            float r = p[0], g = p[1], b = p[2];
            const float lum = 0.299f * r + 0.587f * g + 0.114f * b;
            const float d = std::sqrt((float(x) - cx) * (float(x) - cx) + (float(y) - cy) * (float(y) - cy)) / rr;
            seed = seed * 1664525u + 1013904223u;
            const float grain = (float((seed >> 16) & 255) / 255.0f - 0.5f);
            if (film == kOldPhoto) {  // sepia, faded, darker corners, some grain
                const float l = lum * 0.85f + 22;
                r = l * 1.07f + 8; g = l * 0.93f + 2; b = l * 0.72f - 4;
                const float v = 1 - 0.45f * std::pow(d, 2.2f);
                r = r * v + grain * 18; g = g * v + grain * 18; b = b * v + grain * 18;
            } else if (film == kPolaroid) {  // warm, lifted shadows, soft greens, cyan-ish highlights
                r = 24 + r * 0.86f + 10; g = 20 + g * 0.82f + 4; b = 30 + b * 0.78f;
                const float v = 1 - 0.18f * std::pow(d, 2.0f);
                r *= v; g *= v; b *= v;
            } else {  // B&W: a little more contrast, light grain
                float l = (lum - 128) * 1.15f + 128 + grain * 10;
                r = g = b = l;
            }
            p[0] = c8(r); p[1] = c8(g); p[2] = c8(b);
        }
    if (film == kPolaroid) {  // the white frame, wider at the bottom
        const int side = std::max(2, w / 28), top = side, bottom = std::max(4, h / 7);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x)
                if (x < side || x >= w - side || y < top || y >= h - bottom) {
                    uint8_t* p = rgba + size_t(y) * size_t(pitch) + size_t(x) * 4;
                    p[0] = 246; p[1] = 244; p[2] = 236;
                }
    }
}

}  // namespace gh::photo
