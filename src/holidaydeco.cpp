#include "holidaydeco.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <functional>
#include <map>

#include "talk.h"

namespace gh::holidaydeco {

using outdoor::Builder;
using outdoor::Rng;

namespace {

constexpr float kPi = 3.14159265f;

// ---------------------------------------------------------------------------------------------------------------
// Cutout pictures: shapes painted flat with a dark ink rim, like a painted plywood yard cutout (and the UI's
// holiday icons). Each shape is a signed distance in picture units (0..100 across); painted in order, each one
// first as ink grown by the rim, then its fill, so overlapping shapes keep a line between them.

struct Shape {
    std::function<float(float, float)> d;  // < 0 inside
    Vec3 color;
    bool ink = true;
};

float circle(float x, float y, float cx, float cy, float r) { return std::hypot(x - cx, y - cy) - r; }
float ellipse(float x, float y, float cx, float cy, float rx, float ry) {
    const float k = std::hypot((x - cx) / rx, (y - cy) / ry);
    return (k - 1.0f) * std::min(rx, ry);
}
float capsule(float x, float y, float ax, float ay, float bx, float by, float r) {
    const float px = x - ax, py = y - ay, vx = bx - ax, vy = by - ay;
    const float t = std::clamp((px * vx + py * vy) / std::max(1e-4f, vx * vx + vy * vy), 0.0f, 1.0f);
    return std::hypot(px - vx * t, py - vy * t) - r;
}
float poly(float x, float y, const std::vector<std::pair<float, float>>& p) {
    float d = 1e9f;
    bool in = false;
    for (size_t i = 0, j = p.size() - 1; i < p.size(); j = i++) {
        const auto [xi, yi] = p[i];
        const auto [xj, yj] = p[j];
        if ((yi > y) != (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) in = !in;
        d = std::min(d, capsule(x, y, xi, yi, xj, yj, 0));
    }
    return in ? -d : d;
}
std::vector<std::pair<float, float>> heart_pts(float cx, float cy, float s, float turn = 0) {
    std::vector<std::pair<float, float>> out;
    for (int i = 0; i < 48; ++i) {
        const float t = 2 * kPi * i / 48;
        float x = 16 * std::pow(std::sin(t), 3.0f);
        float y = -(13 * std::cos(t) - 5 * std::cos(2 * t) - 2 * std::cos(3 * t) - std::cos(4 * t));
        x *= s / 17; y *= s / 17;
        const float c = std::cos(turn), sn = std::sin(turn);
        out.push_back({cx + x * c - y * sn, cy + x * sn + y * c});
    }
    return out;
}
std::vector<std::pair<float, float>> star_pts(float cx, float cy, float r, float inner = 0.45f) {
    std::vector<std::pair<float, float>> out;
    for (int i = 0; i < 10; ++i) {
        const float a = kPi * i / 5, rr = i % 2 ? r * inner : r;
        out.push_back({cx + rr * std::sin(a), cy - rr * std::cos(a)});
    }
    return out;
}

const Vec3 kInk{0.17f, 0.11f, 0.08f};
Vec3 rgb(int hex) { return {((hex >> 16) & 255) / 255.0f, ((hex >> 8) & 255) / 255.0f, (hex & 255) / 255.0f}; }

std::vector<Shape> cutout_shapes(const std::string& n) {
    std::vector<Shape> s;
    auto add = [&](std::function<float(float, float)> d, int hex, bool ink = true) { s.push_back({std::move(d), rgb(hex), ink}); };
    if (n == "heart") {
        auto h = heart_pts(50, 54, 40);
        add([h](float x, float y) { return poly(x, y, h); }, 0xd23a3a);
        add([](float x, float y) { return capsule(x, y, 28, 36, 36, 28, 3.5f); }, 0xf3b1a8, false);
    } else if (n == "groundhog") {
        add([](float x, float y) { return ellipse(x, y, 30, 34, 8, 8); }, 0xa8763f);
        add([](float x, float y) { return ellipse(x, y, 70, 34, 8, 8); }, 0xa8763f);
        add([](float x, float y) { return std::max(ellipse(x, y, 50, 70, 32, 42), y - 96); }, 0xa8763f);
        add([](float x, float y) { return ellipse(x, y, 50, 66, 15, 11); }, 0xe3c391);
        add([](float x, float y) { return circle(x, y, 40, 50, 4); }, 0x2b1d14, false);
        add([](float x, float y) { return circle(x, y, 60, 50, 4); }, 0x2b1d14, false);
        add([](float x, float y) { return ellipse(x, y, 50, 60, 5, 3.5f); }, 0x2b1d14, false);
        add([](float x, float y) { return std::max(std::abs(x - 50) - 4.5f, std::abs(y - 70) - 4.5f); }, 0xf6efe0);
    } else if (n == "shamrock") {
        add([](float x, float y) { return capsule(x, y, 50, 52, 64, 94, 3.5f); }, 0x3f8a3f);
        for (float a : {0.0f, 2.094f, 4.189f}) {
            auto h = heart_pts(50 + 20 * std::sin(a), 46 - 20 * std::cos(a), 22, a);
            add([h](float x, float y) { return poly(x, y, h); }, 0x3f9a45);
        }
    } else if (n == "egg") {
        add([](float x, float y) { return ellipse(x, y, 50, 54, 34, 44); }, 0x9ccfe6);
        for (int i = 0; i < 6; ++i) {
            const float x0 = 18 + i * 11.0f, x1 = x0 + 11;
            const float y0 = i % 2 ? 40 : 50, y1 = i % 2 ? 50 : 40;
            add([=](float x, float y) { return std::max(capsule(x, y, x0, y0, x1, y1, 2.5f), ellipse(x, y, 50, 54, 32, 42)); }, 0xf7e27a, false);
        }
        add([](float x, float y) { return std::max(std::abs(y - 70) - 5, ellipse(x, y, 50, 54, 32, 42)); }, 0xf2a7c2, false);
        add([](float x, float y) { return circle(x, y, 38, 24, 4); }, 0xf2a7c2, false);
        add([](float x, float y) { return circle(x, y, 62, 26, 4); }, 0xf7e27a, false);
    } else if (n == "bunny") {
        add([](float x, float y) { return ellipse(x, y, 40, 22, 7, 20); }, 0xf6f2ea);
        add([](float x, float y) { return ellipse(x, y, 58, 22, 7, 20); }, 0xf6f2ea);
        add([](float x, float y) { return ellipse(x, y, 40, 22, 3, 14); }, 0xf2a7c2, false);
        add([](float x, float y) { return ellipse(x, y, 58, 22, 3, 14); }, 0xf2a7c2, false);
        add([](float x, float y) { return ellipse(x, y, 50, 74, 26, 22); }, 0xf6f2ea);
        add([](float x, float y) { return circle(x, y, 49, 46, 15); }, 0xf6f2ea);
        add([](float x, float y) { return circle(x, y, 75, 82, 7); }, 0xf6f2ea);
        add([](float x, float y) { return circle(x, y, 43, 44, 2.6f); }, 0x2b1d14, false);
        add([](float x, float y) { return circle(x, y, 55, 44, 2.6f); }, 0x2b1d14, false);
        add([](float x, float y) { return ellipse(x, y, 49, 51, 3, 2.2f); }, 0xe8669a, false);
    } else if (n == "tulip") {
        add([](float x, float y) { return capsule(x, y, 50, 46, 50, 96, 3.5f); }, 0x3f8a3f);
        add([](float x, float y) { return poly(x, y, {{50, 80}, {30, 62}, {26, 54}, {40, 60}}); }, 0x4fa14f);
        add([](float x, float y) { return poly(x, y, {{50, 76}, {70, 58}, {74, 50}, {60, 56}}); }, 0x4fa14f);
        add([](float x, float y) { return poly(x, y, {{28, 10}, {39, 24}, {50, 6}, {61, 24}, {72, 10}, {72, 34}, {64, 48}, {50, 52}, {36, 48}, {28, 34}}); }, 0xe8669a);
    } else if (n == "star") {
        auto p = star_pts(50, 52, 46);
        auto q = star_pts(50, 52, 26);
        add([p](float x, float y) { return poly(x, y, p); }, 0x3b5fa8);
        add([q](float x, float y) { return poly(x, y, q); }, 0xf6efe0);
        add([](float x, float y) { return circle(x, y, 50, 52, 7); }, 0xd23a3a, false);
    } else if (n == "ghost") {
        std::vector<std::pair<float, float>> g{{22, 92}, {22, 40}};
        for (int i = 0; i <= 12; ++i) { const float a = kPi + kPi * i / 12; g.push_back({50 + 28 * std::cos(a), 40 + 30 * std::sin(a)}); }
        g.push_back({78, 92}); g.push_back({68, 84}); g.push_back({59, 94}); g.push_back({50, 84}); g.push_back({41, 94}); g.push_back({32, 84});
        add([g](float x, float y) { return poly(x, y, g); }, 0xf4f1ea);
        add([](float x, float y) { return ellipse(x, y, 40, 42, 4.5f, 7); }, 0x2b1d14, false);
        add([](float x, float y) { return ellipse(x, y, 60, 42, 4.5f, 7); }, 0x2b1d14, false);
        add([](float x, float y) { return ellipse(x, y, 50, 60, 6, 8); }, 0x2b1d14, false);
    } else if (n == "bat") {
        add([](float x, float y) {
            return poly(x, y, {{50, 36}, {58, 26}, {60, 38}, {72, 30}, {96, 34}, {88, 46}, {92, 60}, {78, 54}, {68, 66}, {58, 56},
                               {50, 70}, {42, 56}, {32, 66}, {22, 54}, {8, 60}, {12, 46}, {4, 34}, {28, 30}, {40, 38}, {42, 26}});
        }, 0x2a2430);
        add([](float x, float y) { return circle(x, y, 46, 42, 2.5f); }, 0xffd34a, false);
        add([](float x, float y) { return circle(x, y, 54, 42, 2.5f); }, 0xffd34a, false);
    } else if (n == "turkey") {
        const int cols[5] = {0xd23a3a, 0xe8822a, 0xf0c64a, 0xe8822a, 0xd23a3a};
        for (int i = 0; i < 5; ++i) {
            const float a = (-60 + 30 * i) * kPi / 180;
            const float cx = 50 + 30 * std::sin(a), cy = 58 - 30 * std::cos(a);
            add([=](float x, float y) {
                const float dx = x - cx, dy = y - cy, c = std::cos(a), sn = std::sin(a);
                return ellipse(dx * c + dy * sn + 50, -dx * sn + dy * c + 50, 50, 50, 9, 22);
            }, cols[i]);
        }
        add([](float x, float y) { return circle(x, y, 50, 68, 22); }, 0x8a5a30);
        add([](float x, float y) { return circle(x, y, 50, 42, 11); }, 0x8a5a30);
        add([](float x, float y) { return poly(x, y, {{50, 43}, {60, 47}, {50, 51}}); }, 0xf0c64a);
        add([](float x, float y) { return capsule(x, y, 48, 51, 47, 60, 2.5f); }, 0xd23a3a, false);
        add([](float x, float y) { return circle(x, y, 46, 39, 2.5f); }, 0x2b1d14, false);
        add([](float x, float y) { return capsule(x, y, 42, 88, 40, 97, 2.5f); }, 0xf0c64a);
        add([](float x, float y) { return capsule(x, y, 58, 88, 60, 97, 2.5f); }, 0xf0c64a);
    } else if (n == "snowman") {
        add([](float x, float y) { return circle(x, y, 50, 74, 22); }, 0xf6f7fa);
        add([](float x, float y) { return circle(x, y, 50, 44, 16); }, 0xf6f7fa);
        add([](float x, float y) { return std::max(std::abs(x - 50) - 13, std::abs(y - 20) - 10); }, 0x2b2b30);
        add([](float x, float y) { return std::max(std::abs(x - 50) - 20, std::abs(y - 29) - 2.5f); }, 0x2b2b30);
        add([](float x, float y) { return std::max(std::abs(x - 50) - 17, std::abs(y - 58) - 4); }, 0xd23a3a);
        add([](float x, float y) { return std::max(std::abs(x - 60) - 4, std::abs(y - 66) - 8); }, 0xd23a3a);
        add([](float x, float y) { return poly(x, y, {{50, 44}, {66, 47}, {50, 49}}); }, 0xe8822a);
        add([](float x, float y) { return circle(x, y, 44, 40, 2.4f); }, 0x2b1d14, false);
        add([](float x, float y) { return circle(x, y, 56, 40, 2.4f); }, 0x2b1d14, false);
        for (float yy : {68.0f, 78.0f, 88.0f}) add([yy](float x, float y) { return circle(x, y, 50, yy, 2.4f); }, 0x2b1d14, false);
    } else if (n == "potofgold") {
        for (int i = 0; i < 7; ++i) {
            const float cx = 30 + i * 6.7f, cy = 42 - 8 * std::sin(i * 0.45f) - (i == 3 ? 8 : 0);
            add([=](float x, float y) { return circle(x, y, cx, cy, 8); }, 0xf0c64a);
        }
        add([](float x, float y) { return std::min(ellipse(x, y, 50, 66, 32, 26), std::max(std::abs(x - 50) - 36, std::abs(y - 46) - 5)); }, 0x2a2a2e);
        add([](float x, float y) { return capsule(x, y, 30, 62, 40, 56, 2.5f); }, 0x6b6b74, false);
        add([](float x, float y) { return capsule(x, y, 28, 92, 24, 98, 3); }, 0x2a2a2e);
        add([](float x, float y) { return capsule(x, y, 72, 92, 76, 98, 3); }, 0x2a2a2e);
    } else if (n == "candycane") {
        for (int i = 0; i < 14; ++i) {
            const float t0 = i / 14.0f, t1 = (i + 1) / 14.0f;
            auto at = [](float t) -> std::pair<float, float> {
                if (t < 0.6f) return {58, 96 - t / 0.6f * 62};
                const float a = (t - 0.6f) / 0.4f * kPi;
                return {58 - 16 * (1 - std::cos(a)), 34 - 16 * std::sin(a)};
            };
            auto [ax, ay] = at(t0);
            auto [bx, by] = at(t1);
            add([=](float x, float y) { return capsule(x, y, ax, ay, bx, by, 8); }, i % 2 ? 0xf6efe0 : 0xd23a3a, i == 0);
        }
    } else if (n == "firework") {
        const int cols[3] = {0xd23a3a, 0xf6efe0, 0x3b5fa8};
        for (int i = 0; i < 12; ++i) {
            const float a = i * kPi / 6;
            add([=](float x, float y) { return capsule(x, y, 50 + 12 * std::cos(a), 50 + 12 * std::sin(a), 50 + 42 * std::cos(a), 50 + 42 * std::sin(a), 3.2f); }, cols[i % 3]);
        }
        add([](float x, float y) { return circle(x, y, 50, 50, 10); }, 0xf0c64a);
    } else if (n == "flower") {   // a daisy, for the planters and the Mother's Day fence
        for (int i = 0; i < 8; ++i) {
            const float a = i * kPi / 4;
            add([=](float x, float y) { return circle(x, y, 50 + 24 * std::cos(a), 50 + 24 * std::sin(a), 15); }, 0xf6efe0);
        }
        add([](float x, float y) { return circle(x, y, 50, 50, 14); }, 0xf0c64a);
    } else if (n == "tie") {
        add([](float x, float y) { return poly(x, y, {{38, 8}, {62, 8}, {57, 22}, {43, 22}}); }, 0x3b5fa8);
        add([](float x, float y) { return poly(x, y, {{43, 22}, {57, 22}, {70, 72}, {50, 94}, {30, 72}}); }, 0x3b5fa8);
        add([](float x, float y) { return std::max(capsule(x, y, 30, 46, 70, 36, 3), poly(x, y, {{43, 22}, {57, 22}, {70, 72}, {50, 94}, {30, 72}})); }, 0xf0c64a, false);
        add([](float x, float y) { return std::max(capsule(x, y, 28, 64, 72, 54, 3), poly(x, y, {{43, 22}, {57, 22}, {70, 72}, {50, 94}, {30, 72}})); }, 0xf0c64a, false);
    }
    return s;
}

Image paint_cutout(const std::string& name, int px) {
    Image im = outdoor::blank(px, px, 0);
    const auto shapes = cutout_shapes(name);
    const float k = 100.0f / px, rim = 3.6f;  // the ink rim, in picture units
    for (int j = 0; j < px; ++j)
        for (int i = 0; i < px; ++i) {
            const float x = (i + 0.5f) * k, y = (j + 0.5f) * k;
            Vec3 c{0, 0, 0};
            float a = 0;
            for (const auto& s : shapes) {
                const float d = s.d(x, y);
                if (s.ink && d < rim) {   // the rim, softened over one pixel
                    const float t = std::clamp((rim - d) / k, 0.0f, 1.0f);
                    c = c * (1 - t) + kInk * t;
                    a = std::max(a, t);
                }
                if (d < 0) {
                    const float t = std::clamp(-d / k, 0.0f, 1.0f);
                    c = c * (1 - t) + s.color * t;
                    a = std::max(a, t);
                }
            }
            // worn paint: a faint grain so the flat colors don't look printed
            const float grain = 0.94f + 0.06f * float((i * 73856093u ^ j * 19349663u) % 97u) / 97.0f;
            outdoor::put(im, i, j, c.x * grain, c.y * grain, c.z * grain, a);
        }
    return im;
}

// A painted board with words (brush letters on weathered planks), w x h pixels.
Image board_image(const std::string& text, Vec3 paint, Vec3 letters) {
    const int px = 6;
    const int w = std::max(160, outdoor::text_width(text, px) + 40), h = 7 * px + 34;
    Image im = outdoor::blank(w, h);
    outdoor::Noise n(16, 77);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const float plank = (y % (h / 2) < 2) ? 0.55f : 1.0f;
            const float v = (0.88f + 0.12f * n.at(float(x) / w * 0.3f, float(y) / h)) * plank;
            const bool rim = x < 5 || y < 5 || x >= w - 5 || y >= h - 5;
            const Vec3 c = rim ? kInk : paint * v;
            outdoor::put(im, x, y, c.x, c.y, c.z);
        }
    outdoor::paint_text_soft(im, text, (w - outdoor::text_width(text, px)) / 2, (h - 7 * px) / 2, px, letters.x, letters.y, letters.z, 1);
    return im;
}

// A US flag, w x h (stripes, a blue field with white dots for stars).
Image flag_image() {
    const int w = 190, h = 100;
    Image im = outdoor::blank(w, h);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const int stripe = y * 13 / h;
            Vec3 c = stripe % 2 ? rgb(0xf4f1ea) : rgb(0xb8263a);
            if (x < 80 && y < 54) {
                c = rgb(0x2b3d78);
                const int gx = (x - 4) % 13, gy = (y - 3) % 10;
                const bool odd = ((y - 3) / 10) % 2;
                if (std::hypot(float(gx - (odd ? 9 : 4)), float(gy - 4)) < 2.2f) c = rgb(0xf4f1ea);
            }
            outdoor::put(im, x, y, c.x, c.y, c.z);
        }
    return im;
}

// A jack-o'-lantern face (yellow cut-outs, transparent around): drawn as a glow piece in front of the pumpkin.
Image face_image(int seed) {
    const int px = 96;
    Image im = outdoor::blank(px, px, 0);
    std::vector<std::vector<std::pair<float, float>>> holes = {{{24, 44}, {38, 30}, {42, 46}}, {{76, 44}, {62, 30}, {58, 46}}};
    if (seed % 2) holes.push_back({{20, 60}, {32, 70}, {40, 62}, {50, 72}, {60, 62}, {68, 70}, {80, 60}, {70, 80}, {30, 80}});
    else holes.push_back({{22, 62}, {78, 62}, {66, 78}, {56, 72}, {50, 80}, {44, 72}, {34, 78}});
    holes.push_back({{50, 46}, {45, 56}, {55, 56}});
    for (int j = 0; j < px; ++j)
        for (int i = 0; i < px; ++i) {
            const float x = (i + 0.5f) * 100 / px, y = (j + 0.5f) * 100 / px;
            for (const auto& h : holes)
                if (poly(x, y, h) < 0) { outdoor::put(im, i, j, 1.0f, 0.78f, 0.25f, 1); break; }
        }
    return im;
}

// ---------------------------------------------------------------------------------------------------------------
// Mesh pieces

struct Frame {  // a spot's own axes: right, up, out (toward the viewer)
    Vec3 o, r, u{0, 1, 0}, f;
    Vec3 at(float x, float y, float z) const { return o + r * x + u * y + f * z; }
};
Frame frame_of(Vec3 o, Vec3 facing) {
    Vec3 f{facing.x, 0, facing.z};
    const float l = std::hypot(f.x, f.z);
    f = l > 1e-4f ? f * (1.0f / l) : Vec3{0, 0, -1};
    return {o, {f.z, 0, -f.x}, {0, 1, 0}, f};
}

void sphere(Builder& b, Vec3 c, Vec3 rad, int segs = 10, int rings = 7) {
    for (int j = 0; j < rings; ++j) {
        const float a0 = kPi * j / rings - kPi / 2, a1 = kPi * (j + 1) / rings - kPi / 2;
        for (int i = 0; i < segs; ++i) {
            const float b0 = 2 * kPi * i / segs, b1 = 2 * kPi * (i + 1) / segs;
            auto p = [&](float a, float bb) {
                Vec3 n{std::cos(a) * std::cos(bb), std::sin(a), std::cos(a) * std::sin(bb)};
                return std::make_pair(Vec3{c.x + n.x * rad.x, c.y + n.y * rad.y, c.z + n.z * rad.z}, n);
            };
            auto [p00, n00] = p(a0, b0);
            auto [p01, n01] = p(a0, b1);
            auto [p11, n11] = p(a1, b1);
            auto [p10, n10] = p(a1, b0);
            b.vert(p00, n00, 0, 0); b.vert(p11, n11, 1, 1); b.vert(p01, n01, 1, 0);
            b.vert(p00, n00, 0, 0); b.vert(p10, n10, 0, 1); b.vert(p11, n11, 1, 1);
        }
    }
}
void cone(Builder& b, Vec3 base, float r, float h, int segs = 10) {
    const Vec3 top = base + Vec3{0, h, 0};
    for (int i = 0; i < segs; ++i) {
        const float a0 = 2 * kPi * i / segs, a1 = 2 * kPi * (i + 1) / segs;
        const Vec3 d0{std::cos(a0), 0, std::sin(a0)}, d1{std::cos(a1), 0, std::sin(a1)};
        const Vec3 n0 = normalize(Vec3{d0.x * h, r, d0.z * h}), n1 = normalize(Vec3{d1.x * h, r, d1.z * h});
        b.vert(base + d0 * r, n0, 0, 1); b.vert(top, normalize(n0 + n1), 0.5f, 0); b.vert(base + d1 * r, n1, 1, 1);
        b.vert(base + d0 * r, {0, -1, 0}, 0, 0); b.vert(base + d1 * r, {0, -1, 0}, 1, 0); b.vert(base, {0, -1, 0}, 0.5f, 0.5f);
    }
}
// A ring of tubes (a wreath) standing upright in the frame's r-u plane, center c (frame coords), radius R, thickness t.
void ring(Builder& b, const Frame& fr, Vec3 c, float R, float t, int segs = 16) {
    for (int i = 0; i < segs; ++i) {
        const float a0 = 2 * kPi * i / segs, a1 = 2 * kPi * (i + 1) / segs;
        for (int k = 0; k < 6; ++k) {
            const float b0 = 2 * kPi * k / 6, b1 = 2 * kPi * (k + 1) / 6;
            auto p = [&](float a, float bb) {
                const Vec3 radial = fr.r * std::cos(a) + fr.u * std::sin(a);
                const Vec3 n = radial * std::cos(bb) + fr.f * std::sin(bb);
                return std::make_pair(fr.at(c.x, c.y, c.z) + radial * R + n * t, n);
            };
            auto [p00, n00] = p(a0, b0);
            auto [p01, n01] = p(a0, b1);
            auto [p11, n11] = p(a1, b1);
            auto [p10, n10] = p(a1, b0);
            b.vert(p00, n00, 0, 0); b.vert(p01, n01, 1, 0); b.vert(p11, n11, 1, 1);
            b.vert(p00, n00, 0, 0); b.vert(p11, n11, 1, 1); b.vert(p10, n10, 0, 1);
        }
    }
}
// A flat picture both ways round (a cutout or a board), w x h, bottom middle at frame point (x, y, z).
void card(Builder& b, const Frame& fr, float x, float y, float z, float w, float h) {
    const Vec3 a = fr.at(x - w / 2, y, z), c = fr.at(x + w / 2, y, z), d = fr.at(x + w / 2, y + h, z), e = fr.at(x - w / 2, y + h, z);
    b.quad(a, c, d, e, 0, 1, 1, 0);
    const Vec3 back = fr.f * -0.6f;
    b.quad(c + back, a + back, e + back, d + back, 1, 1, 0, 0);
}
void boxf(Builder& b, const Frame& fr, Vec3 lo, Vec3 hi) {  // a box in frame coords (axis-aligned there)
    const Vec3 p[8] = {fr.at(lo.x, lo.y, lo.z), fr.at(hi.x, lo.y, lo.z), fr.at(hi.x, hi.y, lo.z), fr.at(lo.x, hi.y, lo.z),
                       fr.at(lo.x, lo.y, hi.z), fr.at(hi.x, lo.y, hi.z), fr.at(hi.x, hi.y, hi.z), fr.at(lo.x, hi.y, hi.z)};
    b.quad(p[1], p[0], p[3], p[2]); b.quad(p[4], p[5], p[6], p[7]);
    b.quad(p[0], p[4], p[7], p[3]); b.quad(p[5], p[1], p[2], p[6]);
    b.quad(p[3], p[7], p[6], p[2]); b.quad(p[0], p[1], p[5], p[4]);
}

// ---------------------------------------------------------------------------------------------------------------
// The kit: textures made on first use, then props.

struct Kit {
    Builder& b;
    std::vector<Image>& tex;
    std::string node;  // "<place>:holiday:"
    std::string hol;
    Rng rng;
    std::map<std::string, int> tex_ids;
    int placed = 0;

