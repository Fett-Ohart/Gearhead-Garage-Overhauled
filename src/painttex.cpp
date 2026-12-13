#include "painttex.h"
#include "u8path.h"

#include <cctype>

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <filesystem>

namespace gh {

namespace {

uint8_t byte(float f) { return uint8_t(std::clamp(f, 0.0f, 1.0f) * 255.0f + 0.5f); }

void blend(Image& img, int x, int y, const uint8_t rgb[3], float a) {
    x = ((x % img.width) + img.width) % img.width;  // the paint texture wraps like the sampler (repeat)
    y = ((y % img.height) + img.height) % img.height;
    uint8_t* p = &img.rgba[(size_t(y) * size_t(img.width) + size_t(x)) * 4];
    for (int k = 0; k < 3; ++k) p[k] = uint8_t(float(p[k]) + (float(rgb[k]) - float(p[k])) * a + 0.5f);
    p[3] = 255;
}

}  // namespace

namespace {
int g_paint_size = PaintTex::kSize;
}
void PaintTex::set_size(int texels) { g_paint_size = std::clamp(texels, 64, 2048); }
int PaintTex::size() { return g_paint_size; }

void PaintTex::fill(const Rgb& c) {
    img.width = img.height = size();
    img.rgba.assign(size_t(size()) * size_t(size()) * 4, 255);
    for (size_t i = 0; i < img.rgba.size(); i += 4) {
        img.rgba[i] = byte(c[0]); img.rgba[i + 1] = byte(c[1]); img.rgba[i + 2] = byte(c[2]);
    }
}

void PaintTex::spray(float u, float v, float radius, const Rgb& c) {
    if (img.rgba.empty()) fill({1, 1, 1});
    const uint8_t rgb[3] = {byte(c[0]), byte(c[1]), byte(c[2])};
    float cx = u * float(img.width), cy = v * float(img.height);
    radius *= float(img.width) / float(kSize);  // given in the original's texels
    int r = int(std::ceil(radius)) + 1;
    for (int y = int(cy) - r; y <= int(cy) + r; ++y)
        for (int x = int(cx) - r; x <= int(cx) + r; ++x) {
            float d = std::hypot(float(x) + 0.5f - cx, float(y) + 0.5f - cy);
            if (d > radius) continue;
            float a = d < radius * 0.6f ? 1.0f : (radius - d) / (radius * 0.4f);  // soft rim, like a spray can
            blend(img, x, y, rgb, a);
        }
}

void PaintTex::fill_part(const Model& m, const DrawPart& p, const Rgb& c) {
    if (img.rgba.empty()) fill({1, 1, 1});
    const uint8_t rgb[3] = {byte(c[0]), byte(c[1]), byte(c[2])};
    const float W = float(img.width), H = float(img.height);
    for (uint32_t i = p.first; i + 2 < p.first + p.count && i + 2 < m.vertices.size(); i += 3) {
        float ax = m.vertices[i].uv[0] * W, ay = m.vertices[i].uv[1] * H;
        float bx = m.vertices[i + 1].uv[0] * W, by = m.vertices[i + 1].uv[1] * H;
        float cx = m.vertices[i + 2].uv[0] * W, cy = m.vertices[i + 2].uv[1] * H;
        int x0 = int(std::floor(std::min({ax, bx, cx}))) - 1, x1 = int(std::ceil(std::max({ax, bx, cx}))) + 1;
        int y0 = int(std::floor(std::min({ay, by, cy}))) - 1, y1 = int(std::ceil(std::max({ay, by, cy}))) + 1;
        float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
        if (std::fabs(area) < 1e-6f || x1 - x0 > 4 * img.width || y1 - y0 > 4 * img.height) continue;
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                // Texel center inside the triangle, with a one-texel margin so seams don't show.
                float px = float(x) + 0.5f, py = float(y) + 0.5f;
                float w0 = ((bx - px) * (cy - py) - (by - py) * (cx - px)) / area;
                float w1 = ((cx - px) * (ay - py) - (cy - py) * (ax - px)) / area;
                float w2 = 1 - w0 - w1;
                float m0 = 1.0f / std::max(1.0f, std::sqrt(std::fabs(area)));
                if (w0 >= -m0 && w1 >= -m0 && w2 >= -m0) blend(img, x, y, rgb, 1);
            }
    }
}

namespace {

float hash3(int x, int y, int z, uint32_t seed) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(z) * 2147483647u + seed * 144665u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xffffff) / float(0xffffff);
}

// Smooth value noise 0..1 at a point in space.
float noise3(float x, float y, float z, uint32_t seed) {
    const int xi = int(std::floor(x)), yi = int(std::floor(y)), zi = int(std::floor(z));
    float fx = x - float(xi), fy = y - float(yi), fz = z - float(zi);
    fx = fx * fx * (3 - 2 * fx); fy = fy * fy * (3 - 2 * fy); fz = fz * fz * (3 - 2 * fz);
    auto L = [](float a, float b, float t) { return a + (b - a) * t; };
    float c[2][2];
    for (int dz = 0; dz < 2; ++dz)
        for (int dy = 0; dy < 2; ++dy)
            c[dz][dy] = L(hash3(xi, yi + dy, zi + dz, seed), hash3(xi + 1, yi + dy, zi + dz, seed), fx);
    return L(L(c[0][0], c[0][1], fy), L(c[1][0], c[1][1], fy), fz);
}

}  // namespace

