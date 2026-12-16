#include "showroom.h"

#include <algorithm>
#include <cmath>
#include <random>
#include <string>

#include "haul.h"
#include "hitch.h"
#include "mechanic.h"
#include "outdoor_build.h"

namespace gh::showroom {

namespace {
using outdoor::Builder;
constexpr float kPi = 3.14159265f;
// The room: back wall at z = kBack, open toward +z where the camera stands; side walls at x = +-kSide.
constexpr float kBack = -1000, kFront = 700, kSide = 1250, kHigh = 620;

OwnedCar* find(Mechanic& m, int num) {
    for (auto& c : m.cars)
        if (c.career_num == num) return &c;
    return nullptr;
}

Image tile_noise(int n, float r, float g, float b, float amt, uint32_t seed) {
    Image im = outdoor::blank(n, n);
    outdoor::Noise a(16, seed), c(64, seed + 9);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float u = (i + 0.5f) / n, v = (j + 0.5f) / n;
            const float k = 1 - amt + amt * (0.6f * a.at(u, v) + 0.4f * c.at(u, v));
            outdoor::put(im, i, j, r * k, g * k, b * k, 1);
        }
    return im;
}

// Black and white checker tiles, a little worn (the classic dealer floor): 2 x 2 tiles per texture repeat.
Image checker() {
    Image im = outdoor::blank(128, 128);
    outdoor::Noise a(16, 3);
    for (int j = 0; j < 128; ++j)
        for (int i = 0; i < 128; ++i) {
            const bool dark = ((i / 64) + (j / 64)) % 2 == 1;
            const float k = 0.94f + 0.06f * a.at((i + 0.5f) / 128, (j + 0.5f) / 128);
            const bool grout = i % 64 < 1 || j % 64 < 1;
            const float v = grout ? 0.40f : dark ? 0.16f * k : 0.86f * k;
            outdoor::put(im, i, j, dark ? v : v * 1.0f, dark ? v : v * 0.97f, dark ? v * 1.04f : v * 0.88f, 1);
        }
    return im;
}

// The sign over the back wall: red letters on cream, a dark rim.
Image sign() {
    Image im = tile_noise(256, 0.93f, 0.89f, 0.76f, 0.12f, 61);
    Image out = outdoor::blank(256, 64);
    for (int j = 0; j < 64; ++j)
        for (int i = 0; i < 256; ++i) {
            const uint8_t* p = &im.rgba[(size_t(j) * 256 + size_t(i)) * 4];
            const bool rim = i < 4 || i > 251 || j < 4 || j > 59;
            outdoor::put(out, i, j, rim ? 0.15f : p[0] / 255.0f, rim ? 0.12f : p[1] / 255.0f, rim ? 0.10f : p[2] / 255.0f, 1);
        }
    const std::string t = "SHOWROOM";
    outdoor::paint_text_soft(out, t, (256 - outdoor::text_width(t, 5)) / 2, (64 - 35) / 2, 5, 0.72f, 0.10f, 0.08f, 1);
    return out;
}

// The card on each stand: a white sheet with a title bar and lines (read as a spec sheet from across the room).
Image card() {
    Image im = outdoor::blank(64, 80);
    for (int j = 0; j < 80; ++j)
        for (int i = 0; i < 64; ++i) {
            float v = 0.96f;
            if (j >= 6 && j < 16 && i >= 6 && i < 58) v = 0.25f;                       // title bar
            else if (j >= 22 && j < 74 && (j - 22) % 7 < 2 && i >= 8 && i < 56 - (j % 3) * 6) v = 0.55f;  // lines
            outdoor::put(im, i, j, j >= 6 && j < 16 && i >= 6 && i < 58 ? 0.7f : v, v, v * 0.98f, 1);
        }
    return im;
}

void flat(Builder& b, float x0, float z0, float x1, float z1, float y, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) {
    b.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0}, u0, v0, u1, v1);
}

Camera cam_from(Vec3 eye, Vec3 target, float fov) {
    Camera c;
    const Vec3 d = eye - target;
    c.target = target;
    c.distance = length(d);
    c.pitch = std::asin(std::clamp(d.y / c.distance, -1.0f, 1.0f));
    c.yaw = std::atan2(d.z, d.x);
    c.fov_y = fov;
    c.min_distance = 60;
    c.max_distance = 20000;
    return c;
}
}  // namespace

