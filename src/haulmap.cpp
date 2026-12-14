#include "haulmap.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace gh::haulmap {

namespace {
struct Row { const char* name; float x, y; };
const Row kTownSpots[] = {
    {"Millbrook", 0.50f, 0.52f}, {"Cedar Falls", 0.30f, 0.30f}, {"Red Oak", 0.18f, 0.58f}, {"Fairview", 0.64f, 0.30f},
    {"Granite City", 0.84f, 0.22f}, {"Willow Creek", 0.40f, 0.76f}, {"Dry Gulch", 0.10f, 0.82f}, {"Port Ellis", 0.90f, 0.62f},
    {"Harlan", 0.70f, 0.74f}, {"Bay Ridge", 0.88f, 0.86f}, {"Sandy Flats", 0.24f, 0.88f}, {"North Fork", 0.46f, 0.12f},
    {"Iron Hill", 0.12f, 0.20f}, {"Lakeview", 0.66f, 0.50f}};
constexpr int kN = int(sizeof kTownSpots / sizeof kTownSpots[0]);

float hash(int x, int y) {
    uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float(h & 0xffff) / 65535.0f;
}
float noise(float x, float y) {  // smooth value noise
    const int xi = int(std::floor(x)), yi = int(std::floor(y));
    const float fx = x - float(xi), fy = y - float(yi);
    const float sx = fx * fx * (3 - 2 * fx), sy = fy * fy * (3 - 2 * fy);
    const float a = hash(xi, yi), b = hash(xi + 1, yi), c = hash(xi, yi + 1), d = hash(xi + 1, yi + 1);
    return a + (b - a) * sx + (c - a) * sy + (a - b - c + d) * sx * sy;
}
void blend(Image& img, int x, int y, float r, float g, float b, float a) {
    if (x < 0 || y < 0 || x >= img.width || y >= img.height || a <= 0) return;
    uint8_t* p = &img.rgba[size_t(y * img.width + x) * 4];
    a = std::min(a, 1.0f);
    p[0] = uint8_t(float(p[0]) * (1 - a) + r * a);
    p[1] = uint8_t(float(p[1]) * (1 - a) + g * a);
    p[2] = uint8_t(float(p[2]) * (1 - a) + b * a);
}
void stroke(Image& img, float x0, float y0, float x1, float y1, float width, float r, float g, float b, float a) {
    const float len = std::hypot(x1 - x0, y1 - y0);
    const int n = std::max(2, int(len * 2));
    for (int i = 0; i <= n; ++i) {
        const float t = float(i) / float(n), cx = x0 + (x1 - x0) * t, cy = y0 + (y1 - y0) * t;
        const int R = int(std::ceil(width));
        for (int dy = -R; dy <= R; ++dy)
            for (int dx = -R; dx <= R; ++dx) {
                const float d = std::hypot(float(dx), float(dy));
                if (d <= width) blend(img, int(cx) + dx, int(cy) + dy, r, g, b, a * std::clamp(width - d + 0.5f, 0.0f, 1.0f) * 0.5f);
            }
    }
}
}  // namespace

const std::vector<std::string>& towns() {
    static const std::vector<std::string> v = [] {
        std::vector<std::string> o;
        for (const auto& t : kTownSpots) o.push_back(t.name);
        return o;
    }();
    return v;
}

Spot town(const std::string& name) {
    for (const auto& t : kTownSpots) if (name == t.name) return {t.x, t.y};
    return {kTownSpots[0].x, kTownSpots[0].y};
}

const std::vector<std::pair<int, int>>& roads() {
    static const std::vector<std::pair<int, int>> r = {
        {0, 1}, {0, 3}, {0, 13}, {0, 5}, {0, 2}, {1, 12}, {1, 11}, {3, 11}, {3, 4}, {13, 7}, {13, 8}, {8, 9}, {8, 5},
        {5, 10}, {10, 6}, {2, 6}, {2, 12}, {4, 7}, {7, 9}};
    return r;
}