namespace {

// Calls fn(x, y, pos, up, part) for every texel the painted panels cover, with the car-space position, the normal's
// y there and the panel; lo/hi = the panels' lowest and highest y. Returns false when nothing is painted.
template <class Fn, class Keep>
bool for_painted_texels_p(const Model& m, int width, int height, float& lo, float& hi, Fn fn, Keep keep) {
    lo = 1e30f; hi = -1e30f;
    for (const DrawPart& p : m.parts)
        if (p.paint && keep(p))
            for (uint32_t i = p.first; i < p.first + p.count && i < m.vertices.size(); ++i) {
                lo = std::min(lo, m.vertices[i].pos[1]);
                hi = std::max(hi, m.vertices[i].pos[1]);
            }
    if (lo > hi) return false;
    const float W = float(width), H = float(height);
    for (const DrawPart& p : m.parts) {
        if (!p.paint || !keep(p)) continue;
        for (uint32_t i = p.first; i + 2 < p.first + p.count && i + 2 < m.vertices.size(); i += 3) {
            const Vertex* v[3] = {&m.vertices[i], &m.vertices[i + 1], &m.vertices[i + 2]};
            float ax = v[0]->uv[0] * W, ay = v[0]->uv[1] * H, bx = v[1]->uv[0] * W, by = v[1]->uv[1] * H;
            float cx = v[2]->uv[0] * W, cy = v[2]->uv[1] * H;
            int x0 = int(std::floor(std::min({ax, bx, cx}))) - 1, x1 = int(std::ceil(std::max({ax, bx, cx}))) + 1;
            int y0 = int(std::floor(std::min({ay, by, cy}))) - 1, y1 = int(std::ceil(std::max({ay, by, cy}))) + 1;
            float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
            if (std::fabs(area) < 1e-6f || x1 - x0 > 4 * width || y1 - y0 > 4 * height) continue;
            const float m0 = 1.0f / std::max(1.0f, std::sqrt(std::fabs(area)));
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) {
                    float px = float(x) + 0.5f, py = float(y) + 0.5f;
                    float w0 = ((bx - px) * (cy - py) - (by - py) * (cx - px)) / area;
                    float w1 = ((cx - px) * (ay - py) - (cy - py) * (ax - px)) / area;
                    float w2 = 1 - w0 - w1;
                    if (w0 < -m0 || w1 < -m0 || w2 < -m0) continue;
                    float pos[3];
                    for (int k = 0; k < 3; ++k) pos[k] = v[0]->pos[k] * w0 + v[1]->pos[k] * w1 + v[2]->pos[k] * w2;
                    const float up = v[0]->normal[1] * w0 + v[1]->normal[1] * w1 + v[2]->normal[1] * w2;
                    fn(((x % width) + width) % width, ((y % height) + height) % height, pos, up, p);
                }
        }
    }
    return true;
}
template <class Fn, class Keep>
bool for_painted_texels(const Model& m, int width, int height, float& lo, float& hi, Fn fn, Keep keep) {
    return for_painted_texels_p(m, width, height, lo, hi, [&](int x, int y, const float* pos, float up, const DrawPart&) { fn(x, y, pos, up); }, keep);
}
template <class Fn>
bool for_painted_texels(const Model& m, int width, int height, float& lo, float& hi, Fn fn) {
    return for_painted_texels(m, width, height, lo, hi, fn, [](const DrawPart&) { return true; });
}

bool is_tank(const DrawPart& p) {
    std::string n;
    for (char ch : p.node) n += char(std::tolower(static_cast<unsigned char>(ch)));
    return n.find("tank") != std::string::npos && n.find("oil") == std::string::npos;
}

}  // namespace

void PaintTex::fill_band(const Model& m, const Rgb& c, float h0, float h1) {
    if (img.rgba.empty()) fill({1, 1, 1});
    const uint8_t rgb[3] = {byte(c[0]), byte(c[1]), byte(c[2])};
    float lo = 0, hi = 0;  // set by for_painted_texels before the first texel
    for_painted_texels(m, img.width, img.height, lo, hi, [&](int x, int y, const float* pos, float) {
        const float h = (pos[1] - lo) / std::max(1e-4f, hi - lo);
        if (h >= h0 && h <= h1) blend(img, x, y, rgb, 1);
    });
}

bool PaintTex::fill_tank(const Model& m, const Rgb& c, TankStyle style) {
    if (img.rgba.empty()) fill({1, 1, 1});
    float x0 = 1e30f, x1 = -1e30f;  // the tank's length (front = +x)
    for (const DrawPart& p : m.parts)
        if (p.paint && is_tank(p))
            for (uint32_t i = p.first; i < p.first + p.count && i < m.vertices.size(); ++i) {
                x0 = std::min(x0, m.vertices[i].pos[0]);
                x1 = std::max(x1, m.vertices[i].pos[0]);
            }
    if (x0 > x1) return false;
    const uint8_t rgb[3] = {byte(c[0]), byte(c[1]), byte(c[2])};
    float lo = 0, hi = 0;
    return for_painted_texels(m, img.width, img.height, lo, hi, [&](int x, int y, const float* pos, float) {
        const float h = (pos[1] - lo) / std::max(1e-4f, hi - lo);       // 0 bottom .. 1 top of the tank
        const float t = (x1 - pos[0]) / std::max(1e-4f, x1 - x0);       // 0 front .. 1 back
        bool on = false;
        switch (style) {
            case TankStyle::stripe: on = h >= 0.40f && h <= 0.62f; break;
            case TankStyle::scallops:  // two points running back from the front, the classic hot-rod scallop
                on = (t < 0.78f && std::fabs(h - 0.60f) < 0.20f * (1 - t / 0.78f)) ||
                     (t < 0.55f && std::fabs(h - 0.30f) < 0.13f * (1 - t / 0.55f));
                break;
            case TankStyle::top: on = h >= 0.56f; break;
        }
        if (on) blend(img, x, y, rgb, 1);
    }, is_tank);
}