bool can_show(const OwnedCar& c) {
    return !c.job_car && !is_yard_car_id(c.car_id) && c.towed_by <= 0;
}

void tidy(Mechanic& m) {
    if (m.show_cars.size() > size_t(kPlatforms)) m.show_cars.resize(kPlatforms);
    for (int& num : m.show_cars) {
        if (num <= 0) continue;
        const OwnedCar* c = find(m, num);
        if (!c || !can_show(*c) || c->in_workshop || c->parked_bay >= 0 || haul::on_road(m, num)) num = 0;
    }
    while (!m.show_cars.empty() && m.show_cars.back() <= 0) m.show_cars.pop_back();
}

std::vector<std::pair<int, OwnedCar*>> on_show(Mechanic& m) {
    tidy(m);
    std::vector<std::pair<int, OwnedCar*>> out;
    for (size_t k = 0; k < m.show_cars.size(); ++k)
        if (m.show_cars[k] > 0)
            if (OwnedCar* c = find(m, m.show_cars[k])) out.push_back({int(k), c});
    return out;
}

bool is_on_show(const Mechanic& m, int career_num) {
    return career_num > 0 && std::find(m.show_cars.begin(), m.show_cars.end(), career_num) != m.show_cars.end();
}

int free_platform(const Mechanic& m) {
    for (int k = 0; k < kPlatforms; ++k)
        if (size_t(k) >= m.show_cars.size() || m.show_cars[size_t(k)] <= 0) return k;
    return -1;
}

bool put_on(Mechanic& m, OwnedCar& c) {
    tidy(m);
    if (!can_show(c) || c.in_workshop || c.parked_bay >= 0 || c.career_num <= 0 || is_on_show(m, c.career_num)) return false;
    for (const auto& t : m.cars)  // something hitched behind it stays with it in the lot
        if (t.towed_by == c.career_num) return false;
    const int k = free_platform(m);
    if (k < 0) return false;
    if (m.show_cars.size() <= size_t(k)) m.show_cars.resize(size_t(k) + 1, 0);
    m.show_cars[size_t(k)] = c.career_num;
    return true;
}

void take_off(Mechanic& m, int career_num) {
    for (int& num : m.show_cars)
        if (num == career_num) num = 0;
    tidy(m);
}

Vec3 platform_at(int k) {
    // three across the back, two in front between them
    static const Vec3 at[kPlatforms] = {{-780, 0, -520}, {0, 0, -560}, {780, 0, -520}, {-400, 0, 80}, {400, 0, 80}};
    return at[std::clamp(k, 0, kPlatforms - 1)];
}

float turn_at(int k, float secs) {
    return 0.6f + float(k) * 1.3f + 2 * kPi * std::fmod(secs / kTurnSecs, 1.0f);
}

Mat4 platform_place(int k, Vec3 mn, Vec3 mx, float rest, float angle) {
    const Vec3 c = platform_at(k);
    const float cx = (mn.x + mx.x) * 0.5f, cz = (mn.z + mx.z) * 0.5f;
    return translate({c.x, kTop, c.z}) * rotate({0, 1, 0}, angle) * translate({-cx, -rest, -cz});
}

