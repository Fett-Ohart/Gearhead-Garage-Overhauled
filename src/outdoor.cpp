#include <cstdio>
#include <cstdlib>
#include <array>
#include <cctype>
#include "outdoor.h"
#include "keepsakes.h"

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
#include "lot_trailer.h"
#include "holidaydeco.h"

namespace gh {
namespace {

using namespace outdoor;

// The original carlot scene (scenes/carlot): asphalt x -868..934, z -3434..3243 at y -12; a low brick wall
// along x 934..999 (top 49); four bare poles at x 1027 (top 252); slots car_01..12 along x 526.
constexpr float kGround = -12, kLotX0 = -868, kLotX1 = 934, kLotZ0 = -3434, kLotZ1 = 3243;
constexpr float kPoleX = 1027, kPoleTop = 252;
constexpr float kPoleZ[] = {-2456, -854, 733, 2274};
constexpr float kFencePostZ[] = {-2000, 0, 2000, 3080};  // the new lamp posts by the fence
constexpr float kGarageZ0 = 3245, kGarageZ1 = 3830, kGarageH = 420;
constexpr float kBoothX0 = -660, kBoothX1 = -530, kBoothZ0 = -3400, kBoothZ1 = -3270, kBoothH = 235;

}  // namespace

Vec3 lot_row2_centre(const Scene& lot, int j) {
    const auto slots = lot.car_slots();
    if (slots.empty()) return {kLotRow2X, 49.6f, 0};
    const auto* s = slots[size_t(std::clamp(int(slots.size()) - 1 - j, 0, int(slots.size()) - 1))];
    return {kLotRow2X, s->center.y, s->center.z};
}

int lot_space_price(int bought) {
    static const int kPrice[3] = {5000, 10000, 15000};
    const int k = bought / kLotSpaceBlock;
    return k >= 0 && k < 3 ? kPrice[k] : 0;
}

Vec3 lot_prop_spot(int i, float& facing, bool row2) {
    // behind the first 8 parking spaces (car_01..08 at z 2826, 2303, 1764, 1241, 723, 200, -339, -861), out toward
    // the fence and a little to one side, so the camera sees them past the car on show; fronts face the lane (+x)
    static const float slot_z[] = {2826, 2303, 1764, 1241, 723, 200, -339, -861};
    facing = 0;
    return {row2 ? -760.0f : -250.0f, kGround, slot_z[size_t(std::clamp(i, 0, 7))] - 250};
}

Vec3 stage_prop_spot(int i, Vec3 center, float radius, float& facing) {
    const float r = radius;
    const float spots[][2] = {{-r - 150, -r * 0.5f}, {r + 150, -r * 0.5f}, {-r * 0.55f, -r - 90}, {r * 0.55f, -r - 90}};
    const auto& sp = spots[size_t(std::clamp(i, 0, 3))];
    facing = -1.5707963f;  // the prop's front (+x) toward the crowd (+z)
    return {center.x + sp[0], center.y, center.z + sp[1]};
}

Vec3 hall_prop_spot(int i, Vec3 center, float radius, float& facing) {
    const float r = radius;  // three each side, out past the stage spots, fronts toward the middle aisle
    const float x = (i % 2 == 0 ? -1.0f : 1.0f) * (r + 420);
    const float z = -r * 0.5f + float(std::clamp(i, 0, 5) / 2) * (r * 0.9f + 120);
    facing = i % 2 == 0 ? 0.0f : 3.14159265f;
    return {center.x + x, center.y, center.z + z};
}

namespace {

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

Image chainlink_image() {  // galvanized wire diamonds; the holes are see-through (alpha 0)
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

// The shop's sign board: cream with dark red lettering (classic), or an earned style (U8/K2): neon (pink letters on
// black, a cyan edge), gas (an old gas station's white board, red letters, blue edge) or gold (green and gold).
Image sign_image(const std::string& text, const std::string& style = "classic", const std::string& patch = "") {
    const int w = 512, h = 96;
    Image im = blank(w, h);
    Noise fine(64, 29);
    struct Cols { float bg[3], edge[3], ink[3]; };
    const Cols c = style == "neon"   ? Cols{{0.06f, 0.06f, 0.10f}, {0.30f, 0.90f, 1.00f}, {1.00f, 0.35f, 0.75f}}
                   : style == "gas"  ? Cols{{0.95f, 0.95f, 0.93f}, {0.12f, 0.22f, 0.60f}, {0.78f, 0.10f, 0.10f}}
                   : style == "gold" ? Cols{{0.10f, 0.26f, 0.17f}, {0.83f, 0.66f, 0.22f}, {0.92f, 0.76f, 0.30f}}
                                     : Cols{{0.90f, 0.86f, 0.72f}, {0.30f, 0.10f, 0.08f}, {0.55f, 0.12f, 0.09f}};
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            float k = 0.95f + 0.05f * fine.at((i + 0.5f) / w, (j + 0.5f) / h);
            bool border = i < 6 || j < 6 || i >= w - 6 || j >= h - 6;
            const float* col = border ? c.edge : c.bg;
            put(im, i, j, col[0] * k, col[1] * k, col[2] * k);
        }
    int room = 40;
    if (!patch.empty()) {  // U9: the shop patch at both ends
        const int ps = h - 24;
        const std::vector<unsigned char> pic = keepsakes::patch_picture(patch, ps);
        for (int end = 0; end < 2; ++end) {
            const int ox = end ? w - 14 - ps : 14, oy = 12;
            for (int j = 0; j < ps; ++j)
                for (int i = 0; i < ps; ++i) {
                    const unsigned char* p = &pic[(size_t(j) * size_t(ps) + size_t(i)) * 4];
                    const float a = float(p[3]) / 255.0f;
                    if (a <= 0) continue;
                    const size_t at = (size_t(oy + j) * size_t(w) + size_t(ox + i)) * 4;
                    for (int k = 0; k < 3; ++k) im.rgba[at + size_t(k)] = uint8_t(float(im.rgba[at + size_t(k)]) * (1 - a) + float(p[k]) * a);
                }
        }
        room = 40 + 2 * ps;
    }
    int px = 9;
    while (px > 3 && text_width(text, px) > w - room) --px;
    if (style == "neon")  // a soft glow behind the tube letters
        for (int dy = -2; dy <= 2; dy += 2)
            for (int dx = -2; dx <= 2; dx += 2)
                paint_text_soft(im, text, (w - text_width(text, px)) / 2 + dx, (h - 7 * px) / 2 + dy, px, 0.30f, 0.08f, 0.20f);
    paint_text_soft(im, text, (w - text_width(text, px)) / 2, (h - 7 * px) / 2, px, c.ink[0], c.ink[1], c.ink[2]);
    return im;
}

Image numbers_image(int count) {  // white painted slot numbers 1..count, one 96 x 64 cell each, worn a little
    const int cw = 96, ch = 64;
    Image im = blank(cw * count, ch, 0);
    Noise wear(24, 41);
    for (int k = 0; k < count; ++k) {
        std::string t = std::to_string(k + 1);
        const int px = 7;
        paint_text_soft(im, t, k * cw + (cw - text_width(t, px)) / 2, (ch - 7 * px) / 2, px, 0.92f, 0.92f, 0.88f);
    }
    for (int j = 0; j < ch; ++j)  // scuffed paint: a few holes where tires wore it away
        for (int i = 0; i < im.width; ++i) {
            uint8_t* p = &im.rgba[(size_t(j) * size_t(im.width) + size_t(i)) * 4];
            if (p[3] && wear.at(i / float(im.width) * 8, j / float(ch)) > 0.8f) p[3] = 0;
        }
    return im;
}

constexpr float kFarRadius = 11000, kFarHeight = 1500, kFarCentreX = 33, kFarCentreZ = 200;

// The scene's own field grass (node yolo3) made into a sharp tiling picture in its colors.
bool field_grass_image(const Scene& lot, Image& out, bool far = false) {
    for (const auto& p : lot.model.parts)
        if (p.node == "yolo3" && p.texture >= 0 && p.texture < int(lot.model.textures.size())) {
            const Image& src = lot.model.textures[size_t(p.texture)];
            double green[3] = {0, 0, 0}, dry[3] = {0, 0, 0};
            int ng = 0, nd = 0;
            for (size_t i = 0; i + 3 < src.rgba.size(); i += 4) {
                const int r = src.rgba[i], gg = src.rgba[i + 1], bb = src.rgba[i + 2];
                double* acc = r > gg ? dry : green;
                acc[0] += r, acc[1] += gg, acc[2] += bb;
                ++(r > gg ? nd : ng);
            }
            for (int c = 0; c < 3; ++c) {
                green[c] = ng ? green[c] / ng : (c == 1 ? 90 : 50);
                dry[c] = nd ? dry[c] / nd : (c == 2 ? 70 : 150);
            }
            const int n = 256;
            out = blank(n, n);
            Noise patch(4, 901), mid(16, 902), fine(64, 903), blade(128, 904);
            for (int y = 0; y < n; ++y)
                for (int x = 0; x < n; ++x) {
                    const float u = float(x) / n, v = float(y) / n;
                    const float d = std::clamp((patch.at(u, v) * 0.6f + mid.at(u, v) * 0.4f - 0.52f) * 4.0f, 0.0f, 1.0f) * 0.8f;
                    // far off: only the big patches (fine grain would shimmer), a little hazier
                    const float shade = far ? 0.78f + mid.at(u, v) * 0.2f : 0.55f + mid.at(u, v) * 0.35f + fine.at(u, v) * 0.35f + (blade.at(u, v) - 0.5f) * 0.6f;
                    uint8_t* px = &out.rgba[(size_t(y) * n + size_t(x)) * 4];
                    for (int c = 0; c < 3; ++c) {
                        double v2 = (green[c] + (dry[c] - green[c]) * d) * shade;
                        if (far) v2 = v2 * 0.85 + 0.15 * (c == 2 ? 190 : c == 1 ? 175 : 160);
                        px[c] = uint8_t(std::clamp(v2, 0.0, 255.0));
                    }
                }
            return true;
        }
    return false;
}

// The far-off band: tree line, farm buildings, a water tower, telephone poles; transparent above. 4096 x 192, wraps.
// month: autumn colors in October and November, bare gray-brown trees and white fields in December to February.
Image backdrop_image(int month) {
    const int w = 4096, h = 192;
    Image im = blank(w, h, 0);
    Rng r{7331};
    const bool autumn = month == 10 || month == 11, winter = month == 12 || month == 1 || month == 2;
    const float haze[3] = {0.70f, 0.75f, 0.82f};
    auto put_hazy = [&](int x, int y, float cr, float cg, float cb, float hz) {
        x = ((x % w) + w) % w;
        if (y < 0 || y >= h) return;
        put(im, x, y, cr + (haze[0] - cr) * hz, cg + (haze[1] - cg) * hz, cb + (haze[2] - cb) * hz);
    };
    // the ground strip at the bottom: distant fields
    const int ground_y = h - 22;
    for (int y = ground_y; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const float k = float(y - ground_y) / 22.0f;
            if (winter) put_hazy(x, y, 0.86f, 0.88f, 0.90f, 0.35f - k * 0.2f);
            else put_hazy(x, y, 0.36f + 0.05f * k, 0.44f + 0.04f * k, 0.24f, 0.45f - k * 0.25f);
        }
    // buildings first (trees stand in front of some), in gaps along the row
    struct Bld { int x, wdt, hgt, kind; };
    std::vector<Bld> blds;
    for (int i = 0; i < 9; ++i) blds.push_back({int(float(i) / 9 * w + r.next() * 250), 0, 0, i % 5});
    for (auto& bl : blds) {
        const int base = ground_y + 2;
        if (bl.kind == 0) {  // red barn with a gray gambrel roof
            const int bw = 70 + int(r.next() * 30), bh = 38 + int(r.next() * 10);
            for (int x = 0; x < bw; ++x) {
                const float e = std::fabs(float(x) / bw - 0.5f) * 2;
                const int roof = int(bh + 22 * (1 - e * e));
                for (int y = 0; y < roof; ++y) {
                    const bool is_roof = y >= bh - 4;
                    if (is_roof) put_hazy(bl.x + x, base - y, 0.36f, 0.36f, 0.38f, 0.42f);
                    else put_hazy(bl.x + x, base - y, 0.55f, 0.16f, 0.12f, 0.42f);
                }
            }
            for (int x = 0; x < 16; ++x)  // a silo beside it
                for (int y = 0; y < bh + 40; ++y) put_hazy(bl.x + bw + 6 + x, base - y, 0.62f, 0.62f, 0.60f, 0.42f);
            for (int x = 0; x < 16; ++x)
                for (int y = 0; y < int(8 * std::sqrt(std::max(0.0f, 1.0f - ((x - 7.5f) / 8) * ((x - 7.5f) / 8)))); ++y)
                    put_hazy(bl.x + bw + 6 + x, base - bh - 40 - y, 0.55f, 0.56f, 0.58f, 0.42f);
        } else if (bl.kind == 1) {  // water tower: legs and a round tank
            const int lh = 70, tw = 34;
            for (int y = 0; y < lh; ++y) {
                const int spread = int(12 * (1 - float(y) / lh));
                for (int dx : {-spread - 8, spread + 8}) put_hazy(bl.x + 17 + dx, base - y, 0.35f, 0.36f, 0.38f, 0.45f);
            }
            for (int x = 0; x < tw; ++x)
                for (int y = 0; y < 26; ++y) put_hazy(bl.x + x, base - lh - y, 0.72f, 0.73f, 0.74f, 0.42f);
            for (int x = 0; x < tw; ++x)
                for (int y = 0; y < int(9 * (1 - std::fabs(x - tw / 2.0f) / (tw / 2.0f))); ++y)
                    put_hazy(bl.x + x, base - lh - 26 - y, 0.60f, 0.61f, 0.63f, 0.42f);
        } else if (bl.kind == 2) {  // a long low warehouse
            const int bw = 150 + int(r.next() * 60), bh = 26;
            for (int x = 0; x < bw; ++x)
                for (int y = 0; y < bh; ++y) put_hazy(bl.x + x, base - y, 0.62f, 0.63f, 0.62f, 0.5f);
        } else if (bl.kind == 3) {  // a farmhouse: white walls, dark gable roof
            const int bw = 44, bh = 22;
            for (int x = 0; x < bw; ++x) {
                const int roof = int(bh + 16 * (1 - std::fabs(float(x) / bw - 0.5f) * 2));
                for (int y = 0; y < roof; ++y)
                    if (y >= bh) put_hazy(bl.x + x, base - y, 0.30f, 0.28f, 0.28f, 0.42f);
                    else put_hazy(bl.x + x, base - y, 0.85f, 0.84f, 0.80f, 0.42f);
            }
        }
    }
    // the tree line: round crowns of different sizes, a few tall poplars, gaps here and there
    Noise gaps(12, 4242);
    for (int i = 0; i < 1400; ++i) {
        const int cx = int(r.next() * w);
        if (gaps.at(float(cx) / w, 0.3f) > 0.66f) continue;  // open fields
        const bool poplar = r.next() < 0.08f;
        const float rad = poplar ? 8 + r.next() * 4 : 12 + r.next() * 22;
        const float top = ground_y - (poplar ? 50 + r.next() * 30 : rad * 0.8f + r.next() * 30);
        const float shade = 0.7f + r.next() * 0.3f;
        float cr = 0.18f, cg = 0.30f, cb = 0.14f;
        if (autumn) { const float a = r.next(); cr = 0.45f + a * 0.2f; cg = 0.28f + a * 0.1f; cb = 0.10f; }
        if (winter) { cr = 0.36f; cg = 0.32f; cb = 0.30f; }
        const float stretch = poplar ? 3.2f : 1.0f;
        for (int dy = -int(rad * stretch); dy <= int(ground_y - top + rad); ++dy)
            for (int dx = -int(rad); dx <= int(rad); ++dx) {
                const float ny = float(dy) / (rad * stretch);
                const int y = int(top) + dy;
                if (y > ground_y + 1) continue;
                const bool crown = dx * dx / (rad * rad) + ny * ny <= 1.0f;
                const bool below = dy > 0 && std::abs(dx) < rad * 0.85f;  // the crown's lower half reaches the ground
                if (!crown && !below) continue;
                const float lit = 1.0f - std::clamp(float(dy + rad) / (2.5f * rad), 0.0f, 1.0f) * 0.35f;  // lit from above
                put_hazy(cx + dx, y, cr * shade * lit, cg * shade * lit, cb * shade * lit, 0.45f);
            }
    }
    // telephone poles along a road, with their wires
    for (int x = 37; x < w; x += 190) {
        for (int y = 0; y < 64; ++y) put_hazy(x, ground_y - y, 0.22f, 0.20f, 0.18f, 0.35f);
        for (int dx = -7; dx <= 7; ++dx) put_hazy(x + dx, ground_y - 58, 0.22f, 0.20f, 0.18f, 0.35f);
        for (int dx = 1; dx < 190; ++dx) {
            const float t = float(dx) / 190;
            const int sag = int(9 * 4 * t * (1 - t));
            put_hazy(x + dx, ground_y - 58 + sag, 0.25f, 0.24f, 0.23f, 0.4f);
        }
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
    for (int k = 0; k < 3; ++k) out.push_back({kLotX0 + 75, kPoleTop - 12, kFencePostZ[k], 560});
    out.push_back({kLotX0 - 160, kGround + 600, kLotZ0 + 520, 420});  // the roadside sign's lamps (the renderer takes 8)
    return out;
}

std::vector<LotCarport> lot_carports(const Scene& lot, int row2) {
    std::vector<LotCarport> out;
    const auto slots = lot.car_slots();
    if (slots.size() < 3) return out;
    std::vector<float> zs;
    for (const auto* sl : slots) zs.push_back(sl->center.z);
    std::sort(zs.begin(), zs.end());
    const float step = std::fabs(zs[1] - zs[0]);
    out.push_back({345, kLotX1 - 12, std::max(zs.front() - step * 0.5f, kLotZ0 + 10), zs[2] + step * 0.5f});
    // the second row (L9): one over its first three spaces (across from the first), one over its last three
    auto row2_port = [&](int j0, int j1) {
        const float za = lot_row2_centre(lot, j0).z, zb = lot_row2_centre(lot, j1).z;
        out.push_back({-60, kLotX0 + 150, std::min(za, zb) - step * 0.5f, std::max(za, zb) + step * 0.5f});
    };
    if (row2 >= 3) row2_port(0, 2);
    if (row2 >= 12) row2_port(9, 11);
    return out;
}

int lot_carport_blocked(const Scene& lot, int row2, const std::vector<std::pair<Vec3, Vec3>>& vehicles) {
    int mask = 0;
    const auto ports = lot_carports(lot, row2);
    for (size_t k = 0; k < ports.size(); ++k) {
        const auto& p = ports[k];
        const float x0 = std::min(p.xl, p.xb), x1 = std::max(p.xl, p.xb);
        for (const auto& [lo, hi] : vehicles) {
            const float cx = (lo.x + hi.x) * 0.5f, cz = (lo.z + hi.z) * 0.5f;
            if (cx > x0 && cx < x1 && cz > p.z0 && cz < p.z1 && hi.y > kGround + kCarportClearance) mask |= 1 << k;
        }
    }
    return mask;
}

void add_lot_roof_shade(Renderer3D::Env& env, const Scene& lot, int row2, int skip) {
    const auto ports = lot_carports(lot, row2);
    for (size_t k = 0; k < ports.size(); ++k) {
        if (skip & (1 << k)) continue;
        const auto& p = ports[k];
        Renderer3D::Env::Shadow s;
        s.x = (p.xl + p.xb) * 0.5f;
        s.z = (p.z0 + p.z1) * 0.5f;
        s.half_x = std::fabs(p.xb - p.xl) * 0.5f;
        s.half_z = (p.z1 - p.z0) * 0.5f;
        s.ground = kGround;
        s.strength = -0.22f;  // a roof: a light shade, and no snow or rain under it
        s.soft = 40;
        env.shadows.push_back(s);
    }
}

Model make_lot_row2_paint(const Scene& lot, int row2) {
    Builder b;
    row2 = std::clamp(row2, 0, kLotRow2Spaces);
    if (row2 == 0) return b.finish("lotrow2");
    const float g = kGround + 0.6f, xl = -15, xb = -645;  // lane end and back end of the spaces
    const int first = int(lot.car_slots().size());
    std::vector<Image> tex;
    tex.push_back(numbers_image(first + row2));
    b.begin("lot:row2:lines", 0.90f, 0.90f, 0.86f);
    std::vector<float> zs;
    for (int j = 0; j < row2; ++j) zs.push_back(lot_row2_centre(lot, j).z);
    const float step = zs.size() > 1 ? std::fabs(zs[1] - zs[0]) : 523;
    std::vector<float> lines;
    for (float z : zs) for (float e : {z - step * 0.5f, z + step * 0.5f})
        if (std::none_of(lines.begin(), lines.end(), [&](float q) { return std::fabs(q - e) < 1; })) lines.push_back(e);
    for (float z : lines) b.quad({xb, g, z - 6}, {xb, g, z + 6}, {xl, g, z + 6}, {xl, g, z - 6});
    b.quad({xb, g, zs.front() + step * 0.5f}, {xb - 12, g, zs.front() + step * 0.5f}, {xb - 12, g, zs.back() - step * 0.5f},
           {xb, g, zs.back() - step * 0.5f});  // the back line, along the row
    b.begin("lot:row2:numbers", 1, 1, 1, 0);
    const int n = first + row2;
    for (int j = 0; j < row2; ++j) {  // at the lane end, reading from the lane (as the first row's)
        const int k = first + j;
        const float cz = zs[size_t(j)], xin = xl - 30, xout = xl + 32, y = g + 0.1f;  // the first row's, turned round
        const float u0 = float(k) / float(n), u1 = float(k + 1) / float(n);
        b.quad({xin, y, cz + 46}, {xin, y, cz - 46}, {xout, y, cz - 46}, {xout, y, cz + 46}, u0, 0, u1, 1);
    }
    Model m = b.finish("lotrow2");
    m.textures = std::move(tex);
    return m;
}

Model make_lot_surroundings(const Scene& lot) {
    Builder b;
    std::vector<Image> tex;
    Image near, far;
    if (!field_grass_image(lot, near) || !field_grass_image(lot, far, true)) return b.finish("lotfar");
    tex.push_back(std::move(near));
    tex.push_back(std::move(far));
    const float y = kGround - 0.6f, wall_y = -67.0f, R = kFarRadius + 600, N = 6000;
    auto field = [&](float x0, float x1, float z0, float z1, float yy, float tile) {
        if (x1 <= x0 || z1 <= z0) return;
        b.quad({x0, yy, z1}, {x1, yy, z1}, {x1, yy, z0}, {x0, yy, z0}, x0 / tile, z1 / tile, x1 / tile, z0 / tile);
    };
    // close by: sharp grass on the fence side and past both ends of the lot (the scene has none there)
    b.begin("lot:near:grass", 1, 1, 1, 0);
    field(-N, kLotX0, -N, N, y, 900);
    field(kLotX0, kLotX1 + 66, -N, kLotZ0, y, 900);
    field(kLotX0, kLotX1 + 66, kGarageZ1, N, y, 900);
    // far off: a softer grass out to the tree line all round (at the field's height past the brick wall)
    b.begin("lot:near:far", 1, 1, 1, 1);
    field(-R, -N, -R, R, y, 6000);
    field(-N, N, -R, -N, y, 6000);
    field(-N, N, N, R, y, 6000);
    field(N, R, -R, R, wall_y, 6000);
    Model m = b.finish("lotfar");
    m.textures = std::move(tex);
    return m;
}

// Where the car lot takes holiday dressing (holidaydeco): the fence line, the fence lamp posts, the office door and
// window, the garage sign and roof edge, the grass by the booth and by the garage corner.
std::vector<holidaydeco::Spot> lot_holiday_spots() {
    using holidaydeco::Spot;
    using holidaydeco::SpotKind;
    const float g = kGround, z0 = kGarageZ0;
    const Vec3 in_lot{1, 0, 0}, out_front{0, 0, -1};
    std::vector<Spot> s;
    const float big = 1.6f;  // the lot is seen from far off
    for (float z : {-2650.0f, -1000.0f, 1000.0f, 2500.0f}) s.push_back({SpotKind::fence, {kLotX0 + 8, g, z}, in_lot, 700, big});
    for (int k = 0; k < 3; ++k) s.push_back({SpotKind::post, {kLotX0 + 14, g, kFencePostZ[k]}, in_lot, 60, big});
    s.push_back({SpotKind::door, {-515, g, z0 - 3}, out_front, 90, 1.3f});
    s.push_back({SpotKind::window, {-270, g + 110, z0 - 7}, out_front, 240, big});
    s.push_back({SpotKind::sign, {526, g + 398, z0 - 10}, out_front, 460, big});
    s.push_back({SpotKind::roof_edge, {(kLotX0 + kLotX1 + 65) / 2, g + kGarageH + 10, z0 - 7}, out_front, kLotX1 + 65 - kLotX0 - 40, big});
    s.push_back({SpotKind::ground, {kLotX0 + 110, g, kBoothZ0 + 120}, in_lot, 180, big});
    s.push_back({SpotKind::ground, {kLotX0 + 110, g, z0 - 230}, in_lot, 180, big});
    // bunting across the garage front over the office (the roof's edge has the bulbs, the fence the light strings)
    s.push_back({SpotKind::bunting, {-560, g + 335, z0 - 9}, out_front, 560, big});
    s.push_back({SpotKind::bunting, {10, g + 335, z0 - 9}, out_front, 520, big});
    // the words board hangs under the roadside sign's board, between its legs (seen from the road and the lot)
    s.push_back({SpotKind::banner, {kLotX0 - 210, g + 388, kLotZ0 + 520}, in_lot, 280});
    return s;
}

Model make_lot_dressing(const Scene& lot, const std::string& mechanic, int month, int row2, const std::string& holiday,
                        const LotLooks& looks) {
    Builder b;
    std::vector<Image> tex;
    tex.push_back(brick_image());       // 0
    tex.push_back(chainlink_image());   // 1
    tex.push_back(door_image());        // 2
    tex.push_back(sign_image(sign_text(mechanic), looks.sign, looks.patch));  // 3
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
        wallx(x0, x1, g - 70, g);  // down into the grass, which lies lower than the asphalt
        wallx(x0, dx0, g, top);
        wallx(dx1, x1, g, top);
        wallx(dx0, dx1, dtop, top);
        const float gb = g - 70;
        b.quad({x1, gb, z0}, {x1, gb, z1}, {x1, top, z1}, {x1, top, z0}, 0, (top - gb) / tile, (z1 - z0) / tile, 0);  // sides
        b.quad({x0, gb, z1}, {x0, gb, z0}, {x0, top, z0}, {x0, top, z1}, 0, (top - gb) / tile, (z1 - z0) / tile, 0);
        b.begin("lot:garage:roof", 0.33f, 0.32f, 0.31f);
        b.quad({x0, top, z0}, {x1, top, z0}, {x1, top, z1}, {x0, top, z1});
        if (looks.sign == "gold") b.begin("lot:garage:cap", 0.83f, 0.66f, 0.22f);       // K2: gold trim
        else if (looks.sign == "gas") b.begin("lot:garage:cap", 0.92f, 0.92f, 0.90f);  // U8: gas station white
        else b.begin("lot:garage:cap", 0.62f, 0.60f, 0.57f);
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
        if (looks.sign == "gold") b.begin("lot:garage:signframe", 0.83f, 0.66f, 0.22f);
        else if (looks.sign == "gas") b.begin("lot:garage:signframe", 0.12f, 0.22f, 0.60f);
        else b.begin("lot:garage:signframe", 0.25f, 0.25f, 0.27f);
        b.box({sx0 - 4, sy0 - 4, z0 - 9}, {sx1 + 4, sy1 + 4, z0 - 1});
        if (looks.sign == "gas") {  // an old gas station front: a red and white band under the roof cap
            for (int k = 0; k < 2; ++k) {
                b.begin(k ? "lot:garage:band2" : "lot:garage:band", k ? 0.92f : 0.75f, k ? 0.92f : 0.10f, k ? 0.90f : 0.10f);
                b.box({x0, top - 34 + float(k) * 14, z0 - 4}, {x1, top - 20 + float(k) * 14, z0});
            }
        }
        if (looks.sign == "neon") {  // a neon tube round the sign over the door
            b.begin("lot:garage:neon", 0.5f, 1.6f, 1.9f);
            b.glow();
            b.box({sx0 - 8, sy1 + 2, z0 - 14}, {sx1 + 8, sy1 + 6, z0 - 10});
            b.box({sx0 - 8, sy0 - 6, z0 - 14}, {sx1 + 8, sy0 - 2, z0 - 10});
        }
        if (looks.clock) {  // U12: a round neon clock on the wall between the office window and the big door
            const float cxk = 110, cyk = g + 235, r = 38;
            b.begin("lot:garage:clockface", 0.95f, 0.94f, 0.88f);
            for (int k = 0; k < 16; ++k) {
                const float a0 = 6.2831853f * float(k) / 16, a1 = 6.2831853f * float(k + 1) / 16;
                b.quad({cxk, cyk, z0 - 6}, {cxk + r * std::cos(a1), cyk + r * std::sin(a1), z0 - 6}, {cxk + r * std::cos(a1), cyk + r * std::sin(a1), z0 - 6},
                       {cxk + r * std::cos(a0), cyk + r * std::sin(a0), z0 - 6});
            }
            b.begin("lot:garage:clockneon", 1.9f, 0.45f, 0.35f);
            b.glow();
            for (int k = 0; k < 24; ++k) {
                const float a = 6.2831853f * float(k) / 24;
                const float x = cxk + (r + 4) * std::cos(a), y = cyk + (r + 4) * std::sin(a);
                b.box({x - 3, y - 3, z0 - 9}, {x + 3, y + 3, z0 - 5});
            }
            b.begin("lot:garage:clockhands", 0.08f, 0.08f, 0.10f);
            b.box({cxk - 2, cyk - 2, z0 - 8}, {cxk + 2, cyk + 26, z0 - 7});    // twelve
            b.box({cxk - 2, cyk - 2, z0 - 8}, {cxk + 20, cyk + 2, z0 - 7});    // three: a quarter past twelve
        }
        if (looks.pump) {  // U12: a vintage gas pump by the wall, a lit glass globe on top
            const float px = 10, pz = z0 - 34;
            b.begin("lot:garage:pumpbase", 0.20f, 0.20f, 0.22f);
            b.box({px - 26, g, pz - 20}, {px + 26, g + 8, pz + 20});
            b.begin("lot:garage:pump", 0.78f, 0.12f, 0.10f);
            b.shiny();
            b.box({px - 20, g + 8, pz - 15}, {px + 20, g + 150, pz + 15});
            b.begin("lot:garage:pumpdial", 0.95f, 0.94f, 0.88f);
            b.box({px - 13, g + 96, pz - 16}, {px + 13, g + 132, pz - 15});
            b.begin("lot:garage:pumphose", 0.08f, 0.08f, 0.09f);
            b.box({px + 20, g + 40, pz - 3}, {px + 24, g + 110, pz + 3});
            b.begin("lot:garage:pumpglobe", 1.7f, 1.6f, 1.3f);
            b.glow();
            b.cylinder({px, g + 150, pz}, 13, 22, 14);
        }
        b.begin("lot:garage:doorlamp", 0.25f, 0.25f, 0.27f);
        b.box({-525, g + 225, z0 - 18}, {-505, g + 232, z0});
        b.begin("lot:garage:doorbulb", 1.3f, 1.2f, 0.95f);
        b.glow();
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
        b.glow();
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

    // Painted slot numbers on the asphalt, at the lane end of each space, reading from the lane
    {
        b.begin("lot:numbers:paint", 1, 1, 1, 4);
        const int n = int(slots.size());
        for (int k = 0; k < n; ++k) {
            const float cz = slots[size_t(k)]->center.z, x0 = 268, x1 = 330, y = g + 0.6f;
            const float u0 = float(k) / float(n), u1 = float(k + 1) / float(n);
            b.quad({x1, y, cz - 46}, {x1, y, cz + 46}, {x0, y, cz + 46}, {x0, y, cz - 46}, u0, 0, u1, 1);
        }
    }

    // A steel carport over the three spaces at the booth end (the way the lot camera looks): posts, beams and a ribbed galvanized roof
    // that falls a little toward the brick wall
    // xl: the edge over the lane (higher), xb: the back edge (lower); group "carport", "carport2", ...
    auto carport = [&](const std::string& group, float xl, float xb, float z0, float z1) {
        const float s = xb > xl ? 1.0f : -1.0f, ylo = g + 238, yhi = g + 262;
        auto roof_y = [&](float x) { return yhi + (ylo - yhi) * (x - xl) / (xb - xl); };
        const std::string n = "lot:" + group + ":";
        b.begin(n + "posts", 0.56f, 0.57f, 0.58f);
        b.shiny();
        for (float x : {xl + 8 * s, xb - 8 * s})
            for (float z = z0 + 8; z <= z1 - 8 + 1; z += (z1 - z0 - 16) / 3) b.box({x - 5, g, z - 5}, {x + 5, roof_y(x) - 6, z + 5});
        b.begin(n + "beams", 0.50f, 0.51f, 0.53f);
        for (float x : {xl + 8 * s, xb - 8 * s}) b.box({x - 6, roof_y(x) - 14, z0}, {x + 6, roof_y(x) - 4, z1});
        b.begin(n + "roof", 0.66f, 0.67f, 0.68f);
        b.shiny();
        const float ea = xl - 20 * s, eb = xb + 6 * s;  // roof edges, past the beams
        const int ribs = int((z1 - z0) / 24);
        for (int k = 0; k <= ribs; ++k) {  // corrugated: a raised rib every 24 units across the sheet
            const float z = z0 + (z1 - z0) * float(k) / float(std::max(1, ribs));
            b.quad({ea, roof_y(ea) + 1.5f, z - 4}, {ea, roof_y(ea) + 1.5f, z + 4}, {eb, roof_y(eb) + 1.5f, z + 4}, {eb, roof_y(eb) + 1.5f, z - 4});
        }
        b.begin(n + "sheet", 0.58f, 0.59f, 0.60f);
        b.quad({ea, roof_y(ea), z0}, {ea, roof_y(ea), z1}, {eb, roof_y(eb), z1}, {eb, roof_y(eb), z0});
        b.box({std::min(ea - 2 * s, ea + 2 * s), roof_y(ea) - 6, z0}, {std::max(ea - 2 * s, ea + 2 * s), roof_y(ea) + 2, z1});  // drip edge, lane side
    };
    {
        static const char* groups[3] = {"carport", "carport2", "carport3"};
        const auto ports = lot_carports(lot, row2);
        for (size_t k = 0; k < ports.size() && k < 3; ++k) carport(groups[k], ports[k].xl, ports[k].xb, ports[k].z0, ports[k].z1);
    }

    // The field beyond the brick wall: a tiling grass picture in the colors of the scene's own grass, so it stays
    // sharp close up (the original stretches one picture over the whole field)
    {
        Image grass;
        if (field_grass_image(lot, grass)) {
            tex.push_back(std::move(grass));
            const int t = int(tex.size()) - 1;
            b.begin("lot:field:grass", 1, 1, 1, t);
            const float y = -67.0f, x0 = kLotX1 + 66, x1 = 6000, z0 = -6000, z1 = 6000, tile = 900;
            b.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0}, x0 / tile, z1 / tile, x1 / tile, z0 / tile);
        }
    }