void PaintTex::weather(const Model& m, const Rgb& c, float amount, uint32_t seed) {
    fill(c);
    amount = std::clamp(amount, 0.0f, 1.0f);
    if (amount <= 0 || m.vertices.empty()) return;
    const float W = float(img.width), H = float(img.height);
    // Height measured over the painted panels only (wheels and chassis hang far lower).
    float lo = 1e30f, hi = -1e30f;
    for (const DrawPart& p : m.parts)
        if (p.paint)
            for (uint32_t i = p.first; i < p.first + p.count && i < m.vertices.size(); ++i) {
                lo = std::min(lo, m.vertices[i].pos[1]);
                hi = std::max(hi, m.vertices[i].pos[1]);
            }
    if (lo > hi) return;
    const float span = std::max(1e-4f, hi - lo);
    const float R = std::max(1e-3f, m.radius());
    const float lum = 0.3f * c[0] + 0.59f * c[1] + 0.11f * c[2];
    for (const DrawPart& p : m.parts) {
        if (!p.paint) continue;
        for (uint32_t i = p.first; i + 2 < p.first + p.count && i + 2 < m.vertices.size(); i += 3) {
            const Vertex* v[3] = {&m.vertices[i], &m.vertices[i + 1], &m.vertices[i + 2]};
            float ax = v[0]->uv[0] * W, ay = v[0]->uv[1] * H, bx = v[1]->uv[0] * W, by = v[1]->uv[1] * H;
            float cx = v[2]->uv[0] * W, cy = v[2]->uv[1] * H;
            int x0 = int(std::floor(std::min({ax, bx, cx}))) - 1, x1 = int(std::ceil(std::max({ax, bx, cx}))) + 1;
            int y0 = int(std::floor(std::min({ay, by, cy}))) - 1, y1 = int(std::ceil(std::max({ay, by, cy}))) + 1;
            float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
            if (std::fabs(area) < 1e-6f || x1 - x0 > 4 * img.width || y1 - y0 > 4 * img.height) continue;
            const float m0 = 1.0f / std::max(1.0f, std::sqrt(std::fabs(area)));
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) {
                    float px = float(x) + 0.5f, py = float(y) + 0.5f;
                    float w0 = ((bx - px) * (cy - py) - (by - py) * (cx - px)) / area;
                    float w1 = ((cx - px) * (ay - py) - (cy - py) * (ax - px)) / area;
                    float w2 = 1 - w0 - w1;
                    if (w0 < -m0 || w1 < -m0 || w2 < -m0) continue;
                    float pos[3], up = 0;
                    for (int k = 0; k < 3; ++k) pos[k] = v[0]->pos[k] * w0 + v[1]->pos[k] * w1 + v[2]->pos[k] * w2;
                    up = v[0]->normal[1] * w0 + v[1]->normal[1] * w1 + v[2]->normal[1] * w2;
                    const float h = std::clamp((pos[1] - lo) / span, 0.0f, 1.0f);
                    const float sx = pos[0] / R, sy = pos[1] / R, sz = pos[2] / R;
                    const float n1 = noise3(sx * 3, sy * 3, sz * 3, seed);
                    const float n2 = noise3(sx * 7 + 11, sy * 7, sz * 7, seed + 1);
                    const float n3 = 0.65f * noise3(sx * 8 + 23, sy * 8, sz * 8, seed + 2) + 0.35f * noise3(sx * 22, sy * 22 + 5, sz * 22, seed + 3);  // small patches (big ones read as cow spots on pale paint)
                    float col[3] = {c[0], c[1], c[2]};
                    // Sun fade: chalky and paler on surfaces facing up.
                    const float fade = amount * (0.15f + 0.35f * std::max(0.0f, up)) * (0.55f + 0.45f * n1);
                    for (int k = 0; k < 3; ++k) {
                        const float chalk = (lum * 0.6f + col[k] * 0.4f) * 0.8f + 0.28f;
                        col[k] += (chalk - col[k]) * fade;
                    }
                    // Road grime low down.
                    const float grime = amount * 0.75f * std::pow(1 - h, 2.0f) * (0.4f + 0.6f * n2);
                    const float dirt[3] = {0.24f, 0.19f, 0.13f};
                    for (int k = 0; k < 3; ++k) col[k] += (dirt[k] - col[k]) * grime;
                    // Rust spots ringed with primer, more of them low down.
                    const float t = 0.84f - 0.12f * amount - 0.16f * amount * (1 - h) * (1 - h);  // mostly low down: sills, arches, door bottoms
                    if (n3 > t) {
                        // Bright orange rust at a patch's edge, dark brown scale in its middle, speckled.
                        const float depth = std::clamp((n3 - t) / 0.08f, 0.0f, 1.0f);
                        const float edge[3] = {0.66f, 0.31f, 0.09f}, core[3] = {0.30f, 0.12f, 0.05f};
                        const float speck = 0.75f + 0.5f * hash3(x, y, 7, seed);
                        for (int k = 0; k < 3; ++k) col[k] = (edge[k] + (core[k] - edge[k]) * depth) * speck;
                    } else if (n3 > t - 0.035f) {
                        const float primer[3] = {0.56f, 0.54f, 0.5f};
                        for (int k = 0; k < 3; ++k) col[k] += (primer[k] - col[k]) * 0.85f;
                    }
                    // Fine grain.
                    const float g = (hash3(x, y, 3, seed) - 0.5f) * 0.07f * amount;
                    uint8_t* q = &img.rgba[(size_t(((y % img.height) + img.height) % img.height) * size_t(img.width) +
                                            size_t(((x % img.width) + img.width) % img.width)) * 4];
                    for (int k = 0; k < 3; ++k) q[k] = byte(col[k] + g);
                    q[3] = 255;
                }
        }
    }
}