Image paper(int w, int h) {
    Image img;
    img.width = w;
    img.height = h;
    img.rgba.assign(size_t(w * h) * 4, 255);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {  // aged paper: warm cream, soft blotches, darker toward the edges
            const float u = float(x) / float(w), v = float(y) / float(h);
            const float n = noise(u * 9, v * 7) * 0.6f + noise(u * 31, v * 27) * 0.4f;
            const float edge = std::min({u, v, 1 - u, 1 - v});
            const float dark = 0.10f * n + (edge < 0.06f ? (0.06f - edge) * 2.2f : 0.0f);
            uint8_t* p = &img.rgba[size_t(y * w + x) * 4];
            p[0] = uint8_t(std::clamp(236.0f - 70 * dark, 0.0f, 255.0f));
            p[1] = uint8_t(std::clamp(222.0f - 80 * dark, 0.0f, 255.0f));
            p[2] = uint8_t(std::clamp(184.0f - 90 * dark, 0.0f, 255.0f));
        }
    for (int k = 1; k < 4; ++k) {  // fold lines
        const int fx = w * k / 4;
        for (int y = 0; y < h; ++y) { blend(img, fx, y, 120, 105, 80, 0.25f); blend(img, fx + 1, y, 255, 250, 230, 0.25f); }
    }
    {
        const int fy = h / 2;
        for (int x = 0; x < w; ++x) { blend(img, x, fy, 120, 105, 80, 0.25f); blend(img, x, fy + 1, 255, 250, 230, 0.25f); }
    }
    // a river from the top right down to the bottom, and a lake by Lakeview
    float px = 0.98f * float(w), py = 0.05f * float(h);
    for (int i = 1; i <= 40; ++i) {
        const float t = float(i) / 40.0f;
        const float nx = (0.98f - 0.42f * t + 0.06f * std::sin(t * 9.0f)) * float(w), ny = (0.05f + 0.95f * t) * float(h);
        stroke(img, px, py, nx, ny, 2.2f * float(w) / 640.0f, 110, 150, 190, 0.9f);
        px = nx; py = ny;
    }
    const Spot lk = town("Lakeview");
    for (int dy = -int(h * 0.05f); dy <= int(h * 0.05f); ++dy)
        for (int dx = -int(w * 0.05f); dx <= int(w * 0.05f); ++dx) {
            const float e = std::hypot(float(dx) / (w * 0.05f), float(dy) / (h * 0.035f)) + 0.15f * noise(float(dx) * 0.2f, float(dy) * 0.2f);
            if (e < 1.0f) blend(img, int(lk.x * w) + dx + int(w * 0.04f), int(lk.y * h) + dy - int(h * 0.05f), 140, 175, 205, 0.8f);
        }
    for (const auto& [a, b] : roads()) {  // highways: a dark edge and a pale center
        const Spot s = town(towns()[size_t(a)]), e = town(towns()[size_t(b)]);
        stroke(img, s.x * w, s.y * h, e.x * w, e.y * h, 2.4f * float(w) / 640.0f, 120, 100, 80, 0.9f);
        stroke(img, s.x * w, s.y * h, e.x * w, e.y * h, 1.0f * float(w) / 640.0f, 250, 235, 190, 0.9f);
    }
    for (size_t i = 0; i < towns().size(); ++i) {  // town dots (the shop's town bigger)
        const Spot s = town(towns()[i]);
        const float R = (i == 0 ? 6.0f : 4.0f) * float(w) / 640.0f;
        for (int dy = -int(R) - 1; dy <= int(R) + 1; ++dy)
            for (int dx = -int(R) - 1; dx <= int(R) + 1; ++dx) {
                const float d = std::hypot(float(dx), float(dy));
                blend(img, int(s.x * w) + dx, int(s.y * h) + dy, 60, 40, 30, std::clamp(R + 1 - d, 0.0f, 1.0f));
                blend(img, int(s.x * w) + dx, int(s.y * h) + dy, 190, 40, 35, std::clamp(R - 1 - d, 0.0f, 1.0f));
            }
    }
    return img;
}

Spot along(const std::string& from, const std::string& to, float t) {
    const Spot pts[4] = {town("Millbrook"), town(from), town(to), town("Millbrook")};
    float len[3], total = 0;
    for (int i = 0; i < 3; ++i) { len[i] = std::hypot(pts[i + 1].x - pts[i].x, pts[i + 1].y - pts[i].y); total += len[i]; }
    if (total <= 0) return pts[0];
    float d = std::clamp(t, 0.0f, 1.0f) * total;
    for (int i = 0; i < 3; ++i) {
        if (d <= len[i] || i == 2) {
            const float f = len[i] > 0 ? std::clamp(d / len[i], 0.0f, 1.0f) : 0.0f;
            return {pts[i].x + (pts[i + 1].x - pts[i].x) * f, pts[i].y + (pts[i + 1].y - pts[i].y) * f};
        }
        d -= len[i];
    }
    return pts[3];
}

}  // namespace gh::haulmap