    // Far off all round (the lot used to end in sky): a ring of trees, farm buildings, a water tower and telephone
    // poles, hazy with distance, on a band that stands up at the edge of the fields (make_lot_surroundings)
    {
        tex.push_back(backdrop_image(month));
        const int t = int(tex.size()) - 1;
        b.begin("lot:far:backdrop", 1, 1, 1, t);
        const int segs = 64;
        const float r = kFarRadius, y0 = kGround - 70, y1 = y0 + kFarHeight;
        for (int i = 0; i < segs; ++i) {
            const float a0 = 6.2831853f * float(i) / segs, a1 = 6.2831853f * float(i + 1) / segs;
            const float u0 = 2.0f * float(i) / segs, u1 = 2.0f * float(i + 1) / segs;  // the picture twice round
            const Vec3 p0{kFarCentreX + std::cos(a0) * r, y0, kFarCentreZ + std::sin(a0) * r};
            const Vec3 p1{kFarCentreX + std::cos(a1) * r, y0, kFarCentreZ + std::sin(a1) * r};
            const Vec3 q0{p0.x, y1, p0.z}, q1{p1.x, y1, p1.z};
            // mostly up with a little toward the lot, so the side facing the camera is always the lit one
            const Vec3 n0 = normalize(Vec3{-std::cos(a0) * 0.25f, 1, -std::sin(a0) * 0.25f});
            const Vec3 n1 = normalize(Vec3{-std::cos(a1) * 0.25f, 1, -std::sin(a1) * 0.25f});
            b.vert(p0, n0, u0, 1); b.vert(p1, n1, u1, 1); b.vert(q1, n1, u1, 0);
            b.vert(p0, n0, u0, 1); b.vert(q1, n1, u1, 0); b.vert(q0, n0, u0, 0);
        }
    }