void PaintTex::mud(const Model& m, float amount, uint32_t seed) {
    if (img.rgba.empty()) fill({1, 1, 1});
    amount = std::clamp(amount, 0.0f, 1.0f);
    if (amount <= 0) return;
    const float R = std::max(1e-3f, m.radius());
    float lo = 0, hi = 0;
    for_painted_texels(m, img.width, img.height, lo, hi, [&](int x, int y, const float* pos, float up) {
        const float h = std::clamp((pos[1] - lo) / std::max(1e-4f, hi - lo), 0.0f, 1.0f);
        const float sx = pos[0] / R, sy = pos[1] / R, sz = pos[2] / R;
        const float n = 0.6f * noise3(sx * 6, sy * 6, sz * 6, seed) + 0.4f * noise3(sx * 17, sy * 17, sz * 17, seed + 1);
        // a splash line that rises and falls along the body, flecks above it, a dusty film on top surfaces
        const float line = 0.25f + 0.35f * amount + 0.12f * (noise3(sx * 2, 0, sz * 2, seed + 2) - 0.5f);
        float cover = 0;
        if (h < line) cover = std::clamp((line - h) / 0.12f, 0.0f, 1.0f) * (0.55f + 0.45f * n);
        else if (n > 0.86f - 0.12f * amount * (1 - h)) cover = 0.9f;  // flecks thrown up by the tires
        cover = std::max(cover, amount * 0.18f * std::max(0.0f, up) * n);
        if (cover <= 0.02f) return;
        const float wet = hash3(x, y, 11, seed);
        const float mudc[3] = {0.27f + 0.06f * wet, 0.20f + 0.05f * wet, 0.12f + 0.03f * wet};
        const uint8_t rgb[3] = {byte(mudc[0]), byte(mudc[1]), byte(mudc[2])};
        blend(img, x, y, rgb, std::min(1.0f, cover));
    });
}

void PaintTex::dust(const Model& m, float amount, uint32_t seed) {
    amount = std::clamp(amount, 0.0f, 1.0f);
    if (amount <= 0 || m.vertices.empty() || img.rgba.empty()) return;
    const float W = float(img.width), H = float(img.height);
    const float R = std::max(1e-3f, m.radius());
    const float dustc[3] = {0.60f, 0.56f, 0.49f};
    for (const DrawPart& p : m.parts) {
        if (!p.paint) continue;
        for (uint32_t i = p.first; i + 2 < p.first + p.count && i + 2 < m.vertices.size(); i += 3) {
            const Vertex* v[3] = {&m.vertices[i], &m.vertices[i + 1], &m.vertices[i + 2]};
            float ax = v[0]->uv[0] * W, ay = v[0]->uv[1] * H, bx = v[1]->uv[0] * W, by = v[1]->uv[1] * H;
            float cx = v[2]->uv[0] * W, cy = v[2]->uv[1] * H;
            int x0 = int(std::floor(std::min({ax, bx, cx}))) - 1, x1 = int(std::ceil(std::max({ax, bx, cx}))) + 1;
            int y0 = int(std::floor(std::min({ay, by, cy}))) - 1, y1 = int(std::ceil(std::max({ay, by, cy}))) + 1;
            float area = (bx - ax) * (cy - ay) - (by - ay) * (cx - ax);
            if (std::fabs(area) < 1e-6f || x1 - x0 > 4 * img.width || y1 - y0 > 4 * img.height) continue;
            const float m0 = 1.0f / std::max(1.0f, std::sqrt(std::fabs(area)));
            for (int y = y0; y <= y1; ++y)
                for (int x = x0; x <= x1; ++x) {
                    const float px = float(x) + 0.5f, py = float(y) + 0.5f;
                    const float w0 = ((bx - px) * (cy - py) - (by - py) * (cx - px)) / area;
                    const float w1 = ((cx - px) * (ay - py) - (cy - py) * (ax - px)) / area;
                    const float w2 = 1 - w0 - w1;
                    if (w0 < -m0 || w1 < -m0 || w2 < -m0) continue;
                    float pos[3];
                    for (int k = 0; k < 3; ++k) pos[k] = v[0]->pos[k] * w0 + v[1]->pos[k] * w1 + v[2]->pos[k] * w2;
                    const float up = v[0]->normal[1] * w0 + v[1]->normal[1] * w1 + v[2]->normal[1] * w2;
                    const float sx = pos[0] / R, sy = pos[1] / R, sz = pos[2] / R;
                    const float n = 0.6f * noise3(sx * 5, sy * 5, sz * 5, seed + 11) + 0.4f * noise3(sx * 17, sy * 17, sz * 17, seed + 12);
                    const float k = amount * (0.04f + 0.6f * std::max(0.0f, up)) * (0.2f + 1.5f * n * n);  // patchy, thin on the sides
                    if (k <= 0.01f) continue;
                    uint8_t* q = &img.rgba[(size_t(((y % img.height) + img.height) % img.height) * size_t(img.width) +
                                            size_t(((x % img.width) + img.width) % img.width)) * 4];
                    const float t = std::min(0.6f, k);
                    for (int c = 0; c < 3; ++c) q[c] = uint8_t(std::clamp(float(q[c]) + (dustc[c] * 255.0f - float(q[c])) * t, 0.0f, 255.0f));
                }
        }
    }
}