    int texture(const std::string& key, const std::function<Image()>& make) {
        auto it = tex_ids.find(key);
        if (it != tex_ids.end()) return it->second;
        tex.push_back(make());
        return tex_ids[key] = int(tex.size()) - 1;
    }
    void begin(const std::string& thing, Vec3 c, int t = -1) { b.begin(node + thing, c.x, c.y, c.z, t); }

    // A painted plywood cutout on a stake (stake = false: hung or fixed flat, no stake).
    void cutout(const std::string& name, const Frame& fr, float x, float y, float z, float size, bool stake = true) {
        const int t = texture("cut:" + name, [&] { return paint_cutout(name, 160); });
        if (stake) {
            begin("stake", {0.45f, 0.36f, 0.25f});
            boxf(b, fr, {x - 1.5f, y - 2, z - 2.5f}, {x + 1.5f, y + size * 0.55f, z - 1.0f});
        }
        begin(name, {1, 1, 1}, t);
        card(b, fr, x, y + (stake ? size * 0.08f : 0), z, size, size);
        ++placed;
    }
    // A line of pennants (bunting) from a to c, sagging, in the holiday's colors by turns; size = pennant width.
    void bunting(Vec3 a, Vec3 c, float sag, float size, const std::array<Vec3, 4>& cols, Vec3 facing) {
        const float len = length(c - a);
        const int n = std::max(3, int(len / (size * 1.25f)));
        auto at = [&](float t) { return a + (c - a) * t - Vec3{0, sag * 4 * t * (1 - t), 0}; };
        begin("buntingline", {0.85f, 0.83f, 0.78f});
        for (int i = 0; i < n * 2; ++i) {
            const Vec3 p0 = at(float(i) / (n * 2)), p1 = at(float(i + 1) / (n * 2));
            b.box({std::min(p0.x, p1.x) - 0.5f, std::min(p0.y, p1.y) - 0.5f, std::min(p0.z, p1.z) - 0.5f},
                  {std::max(p0.x, p1.x) + 0.5f, std::max(p0.y, p1.y) + 0.5f, std::max(p0.z, p1.z) + 0.5f});
        }
        Vec3 f{facing.x, 0, facing.z};
        f = length(f) > 1e-4f ? normalize(f) : Vec3{0, 0, -1};
        for (int k = 0; k < 4; ++k) {
            begin("bunting", cols[size_t(k)]);
            for (int i = k; i < n; i += 4) {
                const Vec3 l = at((i + 0.1f) / n), r = at((i + 0.9f) / n), tip = at((i + 0.5f) / n) - Vec3{0, size * 1.1f, 0};
                const bool flip = dot(cross(r - l, tip - l), f) < 0;  // the front faces the viewer
                const Vec3 a1 = flip ? r : l, a2 = flip ? l : r;
                b.quad(a1, a2, tip, tip);                                                   // front
                b.quad(a2 - f * 0.4f, a1 - f * 0.4f, tip - f * 0.4f, tip - f * 0.4f);    // back
            }
        }
        ++placed;
    }
    void board(const std::string& text, const Frame& fr, float x, float y, float z, float height, Vec3 paint, Vec3 letters) {
        const int t = texture("board:" + text, [&] { return board_image(text, paint, letters); });
        const float w = height * float(tex[size_t(t)].width) / float(tex[size_t(t)].height);
        begin("board", {1, 1, 1}, t);
        card(b, fr, x, y, z, w, height);
        ++placed;
    }
    void pumpkin(Vec3 c, float r, bool lantern, Vec3 face_dir) {
        begin("pumpkin", {0.91f, 0.48f, 0.12f});
        for (int i = 0; i < 4; ++i) {
            const float a = i * kPi / 2 + 0.4f;
            sphere(b, c + Vec3{std::cos(a) * r * 0.22f, 0, std::sin(a) * r * 0.22f}, {r * 0.78f, r * 0.72f, r * 0.78f}, 10, 6);
        }
        begin("stem", {0.30f, 0.42f, 0.16f});
        b.cylinder(c + Vec3{0, r * 0.6f, 0}, r * 0.12f, r * 0.35f, 6);
        if (lantern) {
            const int t = texture("face:" + std::to_string(placed % 2), [&] { return face_image(placed % 2); });
            begin("face", {1.25f, 1.0f, 0.55f}, t);
            b.glow();
            const Frame fr = frame_of(c, face_dir);
            card(b, fr, 0, -r * 0.62f, r * 0.86f, r * 1.25f, r * 1.25f);
        }
        ++placed;
    }
    void haybale(const Frame& fr, float x, float z, float w) {
        begin("hay", {0.86f, 0.72f, 0.38f});
        boxf(b, fr, {x - w / 2, 0, z - w * 0.28f}, {x + w / 2, w * 0.45f, z + w * 0.28f});
        begin("twine", {0.55f, 0.40f, 0.22f});
        for (float k : {-0.25f, 0.25f}) boxf(b, fr, {x + w * k - 1, -0.3f, z - w * 0.29f}, {x + w * k + 1, w * 0.46f, z + w * 0.29f});
        ++placed;
    }
    void corn(Vec3 base, float h) {
        begin("corn", {0.80f, 0.66f, 0.36f});
        for (int i = 0; i < 9; ++i) {
            const float a = i * 0.7f;
            const Vec3 p = base + Vec3{std::cos(a) * 6, 0, std::sin(a) * 6};
            cone(b, p, 4.5f, h * (0.85f + 0.03f * (i % 5)), 5);
        }
        begin("corntie", {0.55f, 0.40f, 0.22f});
        b.cylinder(base + Vec3{0, h * 0.35f, 0}, 9, 4, 8);
        ++placed;
    }
    void tree(Vec3 base, float h) {
        begin("trunk", {0.38f, 0.24f, 0.13f});
        b.cylinder(base, h * 0.05f, h * 0.15f, 6);
        begin("tree", {0.13f, 0.40f, 0.18f});
        for (int k = 0; k < 3; ++k) cone(b, base + Vec3{0, h * (0.12f + 0.25f * k), 0}, h * (0.36f - 0.09f * k), h * (0.45f - 0.05f * k), 10);
        begin("treestar", {1.3f, 1.05f, 0.35f});
        b.glow();
        sphere(b, base + Vec3{0, h * 1.02f, 0}, {h * 0.05f, h * 0.06f, h * 0.05f}, 6, 4);
        const Vec3 cols[4] = {{1.4f, 0.2f, 0.15f}, {0.2f, 1.2f, 0.3f}, {0.3f, 0.5f, 1.4f}, {1.4f, 1.0f, 0.2f}};
        for (int c = 0; c < 4; ++c) {
            begin("treebulb", cols[c]);
            b.glow();
            for (int i = c; i < 28; i += 4) {
                const float t = float(i) / 28, a = i * 2.3f;
                const float y = h * (0.15f + 0.78f * t), rr = h * 0.33f * (1 - t * 0.9f);
                sphere(b, base + Vec3{std::cos(a) * rr, y, std::sin(a) * rr}, {2.2f, 2.2f, 2.2f}, 5, 3);
            }
        }
        ++placed;
    }
    void present(Vec3 base, float s, Vec3 color, float turn) {
        const Frame fr = frame_of(base, {std::sin(turn), 0, std::cos(turn)});
        begin("present", color);
        boxf(b, fr, {-s / 2, 0, -s / 2}, {s / 2, s * 0.8f, s / 2});
        begin("ribbon", {0.95f, 0.85f, 0.30f});
        boxf(b, fr, {-s / 2 - 0.4f, 0, -s * 0.08f}, {s / 2 + 0.4f, s * 0.8f + 0.4f, s * 0.08f});
        boxf(b, fr, {-s * 0.08f, 0, -s / 2 - 0.4f}, {s * 0.08f, s * 0.8f + 0.4f, s / 2 + 0.4f});
        ++placed;
    }
    void balloons(Vec3 base, float h, const std::vector<Vec3>& cols) {
        begin("weight", {0.30f, 0.30f, 0.33f});
        b.cylinder(base, 4, 5, 8);
        for (size_t i = 0; i < cols.size(); ++i) {
            const float a = float(i) * 2.4f;
            const Vec3 top = base + Vec3{std::cos(a) * 14, h + 8 * float(i % 2), std::sin(a) * 14};
            begin("string", {0.85f, 0.85f, 0.85f});
            const Vec3 d = top - base;
            for (int k = 0; k < 6; ++k) {
                const Vec3 p = base + d * (k / 6.0f) + Vec3{0, 5, 0};
                b.box(p - Vec3{0.25f, 0, 0.25f}, p + Vec3{0.25f, d.y / 6, 0.25f});
            }
            begin("balloon", cols[i]);
            b.shiny();
            sphere(b, top + Vec3{0, 12, 0}, {10, 12.5f, 10}, 10, 7);
        }
        ++placed;
    }
    void flagpole(const Frame& fr, float x, float z, float h) {
        begin("pole", {0.80f, 0.80f, 0.82f});
        b.shiny();
        b.cylinder(fr.at(x, 0, z), 1.6f, h, 6);
        begin("polecap", {0.90f, 0.75f, 0.30f});
        b.shiny();
        sphere(b, fr.at(x, h + 2, z), {3, 3, 3}, 6, 4);
        const int t = texture("flag", flag_image);
        begin("flag", {1, 1, 1}, t);
        const Frame side = frame_of(fr.at(x, 0, z), fr.f);
        card(b, side, x + 0.0f + 28, h - 36 , z - 0.0f, 56, 30);
        ++placed;
    }
    void bulbs(Vec3 a, Vec3 c, int n, const std::array<Vec3, 4>& cols, float sag, float size = 1) {
        begin("wire", {0.10f, 0.18f, 0.10f});
        Vec3 prev = a;
        for (int i = 1; i <= n; ++i) {
            const float t = float(i) / n;
            const Vec3 p = a + (c - a) * t - Vec3{0, sag * 4 * t * (1 - t), 0};
            const Vec3 lo{std::min(prev.x, p.x) - 0.3f, std::min(prev.y, p.y) - 0.3f, std::min(prev.z, p.z) - 0.3f};
            const Vec3 hi{std::max(prev.x, p.x) + 0.3f, std::max(prev.y, p.y) + 0.3f, std::max(prev.z, p.z) + 0.3f};
            b.box(lo, hi);
            prev = p;
        }
        for (int k = 0; k < 4; ++k) {
            begin("bulb", cols[size_t(k)] * 1.25f);
            b.glow();
            for (int i = k; i <= n; i += 4) {
                const float t = float(i) / n;
                const Vec3 p = a + (c - a) * t - Vec3{0, sag * 4 * t * (1 - t) + 3, 0};
                sphere(b, p, Vec3{2.2f, 3.0f, 2.2f} * size, 5, 3);
            }
        }
        ++placed;
    }
};

std::string cutout_for(const std::string& h, int i) {
    static const std::map<std::string, std::vector<std::string>> sets = {
        {"valentine", {"heart"}}, {"groundhog", {"groundhog"}}, {"stpatrick", {"shamrock", "potofgold", "shamrock"}},
        {"easter", {"bunny", "egg", "egg"}}, {"mothersday", {"tulip", "flower"}}, {"fathersday", {"tie"}},
        {"july4", {"star", "firework"}}, {"halloween", {"ghost", "bat", "ghost"}}, {"thanksgiving", {"turkey"}},
        {"christmas", {"snowman", "candycane"}}, {"newyear", {"firework", "star"}}};
    auto it = sets.find(h);
    if (it == sets.end()) return "heart";
    return it->second[size_t(i) % it->second.size()];
}

const std::map<std::string, std::string>& board_words() {
    static const std::map<std::string, std::string> w = {
        {"valentine", "BE MINE"}, {"groundhog", "6 MORE WEEKS?"}, {"stpatrick", "LUCK O' THE IRISH"}, {"easter", "HAPPY EASTER"},
        {"mothersday", "THANKS MOM!"}, {"fathersday", "#1 DAD"}, {"july4", "HAPPY 4TH!"}, {"halloween", "HAPPY HALLOWEEN"},
        {"thanksgiving", "GIVE THANKS"}, {"christmas", "MERRY CHRISTMAS"}, {"newyear", "HAPPY NEW YEAR!"}};
    return w;
}

Vec3 board_paint(const std::string& h) {
    if (h == "halloween") return rgb(0x2a2430);
    if (h == "christmas") return rgb(0x8f1d22);
    if (h == "stpatrick") return rgb(0x2f6e35);
    if (h == "july4") return rgb(0x2b3d78);
    if (h == "newyear") return rgb(0x26232e);
    if (h == "thanksgiving") return rgb(0x7a4a24);
    if (h == "valentine") return rgb(0xf3d6d6);
    if (h == "easter") return rgb(0xd8ecd2);
    if (h == "mothersday") return rgb(0xf6dde8);
    return rgb(0xe9dcc0);
}
Vec3 board_letters(const std::string& h) {
    if (h == "halloween") return rgb(0xf08a2a);
    if (h == "christmas" || h == "july4" || h == "stpatrick" || h == "thanksgiving") return rgb(0xf6efe0);
    if (h == "newyear") return rgb(0xf0c64a);
    if (h == "valentine" || h == "mothersday") return rgb(0xc2304a);
    if (h == "easter") return rgb(0x7b5bb5);
    return rgb(0x3b2a1c);
}

std::vector<Vec3> balloon_colors(const std::string& h) {
    if (h == "newyear") return {rgb(0xd9b44a), rgb(0xc9c9cf), rgb(0x2a2a30), rgb(0xd9b44a), rgb(0xc9c9cf)};
    if (h == "valentine") return {rgb(0xd23a3a), rgb(0xf2a7c2), rgb(0xf6efe0), rgb(0xd23a3a)};
    if (h == "july4") return {rgb(0xc8303a), rgb(0xf4f1ea), rgb(0x34509a)};
    if (h == "easter") return {rgb(0x9ccfe6), rgb(0xf2a7c2), rgb(0xf7e27a), rgb(0xc7a8e8)};
    if (h == "mothersday") return {rgb(0xe8669a), rgb(0xf6efe0), rgb(0xf2a7c2)};
    if (h == "fathersday") return {rgb(0x3b5fa8), rgb(0x6aa4d8), rgb(0xf0c64a)};
    return {rgb(0xd23a3a), rgb(0xf0c64a), rgb(0x3b5fa8)};
}

// ---- what each holiday puts on each kind of spot

void dress_ground(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    const float w = std::max(80.0f, s.width);
    if (h == "halloween") {
        k.haybale(fr, -w * 0.15f, 0, 70);
        k.pumpkin(fr.at(-w * 0.15f, 31.5f + 9, 0), 10, true, s.facing);
        k.pumpkin(fr.at(w * 0.12f, 12, 8), 12, true, s.facing);
        k.pumpkin(fr.at(w * 0.25f, 8, -6), 8, false, s.facing);
        k.cutout(k.rng.next() < 0.5f ? "ghost" : "bat", fr, w * 0.35f, 0, -14, 60);
        k.begin("tombstone", {0.55f, 0.56f, 0.58f});
        boxf(k.b, fr, {-w * 0.42f - 12, 0, -24}, {-w * 0.42f + 12, 28, -20});
        k.b.cylinder(fr.at(-w * 0.42f, 28, -22), 12, 4, 10);
    } else if (h == "thanksgiving") {
        k.haybale(fr, 0, 0, 70);
        k.corn(fr.at(-w * 0.3f, 0, -6), 95);
        k.pumpkin(fr.at(-8, 31.5f + 9, 0), 10, false, s.facing);
        k.pumpkin(fr.at(w * 0.2f, 9, 10), 9, false, s.facing);
        k.cutout("turkey", fr, w * 0.32f, 0, -10, 62);
    } else if (h == "christmas") {
        k.tree(fr.at(0, 0, -10), 150);
        const Vec3 cols[4] = {rgb(0xc8303a), rgb(0x2f8a3e), rgb(0x34509a), rgb(0xf0c64a)};
        for (int i = 0; i < 4; ++i) k.present(fr.at(-30 + 20.0f * i, 0, 22 + 4.0f * (i % 2)), 14 + 3.0f * (i % 3), cols[i], 0.3f * i);
        k.cutout("snowman", fr, w * 0.38f, 0, -4, 70);
    } else if (h == "easter") {
        const Vec3 cols[4] = {rgb(0x9ccfe6), rgb(0xf2a7c2), rgb(0xf7e27a), rgb(0xc7a8e8)};
        for (int i = 0; i < 4; ++i) {
            const Vec3 c = fr.at(-w * 0.3f + w * 0.2f * i, 11, 6.0f * (i % 2));
            k.begin("egg", cols[i]);
            sphere(k.b, c, {8.5f, 11, 8.5f}, 10, 7);
            k.begin("eggband", cols[(i + 2) % 4]);
            sphere(k.b, c, {8.7f, 2.5f, 8.7f}, 10, 2);
            ++k.placed;
        }
        k.cutout("bunny", fr, w * 0.4f, 0, -10, 66);
    } else if (h == "valentine") {
        k.cutout("heart", fr, -w * 0.2f, 0, 0, 55);
        k.cutout("heart", fr, w * 0.15f, 0, -6, 42);
        k.balloons(fr.at(w * 0.38f, 0, 0), 70, balloon_colors(h));
    } else if (h == "stpatrick") {
        k.cutout("potofgold", fr, 0, 0, 0, 60);
        k.cutout("shamrock", fr, -w * 0.3f, 0, -6, 50);
        k.cutout("shamrock", fr, w * 0.3f, 0, -6, 44);
    } else if (h == "groundhog") {
        k.begin("mound", {0.42f, 0.30f, 0.20f});
        sphere(k.b, fr.at(0, 0, 0), {34, 12, 26}, 10, 4);
        k.cutout("groundhog", fr, 0, 6, 6, 50, false);
        k.board(board_words().at(h), fr, w * 0.35f, 30, -8, 24, board_paint(h), board_letters(h));
        k.begin("boardpost", {0.45f, 0.36f, 0.25f});
        boxf(k.b, fr, {w * 0.35f - 1.5f, 0, -10}, {w * 0.35f + 1.5f, 32, -8.5f});
    } else if (h == "mothersday") {
        for (int i = 0; i < 2; ++i) {
            const float x = (i ? 1 : -1) * w * 0.25f;
            k.begin("planter", {0.62f, 0.40f, 0.26f});
            boxf(k.b, fr, {x - 22, 0, -10}, {x + 22, 22, 10});
            const Vec3 cols[3] = {rgb(0xe8669a), rgb(0xf6efe0), rgb(0xf7e27a)};
            for (int f = 0; f < 6; ++f) {
                k.begin("bloom", cols[f % 3]);
                sphere(k.b, fr.at(x - 16 + 6.5f * f, 27 + 3.0f * (f % 2), -3.0f + 5 * (f % 2)), {4, 3.5f, 4}, 7, 4);
            }
            k.begin("leaves", {0.24f, 0.52f, 0.24f});
            boxf(k.b, fr, {x - 20, 22, -8}, {x + 20, 26, 8});
            ++k.placed;
        }
        k.cutout("tulip", fr, 0, 0, -6, 52);
    } else if (h == "fathersday") {
        k.begin("grill", {0.14f, 0.14f, 0.15f});
        k.b.shiny();
        sphere(k.b, fr.at(-w * 0.2f, 58, 0), {22, 14, 22}, 12, 6);
        for (int i = 0; i < 3; ++i) {
            const float a = i * 2.094f;
            k.b.box(fr.at(-w * 0.2f + std::cos(a) * 16, 0, std::sin(a) * 16) - Vec3{1.2f, 0, 1.2f},
                    fr.at(-w * 0.2f + std::cos(a) * 14, 50, std::sin(a) * 14) + Vec3{1.2f, 0, 1.2f});
        }
        k.begin("cooler", {0.20f, 0.42f, 0.70f});
        boxf(k.b, fr, {w * 0.1f - 22, 0, -12}, {w * 0.1f + 22, 26, 12});
        k.begin("coolerlid", {0.94f, 0.94f, 0.92f});
        boxf(k.b, fr, {w * 0.1f - 23, 26, -13}, {w * 0.1f + 23, 31, 13});
        k.placed += 2;
        k.cutout("tie", fr, w * 0.38f, 0, -6, 50);
    } else if (h == "july4") {
        k.flagpole(fr, -w * 0.3f, 0, 150);
        k.begin("crate", {0.70f, 0.18f, 0.18f});
        boxf(k.b, fr, {-10, 0, -12}, {30, 26, 12});
        k.begin("crateband", {0.95f, 0.92f, 0.85f});
        boxf(k.b, fr, {-10.4f, 10, -12.4f}, {30.4f, 15, 12.4f});
        ++k.placed;
        k.cutout("star", fr, w * 0.35f, 0, -4, 50);
    } else if (h == "newyear") {
        k.balloons(fr.at(-w * 0.2f, 0, 0), 80, balloon_colors(h));
        k.balloons(fr.at(w * 0.25f, 0, 6), 70, balloon_colors(h));
        k.begin("confetti", {1, 1, 1});
        const Vec3 cols[4] = {rgb(0xd23a3a), rgb(0xf0c64a), rgb(0x3b9ad2), rgb(0x3f9a45)};
        for (int c = 0; c < 4; ++c) {
            k.begin("confetti", cols[c]);
            for (int i = 0; i < 18; ++i) {
                const Vec3 p = fr.at((k.rng.next() - 0.5f) * w, 0.4f, (k.rng.next() - 0.5f) * 60);
                k.b.box(p - Vec3{1.6f, 0, 1.6f}, p + Vec3{1.6f, 0.3f, 1.6f});
            }
        }
    }
}

void dress_fence(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    const int n = std::max(1, int(s.width / 260));
    for (int i = 0; i < n; ++i) {
        const float x = -s.width / 2 + s.width * (i + 0.5f) / n;
        if (h == "halloween" && i % 2) k.pumpkin(fr.at(x, 10, 10), 10, true, s.facing);
        else if (h == "thanksgiving" && i % 2) k.corn(fr.at(x, 0, 8), 90);
        else if (h == "july4" && i % 2) k.flagpole(fr, x, 6, 120);
        else k.cutout(cutout_for(h, i), fr, x, 0, 8, 56);
    }
}

void dress_door(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    const float w = std::max(60.0f, s.width);
    if (h == "christmas") {
        k.begin("wreath", {0.12f, 0.38f, 0.16f});
        ring(k.b, fr, {0, 150, 3}, 20, 5.5f);
        k.begin("bow", {0.80f, 0.08f, 0.12f});
        boxf(k.b, fr, {-8, 125, 6}, {8, 133, 9});
        k.placed++;
    } else if (h == "mothersday" || h == "fathersday" || h == "thanksgiving" || h == "halloween") {
        for (int side = -1; side <= 1; side += 2) {
            const float x = side * (w / 2 + 22);
            if (h == "halloween") k.pumpkin(fr.at(x, 11, 14), 11, true, s.facing);
            else if (h == "thanksgiving") k.corn(fr.at(x, 0, 10), 100);
            else {
                k.begin("planter", {0.62f, 0.40f, 0.26f});
                boxf(k.b, fr, {x - 14, 0, 2}, {x + 14, 24, 26});
                k.begin("bloom", h == "mothersday" ? rgb(0xe8669a) : rgb(0xf0c64a));
                for (int f = 0; f < 4; ++f) sphere(k.b, fr.at(x - 9 + 6.0f * f, 29, 14 + 3.0f * (f % 2)), {4, 3.5f, 4}, 7, 4);
                k.placed++;
            }
        }
    } else if (h == "newyear") {
        k.balloons(fr.at(w / 2 + 24, 0, 18), 110, balloon_colors(h));
    } else {
        k.cutout(cutout_for(h, 0), fr, 0, 130, 3, 40, false);
    }
}

void dress_sign(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    k.cutout(cutout_for(h, 0), fr, s.width * 0.42f, 0, 2, 38, false);
}

void dress_post(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    if (h == "july4") {
        k.begin("bracket", {0.35f, 0.35f, 0.38f});
        boxf(k.b, fr, {-2, 160, 4}, {2, 164, 22});
        const int t = k.texture("flag", flag_image);
        k.begin("flag", {1, 1, 1}, t);
        card(k.b, frame_of(fr.at(0, 0, 0), fr.r), -14, 128, 0, 40, 22);
        k.placed++;
    } else if (h == "christmas") {
        k.begin("wreath", {0.12f, 0.38f, 0.16f});
        ring(k.b, fr, {0, 150, 7}, 15, 4.5f);
        k.begin("bow", {0.80f, 0.08f, 0.12f});
        boxf(k.b, fr, {-6, 131, 9}, {6, 137, 12});
        k.placed++;
    } else if (h == "halloween" || h == "thanksgiving") {
        k.pumpkin(fr.at(10, 9, 8), 9, h == "halloween", s.facing);
    } else if (h == "valentine" || h == "newyear" || h == "easter" || h == "mothersday" || h == "fathersday") {
        auto cols = balloon_colors(h);
        cols.resize(2);
        k.balloons(fr.at(8, 0, 8), 90, cols);
    } else {
        k.cutout(cutout_for(h, 1), fr, 12, 0, 8, 36);
    }
}

void dress_wall(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    const int n = std::max(1, int(s.width / 70));
    for (int i = 0; i < n; ++i) k.cutout(cutout_for(h, i), fr, -s.width / 2 + s.width * (i + 0.5f) / n, -15 + 8.0f * (i % 2), 1.0f, 30, false);
    if (h == "christmas" || h == "halloween" || h == "july4" || h == "stpatrick" || h == "valentine" || h == "newyear")
        k.bulbs(fr.at(-s.width / 2, 34, 1.5f), fr.at(s.width / 2, 34, 1.5f), std::max(6, int(s.width / 12)), bulb_colors(h), 6);
}

void dress_edge(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    // scallops of about 160 units each, so a long edge doesn't hang in one big sag
    const int segs = std::max(1, int(std::lround(s.width / (160 * s.scale))));
    const float seg = s.width / segs;
    for (int i = 0; i < segs; ++i)
        k.bulbs(fr.at(-s.width / 2 + seg * i, 0, 2), fr.at(-s.width / 2 + seg * (i + 1), 0, 2), std::max(4, int(seg / (18 * s.scale))),
                bulb_colors(h), 8 * s.scale, s.scale);
}

void dress_stack(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    if (h == "halloween" || h == "thanksgiving") k.pumpkin(fr.at(0, 12, 0), 13, h == "halloween", s.facing);
    else if (h == "christmas") {
        k.begin("wreath", {0.12f, 0.38f, 0.16f});
        ring(k.b, fr, {0, 22, 0}, 18, 5);
        k.placed++;
    } else if (h == "newyear") k.balloons(fr.at(0, 0, 0), 60, balloon_colors(h));
    else k.cutout(cutout_for(h, 0), fr, 0, 0, 0, 46);
}

void dress_crane(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    if (h == "christmas" || h == "july4" || h == "newyear") {
        const std::string pic = h == "christmas" ? "star" : (h == "july4" ? "star" : "firework");
        k.cutout(pic, fr, 0, 6, 0, 70, false);
        for (int i = -1; i <= 1; ++i)
            k.bulbs(fr.at(0, 0, 0), fr.at(i * 60.0f, -220, 0), 14, bulb_colors(h), 0);
    } else {
        k.begin("hook", {0.30f, 0.30f, 0.32f});
        boxf(k.b, fr, {-0.6f, -60, -0.6f}, {0.6f, 0, 0.6f});
        k.cutout(cutout_for(h, 0), fr, 0, -130, 0, 70, false);
    }
}

void dress_table(Kit& k, const std::string& h, const Spot& s) {
    const Frame fr = frame_of(s.pos, s.facing);
    if (h == "christmas") k.tree(fr.at(0, 0, 0), 40);
    else if (h == "halloween" || h == "thanksgiving") k.pumpkin(fr.at(0, 7, 0), 7, h == "halloween", s.facing);
    else if (h == "mothersday") {
        k.begin("vase", {0.85f, 0.90f, 0.95f});
        k.b.shiny();
        k.b.cylinder(fr.at(0, 0, 0), 4, 14, 8);
        k.begin("bloom", rgb(0xe8669a));
        for (int f = 0; f < 5; ++f) sphere(k.b, fr.at(-6 + 3.0f * f, 18 + 2.0f * (f % 2), 0), {2.6f, 2.6f, 2.6f}, 6, 4);
        k.placed++;
    } else k.cutout(cutout_for(h, 0), fr, 0, 0, 0, 22);
}

}  // namespace

