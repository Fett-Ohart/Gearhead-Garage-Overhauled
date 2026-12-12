#include "outdoor.h"

#include <algorithm>
#include <cmath>

namespace gh {

void add_car_shadow(Renderer3D::Env& env, Vec3 mn, Vec3 mx, const Mat4& place, float turn) {
    if (mx.x < mn.x || mx.z < mn.z) return;
    Vec3 c = place.point({(mn.x + mx.x) * 0.5f, mn.y, (mn.z + mx.z) * 0.5f});
    Renderer3D::Env::Shadow s;
    // nudged away from the sun (render3d's light comes from +x, +z) by a little of the car's height
    const float lift = (mx.y - mn.y) * 0.12f;
    s.x = c.x - 0.4f * lift;
    s.z = c.z - 0.5f * lift;
    s.ground = c.y;
    // a little inside the body: the shadow is darkest under the car and fades out just past its sides
    s.half_x = (mx.x - mn.x) * 0.5f * 0.92f;
    s.half_z = (mx.z - mn.z) * 0.5f * 0.9f;
    s.turn = turn;
    s.strength = 0.7f;
    s.soft = std::clamp(std::min(s.half_x, s.half_z) * 0.9f, 30.0f, 80.0f);
    env.shadows.push_back(s);
}

}  // namespace gh

// ---------------------------------------------------------------------------------------------------------
// Car lot dressing

#include "outdoor_build.h"

namespace gh {
namespace {

using namespace outdoor;

// The original carlot scene (scenes/carlot): tarmac x -868..934, z -3434..3243 at y -12; a low brick wall
// along x 934..999 (top 49); four bare poles at x 1027 (top 252); slots car_01..12 along x 526.
constexpr float kGround = -12, kLotX0 = -868, kLotX1 = 934, kLotZ0 = -3434, kLotZ1 = 3243;
constexpr float kPoleX = 1027, kPoleTop = 252;
constexpr float kPoleZ[] = {-2456, -854, 733, 2274};
constexpr float kFencePostZ[] = {-2000, 0, 2000};      // the new lamp posts by the fence
constexpr float kGarageZ0 = 3245, kGarageZ1 = 3830, kGarageH = 420;
constexpr float kBoothX0 = -660, kBoothX1 = -530, kBoothZ0 = -3300, kBoothZ1 = -3170, kBoothH = 235;

Image brick_image() {  // red brick, 4 bricks across, 8 courses up per tile
    const int n = 256;
    Image im = blank(n, n);
    Noise fine(64, 17), blot(8, 19);
    Rng r{91};
    float shade[8][5];
    for (auto& row : shade)
        for (auto& b : row) b = 0.82f + 0.18f * r.next();
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const int course = j / 32, off = (course & 1) ? 32 : 0;
            const int ii = (i + off) % n, brick = ii / 64;
            const bool mortar = (j % 32) < 3 || (ii % 64) < 3;
            float k = 0.94f + 0.06f * fine.at((i + 0.5f) / n, (j + 0.5f) / n) + 0.04f * blot.at(i / float(n), j / float(n));
            if (mortar) put(im, i, j, 0.62f * k, 0.60f * k, 0.56f * k);
            else {
                float s = shade[course][brick] * k;
                put(im, i, j, 0.55f * s, 0.24f * s, 0.18f * s);
            }
        }
    return im;
}

Image chainlink_image() {  // galvanised wire diamonds; the holes are see-through (alpha 0)
    const int n = 64;
    Image im = blank(n, n, 0);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            int a = ((i + j) % 32 + 32) % 32, b = ((i - j) % 32 + 32) % 32;
            bool wire = a < 3 || b < 3;
            if (wire) {
                float g = 0.62f + 0.12f * float((i * 7 + j * 3) % 5) / 4.0f;
                put(im, i, j, g, g, g * 1.02f, 1);
            }
        }
    return im;
}

Image door_image() {  // roll-up door: slats with a row of windows near the top
    const int w = 256, h = 256;
    Image im = blank(w, h);
    Noise fine(64, 5);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const int slat = j % 20;
            float g = 0.88f - 0.10f * std::fabs(slat - 10) / 10.0f;
            if (slat < 1) g = 0.58f;
            g *= 0.97f + 0.03f * fine.at((i + 0.5f) / w, (j + 0.5f) / h);
            float r = g, gg = g, b = g * 0.97f;
            if (j >= 42 && j < 56) {
                const int k = i % 40;
                if (k >= 6 && k < 34 && i >= 8 && i < w - 8) { r = 0.28f; gg = 0.32f; b = 0.38f; }
            }
            put(im, i, j, r, gg, b);
        }
    return im;
}