const char* PaintTex::style_name(Style s) {
    static const char* n[int(Style::count)] = {"Tri-Tone", "Racing Stripes", "Side Stripe", "Pinstripe", "Fade", "Scallops",
                                               "Flames", "Camo", "Desert Camo", "Urban Camo", "Checker Roof", "Woodgrain"};
    return int(s) >= 0 && s < Style::count ? n[int(s)] : "";
}

void PaintTex::style(const Model& m, Style st, const Rgb& c1, const Rgb& c2, const Rgb& c3, const StyleGuide& g) {
    if (img.rgba.empty()) fill(c1);
    float box_lo[3] = {1e30f, 1e30f, 1e30f}, box_hi[3] = {-1e30f, -1e30f, -1e30f};
    for (const DrawPart& p : m.parts)
        if (p.paint)
            for (uint32_t i = p.first; i < p.first + p.count && i < m.vertices.size(); ++i)
                for (int k = 0; k < 3; ++k) {
                    box_lo[k] = std::min(box_lo[k], m.vertices[i].pos[k]);
                    box_hi[k] = std::max(box_hi[k], m.vertices[i].pos[k]);
                }
    if (box_lo[0] > box_hi[0]) return;
    const float L = std::max(1e-3f, box_hi[0] - box_lo[0]), Hh = std::max(1e-3f, box_hi[1] - box_lo[1]);
    const float Wd = std::max(1e-3f, box_hi[2] - box_lo[2]);
    const float zc = g.has_centre ? g.centre_z : (box_lo[2] + box_hi[2]) * 0.5f;
    const float line = g.has_line ? (g.line_y - box_lo[1]) / Hh : 0.47f;  // body line, 0 bottom .. 1 top
    auto zone = [&](const DrawPart& p) -> std::string {
        if (g.roof && std::find(g.roof->begin(), g.roof->end(), p.node) != g.roof->end()) return "roof";
        if (!g.zones) return {};
        auto it = g.zones->find(p.node);
        return it == g.zones->end() ? std::string() : it->second;
    };
    bool any_wood = false, any_stripe = false, any_tone = false;
    if (g.zones)
        for (const auto& [mesh, z] : *g.zones) {
            any_wood |= z == "wood";
            any_stripe |= z == "stripe";
            any_tone |= z == "roof" || z == "upper" || z == "lower";
        }
    if (g.roof && !g.roof->empty()) any_tone = true;
    const float R = std::max(1e-3f, m.radius());
    auto mixc = [](const Rgb& a, const Rgb& b, float t) { return Rgb{a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t}; };
    auto put = [&](int x, int y, const Rgb& c) {
        uint8_t* q = &img.rgba[(size_t(y) * size_t(img.width) + size_t(x)) * 4];
        q[0] = byte(c[0]); q[1] = byte(c[1]); q[2] = byte(c[2]); q[3] = 255;
    };
    float lo = 0, hi = 0;
    for_painted_texels_p(m, img.width, img.height, lo, hi, [&](int x, int y, const float* pos, float up, const DrawPart& part) {
        const float t = (box_hi[0] - pos[0]) / L;            // 0 front .. 1 back
        const float h = (pos[1] - box_lo[1]) / Hh;           // 0 bottom .. 1 top
        const float as = std::fabs((pos[2] - zc) / (Wd * 0.5f));  // 0 middle .. 1 side
        const float side = std::fabs(up) < 0.55f ? 1.0f : 0.0f;
        const std::string z = zone(part);
        switch (st) {
            case Style::tritone: {
                Rgb c = c1;
                if (any_tone) { if (z == "roof" || z == "upper") c = c2; else if (z == "lower") c = c3; }
                else { if (h > 0.62f) c = c2; else if (h < 0.25f) c = c3; }
                if (!any_tone && (std::fabs(h - 0.62f) < 0.006f || std::fabs(h - 0.25f) < 0.006f)) c = {0.85f, 0.85f, 0.85f};
                put(x, y, c);
                break;
            }
            case Style::stripes:
                if (any_stripe) { if (z == "stripe") put(x, y, c2); break; }
                if (up > 0.25f && as > 0.06f && as < 0.26f) put(x, y, c2);
                else if (up > 0.25f && ((as > 0.045f && as <= 0.06f) || (as >= 0.26f && as < 0.275f))) put(x, y, c3);
                break;
            case Style::side_stripe:
                if (side > 0 && t > 0.04f && t < 0.97f) {
                    if (h > line - 0.06f && h < line + 0.04f) put(x, y, c2);
                    else if (h > line + 0.065f && h < line + 0.08f) put(x, y, c3);
                }
                break;
            case Style::pinstripe:
                if (side > 0) {
                    const float b = line + 0.15f - 0.05f * std::exp(-t * 12.0f);
                    if (std::fabs(h - b) < 0.009f && t < 0.93f) put(x, y, c2);
                    else if (std::fabs(h - b + 0.03f) < 0.005f && t < 0.9f && t > 0.03f) put(x, y, c2);
                }
                break;
            case Style::fade: {
                const float k = std::clamp((t - 0.25f) / 0.55f, 0.0f, 1.0f);
                const float d = (hash3(x, y, 3, 17) - 0.5f) * 0.06f;
                put(x, y, mixc(c1, c2, std::clamp(k * k * (3 - 2 * k) + d, 0.0f, 1.0f)));
                break;
            }
            case Style::scallops: {
                bool on = false, edge = false;
                for (float sh : {line - 0.12f, line + 0.08f, line + 0.28f}) {
                    const float len = 0.62f - std::fabs(sh - (line + 0.08f)) * 0.6f;
                    if (side > 0 && t < len) {
                        const float w = 0.07f * (1 - t / len), d = std::fabs(h - sh);
                        if (d < w) on = true;
                        else if (d < w + 0.006f) edge = true;
                    }
                }
                if (up > 0.5f)
                    for (float ss : {0.2f, 0.55f})
                        if (t < 0.45f && std::fabs(as - ss) < 0.12f * (1 - t / 0.45f)) on = true;
                if (on) put(x, y, c2); else if (edge) put(x, y, c3);
                break;
            }
            case Style::flames: {
                const float hv = up > 0.5f ? as * 0.9f + 0.55f : h;  // hood flames carry on from the sides
                const float ph = hv * 22.0f;
                const float tongue = 0.18f + 0.22f * std::pow(std::fabs(std::sin(ph * 0.5f)), 3.0f) + 0.10f * noise3(hv * 9.0f, 1, 1, 5);
                if (h > 0.12f && t < tongue) {
                    const float k = std::clamp(t / tongue, 0.0f, 1.0f);
                    put(x, y, mixc(c2, {0.95f, 0.18f, 0.05f}, k * k));
                } else if (h > 0.12f && std::fabs(t - tongue) < 0.006f) put(x, y, c3);
                break;
            }
            case Style::camo: case Style::desert_camo: case Style::urban_camo: {
                static const Rgb pal[3][3] = {{{0.35f, 0.39f, 0.24f}, {0.47f, 0.37f, 0.24f}, {0.14f, 0.16f, 0.10f}},
                                              {{0.78f, 0.71f, 0.51f}, {0.63f, 0.51f, 0.35f}, {0.43f, 0.33f, 0.24f}},
                                              {{0.62f, 0.63f, 0.64f}, {0.38f, 0.39f, 0.41f}, {0.16f, 0.16f, 0.18f}}};
                const int k = st == Style::camo ? 0 : st == Style::desert_camo ? 1 : 2;
                const float sx = pos[0] / R, sy = pos[1] / R, sz = pos[2] / R;
                const float n1 = noise3(sx * 4.2f, sy * 4.2f, sz * 4.2f, 31) * 0.7f + noise3(sx * 13, sy * 13, sz * 13, 32) * 0.3f;
                const float n2 = noise3(sx * 5.3f + 9, sy * 5.3f, sz * 5.3f, 33) * 0.7f + noise3(sx * 16, 4, sz * 16, 34) * 0.3f;
                Rgb c = pal[k][0];
                if (n1 > 0.55f) c = pal[k][1];
                if (n2 > 0.62f) c = pal[k][2];
                put(x, y, c);
                break;
            }
            case Style::checker_roof:
                if (up > 0.6f && (z == "roof" || (!any_tone && h > 0.8f))) {
                    const int cx = int(std::floor(pos[0] / 9.0f)), cz = int(std::floor(pos[2] / 9.0f));
                    put(x, y, ((cx + cz) & 1) ? c2 : c3);
                }
                break;
            case Style::woodgrain: {
                bool in = false, frame = false;
                if (any_wood) {
                    in = z == "wood";
                } else if (side > 0 && h > 0.22f && h < 0.6f && t > 0.30f && t < 0.97f) {
                    in = true;
                    frame = h < 0.25f || h > 0.57f || t < 0.33f || t > 0.94f;
                }
                if (in) {
                    const float gr = std::sin(pos[0] * 0.35f + noise3(pos[0] / 25.0f, pos[1] / 3.0f, 0, 41) * 6.0f) * 0.5f + 0.5f;
                    put(x, y, frame ? Rgb{0.80f, 0.66f, 0.45f} : mixc({0.36f, 0.19f, 0.09f}, {0.52f, 0.30f, 0.15f}, gr));
                }
                break;
            }
            default: break;
        }
    }, [](const DrawPart&) { return true; });
}