    // String lights, one string per side from lamp pole to lamp pole (never across the lot, so they never cross),
    // and a tall roadside sign with the shop name by the lot entrance, its lamps lit
    {
        // string lights: one string per side, pole to pole along the brick wall and post to post along the fence
        // the fence side, and along the brick wall pole to pole ("lot:wlights", left out while the camera stands
        // out past the wall, where it would hang right in front of it: lot_dressing_hidden)
        std::vector<std::vector<Vec3>> rows(2);
        for (float z : kFencePostZ) rows[0].push_back({kLotX0 + 14, kPoleTop - 40, z});
        for (float z : kPoleZ) rows[1].push_back({kPoleX - 12, kPoleTop - 40, z});
        static const char* groups[2] = {"lot:lights:", "lot:wlights:"};
        for (int r = 0; r < 2; ++r) {
            const auto& row = rows[size_t(r)];
            const std::string gname = groups[r];
            b.begin(gname + "wire", 0.12f, 0.12f, 0.12f);
            std::vector<Vec3> bulbs;
            for (size_t s2 = 0; s2 + 1 < row.size(); ++s2) {
                const Vec3 a = row[s2], c = row[s2 + 1];
                const float len = std::fabs(c.z - a.z);
                const int n = std::max(4, int(len / 12));
                auto at = [&](float t) { return Vec3{a.x, a.y - 90 * 4 * t * (1 - t), a.z + (c.z - a.z) * t}; };
                for (int i = 0; i < n; ++i) {
                    const Vec3 p0 = at(float(i) / n), p1 = at(float(i + 1) / n);
                    b.box({p0.x - 0.8f, std::min(p0.y, p1.y) - 0.8f, std::min(p0.z, p1.z)}, {p0.x + 0.8f, std::max(p0.y, p1.y) + 0.8f, std::max(p0.z, p1.z)});
                }
                const int nb = std::max(3, int(len / 45));
                for (int i = 1; i < nb; ++i) bulbs.push_back(at(float(i) / nb));
            }
            b.begin(gname + "socket", 0.10f, 0.10f, 0.10f);
            for (const Vec3& p : bulbs) b.box({p.x - 3, p.y - 6, p.z - 3}, {p.x + 3, p.y, p.z + 3});
            if (holiday.empty()) {
                b.begin(gname + "bulb", 1.9f, 1.55f, 0.85f);
                b.glow();
                for (const Vec3& p : bulbs) b.box({p.x - 5.5f, p.y - 18, p.z - 5.5f}, {p.x + 5.5f, p.y - 5, p.z + 5.5f});
            } else {  // a holiday: the same bulbs in the holiday's colors, four by turns
                const auto cols = holidaydeco::bulb_colors(holiday);
                for (size_t c = 0; c < 4; ++c) {
                    b.begin(gname + "bulb" + (c ? std::to_string(c) : std::string()), cols[c].x * 1.8f, cols[c].y * 1.8f, cols[c].z * 1.8f);
                    b.glow();
                    for (size_t i = c; i < bulbs.size(); i += 4) {
                        const Vec3& p = bulbs[i];
                        b.box({p.x - 5.5f, p.y - 18, p.z - 5.5f}, {p.x + 5.5f, p.y - 5, p.z + 5.5f});
                    }
                }
            }
        }
        // roadside sign: two steel legs, a big board with the shop name, a lamp bar on top
        const float sx = kLotX0 - 220, sz = kLotZ0 + 520, legy = g + 400, w = 420, h = 170;
        b.begin("lot:roadsign:legs", 0.45f, 0.46f, 0.48f);
        b.shiny();
        b.cylinder({sx, g - 60, sz - w * 0.35f}, 7, legy - g + 60 + h, 10);
        b.cylinder({sx, g - 60, sz + w * 0.35f}, 7, legy - g + 60 + h, 10);
        if (looks.sign == "gold") b.begin("lot:roadsign:frame", 0.83f, 0.66f, 0.22f);
        else if (looks.sign == "gas") b.begin("lot:roadsign:frame", 0.12f, 0.22f, 0.60f);
        else if (looks.sign == "neon") b.begin("lot:roadsign:frame", 0.10f, 0.10f, 0.12f);
        else b.begin("lot:roadsign:frame", 0.55f, 0.18f, 0.14f);
        b.box({sx - 8, legy - 8, sz - w / 2 - 8}, {sx + 8, legy + h + 8, sz + w / 2 + 8});
        b.begin("lot:roadsign:board", 1, 1, 1, 3);
        b.quad({sx + 9, legy, sz - w / 2}, {sx + 9, legy, sz + w / 2}, {sx + 9, legy + h, sz + w / 2}, {sx + 9, legy + h, sz - w / 2}, 1, 1, 0, 0);
        b.quad({sx - 9, legy, sz + w / 2}, {sx - 9, legy, sz - w / 2}, {sx - 9, legy + h, sz - w / 2}, {sx - 9, legy + h, sz + w / 2}, 1, 1, 0, 0);
        if (looks.sign == "neon") {  // neon tubes round both faces of the board
            b.begin("lot:roadsign:neon", 0.5f, 1.6f, 1.9f);
            b.glow();
            for (float fx : {sx + 11.0f, sx - 13.0f}) {
                b.box({fx, legy - 4, sz - w / 2 - 4}, {fx + 2, legy, sz + w / 2 + 4});
                b.box({fx, legy + h, sz - w / 2 - 4}, {fx + 2, legy + h + 4, sz + w / 2 + 4});
                b.box({fx, legy, sz - w / 2 - 4}, {fx + 2, legy + h, sz - w / 2});
                b.box({fx, legy, sz + w / 2}, {fx + 2, legy + h, sz + w / 2 + 4});
            }
        }
        if (looks.tow) {  // U12: an old tow truck parked on the grass by the garage's side wall, boom and hook out back
            const float tx = kLotX0 - 150, tz = kGarageZ0 + 260, gy = g - 4;
            auto wheel = [&](float z, float xs) {  // a wheel on its side, facing x
                b.begin("lot:tow:tire", 0.08f, 0.08f, 0.08f);
                for (int k = 0; k < 14; ++k) {
                    const float a0 = 6.2831853f * float(k) / 14, a1 = 6.2831853f * float(k + 1) / 14, r = 34;
                    const Vec3 p0{xs, gy + r + r * std::sin(a0), z + r * std::cos(a0)}, p1{xs, gy + r + r * std::sin(a1), z + r * std::cos(a1)};
                    b.quad({xs, gy + r, z}, p0, p1, p1);
                }
            };
            b.begin("lot:tow:body", 0.18f, 0.32f, 0.22f);
            b.box({tx - 70, gy + 34, tz - 260}, {tx + 70, gy + 90, tz + 250});   // frame and bed
            b.box({tx - 72, gy + 60, tz - 260}, {tx + 72, gy + 140, tz - 130});  // hood
            b.box({tx - 74, gy + 60, tz - 130}, {tx + 74, gy + 220, tz - 20});   // cab
            b.begin("lot:tow:glass", 0.20f, 0.26f, 0.32f);
            b.shiny();
            b.box({tx - 75, gy + 150, tz - 122}, {tx + 75, gy + 205, tz - 60});
            b.begin("lot:tow:chrome", 0.80f, 0.80f, 0.82f);
            b.shiny();
            b.box({tx - 66, gy + 50, tz - 272}, {tx + 66, gy + 64, tz - 260});   // bumper
            b.box({tx - 50, gy + 70, tz - 264}, {tx + 50, gy + 130, tz - 260});  // grille
            b.begin("lot:tow:boom", 0.70f, 0.55f, 0.12f);
            b.box({tx - 8, gy + 90, tz + 40}, {tx + 8, gy + 250, tz + 60});      // the boom post
            b.box({tx - 6, gy + 236, tz + 60}, {tx + 6, gy + 250, tz + 270});    // the arm out back
            b.begin("lot:tow:chain", 0.30f, 0.30f, 0.32f);
            b.box({tx - 2, gy + 120, tz + 262}, {tx + 2, gy + 236, tz + 266});
            b.box({tx - 7, gy + 110, tz + 258}, {tx + 7, gy + 122, tz + 270});  // hook
            for (float z : {tz - 190.0f, tz + 160.0f})
                for (float xs : {tx - 72.0f, tx + 72.0f}) wheel(z, xs);
        }
        b.begin("lot:roadsign:lamps", 1.3f, 1.2f, 0.95f);
        b.glow();
        for (int k = 0; k < 3; ++k) {
            const float z = sz - w / 3 + k * w / 3;
            b.box({sx - 30, legy + h + 10, z - 10}, {sx + 30, legy + h + 16, z + 10});
        }
    }