Image sign_image(const std::string& text) {  // cream sign board with dark red lettering and a thin border
    const int w = 512, h = 96;
    Image im = blank(w, h);
    Noise fine(64, 29);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            float k = 0.95f + 0.05f * fine.at((i + 0.5f) / w, (j + 0.5f) / h);
            bool border = i < 6 || j < 6 || i >= w - 6 || j >= h - 6;
            if (border) put(im, i, j, 0.30f * k, 0.10f * k, 0.08f * k);
            else put(im, i, j, 0.90f * k, 0.86f * k, 0.72f * k);
        }
    int px = 9;
    while (px > 3 && text_width(text, px) > w - 40) --px;
    paint_text(im, text, (w - text_width(text, px)) / 2, (h - 7 * px) / 2, px, 0.55f, 0.12f, 0.09f, 7);
    return im;
}

Image numbers_image(int count) {  // white painted slot numbers 1..count, one 96 x 64 cell each, worn a little
    const int cw = 96, ch = 64;
    Image im = blank(cw * count, ch, 0);
    Noise wear(24, 41);
    for (int k = 0; k < count; ++k) {
        std::string t = std::to_string(k + 1);
        const int px = 7;
        paint_text(im, t, k * cw + (cw - text_width(t, px)) / 2, (ch - 7 * px) / 2, px, 0.92f, 0.92f, 0.88f, uint32_t(11 + k));
    }
    for (int j = 0; j < ch; ++j)  // scuffed paint: a few holes where tyres wore it away
        for (int i = 0; i < im.width; ++i) {
            uint8_t* p = &im.rgba[(size_t(j) * size_t(im.width) + size_t(i)) * 4];
            if (p[3] && wear.at(i / float(im.width) * 8, j / float(ch)) > 0.8f) p[3] = 0;
        }
    return im;
}

std::string sign_text(const std::string& mechanic) {
    std::string n;
    for (char c : mechanic)
        if (has_glyph(c)) n += char(c >= 'a' && c <= 'z' ? c - 32 : c);
    while (!n.empty() && n.back() == ' ') n.pop_back();
    while (!n.empty() && n.front() == ' ') n.erase(n.begin());
    if (n.empty() || n.size() > 14) return "GARAGE";
    return n + (n.back() == 'S' ? "' GARAGE" : "'S GARAGE");
}

}  // namespace

std::vector<Renderer3D::Env::Lamp> lot_lamps(const Scene&) {
    std::vector<Renderer3D::Env::Lamp> out;
    for (float z : kPoleZ) out.push_back({kPoleX - 70, kPoleTop - 12, z, 560});
    for (float z : kFencePostZ) out.push_back({kLotX0 + 75, kPoleTop - 12, z, 560});
    return out;
}