float PaintTex::texels_per_unit(const Model& m, const DrawPart& part) {
    double uv_area = 0, area = 0;
    for (uint32_t i = part.first; i + 2 < part.first + part.count && i + 2 < m.vertices.size(); i += 3) {
        const Vertex &a = m.vertices[i], &b = m.vertices[i + 1], &c = m.vertices[i + 2];
        const Vec3 e1{b.pos[0] - a.pos[0], b.pos[1] - a.pos[1], b.pos[2] - a.pos[2]};
        const Vec3 e2{c.pos[0] - a.pos[0], c.pos[1] - a.pos[1], c.pos[2] - a.pos[2]};
        area += 0.5 * double(length(cross(e1, e2)));
        uv_area += 0.5 * std::abs(double((b.uv[0] - a.uv[0]) * (c.uv[1] - a.uv[1]) - (c.uv[0] - a.uv[0]) * (b.uv[1] - a.uv[1])));
    }
    if (area <= 0 || uv_area <= 0) return 0;
    return float(std::sqrt(uv_area / area) * kSize);
}

std::vector<uint8_t> PaintTex::part_mask(const Model& m, const std::string& node) const {
    const int w = img.rgba.empty() ? size() : img.width, h = img.rgba.empty() ? size() : img.height;
    std::vector<uint8_t> mask(size_t(w) * size_t(h), 0);
    float lo = 0, hi = 0;
    for_painted_texels(m, w, h, lo, hi, [&](int x, int y, const float*, float) { mask[size_t(y) * size_t(w) + size_t(x)] = 1; },
                       [&](const DrawPart& p) { return p.node == node; });
    return mask;
}