const std::vector<std::string>& holidays() {
    static const std::vector<std::string> h = {"valentine", "groundhog", "stpatrick", "easter", "mothersday", "fathersday",
                                               "july4", "halloween", "thanksgiving", "christmas", "newyear"};
    return h;
}

const std::vector<std::string>& cutout_names() {
    static const std::vector<std::string> n = {"heart", "groundhog", "shamrock", "egg", "bunny", "tulip", "star", "ghost", "bat",
                                               "turkey", "snowman", "potofgold", "candycane", "firework", "flower", "tie"};
    return n;
}

Image cutout_image(const std::string& name) { return paint_cutout(name, 160); }

std::string today() {
    if (const char* e = std::getenv("GH_HOLIDAY")) return std::string(e) == "none" ? std::string() : std::string(e);
    if (talk::holiday_mode() != talk::HolidayMode::full) return "";
    return talk::When::now().holiday();
}

std::array<Vec3, 4> bulb_colors(const std::string& h) {
    if (h == "christmas") return {rgb(0xe8352a), rgb(0x2fbf4a), rgb(0x3b6ef0), rgb(0xf6c43a)};
    if (h == "halloween") return {rgb(0xf08a2a), rgb(0x9b4fd8), rgb(0xf08a2a), rgb(0x7ad84a)};
    if (h == "july4") return {rgb(0xe8352a), rgb(0xf4f1ea), rgb(0x3b6ef0), rgb(0xf4f1ea)};
    if (h == "valentine") return {rgb(0xe8352a), rgb(0xf2a7c2), rgb(0xf4f1ea), rgb(0xf2a7c2)};
    if (h == "stpatrick") return {rgb(0x2fbf4a), rgb(0x8fe08a), rgb(0xf6c43a), rgb(0x2fbf4a)};
    if (h == "easter") return {rgb(0x9ccfe6), rgb(0xf2a7c2), rgb(0xf7e27a), rgb(0xc7a8e8)};
    if (h == "thanksgiving") return {rgb(0xf08a2a), rgb(0xf6c43a), rgb(0xc8462a), rgb(0xf6c43a)};
    if (h == "newyear") return {rgb(0xf6c43a), rgb(0xe6e6ee), rgb(0xf6c43a), rgb(0xe6e6ee)};
    if (h == "mothersday") return {rgb(0xf2a7c2), rgb(0xf4f1ea), rgb(0xe8669a), rgb(0xf4f1ea)};
    if (h == "fathersday") return {rgb(0x6aa4d8), rgb(0xf4f1ea), rgb(0x3b5fa8), rgb(0xf6c43a)};
    if (h == "groundhog") return {rgb(0xf6c43a), rgb(0xf4f1ea), rgb(0xf6c43a), rgb(0xf4f1ea)};
    const Vec3 warm{1.0f, 0.93f, 0.78f};
    return {warm, warm, warm, warm};
}