Model make_lot_dressing(const Scene& lot, const std::string& mechanic) {
    Builder b;
    std::vector<Image> tex;
    tex.push_back(brick_image());       // 0
    tex.push_back(chainlink_image());   // 1
    tex.push_back(door_image());        // 2
    tex.push_back(sign_image(sign_text(mechanic)));  // 3
    const auto slots = lot.car_slots();
    tex.push_back(numbers_image(std::max(1, int(slots.size()))));  // 4
    const float g = kGround;

    // Garage building at the far end of the row: red brick, a roll-up door in line with the cars, an office
    // window and door, a painted sign over the big door, flat roof with a cap.
    {
        const float x0 = kLotX0, x1 = kLotX1 + 65, z0 = kGarageZ0, z1 = kGarageZ1, top = g + kGarageH;
        const float tile = 110;
        const float dx0 = 526 - 175, dx1 = 526 + 175, dtop = g + 290;  // big door
        b.begin("lot:garage:brick", 1, 1, 1, 0);
        auto wallx = [&](float xa, float xb, float ya, float yb) {  // a piece of the front wall (faces -z)
            b.quad({xb, ya, z0}, {xa, ya, z0}, {xa, yb, z0}, {xb, yb, z0}, xb / tile, yb / tile, xa / tile, ya / tile);
        };
        wallx(x0, x1, g - 70, g);  // down into the grass, which lies lower than the tarmac
        wallx(x0, dx0, g, top);
        wallx(dx1, x1, g, top);
        wallx(dx0, dx1, dtop, top);
        const float gb = g - 70;
        b.quad({x1, gb, z0}, {x1, gb, z1}, {x1, top, z1}, {x1, top, z0}, 0, (top - gb) / tile, (z1 - z0) / tile, 0);  // sides
        b.quad({x0, gb, z1}, {x0, gb, z0}, {x0, top, z0}, {x0, top, z1}, 0, (top - gb) / tile, (z1 - z0) / tile, 0);
        b.begin("lot:garage:roof", 0.33f, 0.32f, 0.31f);
        b.quad({x0, top, z0}, {x1, top, z0}, {x1, top, z1}, {x0, top, z1});
        b.begin("lot:garage:cap", 0.62f, 0.60f, 0.57f);
        b.box({x0 - 6, top, z0 - 6}, {x1 + 6, top + 10, z0 + 12});
        b.box({x1 - 12, top, z0 - 6}, {x1 + 6, top + 10, z1});
        b.box({x0 - 6, top, z0 - 6}, {x0 + 12, top + 10, z1});
        b.begin("lot:garage:door", 0.86f, 0.86f, 0.84f, 2);
        b.quad({dx1, g, z0 + 4}, {dx0, g, z0 + 4}, {dx0, dtop, z0 + 4}, {dx1, dtop, z0 + 4}, 0, 1, 1, 0);
        b.begin("lot:garage:trim", 0.30f, 0.31f, 0.33f);
        b.box({dx0 - 10, g, z0 - 3}, {dx0, dtop + 10, z0 + 4});
        b.box({dx1, g, z0 - 3}, {dx1 + 10, dtop + 10, z0 + 4});
        b.box({dx0 - 10, dtop, z0 - 3}, {dx1 + 10, dtop + 10, z0 + 4});
        // office: a window and a door to the left of the big door (seen from the lot)
        const float wx1 = -150, wx0 = -390, wy0 = g + 110, wy1 = g + 230;
        b.box({wx0 - 8, wy0 - 10, z0 - 6}, {wx1 + 8, wy0, z0 + 2});  // sill
        b.box({wx0 - 8, wy1, z0 - 3}, {wx1 + 8, wy1 + 8, z0 + 2});
        b.box({wx0 - 8, wy0, z0 - 3}, {wx0, wy1, z0 + 2});
        b.box({wx1, wy0, z0 - 3}, {wx1 + 8, wy1, z0 + 2});
        b.box({(wx0 + wx1) / 2 - 3, wy0, z0 - 2}, {(wx0 + wx1) / 2 + 3, wy1, z0 + 2});
        b.begin("lot:garage:glass", 0.20f, 0.25f, 0.30f);
        b.shiny();
        b.quad({wx1, wy0, z0 + 1}, {wx0, wy0, z0 + 1}, {wx0, wy1, z0 + 1}, {wx1, wy1, z0 + 1});
        b.begin("lot:garage:officedoor", 0.24f, 0.36f, 0.30f);
        b.box({-560, g, z0 - 2}, {-470, g + 205, z0 + 2});
        b.begin("lot:garage:knob", 0.80f, 0.74f, 0.45f);
        b.shiny();
        b.box({-484, g + 95, z0 - 5}, {-478, g + 101, z0 - 2});
        // the sign over the big door, on two brackets, and a lamp over the office door
        b.begin("lot:garage:sign", 1, 1, 1, 3);
        const float sx0 = 526 - 230, sx1 = 526 + 230, sy0 = dtop + 22, sy1 = sy0 + 86;
        b.quad({sx1, sy0, z0 - 10}, {sx0, sy0, z0 - 10}, {sx0, sy1, z0 - 10}, {sx1, sy1, z0 - 10}, 0, 1, 1, 0);
        b.begin("lot:garage:signframe", 0.25f, 0.25f, 0.27f);
        b.box({sx0 - 4, sy0 - 4, z0 - 9}, {sx1 + 4, sy1 + 4, z0 - 1});
        b.begin("lot:garage:doorlamp", 0.25f, 0.25f, 0.27f);
        b.box({-525, g + 225, z0 - 18}, {-505, g + 232, z0});
        b.begin("lot:garage:doorbulb", 1.3f, 1.2f, 0.95f);
        b.box({-522, g + 219, z0 - 15}, {-508, g + 225, z0 - 4});
    }

    // Chain-link fence along the open side of the lot, up to the garage wall
    {
        const float x = kLotX0 + 2, h = 175, step = 300;
        b.begin("lot:fence:mesh", 1, 1, 1, 1);
        b.quad({x, g, kLotZ0}, {x, g, kGarageZ0}, {x, g + h, kGarageZ0}, {x, g + h, kLotZ0},
               0, h / 22, (kGarageZ0 - kLotZ0) / 22, 0);
        b.begin("lot:fence:posts", 0.56f, 0.57f, 0.58f);
        b.shiny();
        for (float z = kLotZ0; z <= kGarageZ0 + 1; z += step) b.cylinder({x, g, std::min(z, kGarageZ0 - 4)}, 3.2f, h + 6, 8);
        b.box({x - 2, g + h - 2, kLotZ0}, {x + 2, g + h + 2, kGarageZ0});  // top rail
        b.box({x - 1.5f, g + 8, kLotZ0}, {x + 1.5f, g + 11, kGarageZ0});   // bottom wire
    }

    // Lamps: heads on the four poles behind the brick wall, three new posts by the fence
    {
        b.begin("lot:lamps:metal", 0.36f, 0.37f, 0.39f);
        for (float z : kPoleZ) {
            b.box({kPoleX - 80, kPoleTop - 6, z - 2}, {kPoleX + 2, kPoleTop - 2, z + 2});  // arm over the lot
            b.box({kPoleX - 100, kPoleTop - 14, z - 16}, {kPoleX - 55, kPoleTop - 2, z + 16});  // head
        }
        for (float z : kFencePostZ) {
            const float x = kLotX0 + 14;
            b.cylinder({x, g, z}, 4, kPoleTop - g, 10);
            b.box({x - 2, kPoleTop - 6, z - 2}, {x + 80, kPoleTop - 2, z + 2});
            b.box({x + 52, kPoleTop - 14, z - 16}, {x + 98, kPoleTop - 2, z + 16});
        }
        b.begin("lot:lamps:lens", 1.15f, 1.10f, 0.95f);
        for (float z : kPoleZ) b.box({kPoleX - 97, kPoleTop - 16, z - 13}, {kPoleX - 58, kPoleTop - 14, z + 13});
        for (float z : kFencePostZ) b.box({kLotX0 + 69, kPoleTop - 16, z - 13}, {kLotX0 + 109, kPoleTop - 14, z + 13});
    }

    // Attendant booth near the far end: white walls, windows all round, a flat roof that overhangs
    {
        const float x0 = kBoothX0, x1 = kBoothX1, z0 = kBoothZ0, z1 = kBoothZ1, wy = g + 100, top = g + kBoothH;
        b.begin("lot:booth:walls", 0.86f, 0.85f, 0.80f);
        b.box({x0, g, z0}, {x1, wy, z1});
        b.box({x0, top - 30, z0}, {x1, top, z1});
        for (float cx : {x0, x1 - 8})
            for (float cz : {z0, z1 - 8}) b.box({cx, wy, cz}, {cx + 8, top - 30, cz + 8});
        b.begin("lot:booth:glass", 0.22f, 0.27f, 0.32f);
        b.shiny();
        b.box({x0 + 2, wy, z0 + 2}, {x1 - 2, top - 30, z1 - 2});
        b.begin("lot:booth:roof", 0.55f, 0.18f, 0.14f);
        b.box({x0 - 16, top, z0 - 16}, {x1 + 16, top + 12, z1 + 16});
        b.begin("lot:booth:stripe", 0.55f, 0.18f, 0.14f);
        b.box({x0 - 0.5f, wy - 14, z0 - 0.5f}, {x1 + 0.5f, wy - 6, z1 + 0.5f});
    }

    // Painted slot numbers on the tarmac, at the lane end of each space, reading from the lane
    {
        b.begin("lot:numbers:paint", 1, 1, 1, 4);
        const int n = int(slots.size());
        for (int k = 0; k < n; ++k) {
            const float cz = slots[size_t(k)]->center.z, x0 = 268, x1 = 330, y = g + 0.6f;
            const float u0 = float(k) / float(n), u1 = float(k + 1) / float(n);
            b.quad({x1, y, cz - 46}, {x1, y, cz + 46}, {x0, y, cz + 46}, {x0, y, cz - 46}, u0, 0, u1, 1);
        }
    }

    Model m = b.finish("lotdress");
    m.textures = std::move(tex);
    return m;
}

void lot_dressing_hidden(const Model& dressing, Vec3 eye, std::vector<std::string>& out) {
    out.clear();
    auto hide_group = [&](const std::string& group) {
        for (const auto& p : dressing.parts)
            if (p.node.rfind("lot:" + group + ":", 0) == 0) out.push_back(p.node);
    };
    if (eye.z > kGarageZ0 - 20) hide_group("garage");
    if (eye.x < kLotX0 + 20) hide_group("fence");
    if (eye.x > kBoothX0 - 30 && eye.x < kBoothX1 + 30 && eye.z > kBoothZ0 - 30 && eye.z < kBoothZ1 + 30) hide_group("booth");
}

}  // namespace gh