    // The season: leaves blown against the fence and wall in autumn, snow banked along them in winter
    if (month == 10 || month == 11) {
        Rng r{uint32_t(500 + month)};
        const float cols[4][3] = {{0.62f, 0.30f, 0.10f}, {0.55f, 0.42f, 0.12f}, {0.45f, 0.20f, 0.08f}, {0.66f, 0.50f, 0.18f}};
        for (int c = 0; c < 4; ++c) {
            b.begin("lot:leaves:" + std::to_string(c), cols[c][0], cols[c][1], cols[c][2]);
            for (int k = 0; k < 260; ++k) {
                const bool fence = r.next() < 0.55f;  // against the fence, else the brick wall, a few out in the lot
                const bool loose = r.next() < 0.18f;
                float x = fence ? kLotX0 + 4 + std::pow(r.next(), 2.0f) * 160 : kLotX1 - 4 - std::pow(r.next(), 2.0f) * 140;
                if (loose) x = kLotX0 + r.next() * (kLotX1 - kLotX0);
                const float z = kLotZ0 + r.next() * (kGarageZ0 - kLotZ0), a = r.next() * 6.283f, sz = 5 + r.next() * 4;
                const float y = g + 0.4f + r.next() * 0.3f;
                const Vec3 u{std::cos(a) * sz, 0, std::sin(a) * sz}, v{-std::sin(a) * sz * 0.6f, 0, std::cos(a) * sz * 0.6f};
                const Vec3 c0{x, y, z};
                b.quad(c0 - u - v, c0 + u - v, c0 + u + v, c0 - u + v);
            }
        }
    }
    if (season_snow(month) > 0) {
        Rng r{uint32_t(900 + month)};
        b.begin("lot:snow:banks", 0.88f, 0.90f, 0.94f);
        auto bank = [&](float x0, float x1, float za, float zb) {  // lumpy drifts along a line
            for (float z = za; z < zb; z += 60 + r.next() * 40) {
                const float h = 8 + r.next() * 14, w = 25 + r.next() * 35, len = 50 + r.next() * 50;
                const float x = x0 + (x1 - x0) * r.next() * 0.3f;
                b.box({std::min(x, x + (x1 - x0) * 0.2f) - w * 0.2f, g, z}, {std::max(x, x + (x1 - x0) * 0.2f) + w * 0.6f, g + h, z + len});
            }
        };
        bank(kLotX0 + 2, kLotX0 + 60, kLotZ0, kGarageZ0 - 20);
        bank(kLotX1 - 50, kLotX1 - 2, kLotZ0, kGarageZ0 - 20);
        b.begin("lot:snow:roofs", 0.90f, 0.92f, 0.96f);  // snow on the garage roof and the booth
        b.box({kLotX0 - 4, g + kGarageH + 0.5f, kGarageZ0 + 10}, {kLotX1 + 61, g + kGarageH + 9, kGarageZ1});
        b.box({kBoothX0 - 14, g + kBoothH + 12, kBoothZ0 - 14}, {kBoothX1 + 14, g + kBoothH + 20, kBoothZ1 + 14});
        const auto snow_ports = lot_carports(lot, row2);
        static const char* snow_groups[3] = {"lot:carport:snow", "lot:carport2:snow", "lot:carport3:snow"};
        for (size_t k = 0; k < snow_ports.size() && k < 3; ++k) {  // and on the carport roofs (as their sheet falls to the back)
            const auto& p = snow_ports[k];
            b.begin(snow_groups[k], 0.90f, 0.92f, 0.96f);
            const float s0 = p.xb > p.xl ? 1.0f : -1.0f, ea = p.xl - 20 * s0, eb = p.xb + 6 * s0;
            auto ry = [&](float x) { return g + 262 + (238 - 262) * (x - p.xl) / (p.xb - p.xl) + 4; };
            b.quad({ea, ry(ea), p.z0 + 4}, {ea, ry(ea), p.z1 - 4}, {eb, ry(eb), p.z1 - 4}, {eb, ry(eb), p.z0 + 4});
            b.box({std::min(ea, eb), ry(ea) - 3, p.z0 + 4}, {std::max(ea, eb), ry(eb) - 3 + 1, p.z0 + 6});
        }
    }

    add_lot_trailer(b, tex, kLotTrailerCentre);  // parked on the neighbor's grass, outside the fence
    if (!holiday.empty()) holidaydeco::add(b, tex, "lot", holiday, lot_holiday_spots(), 7);
    if (holiday == "christmas") {
        // the Sleigh's landing (Shafted by Santa): two runner tracks pressed into the lot's snow that start out of
        // nowhere along the fence aisle, a gentle S on the way in, with reindeer hoofprints out ahead of them
        b.begin("lot:holiday:sleightracks", 0.60f, 0.64f, 0.72f);
        const float y = g + 0.6f, z_land = -2550, z_stop = -650;
        auto mid_x = [&](float z) { return -600.0f + 45.0f * std::sin((z - z_land) / (z_stop - z_land) * 3.14159f); };
        const int n = 40;
        for (int i = 0; i < n; ++i) {
            const float za = z_land + (z_stop - z_land) * float(i) / n, zb = z_land + (z_stop - z_land) * float(i + 1) / n;
            for (float side : {-46.0f, 46.0f}) {
                const float xa = mid_x(za) + side, xb = mid_x(zb) + side, w = 4.5f;
                b.quad({xa - w, y, za}, {xa + w, y, za}, {xb + w, y, zb}, {xb - w, y, zb});
            }
        }
        b.begin("lot:holiday:hoofprints", 0.56f, 0.60f, 0.68f);
        for (float z = z_land + 260; z < z_stop + 520; z += 46) {  // the team runs a few strides past where the sleigh stops
            const float x = mid_x(std::min(z, z_stop)), wob = (int(z) / 46 % 2) ? 9.0f : -9.0f;
            for (float lane : {-30.0f, 30.0f})
                b.box({x + lane + wob - 5, y, z - 7}, {x + lane + wob + 5, y + 0.2f, z + 7});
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
    if (eye.x > kLotX1 - 250) hide_group("wlights");  // the camera out past the brick wall (the first row's view)
    for (const char* group : {"carport", "carport2", "carport3"}) {  // a carport, when the camera is under its roof
        Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        const std::string sheet = std::string("lot:") + group + ":sheet";
        for (const auto& p : dressing.parts)
            if (p.node == sheet)
                for (uint32_t i = p.first; i < p.first + p.count; ++i) {
                    const auto& v = dressing.vertices[i];
                    lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
                    hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
                }
        if (lo.x <= hi.x && eye.x > lo.x - 40 && eye.x < hi.x + 40 && eye.z > lo.z - 40 && eye.z < hi.z + 40 && eye.y < hi.y + 10)
            hide_group(group);
    }
    if (eye.x > kBoothX0 - 30 && eye.x < kBoothX1 + 30 && eye.z > kBoothZ0 - 30 && eye.z < kBoothZ1 + 30) hide_group("booth");
}

}  // namespace gh

// ---------------------------------------------------------------------------------------------------------
// Auction stage dressing

namespace gh {
namespace {

using namespace outdoor;

Image plank_image() {  // used when the stage's own texture isn't there
    const int n = 128;
    Image im = blank(n, n);
    Noise grain(32, 61);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            float k = 0.85f + 0.15f * grain.at(i / float(n) * 4, j / float(n) * 0.5f);
            if (j % 32 < 2) k *= 0.6f;
            put(im, i, j, 0.78f * k, 0.66f * k, 0.48f * k);
        }
    return im;
}

Image banner_image(const std::string& text) {  // deep red cloth, cream letters, a cream hem top and bottom
    const int w = 512, h = 96;
    Image im = blank(w, h);
    Noise weave(128, 71), fold(6, 73);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            float k = 0.9f + 0.06f * weave.at((i + 0.5f) / w, (j + 0.5f) / h) + 0.08f * (fold.at(i / float(w), 0.3f) - 0.5f);
            bool hem = j < 7 || j >= h - 7;
            if (hem) put(im, i, j, 0.88f * k, 0.82f * k, 0.66f * k);
            else put(im, i, j, 0.52f * k, 0.10f * k, 0.08f * k);
        }
    int px = 10;
    while (px > 3 && text_width(text, px) > w - 60) --px;
    paint_text_soft(im, text, (w - text_width(text, px)) / 2, (h - 7 * px) / 2, px, 0.92f, 0.86f, 0.68f);
    return im;
}

Image chalkboard(const std::string& top, const std::string& bottom, int top_px, int bottom_px) {
    const int w = 128, h = 128;
    Image im = blank(w, h);
    Noise smudge(16, 83);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            float k = 0.9f + 0.2f * smudge.at(i / float(w), j / float(h));
            bool frame = i < 8 || j < 8 || i >= w - 8 || j >= h - 8;
            if (frame) put(im, i, j, 0.46f, 0.33f, 0.20f);
            else put(im, i, j, 0.13f * k, 0.16f * k, 0.14f * k);
        }
    while (top_px > 2 && text_width(top, top_px) > w - 24) --top_px;
    while (bottom_px > 2 && text_width(bottom, bottom_px) > w - 24) --bottom_px;
    if (bottom.empty()) {
        paint_text_soft(im, top, (w - text_width(top, top_px)) / 2, (h - 7 * top_px) / 2, top_px, 0.92f, 0.90f, 0.82f);
        return im;
    }
    paint_text_soft(im, top, (w - text_width(top, top_px)) / 2, 20, top_px, 0.85f, 0.85f, 0.80f);
    paint_text_soft(im, bottom, (w - text_width(bottom, bottom_px)) / 2, 68, bottom_px, 0.92f, 0.90f, 0.82f);
    return im;
}

Image placard_image(int lot) {  // chalkboard on an easel: LOT and the number in chalk
    std::string n = std::to_string(std::clamp(lot, 1, 999));
    return chalkboard("LOT", n, 5, n.size() > 2 ? 5 : 7);
}

Image paddle_image(int number) {  // a bidder's paddle: cream card, black number, round, transparent corners
    const int n = 64;
    Image im = blank(n, n, 0);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float dx = (i + 0.5f) / n - 0.5f, dy = (j + 0.5f) / n - 0.5f, r = std::sqrt(dx * dx + dy * dy);
            if (r > 0.49f) continue;
            if (r > 0.44f) put(im, i, j, 0.55f, 0.10f, 0.08f);
            else put(im, i, j, 0.92f, 0.88f, 0.76f);
        }
    const std::string t = std::to_string(number);
    int px = 3;
    while (px > 1 && text_width(t, px) > n - 16) --px;
    paint_text(im, t, (n - text_width(t, px)) / 2, (n - 7 * px) / 2, px, 0.08f, 0.08f, 0.08f);
    return im;
}

}  // namespace