void PaintTex::keep_taped(const Image& before, const Model& m, const std::vector<std::string>& taped) {
    if (taped.empty() || before.width != img.width || before.height != img.height || before.rgba.size() != img.rgba.size()) return;
    float lo = 0, hi = 0;
    for_painted_texels(m, img.width, img.height, lo, hi, [&](int x, int y, const float*, float) {
        const size_t o = (size_t(y) * size_t(img.width) + size_t(x)) * 4;
        for (int k = 0; k < 4; ++k) img.rgba[o + size_t(k)] = before.rgba[o + size_t(k)];
    }, [&](const DrawPart& p) { return std::find(taped.begin(), taped.end(), p.node) != taped.end(); });
}

void PaintTex::stamp(float u, float v, const Image& decal, float scale, int turns, bool flip_h, bool flip_v, const Rgb* tint,
                     const std::vector<uint8_t>* mask) {
    if (img.rgba.empty()) fill({1, 1, 1});
    if (decal.width <= 0 || decal.height <= 0 || scale <= 0) return;
    scale *= float(img.width) / float(kSize);  // given in the original's texels
    turns = ((turns % 4) + 4) % 4;
    const float dw = float(decal.width) * scale, dh = float(decal.height) * scale;
    const float ow = (turns % 2) ? dh : dw, oh = (turns % 2) ? dw : dh;  // size on the car after turning
    const float cx = u * float(img.width), cy = v * float(img.height);
    for (int y = int(std::floor(cy - oh / 2)); y <= int(std::ceil(cy + oh / 2)); ++y)
        for (int x = int(std::floor(cx - ow / 2)); x <= int(std::ceil(cx + ow / 2)); ++x) {
            // Position in the turned box, 0..1, then back to the decal's own pixels.
            float tx = (float(x) + 0.5f - (cx - ow / 2)) / ow, ty = (float(y) + 0.5f - (cy - oh / 2)) / oh;
            if (tx < 0 || ty < 0 || tx >= 1 || ty >= 1) continue;
            if (mask && (x < 0 || y < 0 || x >= img.width || y >= img.height ||
                         size_t(y) * size_t(img.width) + size_t(x) >= mask->size() || !(*mask)[size_t(y) * size_t(img.width) + size_t(x)]))
                continue;
            float sx = tx, sy = ty;
            switch (turns) {  // undo the clockwise quarter turns
                case 1: sx = ty; sy = 1 - tx; break;
                case 2: sx = 1 - tx; sy = 1 - ty; break;
                case 3: sx = 1 - ty; sy = tx; break;
                default: break;
            }
            if (flip_h) sx = 1 - sx;
            if (flip_v) sy = 1 - sy;
            int ix = std::min(decal.width - 1, int(sx * float(decal.width)));
            int iy = std::min(decal.height - 1, int(sy * float(decal.height)));
            const uint8_t* s = &decal.rgba[(size_t(iy) * size_t(decal.width) + size_t(ix)) * 4];
            if (s[0] < 8 && s[1] < 8 && s[2] < 8) continue;  // black = see-through
            uint8_t rgb[3] = {s[0], s[1], s[2]};
            if (tint)
                for (int k = 0; k < 3; ++k) rgb[k] = uint8_t(float(s[k]) * std::clamp((*tint)[size_t(k)], 0.0f, 1.0f));
            blend(img, x, y, rgb, 1);
        }
}

void PaintTex::set_resampled(const Image& src) {
    const int n = size();
    if (src.width == n && src.height == n) { img = src; return; }
    Image out;
    out.width = out.height = n;
    out.rgba.resize(size_t(n) * size_t(n) * 4);
    const auto px = [&](int x, int y, int ch) { return int(src.rgba[(size_t(y) * size_t(src.width) + size_t(x)) * 4 + size_t(ch)]); };
    if (src.width > n) {  // smaller: average each block
        const int k = std::max(1, src.width / n);
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x)
                for (int ch = 0; ch < 4; ++ch) {
                    int sum = 0;
                    for (int dy = 0; dy < k; ++dy)
                        for (int dx = 0; dx < k; ++dx) sum += px(std::min(x * k + dx, src.width - 1), std::min(y * k + dy, src.height - 1), ch);
                    out.rgba[(size_t(y) * size_t(n) + size_t(x)) * 4 + size_t(ch)] = uint8_t(sum / (k * k));
                }
    } else {  // bigger: smooth between the old texels
        const float k = float(src.width) / float(n);
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x) {
                const float sx = std::clamp((float(x) + 0.5f) * k - 0.5f, 0.0f, float(src.width - 1));
                const float sy = std::clamp((float(y) + 0.5f) * k - 0.5f, 0.0f, float(src.height - 1));
                const int x0 = int(sx), y0 = int(sy), x1 = std::min(x0 + 1, src.width - 1), y1 = std::min(y0 + 1, src.height - 1);
                const float fx = sx - float(x0), fy = sy - float(y0);
                for (int ch = 0; ch < 4; ++ch) {
                    const float a = float(px(x0, y0, ch)), b = float(px(x1, y0, ch)), d = float(px(x0, y1, ch)), e = float(px(x1, y1, ch));
                    const float v = (a + (b - a) * fx) * (1 - fy) + (d + (e - d) * fx) * fy;
                    out.rgba[(size_t(y) * size_t(n) + size_t(x)) * 4 + size_t(ch)] = uint8_t(v + 0.5f);
                }
            }
    }
    img = std::move(out);
}