Model make_dressing(const std::vector<bool>& filled) {
    Builder b;
    std::vector<Image> tex;
    tex.push_back(checker());                                          // 0
    tex.push_back(tile_noise(128, 0.90f, 0.86f, 0.74f, 0.10f, 11));   // 1 cream wall
    tex.push_back(sign());                                             // 2
    tex.push_back(card());                                             // 3
    tex.push_back(tile_noise(128, 0.42f, 0.52f, 0.30f, 0.35f, 1));    // 4 grass outside
    tex.push_back(tile_noise(128, 0.68f, 0.68f, 0.66f, 0.20f, 7));    // 5 concrete outside

    b.begin("showroom:grass", 1, 1, 1, 4);
    { const float R = 30000, t = 300; b.quad({-R, -14, R}, {R, -14, R}, {R, -14, -R}, {-R, -14, -R}, -R / t, R / t, R / t, -R / t); }
    b.begin("showroom:apron", 1, 1, 1, 5);
    flat(b, -kSide - 400, kBack - 400, kSide + 400, kFront + 1600, -6, 0, 0, 12, 12);
    // the floor (raised a step) and its checker tiles: 128 units a tile
    b.begin("showroom:floor", 1, 1, 1, 0);
    b.shiny();
    flat(b, -kSide, kBack, kSide, kFront, 0, -kSide / 256, kBack / 256, kSide / 256, kFront / 256);
    b.begin("showroom:step", 0.55f, 0.55f, 0.54f);
    b.box({-kSide - 10, -12, kFront}, {kSide + 10, -1, kFront + 30});

    // back wall, cream, with a maroon band and baseboard; the sign above the middle
    b.begin("showroom:wall", 1, 1, 1, 1);
    b.quad({-kSide, 0, kBack}, {kSide, 0, kBack}, {kSide, kHigh, kBack}, {-kSide, kHigh, kBack}, 0, 4, 8, 0);
    b.begin("showroom:band", 0.45f, 0.10f, 0.10f);
    b.box({-kSide, 300, kBack}, {kSide, 330, kBack + 3});
    b.begin("showroom:base", 0.18f, 0.16f, 0.15f);
    b.box({-kSide, 0, kBack}, {kSide, 22, kBack + 4});
    b.begin("showroom:sign", 1, 1, 1, 2);
    b.quad({-420, 360, kBack + 6}, {420, 360, kBack + 6}, {420, 570, kBack + 6}, {-420, 570, kBack + 6}, 0, 1, 1, 0);
    b.begin("showroom:signrim", 0.75f, 0.75f, 0.78f);
    b.shiny();
    b.box({-434, 346, kBack + 1}, {434, 584, kBack + 5});

    // side walls: tall windows (dark glass) between chrome mullions over a cream sill
    for (int s : {-1, 1}) {
        const float x = float(s) * kSide;
        b.begin("showroom:sill", 1, 1, 1, 1);
        b.box({std::min(x, x - float(s) * 10), 0, kBack}, {std::max(x, x - float(s) * 10), 110, kFront});
        b.begin("showroom:glass", 0.30f, 0.40f, 0.48f);
        b.shiny();
        b.box({x - 3, 110, kBack}, {x + 3, kHigh, kFront});
        b.begin("showroom:mullions", 0.78f, 0.79f, 0.82f);
        b.shiny();
        for (float z = kBack; z <= kFront + 1; z += 340) b.box({x - 8, 110, z - 8}, {x + 8, kHigh, z + 8});
        b.box({x - 8, 360, kBack}, {x + 8, 372, kFront});
    }
    // the ceiling: beams and long glowing light panels
    b.begin("showroom:ceiling", 0.86f, 0.85f, 0.82f);
    b.quad({-kSide, kHigh, kFront}, {-kSide, kHigh, kBack}, {kSide, kHigh, kBack}, {kSide, kHigh, kFront});
    b.begin("showroom:beams", 0.30f, 0.30f, 0.32f);
    for (float z = kBack + 300; z < kFront; z += 400) b.box({-kSide, kHigh - 30, z - 12}, {kSide, kHigh, z + 12});
    b.box({-kSide, kHigh - 40, kFront - 20}, {kSide, kHigh, kFront});
    b.begin("showroom:lights", 1.0f, 0.97f, 0.88f);
    b.glow();
    for (float z = kBack + 150; z < kFront - 50; z += 400)
        for (float x : {-800.0f, 0.0f, 800.0f}) b.box({x - 160, kHigh - 34, z - 22}, {x + 160, kHigh - 30, z + 22});

    // the platforms: a dark base, a brushed top and a chrome rim, each with its own little step light
    for (int k = 0; k < kPlatforms; ++k) {
        const Vec3 c = platform_at(k);
        b.begin("showroom:platform", 0.20f, 0.20f, 0.22f);
        b.cylinder(c, kRadius + 6, kTop - 4, 40);
        b.begin("showroom:platformtop", 0.62f, 0.63f, 0.66f);
        b.shiny();
        b.cylinder(c + Vec3{0, kTop - 4, 0}, kRadius, 4, 40);
        b.begin("showroom:platformrim", 0.85f, 0.86f, 0.90f);
        b.shiny();
        b.cylinder(c + Vec3{0, kTop - 6, 0}, kRadius + 10, 7, 40, kRadius - 2);
        b.begin("showroom:steplight", 1.0f, 0.85f, 0.45f);
        b.glow();
        for (int i = 0; i < 8; ++i) {
            const float a = 2 * kPi * float(i) / 8 + 0.2f;
            const Vec3 p = c + Vec3{std::cos(a) * (kRadius + 6), 3, std::sin(a) * (kRadius + 6)};
            b.box(p - Vec3{4, 0, 4}, p + Vec3{4, 4, 4});
        }
        // the stand with its card, front right of a filled platform
        if (size_t(k) < filled.size() && filled[size_t(k)]) {
            const Vec3 s = c + Vec3{kRadius * 0.85f, 0, kRadius * 0.85f};
            b.begin("showroom:stand", 0.22f, 0.20f, 0.18f);
            b.box(s + Vec3{-4, 0, -4}, s + Vec3{4, 88, 4});
            b.box(s + Vec3{-20, 0, -20}, s + Vec3{20, 3, 20});
            b.begin("showroom:card", 1, 1, 1, 3);
            const Vec3 d = normalize(Vec3{1, 0, 1}) * 1.0f;  // faces the camera side (+x +z), tipped back a little
            const Vec3 side{d.z, 0, -d.x};
            const Vec3 lo = s + Vec3{0, 84, 0} + d * 6, hi = s + Vec3{0, 132, 0} + d * 2;
            b.quad(lo - side * 19, lo + side * 19, hi + side * 19, hi - side * 19, 1, 1, 0, 0);
        }
    }
    // rope posts in front of the two front platforms (chrome posts, red rope)
    for (int k : {3, 4}) {
        const Vec3 c = platform_at(k);
        const float z = c.z + kRadius + 90;
        b.begin("showroom:posts", 0.85f, 0.86f, 0.90f);
        b.shiny();
        for (float x : {c.x - 200, c.x, c.x + 200}) {
            b.cylinder({x, 0, z}, 16, 4, 12);
            b.cylinder({x, 0, z}, 4, 66, 8);
            b.cylinder({x, 66, z}, 7, 6, 10);
        }
        b.begin("showroom:rope", 0.62f, 0.08f, 0.10f);
        for (float x : {c.x - 200, c.x}) {
            for (int i = 0; i < 8; ++i) {  // a sagging rope from post to post
                const float t0 = float(i) / 8, t1 = float(i + 1) / 8;
                const float y0 = 62 - 18 * std::sin(kPi * t0), y1 = 62 - 18 * std::sin(kPi * t1);
                b.box({x + 200 * t0, y1 - 2.5f, z - 2.5f}, {x + 200 * t1, y0 + 2.5f, z + 2.5f});
            }
        }
    }
    // potted plants in the corners and a small desk with a chair by the back wall
    std::mt19937 rng(17);
    for (const Vec3 p : {Vec3{-kSide + 90, 0, kBack + 90}, Vec3{kSide - 90, 0, kBack + 90}, Vec3{-kSide + 90, 0, kFront - 120}, Vec3{kSide - 90, 0, kFront - 120}}) {
        b.begin("showroom:pot", 0.55f, 0.30f, 0.18f);
        b.cylinder(p, 34, 56, 14);
        b.begin("showroom:leaves", 0.18f, 0.42f, 0.20f);
        for (int i = 0; i < 7; ++i) {
            const float a = float(rng() % 628) / 100, r = 10 + float(rng() % 18), h = 70 + float(rng() % 70);
            const Vec3 q = p + Vec3{std::cos(a) * r, 0, std::sin(a) * r};
            b.box(q + Vec3{-12, 50, -12}, q + Vec3{12, h, 12});
        }
    }
    b.begin("showroom:desk", 0.42f, 0.26f, 0.14f);
    b.box({-1050, 0, kBack + 200}, {-830, 76, kBack + 300});
    b.begin("showroom:desktop", 0.85f, 0.83f, 0.78f);
    b.box({-1056, 76, kBack + 196}, {-824, 80, kBack + 304});
    b.begin("showroom:chair", 0.15f, 0.15f, 0.17f);
    b.box({-970, 0, kBack + 330}, {-910, 46, kBack + 390});
    b.box({-970, 46, kBack + 382}, {-910, 110, kBack + 392});
    Model m = b.finish("showroom");
    m.textures = std::move(tex);
    return m;
}

Camera overview() {
    // from just inside the open front, above head height, the whole room in view
    return cam_from({0, 400, kFront + 260}, {0, 20, -360}, 50.0f * kPi / 180.0f);
}

Camera platform_view(int k, float len) {
    const Vec3 c = platform_at(k);
    const float d = std::max(650.0f, len * 1.6f);
    return cam_from({c.x + d * 0.45f, 230, c.z + d * 0.9f}, {c.x, 85, c.z}, 40.0f * kPi / 180.0f);
}

}  // namespace gh::showroom
