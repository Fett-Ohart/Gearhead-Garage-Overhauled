#include "storeshed.h"

#include <algorithm>
#include <cmath>

#include "outdoor_build.h"

namespace gh {

namespace {
using namespace outdoor;

// The lot's numbers (outdoor.cpp): ground y, the garage's fence-side wall x and its back z
constexpr float kGround = -12, kWallX = -868, kGarageZ1 = 3830;
constexpr float kDepth = 230;    // out from the garage wall
constexpr float kHighH = 300, kLowH = 225;  // the roof runs down from the garage wall
constexpr float kLength[6] = {0, 170, 250, 340, 440, 540};  // along the garage wall, per level

Image tin_image() {  // corrugated galvanized sheet, a little weathered: ribs run up (u across)
    const int n = 128;
    Image im = blank(n, n);
    Noise fine(32, 7), blot(6, 11);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float rib = 0.5f + 0.5f * std::cos(float(i % 16) / 16.0f * 6.2831853f);
            float k = 0.78f + 0.16f * rib + 0.04f * fine.at((i + 0.5f) / n, (j + 0.5f) / n);
            const float rust = std::clamp(blot.at(i / float(n), j / float(n)) * 1.6f - 0.95f, 0.0f, 0.4f);
            put(im, i, j, (0.66f + 0.20f * rust) * k, (0.69f - 0.05f * rust) * k, (0.70f - 0.20f * rust) * k);
        }
    return im;
}
}  // namespace

void storeroom_shed_box(int level, float& x0, float& z0, float& x1, float& z1) {
    const float len = kLength[std::clamp(level, 0, 5)];
    x0 = kWallX - kDepth;
    x1 = kWallX;
    z1 = kGarageZ1 - 25;
    z0 = z1 - len;
}