void PaintTex::fit() {
    if (!img.rgba.empty() && img.width != size()) { const Image old = img; set_resampled(old); }
}

bool PaintTex::save(const std::string& path) const {
    if (img.rgba.empty()) return false;
    SDL_Surface* s = SDL_CreateSurfaceFrom(img.width, img.height, SDL_PIXELFORMAT_RGBA32,
                                           const_cast<uint8_t*>(img.rgba.data()), img.width * 4);
    if (!s) return false;
    std::string tmp = path + ".tmp";
    bool ok = SDL_SavePNG(s, tmp.c_str());
    SDL_DestroySurface(s);
    return ok && SDL_RenamePath(tmp.c_str(), path.c_str());
}

bool PaintTex::load(const std::string& path) {
    SDL_Surface* s = SDL_LoadPNG(path.c_str());
    if (!s) return false;
    SDL_Surface* c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(s);
    if (!c) return false;
    bool ok = c->w == c->h && c->w >= 16;
    if (ok) {
        Image src;
        src.width = c->w; src.height = c->h;
        src.rgba.resize(size_t(c->w) * size_t(c->h) * 4);
        for (int y = 0; y < c->h; ++y)
            std::memcpy(&src.rgba[size_t(y) * size_t(c->w) * 4], static_cast<uint8_t*>(c->pixels) + y * c->pitch, size_t(c->w) * 4);
        set_resampled(src);
    }
    SDL_DestroySurface(c);
    return ok;
}

bool FinishMap::empty() const {
    for (size_t i = 0; i < img.rgba.size(); i += 4) if (img.rgba[i]) return false;
    return true;
}

namespace {
void finish_ready(Image& img) {
    if (!img.rgba.empty()) return;
    img.width = img.height = FinishMap::kSize;
    img.rgba.assign(size_t(FinishMap::kSize) * size_t(FinishMap::kSize) * 4, 0);
}
uint8_t finish_byte(int finish) { return uint8_t(std::clamp(finish + 1, 0, 64)); }
}  // namespace

void FinishMap::spray(float u, float v, float radius, int finish) {
    finish_ready(img);
    const uint8_t b = finish_byte(finish);
    const float cx = u * float(img.width), cy = v * float(img.height);
    radius *= float(img.width) / float(PaintTex::kSize);
    const int r = int(std::ceil(radius)) + 1;
    for (int y = int(cy) - r; y <= int(cy) + r; ++y)
        for (int x = int(cx) - r; x <= int(cx) + r; ++x) {
            if (x < 0 || y < 0 || x >= img.width || y >= img.height) continue;
            if (std::hypot(float(x) + 0.5f - cx, float(y) + 0.5f - cy) > radius * 0.8f) continue;  // inside the spray's solid middle
            img.rgba[(size_t(y) * size_t(img.width) + size_t(x)) * 4] = b;
        }
}

void FinishMap::fill_part(const Model& m, const DrawPart& p, int finish) {
    finish_ready(img);
    PaintTex t;
    t.img = img;
    const float k = float(finish_byte(finish)) / 255.0f;
    t.fill_part(m, p, {k, 0, 0});
    for (size_t i = 0; i < img.rgba.size(); i += 4) img.rgba[i] = t.img.rgba[i];
}

void FinishMap::keep_taped(const Image& before, const Model& m, const std::vector<std::string>& taped) {
    if (taped.empty() || (before.rgba.empty() && img.rgba.empty())) return;
    Image was = before;
    finish_ready(was);
    finish_ready(img);
    PaintTex t;
    t.img = img;
    t.keep_taped(was, m, taped);
    img = t.img;
}

int FinishMap::at(float u, float v) const {
    if (img.rgba.empty()) return -1;
    const int x = std::clamp(int(u * float(img.width)), 0, img.width - 1), y = std::clamp(int(v * float(img.height)), 0, img.height - 1);
    return int(img.rgba[(size_t(y) * size_t(img.width) + size_t(x)) * 4]) - 1;
}

bool FinishMap::save(const std::string& path) const {
    if (empty()) {
        std::error_code ec;
        std::filesystem::remove(u8path(path), ec);
        return true;
    }
    PaintTex t;
    t.img = img;
    return t.save(path);
}

bool FinishMap::load(const std::string& path) {
    clear();
    std::error_code ec;
    if (!std::filesystem::exists(u8path(path), ec)) return false;
    SDL_Surface* s = SDL_LoadPNG(path.c_str());
    if (!s) return false;
    SDL_Surface* c = SDL_ConvertSurface(s, SDL_PIXELFORMAT_RGBA32);
    SDL_DestroySurface(s);
    if (!c) return false;
    finish_ready(img);
    for (int y = 0; y < kSize; ++y)  // nearest texel, whatever size it was saved at
        for (int x = 0; x < kSize; ++x) {
            const int sx = x * c->w / kSize, sy = y * c->h / kSize;
            const uint8_t v = static_cast<uint8_t*>(c->pixels)[sy * c->pitch + sx * 4];
            img.rgba[(size_t(y) * size_t(kSize) + size_t(x)) * 4] = v <= 64 ? v : 0;
        }
    SDL_DestroySurface(c);
    if (empty()) clear();
    return true;
}

}  // namespace gh
