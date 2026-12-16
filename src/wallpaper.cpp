#include "wallpaper.h"

#include <algorithm>
#include <cmath>

namespace gh::wallpaper {

namespace {

struct C { float r, g, b; };
C rgb(int r, int g, int b) { return {r / 255.0f, g / 255.0f, b / 255.0f}; }
C mix(C a, C b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
constexpr float kPi = 3.14159265f;

// A float canvas in unit coordinates: x 0..1 left to right, y 0..1 top to bottom (aspect kept by the caller's w/h).
struct Canvas {
    int w, h;
    std::vector<C> px;
    Canvas(int w_, int h_) : w(w_), h(h_), px(size_t(w_) * size_t(h_), C{0, 0, 0}) {}
    float aspect() const { return float(w) / float(h); }
    void put(int x, int y, C c, float a = 1) {
        if (x < 0 || y < 0 || x >= w || y >= h) return;
        C& d = px[size_t(y) * size_t(w) + size_t(x)];
        d = mix(d, c, a);
    }
    void vgrad(std::vector<std::pair<float, C>> stops, float y0 = 0, float y1 = 1) {
        for (int y = int(y0 * h); y < int(y1 * h) && y < h; ++y) {
            const float t = (float(y) / float(h) - y0) / std::max(1e-4f, y1 - y0);
            C c = stops.front().second;
            for (size_t i = 1; i < stops.size(); ++i)
                if (t <= stops[i].first) {
                    const float k = (t - stops[i - 1].first) / std::max(1e-4f, stops[i].first - stops[i - 1].first);
                    c = mix(stops[i - 1].second, stops[i].second, std::clamp(k, 0.0f, 1.0f));
                    break;
                } else c = stops[i].second;
            for (int x = 0; x < w; ++x) put(x, y, c);
        }
    }
    void rect(float x0, float y0, float x1, float y1, C c, float a = 1) {
        for (int y = std::max(0, int(y0 * h)); y < std::min(h, int(std::ceil(y1 * h))); ++y)
            for (int x = std::max(0, int(x0 * w)); x < std::min(w, int(std::ceil(x1 * w))); ++x) put(x, y, c, a);
    }
    // an ellipse; r in units of the height (so a circle stays round)
    void ellipse(float cx, float cy, float rx, float ry, C c, float a = 1) {
        const float px_rx = rx * h, px_ry = ry * h, pcx = cx * w, pcy = cy * h;
        for (int y = std::max(0, int(pcy - px_ry - 1)); y <= std::min(h - 1, int(pcy + px_ry + 1)); ++y)
            for (int x = std::max(0, int(pcx - px_rx - 1)); x <= std::min(w - 1, int(pcx + px_rx + 1)); ++x) {
                const float dx = (float(x) + 0.5f - pcx) / px_rx, dy = (float(y) + 0.5f - pcy) / px_ry;
                if (dx * dx + dy * dy <= 1) put(x, y, c, a);
            }
    }
    void disc(float cx, float cy, float r, C c, float a = 1) { ellipse(cx, cy, r, r, c, a); }
    void ring(float cx, float cy, float r0, float r1, C c, float a = 1) {
        const float pcx = cx * w, pcy = cy * h;
        for (int y = std::max(0, int(pcy - r1 * h - 1)); y <= std::min(h - 1, int(pcy + r1 * h + 1)); ++y)
            for (int x = std::max(0, int(pcx - r1 * h - 1)); x <= std::min(w - 1, int(pcx + r1 * h + 1)); ++x) {
                const float d = std::hypot(float(x) + 0.5f - pcx, float(y) + 0.5f - pcy) / float(h);
                if (d >= r0 && d <= r1) put(x, y, c, a);
            }
    }
    // a filled polygon (even-odd), points in unit coordinates
    void poly(const std::vector<std::pair<float, float>>& p, C c, float a = 1) {
        if (p.size() < 3) return;
        float ymin = 1e9f, ymax = -1e9f;
        for (auto [x, y] : p) { ymin = std::min(ymin, y * h); ymax = std::max(ymax, y * h); }
        std::vector<float> xs;
        for (int y = std::max(0, int(ymin)); y <= std::min(h - 1, int(ymax)); ++y) {
            const float sy = float(y) + 0.5f;
            xs.clear();
            for (size_t i = 0; i < p.size(); ++i) {
                const auto [x0, y0] = p[i];
                const auto [x1, y1] = p[(i + 1) % p.size()];
                const float ay = y0 * h, by = y1 * h;
                if ((ay <= sy && by > sy) || (by <= sy && ay > sy)) xs.push_back((x0 + (sy - ay) / (by - ay) * (x1 - x0)) * w);
            }
            std::sort(xs.begin(), xs.end());
            for (size_t i = 0; i + 1 < xs.size(); i += 2)
                for (int x = std::max(0, int(std::lround(xs[i]))); x < std::min(w, int(std::lround(xs[i + 1]))); ++x) put(x, y, c, a);
        }
    }
    void line(float x0, float y0, float x1, float y1, float th, C c, float a = 1) {  // th in units of the height
        const float dx = (x1 - x0) * aspect(), dy = y1 - y0, len = std::max(1e-5f, std::hypot(dx, dy));
        const float nx = -dy / len * th / 2 / aspect(), ny = dx / len * th / 2;
        poly({{x0 + nx, y0 + ny}, {x1 + nx, y1 + ny}, {x1 - nx, y1 - ny}, {x0 - nx, y0 - ny}}, c, a);
    }
};

// a small fixed random sequence, so a wallpaper is the same every time
struct Rng {
    uint32_t s;
    float next() { s = s * 1664525u + 1013904223u; return float((s >> 8) & 0xFFFFFF) / float(0x1000000); }
};

void cloud(Canvas& c, float x, float y, float s, C col, float a = 1) {
    c.ellipse(x, y, 0.10f * s, 0.05f * s, col, a);
    c.disc(x - 0.035f * s / c.aspect() * 1.3f, y - 0.03f * s, 0.045f * s, col, a);
    c.disc(x + 0.02f * s / c.aspect() * 1.3f, y - 0.045f * s, 0.06f * s, col, a);
    c.disc(x + 0.075f * s / c.aspect() * 1.3f, y - 0.015f * s, 0.04f * s, col, a);
}

void car_side(Canvas& c, float x, float y, float s, C body, C glass, C tire, C rim) {  // a 50s coupe, facing right
    const float k = s, ax = 1 / c.aspect();
    auto P = [&](float u, float v) { return std::pair<float, float>{x + u * k * ax, y + v * k}; };
    c.poly({P(-0.50f, 0.02f), P(-0.48f, -0.10f), P(-0.30f, -0.13f), P(-0.18f, -0.26f), P(0.10f, -0.27f), P(0.24f, -0.14f),
            P(0.46f, -0.12f), P(0.52f, -0.04f), P(0.52f, 0.04f), P(-0.50f, 0.06f)}, body);
    c.poly({P(-0.14f, -0.22f), P(0.08f, -0.23f), P(0.18f, -0.14f), P(-0.20f, -0.14f)}, glass);
    for (float u : {-0.30f, 0.30f}) {
        c.disc(P(u, 0.05f).first, P(u, 0.05f).second, 0.11f * k, tire);
        c.disc(P(u, 0.05f).first, P(u, 0.05f).second, 0.06f * k, rim);
        c.disc(P(u, 0.05f).first, P(u, 0.05f).second, 0.02f * k, tire);
    }
}

void gear(Canvas& c, float cx, float cy, float r, int teeth, float turn, C col, C hole) {
    c.disc(cx, cy, r * 0.82f, col);
    const float ax = 1 / c.aspect();
    for (int i = 0; i < teeth; ++i) {
        const float a0 = turn + float(i) / float(teeth) * 2 * kPi, hw = kPi / float(teeth) * 0.5f;
        auto P = [&](float ang, float rr) { return std::pair<float, float>{cx + std::cos(ang) * rr * ax, cy + std::sin(ang) * rr}; };
        c.poly({P(a0 - hw, r * 0.78f), P(a0 - hw * 0.7f, r), P(a0 + hw * 0.7f, r), P(a0 + hw, r * 0.78f)}, col);
    }
    c.disc(cx, cy, r * 0.3f, hole);
}

void paint_into(Canvas& c, const std::string& id) {
    const float A = c.aspect(), ax = 1 / A;
    Rng rng{0x9e3779b9u ^ uint32_t(std::hash<std::string>{}(id))};
    if (id == "clouds") {
        c.vgrad({{0, rgb(40, 110, 200)}, {1, rgb(150, 200, 240)}});
        for (int i = 0; i < 9; ++i) cloud(c, rng.next(), 0.1f + rng.next() * 0.8f, 0.8f + rng.next() * 1.2f, rgb(255, 255, 255), 0.92f);
    } else if (id == "sunset") {
        c.vgrad({{0, rgb(60, 20, 90)}, {0.45f, rgb(220, 80, 90)}, {0.7f, rgb(255, 170, 60)}, {1, rgb(255, 210, 120)}}, 0, 0.7f);
        c.disc(0.5f, 0.6f, 0.22f, rgb(255, 230, 110));
        for (int i = 0; i < 5; ++i) c.rect(0, 0.52f + float(i) * 0.03f, 1, 0.52f + float(i) * 0.03f + 0.004f + float(i) * 0.003f, rgb(230, 100, 90));
        c.rect(0, 0.7f, 1, 1, rgb(40, 20, 50));
        c.poly({{0, 0.7f}, {0.12f, 0.58f}, {0.22f, 0.66f}, {0.33f, 0.55f}, {0.42f, 0.7f}}, rgb(60, 25, 60));
        c.poly({{0.6f, 0.7f}, {0.74f, 0.56f}, {0.86f, 0.64f}, {1, 0.52f}, {1, 0.7f}}, rgb(60, 25, 60));
        c.poly({{0.47f, 0.7f}, {0.53f, 0.7f}, {0.9f, 1}, {0.1f, 1}}, rgb(70, 60, 70));  // the road
        for (int i = 0; i < 6; ++i) {
            const float t0 = float(i) / 6, t1 = t0 + 0.08f, y0 = 0.7f + t0 * t0 * 0.3f, y1 = 0.7f + t1 * t1 * 0.3f;
            c.poly({{0.5f - 0.003f - t0 * 0.01f, y0}, {0.5f + 0.003f + t0 * 0.01f, y0}, {0.5f + 0.003f + t1 * 0.01f, y1}, {0.5f - 0.003f - t1 * 0.01f, y1}}, rgb(255, 220, 90));
        }
    } else if (id == "night") {
        c.vgrad({{0, rgb(5, 8, 30)}, {1, rgb(30, 40, 90)}});
        for (int i = 0; i < 220; ++i) {
            const float x = rng.next(), y = rng.next(), s = rng.next();
            c.disc(x, y * 0.85f, 0.002f + s * s * 0.004f, rgb(255, 255, 230), 0.5f + s * 0.5f);
        }
        c.disc(0.78f, 0.22f, 0.09f, rgb(250, 240, 200));
        c.disc(0.80f, 0.20f, 0.085f, rgb(10, 14, 40));
        c.poly({{0, 1}, {0, 0.82f}, {0.2f, 0.78f}, {0.45f, 0.84f}, {0.7f, 0.76f}, {1, 0.83f}, {1, 1}}, rgb(5, 5, 15));
    } else if (id == "lighthouse") {
        c.vgrad({{0, rgb(90, 150, 210)}, {1, rgb(200, 225, 240)}}, 0, 0.65f);
        c.vgrad({{0, rgb(30, 90, 140)}, {1, rgb(10, 40, 80)}}, 0.65f, 1);
        for (int i = 0; i < 30; ++i) { const float x = rng.next(), y = 0.68f + rng.next() * 0.3f; c.rect(x, y, x + 0.04f, y + 0.004f, rgb(180, 210, 230), 0.6f); }
        c.poly({{0.55f, 0.72f}, {0.62f, 0.6f}, {0.85f, 0.62f}, {0.98f, 0.74f}}, rgb(90, 80, 70));  // rocks
        const float lx = 0.74f;
        for (int b = 0; b < 5; ++b) {
            const float y0 = 0.2f + float(b) * 0.08f, y1 = y0 + 0.08f, w0 = 0.028f + float(b) * 0.006f, w1 = w0 + 0.006f;
            c.poly({{lx - w0 * ax * 1.6f, y0}, {lx + w0 * ax * 1.6f, y0}, {lx + w1 * ax * 1.6f, y1}, {lx - w1 * ax * 1.6f, y1}}, b % 2 ? rgb(240, 240, 240) : rgb(200, 40, 40));
        }
        c.rect(lx - 0.035f, 0.13f, lx + 0.035f, 0.2f, rgb(40, 40, 40));
        c.rect(lx - 0.022f, 0.145f, lx + 0.022f, 0.195f, rgb(255, 240, 150));
        c.poly({{lx - 0.04f, 0.13f}, {lx, 0.09f}, {lx + 0.04f, 0.13f}}, rgb(200, 40, 40));
        c.poly({{lx, 0.17f}, {0.0f, 0.05f}, {0.0f, 0.3f}}, rgb(255, 250, 200), 0.25f);
        cloud(c, 0.2f, 0.25f, 1.2f, rgb(255, 255, 255), 0.85f);
    } else if (id == "flames") {
        c.vgrad({{0, rgb(10, 10, 10)}, {1, rgb(30, 20, 20)}});
        for (int layer = 0; layer < 3; ++layer) {
            const C col = layer == 0 ? rgb(200, 30, 10) : layer == 1 ? rgb(250, 120, 20) : rgb(255, 220, 60);
            const float base = 1.0f, height = 0.75f - float(layer) * 0.2f;
            std::vector<std::pair<float, float>> p{{0, base}};
            for (int i = 0; i <= 160; ++i) {
                const float x = float(i) / 160, k = std::fmod(x * 7 + float(layer) * 0.3f, 1.0f);
                const float tip = std::pow(1 - std::abs(k * 2 - 1), 2.2f);
                p.push_back({x, base - height * (0.25f + 0.75f * tip) * (0.8f + 0.2f * std::sin(x * 23 + float(layer)))});
            }
            p.push_back({1, base});
            c.poly(p, col);
        }
    } else if (id == "tiles") {
        const int n = 10;
        for (int j = 0; j < n + 1; ++j)
            for (int i = 0; i < int(float(n) * A) + 2; ++i) {
                const float cx = (float(i) + (j % 2 ? 0.5f : 0)) / (float(n) * A), cy = float(j) / float(n), r = 0.5f / float(n);
                c.poly({{cx, cy - r}, {cx + r * ax, cy}, {cx, cy + r}, {cx - r * ax, cy}}, (i + j) % 3 == 0 ? rgb(60, 120, 160) : (i + j) % 3 == 1 ? rgb(230, 220, 190) : rgb(190, 90, 70));
                c.poly({{cx, cy - r * 0.4f}, {cx + r * 0.4f * ax, cy}, {cx, cy + r * 0.4f}, {cx - r * 0.4f * ax, cy}}, rgb(250, 240, 210), 0.7f);
            }
    } else if (id == "bricks") {
        c.vgrad({{0, rgb(200, 190, 175)}, {1, rgb(200, 190, 175)}});
        const float bh = 1.0f / 14, bw = bh * 2.2f * ax;
        for (int j = 0; j < 14; ++j)
            for (int i = -1; i < int(1 / bw) + 2; ++i) {
                const float x0 = float(i) * bw + (j % 2 ? bw / 2 : 0), y0 = float(j) * bh, s = 0.85f + rng.next() * 0.25f;
                c.rect(x0 + 0.004f * ax, y0 + 0.006f, x0 + bw - 0.004f * ax, y0 + bh - 0.006f, rgb(int(160 * s), int(60 * s), int(45 * s)));
            }
    } else if (id == "blueprint") {
        c.vgrad({{0, rgb(20, 60, 140)}, {1, rgb(15, 45, 115)}});
        for (int i = 0; i < 64; ++i) c.rect(float(i) / 64, 0, float(i) / 64 + 0.0015f, 1, rgb(120, 170, 230), i % 4 ? 0.25f : 0.5f);
        for (int i = 0; i < 48; ++i) c.rect(0, float(i) / 48, 1, float(i) / 48 + 0.002f, rgb(120, 170, 230), i % 4 ? 0.25f : 0.5f);
        car_side(c, 0.5f, 0.55f, 0.75f, rgb(230, 240, 255), rgb(20, 60, 140), rgb(230, 240, 255), rgb(20, 60, 140));
        car_side(c, 0.5f, 0.55f, 0.72f, rgb(20, 60, 140), rgb(20, 60, 140), rgb(20, 60, 140), rgb(230, 240, 255));
        c.line(0.13f, 0.75f, 0.87f, 0.75f, 0.004f, rgb(230, 240, 255));
        c.line(0.13f, 0.73f, 0.13f, 0.77f, 0.004f, rgb(230, 240, 255));
        c.line(0.87f, 0.73f, 0.87f, 0.77f, 0.004f, rgb(230, 240, 255));
    } else if (id == "checkers") {
        c.vgrad({{0, rgb(120, 120, 130)}, {1, rgb(60, 60, 70)}});
        const int nx = 16, ny = 10;
        for (int j = 0; j < ny; ++j)
            for (int i = 0; i < nx; ++i) {
                auto P = [&](float u, float v) { return std::pair<float, float>{0.08f + u * 0.84f, 0.12f + v * 0.7f + 0.06f * std::sin(u * 2 * kPi * 1.2f)}; };
                const float u0 = float(i) / nx, u1 = float(i + 1) / nx, v0 = float(j) / ny, v1 = float(j + 1) / ny;
                const float shade = 0.75f + 0.25f * std::cos(u0 * 2 * kPi * 1.2f);
                const C col = (i + j) % 2 ? rgb(int(245 * shade), int(245 * shade), int(245 * shade)) : rgb(15, 15, 15);
                c.poly({P(u0, v0), P(u1, v0), P(u1, v1), P(u0, v1)}, col);
            }
    } else if (id == "cat") {
        c.vgrad({{0, rgb(30, 30, 80)}, {1, rgb(90, 70, 130)}});
        c.disc(0.7f, 0.3f, 0.16f, rgb(250, 235, 170));
        c.rect(0, 0.78f, 1, 1, rgb(110, 70, 40));  // the sill
        c.rect(0, 0.78f, 1, 0.8f, rgb(150, 100, 60));
        c.rect(0, 0, 0.04f, 0.78f, rgb(110, 70, 40)); c.rect(0.96f, 0, 1, 0.78f, rgb(110, 70, 40));
        c.rect(0.495f, 0, 0.505f, 0.78f, rgb(110, 70, 40)); c.rect(0, 0.39f, 1, 0.4f, rgb(110, 70, 40));
        const C k = rgb(10, 10, 15);
        c.ellipse(0.32f, 0.66f, 0.11f, 0.13f, k);                 // body
        c.disc(0.32f, 0.47f, 0.08f, k);                           // head
        c.poly({{0.29f, 0.43f}, {0.30f, 0.36f}, {0.315f, 0.42f}}, k);
        c.poly({{0.325f, 0.42f}, {0.34f, 0.36f}, {0.35f, 0.43f}}, k);
        for (int i = 0; i < 30; ++i) {  // the tail curling up
            const float t = float(i) / 29, x = 0.39f + t * 0.1f, y = 0.76f - std::sin(t * kPi * 0.9f) * 0.18f;
            c.disc(x, y, 0.017f, k);
        }
        c.disc(0.305f, 0.47f, 0.008f, rgb(240, 220, 60)); c.disc(0.335f, 0.47f, 0.008f, rgb(240, 220, 60));
    } else if (id == "paws") {
        c.vgrad({{0, rgb(245, 225, 200)}, {1, rgb(235, 205, 175)}});
        for (int i = 0; i < 14; ++i) {
            const float t = float(i) / 13, x = 0.05f + t * 0.9f, y = 0.85f - t * 0.7f + (i % 2 ? 0.06f : -0.06f);
            const C col = rgb(150, 90, 60);
            c.ellipse(x, y, 0.035f, 0.03f, col);
            for (int k = 0; k < 4; ++k) c.disc(x + (float(k) - 1.5f) * 0.022f * ax, y - 0.045f + (k == 0 || k == 3 ? 0.012f : 0), 0.013f, col);
        }
    } else if (id == "desert") {
        c.vgrad({{0, rgb(80, 160, 220)}, {1, rgb(240, 210, 160)}}, 0, 0.6f);
        c.vgrad({{0, rgb(220, 160, 100)}, {1, rgb(190, 120, 70)}}, 0.6f, 1);
        c.poly({{0.05f, 0.6f}, {0.08f, 0.42f}, {0.22f, 0.42f}, {0.25f, 0.6f}}, rgb(170, 80, 50));
        c.poly({{0.7f, 0.6f}, {0.73f, 0.47f}, {0.82f, 0.46f}, {0.85f, 0.38f}, {0.93f, 0.38f}, {0.96f, 0.6f}}, rgb(160, 75, 50));
        c.poly({{0.49f, 0.6f}, {0.51f, 0.6f}, {0.85f, 1}, {0.15f, 1}}, rgb(60, 55, 55));
        for (int i = 0; i < 7; ++i) {
            const float t0 = float(i) / 7, t1 = t0 + 0.07f, y0 = 0.6f + t0 * t0 * 0.4f, y1 = 0.6f + t1 * t1 * 0.4f;
            c.poly({{0.5f - 0.002f - t0 * 0.01f, y0}, {0.5f + 0.002f + t0 * 0.01f, y0}, {0.5f + 0.002f + t1 * 0.01f, y1}, {0.5f - 0.002f - t1 * 0.01f, y1}}, rgb(250, 230, 120));
        }
        c.disc(0.18f, 0.16f, 0.06f, rgb(255, 245, 200));
        // a saguaro
        c.rect(0.34f - 0.01f, 0.58f, 0.34f + 0.01f, 0.78f, rgb(50, 110, 50));
        c.rect(0.315f, 0.64f, 0.325f, 0.69f, rgb(50, 110, 50)); c.rect(0.315f, 0.68f, 0.34f, 0.69f, rgb(50, 110, 50));
        c.rect(0.355f, 0.61f, 0.365f, 0.67f, rgb(50, 110, 50)); c.rect(0.34f, 0.66f, 0.365f, 0.67f, rgb(50, 110, 50));
    } else if (id == "aquarium") {
        c.vgrad({{0, rgb(40, 150, 200)}, {1, rgb(10, 50, 110)}});
        c.poly({{0, 1}, {0, 0.88f}, {0.3f, 0.92f}, {0.6f, 0.87f}, {1, 0.9f}, {1, 1}}, rgb(220, 200, 140));
        for (int i = 0; i < 6; ++i) {  // weeds
            const float x = 0.05f + rng.next() * 0.9f;
            for (int k = 0; k < 20; ++k) c.disc(x + 0.01f * std::sin(float(k) * 0.6f), 0.92f - float(k) * 0.015f, 0.008f, rgb(40, 140, 60));
        }
        for (int i = 0; i < 7; ++i) {
            const float x = 0.1f + rng.next() * 0.8f, y = 0.15f + rng.next() * 0.6f, s = 0.6f + rng.next() * 0.8f;
            const C col = i % 3 == 0 ? rgb(250, 140, 30) : i % 3 == 1 ? rgb(250, 220, 60) : rgb(230, 80, 120);
            const float dir = i % 2 ? 1.0f : -1.0f;
            c.ellipse(x, y, 0.05f * s, 0.028f * s, col);
            c.poly({{x - dir * 0.04f * s * ax, y}, {x - dir * 0.075f * s * ax, y - 0.025f * s}, {x - dir * 0.075f * s * ax, y + 0.025f * s}}, col);
            c.disc(x + dir * 0.025f * s * ax, y - 0.006f * s, 0.006f * s, rgb(10, 10, 10));
        }
        for (int i = 0; i < 25; ++i) c.ring(rng.next(), rng.next() * 0.85f, 0.006f, 0.01f, rgb(220, 240, 255), 0.6f);
    } else if (id == "planet") {
        c.vgrad({{0, rgb(5, 5, 15)}, {1, rgb(20, 10, 40)}});
        for (int i = 0; i < 180; ++i) c.disc(rng.next(), rng.next(), 0.002f + rng.next() * 0.003f, rgb(255, 255, 255), 0.4f + rng.next() * 0.6f);
        c.ellipse(0.5f, 0.5f, 0.4f, 0.08f, rgb(210, 180, 120), 0.8f);
        c.ellipse(0.5f, 0.5f, 0.3f, 0.05f, rgb(20, 10, 40));
        for (int y = 0; y < c.h; ++y)  // the planet, banded and shaded
            for (int x = 0; x < c.w; ++x) {
                const float dx = (float(x) / float(c.w) - 0.5f) * A, dy = float(y) / float(c.h) - 0.5f, d = std::hypot(dx, dy);
                if (d < 0.2f) {
                    const float band = 0.5f + 0.5f * std::sin(dy * 60);
                    C col = mix(rgb(200, 110, 60), rgb(240, 170, 90), band);
                    col = mix(col, rgb(0, 0, 0), std::clamp((dx + dy) * 1.8f, 0.0f, 0.6f));
                    c.put(x, y, col);
                }
            }
        for (int y = int(0.5f * c.h); y < int(0.6f * c.h); ++y)  // the front half of the ring over the planet
            for (int x = 0; x < c.w; ++x) {
                const float dx = (float(x) / float(c.w) - 0.5f) * A / 0.4f, dy = (float(y) / float(c.h) - 0.5f) / 0.08f, e = dx * dx + dy * dy;
                const float dx2 = (float(x) / float(c.w) - 0.5f) * A / 0.3f, dy2 = (float(y) / float(c.h) - 0.5f) / 0.05f;
                if (e <= 1 && dx2 * dx2 + dy2 * dy2 > 1) c.put(x, y, rgb(210, 180, 120), 0.85f);
            }
    } else if (id == "lake") {
        c.vgrad({{0, rgb(110, 170, 230)}, {1, rgb(220, 235, 245)}}, 0, 0.55f);
        const std::vector<std::pair<float, float>> m1{{0, 0.55f}, {0.15f, 0.3f}, {0.3f, 0.45f}, {0.48f, 0.2f}, {0.66f, 0.42f}, {0.8f, 0.28f}, {1, 0.5f}, {1, 0.55f}};
        c.poly(m1, rgb(90, 100, 130));
        c.poly({{0.42f, 0.27f}, {0.48f, 0.2f}, {0.54f, 0.28f}, {0.5f, 0.26f}, {0.47f, 0.29f}}, rgb(250, 250, 255));
        c.poly({{0.76f, 0.32f}, {0.8f, 0.28f}, {0.85f, 0.33f}}, rgb(250, 250, 255));
        c.vgrad({{0, rgb(60, 110, 150)}, {1, rgb(30, 70, 110)}}, 0.55f, 1);
        std::vector<std::pair<float, float>> m2;
        for (auto [x, y] : m1) m2.push_back({x, 1.1f - y});
        c.poly(m2, rgb(70, 90, 120), 0.5f);
        for (int i = 0; i < 12; ++i) {  // pines along the shore
            const float x = float(i) / 11, s = 0.07f + rng.next() * 0.05f;
            c.poly({{x - s * 0.3f * ax, 0.56f}, {x, 0.56f - s}, {x + s * 0.3f * ax, 0.56f}}, rgb(20, 60, 35));
        }
    } else if (id == "hotrod") {
        c.vgrad({{0, rgb(250, 200, 80)}, {1, rgb(240, 120, 50)}}, 0, 0.72f);
        c.rect(0, 0.72f, 1, 1, rgb(50, 45, 45));
        for (int i = 0; i < 16; ++i) c.rect(float(i) / 16, 0.84f, float(i) / 16 + 0.03f, 0.85f, rgb(240, 220, 120));
        car_side(c, 0.5f, 0.63f, 0.55f, rgb(190, 20, 25), rgb(120, 190, 220), rgb(20, 20, 20), rgb(220, 220, 225));
        for (int i = 0; i < 5; ++i) c.rect(0.12f - float(i) * 0.02f, 0.53f + float(i) * 0.02f, 0.2f - float(i) * 0.02f, 0.535f + float(i) * 0.02f, rgb(255, 250, 220), 0.8f);
    } else if (id == "puppy") {
        c.vgrad({{0, rgb(170, 220, 240)}, {1, rgb(120, 190, 140)}});
        const C fur = rgb(210, 160, 100), ear = rgb(140, 90, 50);
        c.ellipse(0.5f, 0.88f, 0.28f, 0.2f, fur);
        c.ellipse(0.38f, 0.5f, 0.07f, 0.17f, ear);
        c.ellipse(0.62f, 0.5f, 0.07f, 0.17f, ear);
        c.ellipse(0.5f, 0.47f, 0.2f, 0.22f, fur);
        c.ellipse(0.5f, 0.56f, 0.11f, 0.08f, rgb(245, 225, 190));
        c.disc(0.455f, 0.42f, 0.025f, rgb(30, 20, 15)); c.disc(0.545f, 0.42f, 0.025f, rgb(30, 20, 15));
        c.disc(0.46f, 0.413f, 0.008f, rgb(255, 255, 255)); c.disc(0.55f, 0.413f, 0.008f, rgb(255, 255, 255));
        c.ellipse(0.5f, 0.52f, 0.03f, 0.022f, rgb(30, 20, 15));
        c.ellipse(0.5f, 0.6f, 0.025f, 0.03f, rgb(230, 100, 110));
        c.rect(0.33f, 0.68f, 0.67f, 0.7f, rgb(200, 30, 40));
        c.disc(0.5f, 0.72f, 0.02f, rgb(240, 200, 60));
    } else if (id == "gears") {
        c.vgrad({{0, rgb(40, 40, 45)}, {1, rgb(20, 20, 25)}});
        gear(c, 0.32f, 0.45f, 0.28f, 14, 0.1f, rgb(200, 150, 40), rgb(40, 40, 45));
        gear(c, 0.64f, 0.66f, 0.2f, 10, 0.3f, rgb(160, 160, 170), rgb(25, 25, 30));
        gear(c, 0.78f, 0.25f, 0.13f, 8, 0.0f, rgb(150, 70, 40), rgb(35, 35, 40));
    } else if (id == "waves") {
        for (int y = 0; y < c.h; ++y)
            for (int x = 0; x < c.w; ++x) {
                const float u = float(x) / float(c.w) * A, v = float(y) / float(c.h);
                const float s = std::sin((v + 0.06f * std::sin(u * 9)) * 40);
                c.put(x, y, mix(rgb(20, 120, 140), rgb(200, 90, 160), 0.5f + 0.5f * s));
            }
    } else if (id == "owner") {  // Owner mode reward: a gold crest on deep green
        c.vgrad({{0, rgb(16, 52, 36)}, {1, rgb(6, 26, 18)}});
        const C gold = rgb(212, 170, 52), dark = rgb(120, 90, 20);
        for (int i = 0; i < 24; ++i) {  // soft rays
            const float a0 = float(i) / 24.0f * 2 * kPi;
            c.line(0.5f, 0.48f, 0.5f + std::cos(a0) * 0.9f * ax, 0.48f + std::sin(a0) * 0.9f, 0.02f, gold, 0.08f);
        }
        auto S = [&](float u, float v) { return std::pair<float, float>{0.5f + u * ax, v}; };
        c.poly({S(-0.2f, 0.22f), S(0.2f, 0.22f), S(0.2f, 0.5f), S(0.0f, 0.74f), S(-0.2f, 0.5f)}, dark);
        c.poly({S(-0.18f, 0.24f), S(0.18f, 0.24f), S(0.18f, 0.49f), S(0.0f, 0.71f), S(-0.18f, 0.49f)}, gold);
        c.poly({S(-0.15f, 0.27f), S(0.15f, 0.27f), S(0.15f, 0.48f), S(0.0f, 0.67f), S(-0.15f, 0.48f)}, rgb(18, 60, 40));
        gear(c, 0.5f, 0.43f, 0.1f, 10, 0.2f, gold, rgb(18, 60, 40));
        c.line(0.5f - 0.09f * ax, 0.56f, 0.5f + 0.09f * ax, 0.56f, 0.02f, gold);
        c.rect(0.5f - 0.3f * ax, 0.78f, 0.5f + 0.3f * ax, 0.84f, gold);  // ribbon
        c.rect(0.5f - 0.29f * ax, 0.79f, 0.5f + 0.29f * ax, 0.83f, dark, 0.5f);
        for (float u : {-0.36f, 0.36f}) c.disc(0.5f + u * ax, 0.48f, 0.035f, gold, 0.9f);
    } else if (id == "pipes") {
        c.vgrad({{0, rgb(0, 0, 0)}, {1, rgb(0, 0, 0)}});
        for (int p = 0; p < 6; ++p) {
            const C col = p % 3 == 0 ? rgb(220, 60, 60) : p % 3 == 1 ? rgb(60, 180, 90) : rgb(70, 110, 230);
            float x = 0.1f + rng.next() * 0.8f, y = 0.1f + rng.next() * 0.8f;
            for (int s = 0; s < 8; ++s) {
                const bool horiz = s % 2 == 0;
                const float len = 0.1f + rng.next() * 0.3f, dir = rng.next() < 0.5f ? -1.0f : 1.0f;
                const float nx = horiz ? std::clamp(x + dir * len * ax, 0.02f, 0.98f) : x, ny = horiz ? y : std::clamp(y + dir * len, 0.02f, 0.98f);
                c.line(x, y, nx, ny, 0.025f, col);
                c.line(x, y, nx, ny, 0.008f, mix(col, rgb(255, 255, 255), 0.5f), 0.6f);
                c.disc(nx, ny, 0.02f, col);
                x = nx, y = ny;
            }
        }
    }
}

}  // namespace

const std::vector<Info>& all() {
    static const std::vector<Info> v = {
        {"plain", "Plain"}, {"clouds", "Clouds"}, {"sunset", "Sunset Road"}, {"night", "Night Sky"}, {"lighthouse", "Lighthouse"},
        {"flames", "Hot Rod Flames"}, {"hotrod", "Red Coupe"}, {"blueprint", "Blueprint"}, {"checkers", "Checkered Flag"},
        {"cat", "Window Cat"}, {"puppy", "Puppy"}, {"paws", "Paw Prints"}, {"desert", "Desert Road"}, {"aquarium", "Aquarium"},
        {"planet", "Ringed Planet"}, {"lake", "Mountain Lake"}, {"tiles", "Tiles"}, {"bricks", "Bricks"}, {"gears", "Gears"},
        {"waves", "Waves"}, {"pipes", "Pipes"}, {"owner", "Owner Crest"},
    };
    return v;
}

const Info* find(const std::string& id) {
    for (const auto& i : all()) if (id == i.id) return &i;
    return nullptr;
}

Picture paint(const std::string& id, int w, int h) {
    Picture out;
    if (id == "plain" || !find(id) || w <= 0 || h <= 0) return out;
    Canvas c(w * 2, h * 2);  // painted at twice the size, then averaged down: smooth edges
    paint_into(c, id);
    out.w = w, out.h = h;
    out.rgba.resize(size_t(w) * size_t(h) * 4);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            float r = 0, g = 0, b = 0;
            for (int k = 0; k < 4; ++k) {
                const C& p = c.px[size_t(y * 2 + k / 2) * size_t(c.w) + size_t(x * 2 + k % 2)];
                r += p.r, g += p.g, b += p.b;
            }
            uint8_t* d = &out.rgba[(size_t(y) * size_t(w) + size_t(x)) * 4];
            d[0] = uint8_t(std::clamp(r / 4, 0.0f, 1.0f) * 255 + 0.5f);
            d[1] = uint8_t(std::clamp(g / 4, 0.0f, 1.0f) * 255 + 0.5f);
            d[2] = uint8_t(std::clamp(b / 4, 0.0f, 1.0f) * 255 + 0.5f);
            d[3] = 255;
        }
    return out;
}

}  // namespace gh::wallpaper
