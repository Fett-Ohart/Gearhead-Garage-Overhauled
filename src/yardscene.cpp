#include "yardscene.h"

#include "holidaydeco.h"

#include <cmath>
#include <random>
#include <string>

#include "outdoor_build.h"
#include "yardstock.h"

namespace gh {
namespace {

using outdoor::Builder;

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

Image chainlink() {
    const int n = 64;
    Image im = outdoor::blank(n, n, 0);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const int a = ((i + j) % 32 + 32) % 32, b = ((i - j) % 32 + 32) % 32;
            if (a < 3 || b < 3) outdoor::put(im, i, j, 0.55f, 0.55f, 0.56f, 1);
        }
    return im;
}

Image sign(const std::string& top, const std::string& bottom) {
    Image im = tile_noise(256, 0.86f, 0.70f, 0.18f, 0.25f, 3);  // old yellow board
    for (int j = 0; j < 128; ++j)
        for (int i = 0; i < 256; ++i)
            if (i < 6 || i > 249 || j < 4 || j > 123) outdoor::put(im, i, j, 0.15f, 0.12f, 0.1f, 1);
    outdoor::paint_text(im, top, (256 - outdoor::text_width(top, 5)) / 2, 22, 5, 0.12f, 0.1f, 0.08f, 2);
    outdoor::paint_text(im, bottom, (256 - outdoor::text_width(bottom, 3)) / 2, 82, 3, 0.55f, 0.12f, 0.08f, 4);
    return im;
}

}  // namespace

float yard_lane_x(int row) { return -float(row) * kYardRowGap - kYardRowGap * 0.5f; }

Mat4 yard_slot_place(int slot, Vec3 c, float rest, float* turn) {
    const int row = std::clamp(slot / yardstock::kPerRow, 0, yardstock::kRows - 1), k = slot % yardstock::kPerRow;
    // a little crooked, the same every visit; cars face along x, across the row
    const float crook = (float((slot * 7919) % 100) / 100.0f - 0.5f) * 0.14f;
    const float t = crook + (row % 2 ? 3.14159265f : 0.0f);
    if (turn) *turn = t;
    const Vec3 at{-float(row) * kYardRowGap, kYardGround, kYardRowZ0 + float(k) * kYardCarGap};
    return translate(at) * rotate({0, 1, 0}, t) * translate({-c.x, -rest, -c.z});
}