int add(outdoor::Builder& b, std::vector<Image>& tex, const std::string& place, const std::string& holiday,
        const std::vector<Spot>& spots, uint32_t seed) {
    if (holiday.empty() || std::find(holidays().begin(), holidays().end(), holiday) == holidays().end()) return 0;
    Kit k{b, tex, place + ":holiday:", holiday, Rng{seed * 2654435761u + 17u}, {}, 0};
    for (const auto& s : spots) {
        const size_t first_piece = b.pieces.size();
        const size_t first_vert = first_piece ? b.pieces.back().v.size() : 0;
        switch (s.kind) {
            case SpotKind::ground: dress_ground(k, holiday, s); break;
            case SpotKind::fence: dress_fence(k, holiday, s); break;
            case SpotKind::door: dress_door(k, holiday, s); break;
            case SpotKind::sign: dress_sign(k, holiday, s); break;
            case SpotKind::post: dress_post(k, holiday, s); break;
            case SpotKind::wall_in: dress_wall(k, holiday, s); break;
            case SpotKind::window: k.cutout(cutout_for(holiday, 1), frame_of(s.pos, s.facing), 0, 0, 1, std::min(40.0f, s.width * 0.6f), false); break;
            case SpotKind::roof_edge:
            case SpotKind::canopy_edge: dress_edge(k, holiday, s); break;
            case SpotKind::stack: dress_stack(k, holiday, s); break;
            case SpotKind::crane: dress_crane(k, holiday, s); break;
            case SpotKind::table: dress_table(k, holiday, s); break;
            case SpotKind::banner: break;
            case SpotKind::bunting: {
                const Frame fr = frame_of(s.pos, s.facing);
                k.bunting(fr.at(-s.width / 2, 0, 1), fr.at(s.width / 2, 0, 1), std::min(40.0f, s.width * 0.06f), 9 * s.scale, bulb_colors(holiday), s.facing);
                break;
            }
        }
        // grow the spot's props about its point (never along a light string: edges keep their bulb size)
        if (s.scale != 1 && s.kind != SpotKind::roof_edge && s.kind != SpotKind::canopy_edge && s.kind != SpotKind::bunting) {
            for (size_t i = first_piece ? first_piece - 1 : 0; i < b.pieces.size(); ++i)
                for (size_t j = (first_piece && i == first_piece - 1) ? first_vert : 0; j < b.pieces[i].v.size(); ++j) {
                    float* p = b.pieces[i].v[j].pos;
                    p[0] = s.pos.x + (p[0] - s.pos.x) * s.scale;
                    p[1] = s.pos.y + (p[1] - s.pos.y) * s.scale;
                    p[2] = s.pos.z + (p[2] - s.pos.z) * s.scale;
                }
        }
    }
    // the signboard words go up once, on the first sign spot (or the first ground spot without one)
    const Spot* words = nullptr;
    for (const auto& s : spots)
        if (s.kind == SpotKind::banner) { words = &s; break; }
    if (!words)
        for (const auto& s : spots)
            if (s.kind == SpotKind::sign) { words = &s; break; }
    if (words) {
        const Frame fr = frame_of(words->pos, words->facing);
        const float h = words->kind == SpotKind::banner ? std::min(60.0f, words->width * 0.2f) : 30.0f;
        const float top = words->kind == SpotKind::banner ? 0.0f : -10.0f;
        k.board(board_words().at(holiday), fr, 0, top - h, 3, h, board_paint(holiday), board_letters(holiday));
    }
    return k.placed;
}

}  // namespace gh::holidaydeco