Model make_parts_crate(const Image* plank, int parts) {
    Builder b;
    const float w = 170, d = 110, h = 62, t = 5;
    b.begin("crate:boards", 0.92f, 0.82f, 0.66f, 0);
    auto wall = [&](Vec3 a, Vec3 c, float hh) {  // one side, planks along it (outside and inside faces)
        const float L = length(c - a);
        b.quad(a, c, c + Vec3{0, hh, 0}, a + Vec3{0, hh, 0}, 0, hh / 64, L / 64, 0);
        b.quad(c, a, a + Vec3{0, hh, 0}, c + Vec3{0, hh, 0}, 0, hh / 64, L / 64, 0);
    };
    wall({-w / 2, 0, -d / 2}, {w / 2, 0, -d / 2}, h);
    wall({w / 2, 0, d / 2}, {-w / 2, 0, d / 2}, h);
    wall({-w / 2, 0, d / 2}, {-w / 2, 0, -d / 2}, h);
    wall({w / 2, 0, -d / 2}, {w / 2, 0, d / 2}, h);
    b.quad({-w / 2, 2, d / 2}, {w / 2, 2, d / 2}, {w / 2, 2, -d / 2}, {-w / 2, 2, -d / 2}, 0, 0, w / 64, d / 64);
    b.begin("crate:battens", 0.55f, 0.40f, 0.26f);  // dark corner posts and a rim
    for (float x : {-w / 2, w / 2})
        for (float z : {-d / 2, d / 2}) b.box({x - t, 0, z - t}, {x + t, h + 2, z + t});
    b.box({-w / 2 - t, h - 6, -d / 2 - t}, {w / 2 + t, h, -d / 2 + 1});
    b.box({-w / 2 - t, h - 6, d / 2 - 1}, {w / 2 + t, h, d / 2 + t});
    // a heap of parts showing over the top: a tire, a drum, a hood panel, boxes; more parts, more of the heap
    const int n = std::clamp(parts, 1, 12);
    uint32_t seed = 7;
    auto r = [&]() { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / 16777216.0f; };
    for (int i = 0; i < n; ++i) {
        const float x = -w / 2 + 22 + r() * (w - 44), z = -d / 2 + 20 + r() * (d - 40), y = h - 24 + r() * 14 + float(i / 4) * 6;
        switch (i % 4) {
        case 0:
            b.begin("crate:tire", 0.10f, 0.10f, 0.10f);
            b.cylinder({x, y, z}, 26, 16, 20, 14);
            b.cylinder({x, y, z}, 14, 14, 16);
            break;
        case 1:
            b.begin("crate:steel", 0.55f, 0.56f, 0.58f);
            b.shiny();
            b.cylinder({x, y, z}, 13, 26, 14);
            break;
        case 2:
            b.begin("crate:panel", 0.62f, 0.15f, 0.10f);
            b.shiny();
            b.quad({x - 34, y + 22, z - 20}, {x + 34, y + 30, z - 20}, {x + 34, y + 18, z + 22}, {x - 34, y + 10, z + 22});
            b.quad({x + 34, y + 30, z - 20}, {x - 34, y + 22, z - 20}, {x - 34, y + 10, z + 22}, {x + 34, y + 18, z + 22});
            break;
        default:
            b.begin("crate:box", 0.30f, 0.30f, 0.32f);
            b.box({x - 14, y, z - 10}, {x + 14, y + 20, z + 10});
            break;
        }
    }
    Model m = b.finish("crate");
    m.textures.push_back(plank && plank->width > 0 ? *plank : plank_image());
    return m;
}

Model make_turntable(float radius, float height, const Image* plank) {
    Builder b;
    b.begin("stage:turntable:top", 1, 1, 1, 0);
    const int segs = 48;
    for (int i = 0; i < segs; ++i) {  // the top, planks running across it (uv in world units / 64)
        float a0 = 6.2831853f * i / segs, a1 = 6.2831853f * (i + 1) / segs;
        Vec3 c{0, height, 0}, p0{radius * std::cos(a0), height, radius * std::sin(a0)}, p1{radius * std::cos(a1), height, radius * std::sin(a1)};
        b.vert(c, {0, 1, 0}, 0.5f, 0.5f);
        b.vert(p1, {0, 1, 0}, 0.5f + p1.x / 128.0f, 0.5f + p1.z / 128.0f);
        b.vert(p0, {0, 1, 0}, 0.5f + p0.x / 128.0f, 0.5f + p0.z / 128.0f);
    }
    b.begin("stage:turntable:rim", 0.30f, 0.22f, 0.15f);
    for (int i = 0; i < segs; ++i) {
        float a0 = 6.2831853f * i / segs, a1 = 6.2831853f * (i + 1) / segs;
        Vec3 d0{std::cos(a0), 0, std::sin(a0)}, d1{std::cos(a1), 0, std::sin(a1)};
        Vec3 b0 = d0 * radius, b1 = d1 * radius, t0 = b0 + Vec3{0, height, 0}, t1 = b1 + Vec3{0, height, 0};
        b.vert(b0, d0, 0, 1); b.vert(b1, d1, 0, 1); b.vert(t1, d1, 0, 0);
        b.vert(b0, d0, 0, 1); b.vert(t1, d1, 0, 0); b.vert(t0, d0, 0, 0);
    }
    b.begin("stage:turntable:ring", 0.70f, 0.62f, 0.38f);  // a brass strip round the top edge
    b.shiny();
    b.cylinder({0, height, 0}, radius, 0.8f, segs, radius - 3);
    Model m = b.finish("turntable");
    m.textures.push_back(plank && plank->width > 0 ? *plank : plank_image());
    return m;
}

Image concrete_image() {  // poured concrete, a saw-cut joint round each tile, faint stains
    const int n = 256;
    Image im = blank(n, n);
    Noise fine(64, 201), blot(6, 203);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float u = (i + 0.5f) / n, v = (j + 0.5f) / n;
            float k = 0.62f + 0.08f * fine.at(u, v) + 0.07f * blot.at(u, v);
            if (i < 2 || j < 2) k *= 0.72f;
            put(im, i, j, k, k * 0.99f, k * 0.95f);
        }
    return im;
}

Image dirt_image() {  // packed dirt and gravel, like the painted ground under the chairs
    const int n = 256;
    Image im = blank(n, n);
    Noise patch(5, 211), mid(20, 212), fine(96, 213);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float u = (i + 0.5f) / n, v = (j + 0.5f) / n;
            const float k = 0.55f + 0.25f * mid.at(u, v) + 0.30f * (fine.at(u, v) - 0.5f);
            const float g = patch.at(u, v);
            put(im, i, j, (0.62f + 0.10f * g) * k, (0.48f + 0.06f * g) * k, (0.32f - 0.04f * g) * k);
        }
    return im;
}

Image canvas_image() {  // red and cream tent stripes, a little weave
    const int n = 128;
    Image im = blank(n, n);
    Noise weave(64, 221);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float k = 0.92f + 0.08f * weave.at((i + 0.5f) / n, (j + 0.5f) / n);
            if ((i / 32) % 2 == 0) put(im, i, j, 0.70f * k, 0.13f * k, 0.11f * k);
            else put(im, i, j, 0.90f * k, 0.86f * k, 0.74f * k);
        }
    return im;
}

Image carpet_image() {  // deep red carpet
    const int n = 128;
    Image im = blank(n, n);
    Noise fine(64, 231), mid(12, 232);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float u = (i + 0.5f) / n, v = (j + 0.5f) / n;
            const float k = 0.80f + 0.12f * fine.at(u, v) + 0.08f * mid.at(u, v);
            put(im, i, j, 0.42f * k, 0.08f * k, 0.09f * k);
        }
    return im;
}

Image hall_wall_image() {  // a hall's back wall: gray steel panels with ribs
    const int n = 128;
    Image im = blank(n, n);
    Noise fine(48, 241);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            float k = 0.36f + 0.04f * fine.at((i + 0.5f) / n, (j + 0.5f) / n);
            const int r = i % 32;
            if (r < 3) k *= 0.7f;
            else if (r < 6) k *= 1.15f;
            put(im, i, j, k, k * 1.02f, k * 1.06f);
        }
    return im;
}