Model make_yard_dressing(const Image* dirt, const std::vector<std::array<float, 3>>& paints, const std::string& holiday) {
    Builder b;
    std::vector<Image> tex;
    tex.push_back(dirt ? *dirt : tile_noise(256, 0.45f, 0.36f, 0.25f, 0.4f, 1));  // 0
    tex.push_back(chainlink());                                                    // 1
    tex.push_back(tile_noise(128, 0.50f, 0.30f, 0.18f, 0.6f, 5));                  // 2 rust
    tex.push_back(sign("U-PULL-IT", "USED PARTS"));                                 // 3
    tex.push_back(tile_noise(128, 0.62f, 0.63f, 0.62f, 0.25f, 8));                 // 4 tin
    const float g = kYardGround;
    b.begin("yard:dirt", 1, 1, 1, 0);
    {
        const float R = 12000, t = 260;
        b.quad({-R, g, R}, {R, g, R}, {R, g, -R}, {-R, g, -R}, -R / t, R / t, R / t, -R / t);
    }
    const float x0 = -3100, x1 = 1200, z0 = -2700, z1 = 2600, h = 220;
    b.begin("yard:fence", 1, 1, 1, 1);
    {
        const float t = 60;
        auto run = [&](Vec3 a, Vec3 c) {
            const float L = length(c - a);
            b.quad(a, c, c + Vec3{0, h, 0}, a + Vec3{0, h, 0}, 0, h / t, L / t, 0);
            b.quad(c, a, a + Vec3{0, h, 0}, c + Vec3{0, h, 0}, L / t, h / t, 0, 0);
        };
        run({x0, g, z0}, {x1, g, z0});
        run({x0, g, z0}, {x0, g, z1});
        run({x0, g, z1}, {x1, g, z1});
    }
    b.begin("yard:posts", 0.5f, 0.5f, 0.52f);
    for (float z = z0; z <= z1; z += 400) b.cylinder({x0, g, z}, 5, 230, 8);
    for (float x = x0; x <= x1; x += 400) { b.cylinder({x, g, z0}, 5, 230, 8); b.cylinder({x, g, z1}, 5, 230, 8); }
    // crushed cars, stacked three high in two piles
    std::mt19937 cr(4);
    for (int pile = 0; pile < 2; ++pile)
        for (int lvl = 0; lvl < 3; ++lvl)
            for (int k = 0; k < 4 - lvl; ++k) {
                std::array<float, 3> col{0.5f, 0.3f, 0.2f};
                if (!paints.empty()) col = paints[size_t(cr() % paints.size())];
                b.begin("yard:cube", col[0] * 0.8f + 0.1f, col[1] * 0.8f + 0.08f, col[2] * 0.8f + 0.05f, 2);
                const float x = -2800 + float(pile) * 520 + float(k) * 125 + float(lvl) * 60, z = -2350 + float(cr() % 30);
                const float y = g + float(lvl) * 88;
                b.box({x, y, z}, {x + 118, y + 86, z + 150});
            }
    // the office shack by the gate, its sign on the roof
    b.begin("yard:shack", 1, 1, 1, 4);
    b.box({700, g, 1500}, {1050, g + 260, 1900});
    b.begin("yard:shackroof", 0.42f, 0.30f, 0.22f, 2);
    b.box({680, g + 260, 1480}, {1070, g + 272, 1920});
    b.begin("yard:door", 0.30f, 0.22f, 0.16f);
    b.box({690, g, 1640}, {701, g + 200, 1740});
    b.begin("yard:window", 0.25f, 0.32f, 0.38f);
    b.shiny();
    b.box({690, g + 120, 1540}, {701, g + 200, 1620});
    b.begin("yard:sign", 1, 1, 1, 3);
    b.quad({690, g + 290, 1950}, {690, g + 290, 1450}, {690, g + 540, 1450}, {690, g + 540, 1950}, 0, 1, 1, 0.5f);
    b.begin("yard:signpost", 0.25f, 0.2f, 0.15f);
    b.box({694, g + 260, 1500}, {706, g + 300, 1512});
    b.box({694, g + 260, 1890}, {706, g + 300, 1902});
    // the crane with a magnet, at the back
    b.begin("yard:crane", 0.86f, 0.62f, 0.10f, 2);
    b.box({-2300, g, 1700}, {-2160, g + 120, 2050});
    b.box({-2290, g + 120, 1760}, {-2170, g + 260, 1990});
    for (int i = 0; i < 10; ++i) {
        const float t0 = float(i) / 10, t1 = float(i + 1) / 10;
        const Vec3 a{-2230 + 900 * t0, g + 260 + 700 * t0, 1870 - 300 * t0}, c{-2230 + 900 * t1, g + 260 + 700 * t1, 1870 - 300 * t1};
        b.box({std::min(a.x, c.x) - 14, std::min(a.y, c.y) - 14, std::min(a.z, c.z) - 14},
              {std::max(a.x, c.x) + 14, std::max(a.y, c.y) + 14, std::max(a.z, c.z) + 14});
    }
    b.begin("yard:cable", 0.1f, 0.1f, 0.1f);
    b.box({-1332, g + 380, 1568}, {-1328, g + 960, 1572});
    b.begin("yard:magnet", 0.18f, 0.18f, 0.19f);
    b.shiny();
    b.cylinder({-1330, g + 340, 1570}, 70, 40, 18);
    // the crusher beside the stacks
    b.begin("yard:crusher", 0.80f, 0.20f, 0.12f, 2);
    b.box({-1700, g, -2450}, {-1150, g + 140, -2150});
    b.box({-1700, g + 140, -2450}, {-1640, g + 330, -2150});
    b.box({-1210, g + 140, -2450}, {-1150, g + 330, -2150});
    b.begin("yard:crusherlid", 0.32f, 0.32f, 0.33f, 4);
    b.box({-1640, g + 250, -2440}, {-1210, g + 300, -2160});
    // Holiday dressing (holidaydeco)
    if (!holiday.empty()) {
        using holidaydeco::Spot;
        using holidaydeco::SpotKind;
        const Vec3 west{-1, 0, 0}, east{1, 0, 0}, south{0, 0, 1}, north{0, 0, -1};
        const std::vector<Spot> spots = {
            {SpotKind::door, {690, g, 1690}, west, 100, 1.4f},
            {SpotKind::window, {689, g + 120, 1580}, west, 80, 1.4f},
            {SpotKind::sign, {690, g + 540, 1700}, west, 500},
            {SpotKind::roof_edge, {679, g + 272, 1700}, west, 440, 1.4f},
            {SpotKind::stack, {-2620, g + 262, -2275}, south, 120, 1.4f},
            {SpotKind::stack, {-2100, g + 262, -2275}, south, 120, 1.4f},
            {SpotKind::crane, {-1330, g + 960, 1570}, east, 120, 1.4f},
            {SpotKind::fence, {x0 + 3, g, 0}, east, 3000, 1.4f},
            {SpotKind::fence, {-950, g, z1 - 3}, north, 3000, 1.4f},
            {SpotKind::ground, {480, g, 1300}, west, 300, 1.4f},
            {SpotKind::ground, {-600, g, -2300}, south, 300, 1.4f},
        };
        holidaydeco::add(b, tex, "yard", holiday, spots, 41);
    }
    Model m = b.finish("yard");
    m.textures = std::move(tex);
    return m;
}

}  // namespace gh