// ---------------------------------------------------------------------------------------------------------
// The wall calendar (B1): a shop calendar page for the PC's month

namespace gh::holidaydeco {
namespace {

int days_in(int y, int m) {
    static const int d[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
    return m == 2 && leap ? 29 : d[(m - 1 + 12) % 12];
}
int weekday0(int y, int m, int d) {  // 0 = Sunday (Sakamoto)
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}
int nth_weekday(int y, int m, int wd, int n) {  // the n-th weekday wd (0 = Sunday) of the month
    const int first = weekday0(y, m, 1);
    return 1 + (wd - first + 7) % 7 + (n - 1) * 7;
}
void easter(int y, int& m, int& d) {  // anonymous Gregorian computus
    const int a = y % 19, b = y / 100, c = y % 100, dd = b / 4, e = b % 4, f = (b + 8) / 25, g = (b - f + 1) / 3;
    const int h = (19 * a + b - dd - g + 15) % 30, i = c / 4, k = c % 4, l = (32 + 2 * e + 2 * i - h - k) % 7;
    const int mm = (a + 11 * h + 22 * l) / 451;
    m = (h + l - 7 * mm + 114) / 31;
    d = (h + l - 7 * mm + 114) % 31 + 1;
}

}  // namespace

std::string holiday_on(int y, int m, int d) {
    int em = 0, ed = 0;
    easter(y, em, ed);
    if (m == 1 && d == 1) return "newyear";
    if (m == 2 && d == 2) return "groundhog";
    if (m == 2 && d == 14) return "valentine";
    if (m == 3 && d == 17) return "stpatrick";
    if (m == em && d == ed) return "easter";
    if (m == 5 && d == nth_weekday(y, 5, 0, 2)) return "mothersday";
    if (m == 6 && d == nth_weekday(y, 6, 0, 3)) return "fathersday";
    if (m == 7 && d == 4) return "july4";
    if (m == 10 && d == 31) return "halloween";
    if (m == 11 && d == nth_weekday(y, 11, 4, 4)) return "thanksgiving";
    if (m == 12 && d == 25) return "christmas";
    return "";
}

Image calendar_image(int year, int month, int day, bool holidays_on) {
    static const char* names[12] = {"JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE", "JULY", "AUGUST", "SEPTEMBER",
                                    "OCTOBER", "NOVEMBER", "DECEMBER"};
    month = std::clamp(month, 1, 12);
    const int W = 256, H = 336;
    Image im = outdoor::blank(W, H, 255);
    const Vec3 paper{0.95f, 0.93f, 0.87f}, ink{0.18f, 0.17f, 0.16f}, red{0.72f, 0.14f, 0.11f};
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x) outdoor::put(im, x, y, paper.x, paper.y, paper.z, 1);
    // the top half: a picture, as on a parts-supplier calendar: a wrench and a spark plug on a red ground (or this
    // month's holiday cutout when holidays are on)
    for (int y = 6; y < 150; ++y)
        for (int x = 6; x < W - 6; ++x) {
            const float k = 0.85f + 0.15f * float(y) / 150.0f;
            outdoor::put(im, x, y, red.x * k, red.y * k, red.z * k, 1);
        }
    std::string pic;
    if (holidays_on)
        for (int d = 1; d <= days_in(year, month) && pic.empty(); ++d) {
            const std::string h = holiday_on(year, month, d);
            if (!h.empty()) pic = cutout_for(h, 0);
        }
    if (pic.empty()) pic = "star";
    const Image cut = paint_cutout(pic, 120);
    const int ox = (W - cut.width) / 2, oy = 6 + (144 - cut.height) / 2;
    for (int y = 0; y < cut.height; ++y)
        for (int x = 0; x < cut.width; ++x) {
            const uint8_t* p = &cut.rgba[(size_t(y) * size_t(cut.width) + size_t(x)) * 4];
            const float a = p[3] / 255.0f;
            if (a <= 0.02f) continue;
            uint8_t* q = &im.rgba[(size_t(oy + y) * size_t(W) + size_t(ox + x)) * 4];
            for (int c = 0; c < 3; ++c) q[c] = uint8_t(q[c] * (1 - a) + p[c] * a);
        }
    // the month and year, then the days in a grid of seven columns
    const std::string title = std::string(names[month - 1]) + " " + std::to_string(year);
    outdoor::paint_text_soft(im, title, (W - outdoor::text_width(title, 2)) / 2, 158, 2, ink.x, ink.y, ink.z);
    const char* wd = "SMTWTFS";
    const int gx = 12, gy = 178, cw = (W - 24) / 7, ch = 24;
    for (int c = 0; c < 7; ++c) {
        const Vec3 col = c == 0 ? red : ink;
        outdoor::paint_text(im, std::string(1, wd[c]), gx + c * cw + cw / 2 - 2, gy, 1, col.x, col.y, col.z);
    }
    const int first = weekday0(year, month, 1), n = days_in(year, month);
    for (int d = 1; d <= n; ++d) {
        const int cell = first + d - 1, cx = gx + (cell % 7) * cw, cy = gy + 12 + (cell / 7) * ch;
        const std::string h = holidays_on ? holiday_on(year, month, d) : std::string();
        if (!h.empty()) {  // a holiday: the cell in its first light color
            const Vec3 t = bulb_colors(h)[0];
            for (int y = cy + 1; y < cy + ch - 1; ++y)
                for (int x = cx + 1; x < cx + cw - 1; ++x)
                    outdoor::put(im, x, y, paper.x * 0.45f + t.x * 0.55f, paper.y * 0.45f + t.y * 0.55f, paper.z * 0.45f + t.z * 0.55f, 1);
        }
        const std::string s = std::to_string(d);
        const Vec3 col = cell % 7 == 0 ? red : ink;
        outdoor::paint_text(im, s, cx + (cw - outdoor::text_width(s, 2)) / 2, cy + 5, 2, col.x, col.y, col.z, uint32_t(d));
        if (d == day) {  // today, ringed in red marker
            const float rx = cw * 0.5f, ry = ch * 0.5f, mx = cx + rx, my = cy + ry;
            for (int a = 0; a < 720; ++a) {
                const float t = a / 720.0f * 6.2831853f;
                for (int w = 0; w < 3; ++w) {
                    const int x = int(mx + std::cos(t) * (rx - 1 - w * 0.6f)), y = int(my + std::sin(t) * (ry - 1 - w * 0.6f));
                    outdoor::put(im, x, y, red.x, red.y, red.z, 1);
                }
            }
        }
    }
    for (int x = 0; x < W; ++x)  // a thin gray edge so it reads against a light wall
        for (int y : {0, 1, H - 2, H - 1}) outdoor::put(im, x, y, 0.55f, 0.53f, 0.50f, 1);
    for (int y = 0; y < H; ++y)
        for (int x : {0, 1, W - 2, W - 1}) outdoor::put(im, x, y, 0.55f, 0.53f, 0.50f, 1);
    return im;
}

}  // namespace gh::holidaydeco