Model make_stage_dressing(Vec3 center, float radius, float car_height, int lot_number, const Image* plank,
                          const std::string& banner, const std::string& holiday) {
    Builder b;
    std::vector<Image> tex;
    tex.push_back(plank && plank->width > 0 ? *plank : plank_image());  // 0
    tex.push_back(banner_image(banner));                              // 1
    tex.push_back(placard_image(lot_number));                           // 2
    tex.push_back(chalkboard("GOING", "ONCE", 5, 5));                   // 3.. the calls, in kStageCalls order
    tex.push_back(chalkboard("GOING", "TWICE", 5, 5));
    tex.push_back(chalkboard("SOLD!", "", 7, 0));
    tex.push_back(chalkboard("NO", "SALE", 5, 5));
    const float y = center.y, cx = center.x, cz = center.z;

    // The stage goes on back behind the original's (same planks, same height), wide enough for any view
    // The setting round the stage: an auction hall (Fett's pick, 2026-12-12). GH_STAGE_STYLE=tent|wood (tests) shows
    // the other mockups.
    const char* style_env = std::getenv("GH_STAGE_STYLE");
    const std::string style = style_env ? style_env : "hall";  // the hall Fett chose; tent and wood stay for tests
    const float bz0 = cz - radius - 40, btop0 = y + std::max(car_height + 150, 230.0f);
    if (style == "tent") {
        tex.push_back(concrete_image()); const int tc = int(tex.size()) - 1;
        tex.push_back(dirt_image()); const int td = int(tex.size()) - 1;
        tex.push_back(canvas_image()); const int tv = int(tex.size()) - 1;
        b.begin("stage:dirt", 1, 1, 1, td);
        b.quad({-6000, y - 1.0f, 3000}, {6000, y - 1.0f, 3000}, {6000, y - 1.0f, -6000}, {-6000, y - 1.0f, -6000}, -6000 / 300.0f, 3000 / 300.0f, 6000 / 300.0f, -6000 / 300.0f);
        const float px0 = -560, px1 = 560, pz1 = -120, pz0 = bz0 - 180;
        b.begin("stage:pad", 1, 1, 1, tc);
        b.quad({px0, y + 0.4f, pz1}, {px1, y + 0.4f, pz1}, {px1, y + 0.4f, pz0}, {px0, y + 0.4f, pz0}, px0 / 160, pz1 / 160, px1 / 160, pz0 / 160);
        b.box({px0, y - 1, pz1 - 2}, {px1, y + 0.4f, pz1 + 6});  // the pad's front lip
        const float eave = btop0 + 45, ridge = eave + 130, zm = (pz0 + pz1) * 0.5f;
        b.begin("stage:tentpoles", 0.80f, 0.80f, 0.82f);
        for (float px : {px0 + 20, 0.0f, px1 - 20})
            for (float pz : {pz0 + 20, pz1 - 20})
                if (px != 0.0f || pz < zm) b.cylinder({px, y, pz}, 4, eave - y, 8);  // no pole in front of the car
        b.begin("stage:canvas", 1, 1, 1, tv);
        const float ox = 40, oz = 40;  // the roof overhangs the poles
        b.quad({px0 - ox, eave, pz1 + oz}, {px1 + ox, eave, pz1 + oz}, {px1 + ox, ridge, zm}, {px0 - ox, ridge, zm}, px0 / 64, 0, px1 / 64, 1);
        b.quad({px1 + ox, eave, pz0 - oz}, {px0 - ox, eave, pz0 - oz}, {px0 - ox, ridge, zm}, {px1 + ox, ridge, zm}, px1 / 64, 0, px0 / 64, 1);
        b.quad({px0 - ox, eave - 26, pz1 + oz}, {px1 + ox, eave - 26, pz1 + oz}, {px1 + ox, eave, pz1 + oz}, {px0 - ox, eave, pz1 + oz}, px0 / 64, 0, px1 / 64, 0.3f);  // valance
        b.quad({px0 - ox, eave, pz0 - oz}, {px0 - ox, eave, pz1 + oz}, {px0 - ox, ridge, zm}, {px0 - ox, ridge, zm}, 0, 0, 1, 1);  // gable ends
        b.quad({px1 + ox, eave, pz1 + oz}, {px1 + ox, eave, pz0 - oz}, {px1 + ox, ridge, zm}, {px1 + ox, ridge, zm}, 0, 0, 1, 1);
    } else if (style == "hall") {
        tex.push_back(carpet_image()); const int tp = int(tex.size()) - 1;
        tex.push_back(hall_wall_image()); const int tw = int(tex.size()) - 1;
        tex.push_back(dirt_image()); const int td = int(tex.size()) - 1;  // a sale barn's dirt floor, like the painted one
        const float hx = 1100, hz0 = bz0 - 260, hz1 = 1400, roof = btop0 + 420;
        b.begin("stage:hallfloor", 1, 1, 1, td);
        b.quad({-hx, y - 1.0f, hz1}, {hx, y - 1.0f, hz1}, {hx, y - 1.0f, hz0}, {-hx, y - 1.0f, hz0}, -hx / 260, hz1 / 260, hx / 260, hz0 / 260);
        b.begin("stage:carpet", 1, 1, 1, tp);
        const float px0 = -560, px1 = 560, pz1 = -120, pz0 = bz0 - 120;
        b.quad({px0, y + 0.4f, pz1}, {px1, y + 0.4f, pz1}, {px1, y + 0.4f, pz0}, {px0, y + 0.4f, pz0}, px0 / 100, pz1 / 100, px1 / 100, pz0 / 100);
        b.begin("stage:carpetedge", 0.12f, 0.10f, 0.10f);
        b.box({px0, y - 1, pz1 - 2}, {px1, y + 0.6f, pz1 + 6});
        b.begin("stage:hallwalls", 1, 1, 1, tw);
        b.quad({-hx, y - 1, hz0}, {hx, y - 1, hz0}, {hx, roof, hz0}, {-hx, roof, hz0}, -hx / 128, 0, hx / 128, roof / 128);
        b.quad({-hx, y - 1, hz1}, {-hx, y - 1, hz0}, {-hx, roof, hz0}, {-hx, roof, hz1}, hz1 / 128, 0, hz0 / 128, roof / 128);
        b.quad({hx, y - 1, hz0}, {hx, y - 1, hz1}, {hx, roof, hz1}, {hx, roof, hz0}, hz0 / 128, 0, hz1 / 128, roof / 128);
        b.quad({hx, y - 1, hz1}, {-hx, y - 1, hz1}, {-hx, roof, hz1}, {hx, roof, hz1}, hx / 128, 0, -hx / 128, roof / 128);  // behind the seats
        b.begin("stage:hallroof", 0.16f, 0.16f, 0.18f);
        b.quad({-hx, roof, hz0}, {hx, roof, hz0}, {hx, roof, hz1}, {-hx, roof, hz1});
        b.begin("stage:trusses", 0.30f, 0.30f, 0.33f);
        for (float tz = hz0 + 160; tz < hz1; tz += 260) {
            b.box({-hx, roof - 40, tz - 5}, {hx, roof - 30, tz + 5});
            b.box({-hx, roof - 8, tz - 5}, {hx, roof, tz + 5});
            for (float tx = -hx; tx < hx; tx += 80) b.box({tx - 2, roof - 40, tz - 2}, {tx + 2, roof, tz + 2});
        }
        b.begin("stage:halllights", 1.4f, 1.35f, 1.15f);
        for (float tz = hz0 + 160; tz < hz1; tz += 260)
            for (float tx = -700; tx <= 700; tx += 350) b.box({tx - 22, roof - 70, tz - 10}, {tx + 22, roof - 62, tz + 10});
        b.begin("stage:halllightcords", 0.1f, 0.1f, 0.1f);
        for (float tz = hz0 + 160; tz < hz1; tz += 260)
            for (float tx = -700; tx <= 700; tx += 350) b.box({tx - 1, roof - 62, tz - 1}, {tx + 1, roof - 40, tz + 1});
    } else {
    b.begin("stage:floor", 1, 1, 1, 0);
    {
        const float x0 = -760, x1 = 760, z0 = cz - radius - 140, z1 = -337.5f;  // the original floor starts at -337; it
        // ends a little behind the banner, open to the sky like the original's (planks to the horizon looked like sand)
        b.quad({x0, y - 0.3f, z1}, {x1, y - 0.3f, z1}, {x1, y - 0.3f, z0}, {x0, y - 0.3f, z0}, x0 / 64, z1 / 64, x1 / 64, z0 / 64);
        b.quad({-760, y - 0.3f, -137}, {-499.5f, y - 0.3f, -137}, {-499.5f, y - 0.3f, -337.5f}, {-760, y - 0.3f, -337.5f}, -760 / 64.0f, -137 / 64.0f, -499.5f / 64, -337.5f / 64);
        b.quad({501.5f, y - 0.3f, -137}, {760, y - 0.3f, -137}, {760, y - 0.3f, -337.5f}, {501.5f, y - 0.3f, -337.5f}, 501.5f / 64, -137 / 64.0f, 760 / 64.0f, -337.5f / 64);
    }

    }

    // Banner on two poles behind the car, a spotlight on each pole turned to the car
    const float bz = cz - radius - 40, half = radius + 150, btop = y + std::max(car_height + 150, 230.0f), bh = 70;
    b.begin("stage:poles", 0.28f, 0.28f, 0.30f);
    for (float px : {cx - half - 8, cx + half + 8}) b.cylinder({px, y, bz}, 5, btop - y + 50, 10);
    b.box({cx - half - 8, btop + 2, bz - 1.5f}, {cx + half + 8, btop + 5, bz + 1.5f});  // the rope it hangs from
    b.begin("stage:banner", 1, 1, 1, 1);
    b.quad({cx - half, btop - bh, bz}, {cx + half, btop - bh, bz}, {cx + half, btop, bz}, {cx - half, btop, bz}, 0, 1, 1, 0);
    b.begin("stage:lamps", 0.20f, 0.20f, 0.22f);
    for (float side : {-1.0f, 1.0f}) {
        const float px = cx + side * (half + 8), ly = btop + 40;
        b.box({px - 14, ly - 12, bz + 4}, {px + 14, ly + 12, bz + 34});        // can
        b.box({px - 3, ly - 3, bz}, {px + 3, ly + 3, bz + 6});                 // bracket
    }
    b.begin("stage:lamplens", 1.3f, 1.25f, 1.05f);
    for (float side : {-1.0f, 1.0f}) {
        const float px = cx + side * (half + 8), ly = btop + 40;
        b.box({px - 11, ly - 9, bz + 34}, {px + 11, ly + 9, bz + 35});
    }

    // Auctioneer's podium and gavel, stage left, a little in front of the car
    {
        const float px = cx - radius - 80, pz = cz - radius * 0.15f, w = 26, d = 20, h = 84;  // waist high on the auctioneer
        b.begin("stage:podium", 0.42f, 0.27f, 0.16f);
        b.box({px - w, y, pz - d}, {px + w, y + h - 12, pz + d});
        b.box({px - w - 4, y, pz - d - 4}, {px + w + 4, y + 6, pz + d + 4});  // plinth
        // the slanted top, high at the back
        b.quad({px - w - 3, y + h - 12, pz + d + 3}, {px + w + 3, y + h - 12, pz + d + 3}, {px + w + 3, y + h, pz - d - 3}, {px - w - 3, y + h, pz - d - 3});
        b.begin("stage:podiumfront", 0.55f, 0.36f, 0.20f);
        b.box({px - w + 6, y + 18, pz + d}, {px + w - 6, y + h - 22, pz + d + 1.5f});  // inset panel
        b.begin("stage:gavel", 0.30f, 0.18f, 0.10f);
        b.shiny();
        b.box({px - 4, y + h - 2, pz - 9}, {px + 18, y + h + 2, pz - 5});            // handle
        b.box({px - 12, y + h - 4, pz - 13}, {px - 2, y + h + 6, pz - 1});           // head
    }

    // LOT placard on an easel, stage right
    {
        const float px = cx + radius + 80, pz = cz + radius * 0.3f, w = 34, h0 = y + 60, h1 = h0 + 68;
        b.begin("stage:easel", 0.46f, 0.33f, 0.20f);
        b.box({px - w + 2, y, pz + 2}, {px - w + 6, h1 + 8, pz + 6});
        b.box({px + w - 6, y, pz + 2}, {px + w - 2, h1 + 8, pz + 6});
        b.box({px - 2, y, pz - 26}, {px + 2, h1, pz - 22});
        b.box({px - w, h0 - 6, pz + 4}, {px + w, h0, pz + 10});  // ledge
        b.begin("stage:placard", 1, 1, 1, 2);
        b.quad({px - w, h0, pz + 8}, {px + w, h0, pz + 8}, {px + w, h1, pz + 8}, {px - w, h1, pz + 8}, 0, 1, 1, 0);
        // the auctioneer's calls chalked on a board hung over it (drawn one at a time, see stage_call_node)
        for (int k = 0; k < 4; ++k) {
            b.begin(std::string("stage:call:") + kStageCalls[k], 1, 1, 1, 3 + k);
            b.quad({px - w, h0, pz + 9}, {px + w, h0, pz + 9}, {px + w, h1, pz + 9}, {px - w, h1, pz + 9}, 0, 1, 1, 0);
        }
    }

    // D2 holiday dressing (holidaydeco, the hall only): a tree or the holiday's big prop either side of the stage,
    // bulbs along the banner's rope, cutouts and the words board on the back wall
    if (!holiday.empty() && style == "hall") {
        using holidaydeco::Spot;
        using holidaydeco::SpotKind;
        const Vec3 out{0, 0, 1};  // toward the seats
        const float hz0 = bz0 - 260;
        const std::vector<Spot> spots = {
            {SpotKind::ground, {cx - radius - 230, y, cz - radius * 0.7f}, out, 170},
            {SpotKind::ground, {cx + radius + 240, y, cz - radius * 0.6f}, out, 170},
            {SpotKind::roof_edge, {cx, btop + 3, bz + 2}, out, half * 2},
            {SpotKind::banner, {cx, btop + 190, hz0 + 2}, out, 420},
            {SpotKind::wall_in, {cx - 720, y + 210, hz0 + 1}, out, 260},
            {SpotKind::wall_in, {cx + 720, y + 210, hz0 + 1}, out, 260},
        };
        holidaydeco::add(b, tex, "stage", holiday, spots, 21);
    }

    Model m = b.finish("stage");
    m.textures = std::move(tex);
    return m;
}

std::vector<std::string> stage_hidden_calls(int call) {
    std::vector<std::string> out;
    for (int k = 0; k < 4; ++k)
        if (k + 1 != call) out.push_back(std::string("stage:call:") + kStageCalls[k]);
    return out;
}

Model make_bidders(const std::vector<BidderSpot>& spots, int bidders, uint32_t seed) {
    Builder b;
    std::vector<Image> tex;
    Rng r{seed * 2654435761u + 17};
    const float shirts[][3] = {{0.22f, 0.30f, 0.45f}, {0.50f, 0.16f, 0.13f}, {0.55f, 0.48f, 0.32f}, {0.30f, 0.34f, 0.20f},
                               {0.40f, 0.40f, 0.42f}, {0.36f, 0.24f, 0.16f}, {0.18f, 0.18f, 0.20f}, {0.62f, 0.60f, 0.55f}};
    const float hairs[][3] = {{0.20f, 0.13f, 0.08f}, {0.08f, 0.07f, 0.06f}, {0.55f, 0.53f, 0.50f}, {0.62f, 0.50f, 0.28f},
                              {0.75f, 0.56f, 0.44f}};  // the last is a bald head
    const float caps[][3] = {{0.55f, 0.12f, 0.10f}, {0.15f, 0.22f, 0.40f}, {0.85f, 0.82f, 0.75f}, {0.25f, 0.32f, 0.18f}};
    const int shirt0 = int(r.next() * 8);
    for (size_t k = 0; k < spots.size(); ++k) {
        const BidderSpot& sp = spots[k];
        const float s = sp.scale, cy = std::cos(sp.yaw), sy = std::sin(sp.yaw);
        // local: x to the figure's right, y up, -z the way it faces
        auto P = [&](float px, float py, float pz) {
            const float lx = px * s, lz = pz * s;
            return Vec3{sp.base.x + lx * cy - lz * sy, sp.base.y + py * s, sp.base.z + lx * sy + lz * cy};
        };
        auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1) {
            Vec3 q[8] = {P(x0, y0, z0), P(x1, y0, z0), P(x1, y1, z0), P(x0, y1, z0),
                         P(x0, y0, z1), P(x1, y0, z1), P(x1, y1, z1), P(x0, y1, z1)};
            b.quad(q[0], q[1], q[2], q[3]); b.quad(q[5], q[4], q[7], q[6]);
            b.quad(q[4], q[0], q[3], q[7]); b.quad(q[1], q[5], q[6], q[2]);
            b.quad(q[3], q[2], q[6], q[7]); b.quad(q[4], q[5], q[1], q[0]);
        };
        auto ball = [&](float px, float py, float pz, float rx, float ry, float rz) {  // a low-poly ellipsoid
            const int segs = 10, rings = 6;
            auto at = [&](int i, int j) {
                const float a = 6.2831853f * float(i) / segs, e = 3.1415927f * (float(j) / rings - 0.5f);
                return P(px + rx * std::cos(e) * std::cos(a), py + ry * std::sin(e), pz + rz * std::cos(e) * std::sin(a));
            };
            for (int j = 0; j < rings; ++j)
                for (int i = 0; i < segs; ++i) {
                    const Vec3 a = at(i, j), bb = at(i + 1, j), c = at(i + 1, j + 1), d = at(i, j + 1);
                    const Vec3 mid = (a + c) * 0.5f, ctr = P(px, py, pz);
                    const Vec3 n = normalize(mid - ctr);
                    b.vert(a, n, 0, 0); b.vert(c, n, 1, 1); b.vert(bb, n, 1, 0);
                    b.vert(a, n, 0, 0); b.vert(d, n, 0, 1); b.vert(c, n, 1, 1);
                }
        };
        const std::string id = "bidder:" + std::to_string(k + 1);
        b.begin(id + ":chair", 0.24f, 0.24f, 0.26f);  // folding chair
        box(-19, 40, -18, 19, 44, 18);
        box(-19, 44, 16, 19, 82, 19);
        for (float lx : {-17.0f, 15.0f})
            for (float lz : {-16.0f, 14.0f}) box(lx, 0, lz, lx + 2, 40, lz + 2);
        const float* sh = shirts[(shirt0 + int(k) * 3) % 8];
        b.begin(id + ":body", sh[0], sh[1], sh[2]);
        box(-15, 44, -9, 15, 90, 7);
        ball(0, 92, -1, 19, 9, 8.5f);   // rounded shoulders
        ball(-17, 78, -5, 4.5f, 18, 5); // left arm, hand in the lap
        const float* hc = hairs[int(r.next() * 5)];
        b.begin(id + ":neck", 0.75f, 0.56f, 0.44f);
        b.cylinder(P(0, 97, 0), 4.5f * s, 9 * s, 8);
        ball(-8.5f, 112, 0, 1.6f, 3, 2.2f);  // ears
        ball(8.5f, 112, 0, 1.6f, 3, 2.2f);
        b.begin(id + ":head", hc[0], hc[1], hc[2]);
        ball(0, 113, 0.5f, 8.5f, 10.5f, 9.5f);
        if (r.next() < 0.35f) {  // a cap, peak to the front
            const float* cc = caps[int(r.next() * 4)];
            b.begin(id + ":cap", cc[0], cc[1], cc[2]);
            ball(0, 117, 0.5f, 9.2f, 7.5f, 10);
            box(-7, 116, -18, 7, 117.5f, -8);
        }
        if (int(k) >= bidders) continue;  // only came to watch
        b.begin(id + ":down", sh[0], sh[1], sh[2]);  // right arm in the lap, or up with the paddle
        ball(17, 78, -5, 4.5f, 18, 5);
        b.begin(id + ":up", sh[0], sh[1], sh[2]);
        ball(19, 120, -1.5f, 4.5f, 27, 4.5f);
        b.begin(id + ":up:handle", 0.42f, 0.28f, 0.16f);
        box(18, 146, -3, 21, 162, 0);
        tex.push_back(paddle_image(100 + int(r.next() * 899)));
        b.begin(id + ":up:paddle", 1, 1, 1, int(tex.size()) - 1);
        b.quad(P(9, 160, -1), P(30, 160, -1), P(30, 181, -1), P(9, 181, -1), 1, 1, 0, 0);  // the side the camera sees
        b.quad(P(30, 160, -2), P(9, 160, -2), P(9, 181, -2), P(30, 181, -2), 1, 1, 0, 0);
    }
    Model m = b.finish("bidders");
    m.textures = std::move(tex);
    return m;
}