Model make_storeroom_shed(int level, bool lit) {
    Model m;
    if (level <= 0) { m.name = "storeshed"; return m; }
    level = std::min(level, 5);
    float x0, z0, x1, z1;
    storeroom_shed_box(level, x0, z0, x1, z1);
    const float g = kGround, gb = g - 70, hi = g + kHighH, lo = g + kLowH;
    const float tile = 120;
    Builder b;
    std::vector<Image> tex;
    tex.push_back(tin_image());  // 0
    auto roof_y = [&](float x) { return lo + (hi - lo) * (x - x0) / (x1 - x0); };

    // walls: the outer side (faces -x), the front (faces -z, toward the lot) and the back
    b.begin("shed:walls", 0.92f, 0.94f, 0.95f, 0);
    b.quad({x0, gb, z0}, {x0, gb, z1}, {x0, lo, z1}, {x0, lo, z0}, z0 / tile, (lo - gb) / tile, z1 / tile, 0);
    auto end_wall = [&](float z, bool front) {  // a lean-to's end: a quad under the slope, cut by a door at the front
        auto quad_x = [&](float xa, float xb, float ya, float yb_a, float yb_b) {
            if (front) b.quad({xb, ya, z}, {xa, ya, z}, {xa, yb_a, z}, {xb, yb_b, z}, xb / tile, (yb_b - ya) / tile, xa / tile, 0);
            else b.quad({xa, ya, z}, {xb, ya, z}, {xb, yb_b, z}, {xa, yb_a, z}, xa / tile, (yb_a - ya) / tile, xb / tile, 0);
        };
        if (!front) { quad_x(x0, x1, gb, roof_y(x0), roof_y(x1)); return; }
        const float d0 = level >= 5 ? x0 + 30 : x0 + 70, d1 = level >= 5 ? x1 - 30 : x0 + 160;
        const float dtop = g + (level >= 5 ? 190 : 200);
        quad_x(x0, x1, gb, g, g);                            // below the asphalt line
        quad_x(x0, d0, g, roof_y(x0), roof_y(d0));
        quad_x(d1, x1, g, roof_y(d1), roof_y(x1));
        quad_x(d0, d1, dtop, roof_y(d0), roof_y(d1));
    };
    end_wall(z0, true);
    end_wall(z1, false);
    // the roof: one sheet sloping down from the garage wall, with a small overhang
    b.begin("shed:roof", 0.80f, 0.82f, 0.84f, 0);
    {
        const float ox = 18, oz = 14;
        const float ya = roof_y(x0) - (hi - lo) * ox / (x1 - x0);
        b.quad({x0 - ox, ya, z1 + oz}, {x0 - ox, ya, z0 - oz}, {x1, hi, z0 - oz}, {x1, hi, z1 + oz},
               (z1 + oz) / tile, 0, (z0 - oz) / tile, (x1 - x0 + ox) / tile);
        b.quad({x1, hi - 3, z1 + oz}, {x1, hi - 3, z0 - oz}, {x0 - ox, ya - 3, z0 - oz}, {x0 - ox, ya - 3, z1 + oz});  // underside
    }
    // trim: corner posts and the flashing where the roof meets the brick
    b.begin("shed:trim", 0.30f, 0.33f, 0.31f);
    b.box({x0 - 4, gb, z0 - 4}, {x0 + 4, lo, z0 + 4});
    b.box({x0 - 4, gb, z1 - 4}, {x0 + 4, lo, z1 + 4});
    b.box({x1 - 8, hi - 4, z0 - 14}, {x1 + 1, hi + 6, z1 + 14});
    // the door: a green man-door, then at the last step a wide roll-up door
    if (level >= 5) {
        const float d0 = x0 + 30, d1 = x1 - 30, dtop = g + 190;
        b.begin("shed:rollup", 0.86f, 0.86f, 0.84f);
        for (float y = g; y < dtop - 1; y += 14) b.box({d0, y, z0 - 3}, {d1, std::min(y + 12.5f, dtop), z0 + 1});
        b.begin("shed:doortrim", 0.30f, 0.33f, 0.31f);
        b.box({d0 - 8, g, z0 - 5}, {d0, dtop + 8, z0 + 1});
        b.box({d1, g, z0 - 5}, {d1 + 8, dtop + 8, z0 + 1});
        b.box({d0 - 8, dtop, z0 - 5}, {d1 + 8, dtop + 12, z0 + 1});
    } else {
        const float d0 = x0 + 70, d1 = x0 + 160, dtop = g + 200;
        b.begin("shed:door", 0.24f, 0.36f, 0.30f);
        b.box({d0, g, z0 - 2}, {d1, dtop, z0 + 2});
        b.begin("shed:doortrim", 0.30f, 0.33f, 0.31f);
        b.box({d0 - 6, g, z0 - 4}, {d0, dtop + 6, z0 + 1});
        b.box({d1, g, z0 - 4}, {d1 + 6, dtop + 6, z0 + 1});
        b.box({d0 - 6, dtop, z0 - 4}, {d1 + 6, dtop + 6, z0 + 1});
        b.begin("shed:knob", 0.80f, 0.74f, 0.45f);
        b.shiny();
        b.box({d1 - 16, g + 95, z0 - 6}, {d1 - 10, g + 101, z0 - 2});
    }
    // a lamp over the door
    b.begin("shed:lamp", 0.25f, 0.25f, 0.27f);
    const float lx = level >= 5 ? (x0 + x1) / 2 : x0 + 115;
    b.box({lx - 10, g + 212, z0 - 16}, {lx + 10, g + 219, z0});
    b.begin("shed:bulb", lit ? 1.3f : 0.55f, lit ? 1.2f : 0.55f, lit ? 0.95f : 0.50f);
    if (lit) b.glow();
    b.box({lx - 7, g + 206, z0 - 13}, {lx + 7, g + 212, z0 - 3});
    // windows on the outer wall: one, a second from level 3; warm light inside at night
    std::vector<float> wins{(z0 + z1) / 2};
    if (level >= 3) wins = {z0 + (z1 - z0) * 0.3f, z0 + (z1 - z0) * 0.7f};
    for (size_t k = 0; k < wins.size(); ++k) {
        const float wz = wins[k], wy0 = g + 100, wy1 = g + 170, hw = 40;
        b.begin("shed:winframe", 0.30f, 0.33f, 0.31f);
        b.box({x0 - 6, wy0 - 8, wz - hw - 6}, {x0 + 1, wy0, wz + hw + 6});
        b.box({x0 - 4, wy1, wz - hw - 6}, {x0 + 1, wy1 + 6, wz + hw + 6});
        b.box({x0 - 4, wy0, wz - hw - 6}, {x0 + 1, wy1, wz - hw});
        b.box({x0 - 4, wy0, wz + hw}, {x0 + 1, wy1, wz + hw + 6});
        b.box({x0 - 3, wy0, wz - 2}, {x0 + 1, wy1, wz + 2});
        b.begin(std::string("shed:glass") + char('0' + k), lit ? 1.25f : 0.20f, lit ? 1.0f : 0.25f, lit ? 0.55f : 0.30f);
        if (lit) b.glow(); else b.shiny();
        b.quad({x0 - 1, wy0, wz - hw}, {x0 - 1, wy0, wz + hw}, {x0 - 1, wy1, wz + hw}, {x0 - 1, wy1, wz - hw});
    }
    m = b.finish("storeshed");
    m.textures = std::move(tex);
    return m;
}

}  // namespace gh
