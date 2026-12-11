#include "painttex.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <cmath>
#include <cstring>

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

void PaintTex::fill(const Rgb& c) {
    img.width = img.height = kSize;
    img.rgba.assign(size_t(kSize) * kSize * 4, 255);
    for (size_t i = 0; i < img.rgba.size(); i += 4) {
        img.rgba[i] = byte(c[0]); img.rgba[i + 1] = byte(c[1]); img.rgba[i + 2] = byte(c[2]);
    }
}

void PaintTex::spray(float u, float v, float radius, const Rgb& c) {
    if (img.rgba.empty()) fill({1, 1, 1});
    const uint8_t rgb[3] = {byte(c[0]), byte(c[1]), byte(c[2])};
    float cx = u * float(img.width), cy = v * float(img.height);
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
                // Texel centre inside the triangle, with a one-texel margin so seams don't show.
                float px = float(x) + 0.5f, py = float(y) + 0.5f;
                float w0 = ((bx - px) * (cy - py) - (by - py) * (cx - px)) / area;
                float w1 = ((cx - px) * (ay - py) - (cy - py) * (ax - px)) / area;
                float w2 = 1 - w0 - w1;
                float m0 = 1.0f / std::max(1.0f, std::sqrt(std::fabs(area)));
                if (w0 >= -m0 && w1 >= -m0 && w2 >= -m0) blend(img, x, y, rgb, 1);
            }
    }
}

void PaintTex::stamp(float u, float v, const Image& decal, float scale, int turns, bool flip_h, bool flip_v, const Rgb* tint) {
    if (img.rgba.empty()) fill({1, 1, 1});
    if (decal.width <= 0 || decal.height <= 0 || scale <= 0) return;
    turns = ((turns % 4) + 4) % 4;
    const float dw = float(decal.width) * scale, dh = float(decal.height) * scale;
    const float ow = (turns % 2) ? dh : dw, oh = (turns % 2) ? dw : dh;  // size on the car after turning
    const float cx = u * float(img.width), cy = v * float(img.height);
    for (int y = int(std::floor(cy - oh / 2)); y <= int(std::ceil(cy + oh / 2)); ++y)
        for (int x = int(std::floor(cx - ow / 2)); x <= int(std::ceil(cx + ow / 2)); ++x) {
            // Position in the turned box, 0..1, then back to the decal's own pixels.
            float tx = (float(x) + 0.5f - (cx - ow / 2)) / ow, ty = (float(y) + 0.5f - (cy - oh / 2)) / oh;
            if (tx < 0 || ty < 0 || tx >= 1 || ty >= 1) continue;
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
    bool ok = c->w == kSize && c->h == kSize;
    if (ok) {
        img.width = c->w;
        img.height = c->h;
        img.rgba.resize(size_t(c->w) * size_t(c->h) * 4);
        for (int y = 0; y < c->h; ++y)
            std::memcpy(&img.rgba[size_t(y) * size_t(c->w) * 4], static_cast<uint8_t*>(c->pixels) + y * c->pitch, size_t(c->w) * 4);
    }
    SDL_DestroySurface(c);
    return ok;
}

}  // namespace gh