Model make_hall_chairs(int n) {
    // Director's chairs like the painted ones: pale wood frame, black canvas back band and seat, X legs front and back.
    // Local: x to the chair's right, y up, the sitter faces -z (the camera sits behind, at +z).
    Builder b;
    const float hw = kChairBackUnits * 0.5f;
    for (int k = 0; k < n; ++k) {
        const float ox = float(k) * kCrowdCell;
        auto box = [&](float x0, float y0, float z0, float x1, float y1, float z1) { b.box({ox + x0, y0, z0}, {ox + x1, y1, z1}); };
        auto bar = [&](float x0, float y0, float x1, float y1, float z, float t) {  // a slanted bar in the x-y plane at depth z
            const float dx = x1 - x0, dy = y1 - y0, l = std::sqrt(dx * dx + dy * dy), nx = -dy / l * t, ny = dx / l * t;
            const Vec3 a{ox + x0 - nx, y0 - ny, z}, bb{ox + x1 - nx, y1 - ny, z}, c{ox + x1 + nx, y1 + ny, z}, d{ox + x0 + nx, y0 + ny, z};
            b.quad(a, bb, c, d);
            b.quad(bb, a, d, c);
            const Vec3 a2{a.x, a.y, z - 2 * t}, d2{d.x, d.y, z - 2 * t}, b2{bb.x, bb.y, z - 2 * t}, c2{c.x, c.y, z - 2 * t};
            b.quad(d, c, c2, d2);  // top edge
            b.quad(b2, a2, a, bb);
        };
        const std::string id = "hallchair:" + std::to_string(k + 1);
        b.begin(id + ":wood", 0.80f, 0.67f, 0.47f);
        for (float sx : {-1.0f, 1.0f}) {
            box(sx * hw - 2.5f, 42, 14, sx * hw + 2.5f, kChairBackTop + 3, 19);    // back posts
            box(sx * hw - 2.5f, 42, -20, sx * hw + 2.5f, 64, -15);                // front posts up to the arms
            box(sx * hw - 3, 61, -22, sx * hw + 3, 65, 19);                       // arm rests
            box(sx * hw - 2, 40, -20, sx * hw + 2, 44, 19);                       // seat rails
            box(sx * hw - 1.5f, 8, -18, sx * hw + 1.5f, 11, 17);                  // low side stretcher
        }
        for (float z : {19.0f, -15.0f}) {  // the X legs at the back and front, feet on the floor
            bar(-hw, 0, hw, 42, z, 2.2f);
            bar(hw, 0, -hw, 42, z, 2.2f);
            box(-hw - 3, 0, z - 4, -hw + 3, 3, z);
            box(hw - 3, 0, z - 4, hw + 3, 3, z);
        }
        b.begin(id + ":canvas", 0.10f, 0.10f, 0.11f);
        box(-hw + 2, 66, 15.5f, hw - 2, kChairBackTop, 17.5f);  // back band
        box(-hw + 2, 42.5f, -18, hw - 2, 44.5f, 16);           // seat
        b.begin(id + ":pin", 0.55f, 0.56f, 0.58f);
        b.shiny();
        box(-2, 20, 19.5f, 2, 23, 20.5f);
        box(-2, 20, -14.5f, 2, 23, -13.5f);
    }
    return b.finish("hallchairs");
}

Image hall_floor_image(int px) {
    const float x0 = kHallFloorX0, x1 = kHallFloorX1, y0 = kHallFloorTop, y1 = 470;
    const int w = int((x1 - x0) * float(px)), h = int((y1 - y0) * float(px));
    Image im = blank(w, h);
    const float vx = 268, vy = 175;  // where the floor's lines meet, above the stage
    Noise fine(96, 701), blot(7, 703), mid(24, 705);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const float sx = x0 + (i + 0.5f) / float(px), sy = y0 + (j + 0.5f) / float(px);
            const float depth = 1.0f / std::max(1.0f, sy - vy);       // floor depth, larger far away
            const float fz = 900.0f * depth, fx = (sx - vx) * fz * 0.012f;  // floor coordinates
            const float u = fx * 0.4f, v = fz * 0.4f;
            float k = 0.58f + 0.05f * fine.at(u * 3, v * 3) + 0.06f * blot.at(u * 0.5f, v * 0.5f) + 0.03f * mid.at(u, v);
            // saw-cut joints: lines from the meeting point, and rows across
            const float jx = std::fabs(fx - std::round(fx / 3.2f) * 3.2f), jz = std::fabs(fz - std::round(fz / 2.4f) * 2.4f);
            const float jw = 0.014f / (fz * 0.02f + 0.2f);
            if (jx < jw * 1.2f || jz < jw * 0.8f) k *= 0.88f;
            float r = k, g = k * 0.99f, bl = k * 0.96f;
            // yellow aisle lines, painted
            for (float bx : {182.0f, 354.0f}) {
                const float lx = vx + (bx - vx) * (sy - vy) / (470 - vy);
                const float lw = 2.4f * (sy - vy) / (470 - vy);
                if (std::fabs(sx - lx) < lw) { r = 0.80f * k / 0.6f; g = 0.66f * k / 0.6f; bl = 0.18f; }
            }
            // light from the hanging lamps: a little brighter in the middle, darker at the sides and close up
            const float side = (sx - vx) / 260.0f, near = (sy - y0) / (y1 - y0);
            float light = 1.02f - 0.18f * side * side - 0.10f * near;
            // soft shadows under the chairs
            for (const CrowdChair& c : kHallChairs) {
                const float g = c.width / kChairBackUnits;
                const float cx = c.x + c.width * 0.5f, cy = c.top + kChairBackTop * g - 6 * g;
                const float dx = (sx - cx) / (c.width * 0.62f), dy = (sy - cy) / (12 * g);
                const float d2 = dx * dx + dy * dy;
                if (d2 < 1) light *= 1 - 0.45f * (1 - d2) * (1 - d2);
            }
            put(im, i, j, std::clamp(r * light, 0.0f, 1.0f), std::clamp(g * light, 0.0f, 1.0f), std::clamp(bl * light, 0.0f, 1.0f));
        }
    return im;
}

std::vector<std::string> bidders_hidden(int bidders, const std::vector<bool>& raised) {
    std::vector<std::string> out;
    for (int k = 0; k < bidders; ++k) {
        const std::string id = "bidder:" + std::to_string(k + 1);
        const bool up = size_t(k) < raised.size() && raised[size_t(k)];
        if (up) out.push_back(id + ":down");
        else for (const char* n : {":up", ":up:handle", ":up:paddle"}) out.push_back(id + n);
    }
    return out;
}

}  // namespace gh

// ---------------------------------------------------------------------------------------------------------
// Cinder blocks under a car with wheels off

namespace gh {
namespace {

bool wheel_node(const std::string& node) {
    std::string n;
    for (char c : node) n += char(c >= 'A' && c <= 'Z' ? c + 32 : c);
    return !n.empty() && n[0] == '^' && (n.find("wheel") != std::string::npos || n.find("whl") != std::string::npos ||
                                         n.find("tire") != std::string::npos || n.find("tyre") != std::string::npos);
}

Image block_face_image() {  // gray cast concrete, two hollow cores showing on the end
    const int n = 64;
    Image im = outdoor::blank(n, n);
    outdoor::Noise fine(32, 101);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            float g = 0.58f + 0.10f * fine.at((i + 0.5f) / n, (j + 0.5f) / n);
            if (i < 2 || j < 2 || i >= n - 2 || j >= n - 2) g *= 0.8f;
            outdoor::put(im, i, j, g, g * 0.99f, g * 0.96f);
        }
    return im;
}

}  // namespace

float rest_height(const Model& car, const std::vector<std::string>& hidden, const std::vector<std::string>& aftermarket) {
    auto in = [](const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); };
    float lo = 1e30f;
    for (const auto& p : car.parts) {
        if (p.open_state || p.photo_model) continue;
        if (in(hidden, p.node) && !(wheel_node(p.node) && !in(aftermarket, p.node))) continue;
        for (uint32_t i = p.first; i < p.first + p.count && i < car.vertices.size(); ++i) lo = std::min(lo, car.vertices[i].pos[1]);
    }
    return lo < 1e29f ? lo : car.min.y;
}

Model make_cinder_blocks(const Model& car, const std::vector<std::string>& hidden, float ground, const std::vector<WheelPoint>* wheels) {
    struct Spot { Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f}; };
    std::vector<Spot> off, on;
    if (wheels && !wheels->empty()) {  // the wheel points MAKE CAR wrote: any made vehicle, whatever its parts are called
        for (const auto& w : *wheels) {
            const bool gone = std::find(hidden.begin(), hidden.end(), w.node) != hidden.end();
            Spot s;
            s.lo = {w.at[0] - w.radius, w.at[1] - w.radius, w.at[2] - 1};
            s.hi = {w.at[0] + w.radius, w.at[1] + w.radius, w.at[2] + 1};
            (gone ? off : on).push_back(s);
        }
    }
    auto bounds = [&](const DrawPart& p) {
        Spot s;
        for (uint32_t i = p.first; i < p.first + p.count && i < car.vertices.size(); ++i) {
            const float* v = car.vertices[i].pos;
            s.lo = {std::min(s.lo.x, v[0]), std::min(s.lo.y, v[1]), std::min(s.lo.z, v[2])};
            s.hi = {std::max(s.hi.x, v[0]), std::max(s.hi.y, v[1]), std::max(s.hi.z, v[2])};
        }
        return s;
    };
    for (const auto& p : car.parts) {
        if (wheels && !wheels->empty()) break;
        if (p.open_state || p.photo_model || !wheel_node(p.node)) continue;
        const bool gone = std::find(hidden.begin(), hidden.end(), p.node) != hidden.end();
        Spot s = bounds(p);
        if (s.lo.x > s.hi.x) continue;
        if (gone && s.lo.y < ground - 1) continue;  // a bigger wheel that is not fitted (the car stands on its own)
        auto& list = gone ? off : on;
        Vec3 c = (s.lo + s.hi) * 0.5f;
        bool merged = false;
        for (auto& o : list) {  // tire, rim and hub of one wheel are separate parts: one spot for them
            Vec3 oc = (o.lo + o.hi) * 0.5f;
            if (std::fabs(oc.x - c.x) < 40 && std::fabs(oc.z - c.z) < 40) {
                o.lo = {std::min(o.lo.x, s.lo.x), std::min(o.lo.y, s.lo.y), std::min(o.lo.z, s.lo.z)};
                o.hi = {std::max(o.hi.x, s.hi.x), std::max(o.hi.y, s.hi.y), std::max(o.hi.z, s.hi.z)};
                merged = true;
                break;
            }
        }
        if (!merged) list.push_back(s);
    }
    outdoor::Builder b;
    b.begin("blocks:concrete", 1, 1, 1, 0);
    for (const auto& s : off) {
        Vec3 c = (s.lo + s.hi) * 0.5f;
        bool covered = false;  // another wheel (an upgrade) stands where this one was
        for (const auto& o : on) {
            Vec3 oc = (o.lo + o.hi) * 0.5f;
            if (std::fabs(oc.x - c.x) < 40 && std::fabs(oc.z - c.z) < 40) covered = true;
        }
        if (covered) continue;
        const float radius = (s.hi.y - s.lo.y) * 0.5f;
        // up to whatever is left above the spot (hub, brake drum, axle, fork end), so it rests on the blocks;
        // the hub's height when nothing is
        float top = c.y - radius * 0.3f, under = 1e30f;
        const float hx = 14, hz = 14;  // the blocks' own footprint
        for (const auto& p : car.parts) {
            if (p.open_state || p.photo_model || std::find(hidden.begin(), hidden.end(), p.node) != hidden.end()) continue;
            for (uint32_t i = p.first; i < p.first + p.count && i < car.vertices.size(); ++i) {
                const float* v = car.vertices[i].pos;
                // the blocks' footprint, and inward toward the middle where the axle or hub comes out
                const float in = c.z > 0 ? c.z - v[2] : v[2] - c.z;
                if (std::fabs(v[0] - c.x) <= hx && (std::fabs(v[2] - c.z) <= hz || (in > 0 && in <= 45)) &&
                    v[1] > ground + 4 && v[1] < s.hi.y)
                    under = std::min(under, v[1]);
            }
        }
        if (under < 1e29f) top = under;
        const float bl = 26, bw = 12.4f, bh = 12.5f;   // a block: 16 x 8 x 8 inches at the cars' 64 units per meter
        int k = 0;
        for (float y = ground; y < top - 1; y += bh, ++k) {
            const float h = std::min(bh, top - y);
            const bool across = k % 2 == 1;  // two blocks a layer, each layer crosswise like a real jack-up
            for (float side : {-0.5f, 0.5f}) {
                const float ox = across ? side * (bw + 0.6f) : 0, oz = across ? 0 : side * (bw + 0.6f);
                const float hx = across ? bw : bl, hz = across ? bl : bw;
                b.box({c.x + ox - hx * 0.5f, y, c.z + oz - hz * 0.5f}, {c.x + ox + hx * 0.5f, y + h - 0.4f, c.z + oz + hz * 0.5f});
            }
        }
    }
    Model m = b.finish("blocks");
    if (!m.vertices.empty()) m.textures.push_back(block_face_image());
    return m;
}

}  // namespace gh

// ---------------------------------------------------------------------------------------------------------
// Time of day

namespace gh {

namespace {
struct Key { float hour; OutdoorLight l; };
OutdoorLight mix(const OutdoorLight& a, const OutdoorLight& b, float t) {
    OutdoorLight o;
    for (int k = 0; k < 3; ++k) { o.sun[k] = a.sun[k] + (b.sun[k] - a.sun[k]) * t; o.sky[k] = a.sky[k] + (b.sky[k] - a.sky[k]) * t; }
    o.lamps = a.lamps + (b.lamps - a.lamps) * t;
    o.stars = a.stars + (b.stars - a.stars) * t;
    return o;
}
}  // namespace

OutdoorLight outdoor_light(float hour) {
    const OutdoorLight night{{0.34f, 0.38f, 0.56f}, {0.20f, 0.24f, 0.40f}, 1.0f, 1.0f};
    const OutdoorLight dawn{{0.85f, 0.72f, 0.70f}, {0.80f, 0.66f, 0.66f}, 0.3f, 0.1f};
    const OutdoorLight morning{{1.04f, 0.97f, 0.86f}, {1.02f, 0.94f, 0.84f}, 0, 0};
    const OutdoorLight day{{1, 1, 1}, {1, 1, 1}, 0, 0};
    const OutdoorLight sunset{{1.12f, 0.80f, 0.58f}, {1.10f, 0.72f, 0.52f}, 0.2f, 0};
    const OutdoorLight dusk{{0.62f, 0.52f, 0.66f}, {0.55f, 0.42f, 0.58f}, 0.8f, 0.4f};
    static const Key keys[] = {{0, night}, {5.0f, night}, {6.2f, dawn}, {7.5f, morning}, {10, day}, {16.5f, day},
                               {18.3f, sunset}, {19.6f, dusk}, {21, night}, {24, night}};
    hour = std::fmod(std::fmod(hour, 24.0f) + 24.0f, 24.0f);
    for (size_t i = 0; i + 1 < sizeof keys / sizeof keys[0]; ++i)
        if (hour >= keys[i].hour && hour <= keys[i + 1].hour) {
            float t = (hour - keys[i].hour) / std::max(0.001f, keys[i + 1].hour - keys[i].hour);
            t = t * t * (3 - 2 * t);
            return mix(keys[i].l, keys[i + 1].l, t);
        }
    return day;
}

bool weather_day(int year, int month, int day) {
    uint32_t h = uint32_t(year) * 372u + uint32_t(month) * 31u + uint32_t(day);
    h ^= h >> 16; h *= 0x7feb352du; h ^= h >> 15; h *= 0x846ca68bu; h ^= h >> 16;
    return h % 5u == 0;
}

OutdoorLight overcast(const OutdoorLight& l) {
    OutdoorLight o = l;
    const float sun = (l.sun[0] + l.sun[1] + l.sun[2]) / 3, sky = (l.sky[0] + l.sky[1] + l.sky[2]) / 3;
    static const float cool[3] = {0.95f, 0.98f, 1.04f};
    for (int k = 0; k < 3; ++k) {
        o.sun[k] = (sun * 0.8f + (l.sun[k] - sun) * 0.25f) * cool[k];
        o.sky[k] = (sky * 0.86f + (l.sky[k] - sky) * 0.2f) * cool[k];
    }
    o.lamps = std::min(1.0f, l.lamps * 1.2f + (l.lamps > 0.05f ? 0.1f : 0.0f));  // the lamps come on a little sooner
    o.stars = 0;  // no stars through the cloud
    o.gray = 1;
    return o;
}

float season_snow(int month) {
    switch (month) {
        case 12: return 0.5f;
        case 1: return 0.65f;
        case 2: return 0.45f;
        default: return 0;
    }
}

Image tint_sky(const Image& clouds, const OutdoorLight& light) {
    Image out = clouds;
    outdoor::Rng r{4242};
    const int w = out.width, h = out.height;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            uint8_t* p = &out.rgba[(size_t(j) * size_t(w) + size_t(i)) * 4];
            float c[3] = {p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f};
            if (light.gray > 0) {  // overcast: the blue gaps close up, the clouds go flat and gray
                const float lum = c[0] * 0.3f + c[1] * 0.59f + c[2] * 0.11f;
                const float g = 0.52f + lum * 0.4f;
                for (int k = 0; k < 3; ++k) c[k] += (g - c[k]) * light.gray * 0.9f;
            }
            // the sunset glow is strongest near the horizon (the bottom of the picture)
            const float low = float(j) / float(std::max(1, h - 1));
            for (int k = 0; k < 3; ++k) {
                float m = light.sky[k] + (light.sky[k] - 1.0f) * 0.35f * (low - 0.5f) * 2.0f;
                p[k] = uint8_t(std::clamp(c[k] * m, 0.0f, 1.0f) * 255.0f + 0.5f);
            }
        }
    if (light.stars > 0.05f) {  // stars in the clear patches of the upper sky
        const int count = int(float(w) * float(h) / 900.0f * light.stars);
        for (int s = 0; s < count; ++s) {
            const int x = int(r.next() * float(w)), y = int(std::pow(r.next(), 1.6f) * float(h) * 0.7f);
            uint8_t* p = &out.rgba[(size_t(y) * size_t(w) + size_t(x)) * 4];
            const float lum = (p[0] + p[1] + p[2]) / 765.0f;
            if (lum > 0.32f) continue;  // a cloud is in front of it
            const float b = (0.55f + 0.45f * r.next()) * light.stars;
            const int big = r.next() < 0.15f && x + 1 < w && y + 1 < h ? 2 : 1;
            for (int yy = 0; yy < big; ++yy)
                for (int xx = 0; xx < big; ++xx) {
                    uint8_t* q = &out.rgba[(size_t(y + yy) * size_t(w) + size_t(x + xx)) * 4];
                    for (int k = 0; k < 3; ++k) q[k] = uint8_t(std::max(float(q[k]), 255.0f * b * (k == 2 ? 1.0f : 0.94f)));
                }
        }
    }
    return out;
}

}  // namespace gh

namespace gh {

namespace {
Image sale_card_image(bool sold) {  // white card, red border, hand-painted letters
    const int w = 128, h = 64;
    Image im = outdoor::blank(w, h);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const bool edge = i < 5 || j < 5 || i >= w - 5 || j >= h - 5;
            if (edge) outdoor::put(im, i, j, 0.70f, 0.10f, 0.08f);
            else outdoor::put(im, i, j, 0.94f, 0.92f, 0.86f);
        }
    if (sold) {
        outdoor::paint_text_soft(im, "SOLD", (w - outdoor::text_width("SOLD", 5)) / 2, (h - 35) / 2, 5, 0.70f, 0.10f, 0.08f);
    } else {
        outdoor::paint_text_soft(im, "FOR", (w - outdoor::text_width("FOR", 3)) / 2, 10, 3, 0.70f, 0.10f, 0.08f);
        outdoor::paint_text_soft(im, "SALE", (w - outdoor::text_width("SALE", 4)) / 2, 33, 4, 0.70f, 0.10f, 0.08f);
    }
    return im;
}
Image price_card_image(int price) {  // a dealer's window card: white, red border, FOR SALE over the price
    const int w = 128, h = 80;
    Image im = outdoor::blank(w, h);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const bool edge = i < 4 || j < 4 || i >= w - 4 || j >= h - 4;
            if (edge) outdoor::put(im, i, j, 0.70f, 0.10f, 0.08f);
            else outdoor::put(im, i, j, 0.95f, 0.94f, 0.88f);
        }
    outdoor::paint_text_soft(im, "FOR SALE", (w - outdoor::text_width("FOR SALE", 2)) / 2, 10, 2, 0.70f, 0.10f, 0.08f);
    const std::string t = "$" + std::to_string(price);
    const int px = outdoor::text_width(t, 4) <= w - 12 ? 4 : 3;
    outdoor::paint_text_soft(im, t, (w - outdoor::text_width(t, px)) / 2, 34, px, 0.10f, 0.10f, 0.12f);
    return im;
}
}  // namespace

Model make_sale_sign(const Model& car, bool sold) {
    outdoor::Builder b;
    // an A-frame board standing off the front corner of the car, its faces along the car's length
    const bool along_z = car.max.z - car.min.z >= car.max.x - car.min.x;
    const float g = car.min.y, w = 26, h = 40, lean = 7;
    auto P = [&](float side, float y, float off) {  // side: across the car, off: along it, beyond the end
        return along_z ? Vec3{car.max.x - (car.max.x - car.min.x) * 0.25f + side, g + y, car.max.z + 30 + off}
                       : Vec3{car.max.x + 30 + off, g + y, car.max.z - (car.max.z - car.min.z) * 0.25f + side};
    };
    b.begin("sign:legs", 0.30f, 0.22f, 0.15f);
    for (float side : {-w, w - 2}) {
        b.quad(P(side, 0, lean), P(side + 2, 0, lean), P(side + 2, h, 0.5f), P(side, h, 0.5f));
        b.quad(P(side + 2, 0, -lean), P(side, 0, -lean), P(side, h, -0.5f), P(side + 2, h, -0.5f));
    }
    b.begin("sign:card", 1, 1, 1, 0);
    // the two boards, each facing outward (u runs left to right as seen from its side)
    b.quad(P(-w + 2, 4, lean - 0.6f), P(w - 2, 4, lean - 0.6f), P(w - 2, h - 2, 1.0f), P(-w + 2, h - 2, 1.0f), along_z ? 0 : 1, 1, along_z ? 1 : 0, 0);
    b.quad(P(w - 2, 4, -lean + 0.6f), P(-w + 2, 4, -lean + 0.6f), P(-w + 2, h - 2, -1.0f), P(w - 2, h - 2, -1.0f), along_z ? 0 : 1, 1, along_z ? 1 : 0, 0);
    Model m = b.finish("salesign");
    m.textures.push_back(sale_card_image(sold));
    return m;
}

int asking_price(float worth) { return std::max(50, int(std::lround(worth / 50.0f)) * 50); }

Model make_window_cards(const Model& car, const CarDef& def, const std::vector<std::string>& hidden, int price) {
    outdoor::Builder b;
    const bool along_z = car.max.z - car.min.z >= car.max.x - car.min.x;
    const int A = along_z ? 2 : 0, C = along_z ? 0 : 2;  // along the car, across it
    auto axis = [](const Vec3& v, int k) { return k == 0 ? v.x : k == 1 ? v.y : v.z; };
    const float mid = (axis(car.min, A) + axis(car.max, A)) * 0.5f;
    b.begin("windowcard", 1, 1, 1, 0);
    bool any = false;
    for (const auto& p : def.parts) {
        std::string n = p.name;
        for (char& ch : n) ch = char(std::tolower(static_cast<unsigned char>(ch)));
        const bool glass = n.find("windshield") != std::string::npos || n.find("window") != std::string::npos;
        if (!glass || p.mesh.empty() || n.find("side") != std::string::npos || n.find("door") != std::string::npos) continue;
        if (std::find(hidden.begin(), hidden.end(), p.mesh) != hidden.end()) continue;
        Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        for (const auto& mp : car.parts) {
            if (mp.node != p.mesh) continue;
            for (uint32_t i = mp.first; i < mp.first + mp.count; ++i) {
                const auto& v = car.vertices[i];
                lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
                hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
            }
        }
        if (lo.x > hi.x) continue;
        const float wc = (axis(lo, A) + axis(hi, A)) * 0.5f;
        if (std::fabs(wc - mid) < 1) continue;  // not at an end of the car
        const float dir = wc > mid ? 1.0f : -1.0f;  // outward
        const float depth = axis(hi, A) - axis(lo, A), height = hi.y - lo.y, width = axis(hi, C) - axis(lo, C);
        if (height < 4 || width < 10) continue;
        // the glass is opaque in this renderer, so the card sits just outside it, on the slope from the outer
        // bottom edge to the inner top edge, low down on the passenger side
        const float outer = dir > 0 ? axis(hi, A) : axis(lo, A);
        const float slope = std::sqrt(depth * depth + height * height);
        const float cw = std::min(width * 0.30f, slope * 0.8f), ch = cw * 80.0f / 128.0f;
        const float cc = (axis(lo, C) + axis(hi, C)) * 0.5f + width * 0.2f * (dir > 0 ? 1 : -1);
        const float t0 = 0.10f, t1 = std::min(0.95f, t0 + ch / slope);
        auto P = [&](float across, float t) {
            const float y = lo.y + t * height, al = outer - dir * t * depth + dir * 1.6f;
            Vec3 v{0, y + 0.6f, 0};
            if (A == 2) { v.z = al; v.x = across; } else { v.x = al; v.z = across; }
            return v;
        };
        // right hand for a viewer outside looking back along -dir: +x (along z) or -z (along x) when dir > 0
        const float rsign = (A == 2) ? dir : -dir;
        const float l = cc - rsign * cw * 0.5f, r = cc + rsign * cw * 0.5f;
        const float y0 = t0, y1 = t1;
        b.quad(P(l, y0), P(r, y0), P(r, y1), P(l, y1), 0, 1, 1, 0);
        any = true;
    }
    Model m = b.finish("windowcards");
    if (any) m.textures.push_back(price_card_image(price));
    else m.parts.clear();
    return m;
}

}  // namespace gh
