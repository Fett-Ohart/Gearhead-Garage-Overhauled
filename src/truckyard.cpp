#include "truckyard.h"

#include "holidaydeco.h"

#include "haul.h"
#include "hitch.h"
#include "mechanic.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <random>

#include "outdoor_build.h"

namespace gh::truckyard {

namespace {
bool in_yard(Mechanic& m, const OwnedCar& c) {
    return !c.job_car && !c.in_workshop && c.parked_bay < 0 && is_yard_car_id(c.car_id) && !haul::on_road(m, c.career_num);
}
std::vector<OwnedCar*> standing(Mechanic& m) {  // every yard vehicle that needs a bay of its own
    std::vector<OwnedCar*> out;
    for (auto& c : m.cars) {
        if (!in_yard(m, c)) continue;
        bool riding = false;
        if (c.towed_by > 0)
            for (const auto& t : m.cars)
                if (&t != &c && t.career_num == c.towed_by && in_yard(m, t)) { riding = true; break; }
        if (!riding) out.push_back(&c);
    }
    return out;
}
}  // namespace

std::vector<OwnedCar*> bay_cars(Mechanic& m) {
    auto out = standing(m);
    if (int(out.size()) > m.truck_bays) out.resize(size_t(std::max(0, m.truck_bays)));
    return out;
}

int free_bays(Mechanic& m) { return std::max(0, m.truck_bays - int(standing(m).size())); }
namespace {

using outdoor::Builder;
constexpr float kPi = 3.14159265f;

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

Image bricks() {
    Image im = tile_noise(128, 0.62f, 0.26f, 0.18f, 0.3f, 21);
    for (int j = 0; j < 128; ++j)
        for (int i = 0; i < 128; ++i) {
            const int row = j / 16, off = (row % 2) * 16;
            if (j % 16 < 2 || (i + off) % 32 < 2) outdoor::put(im, i, j, 0.72f, 0.70f, 0.66f, 1);
        }
    return im;
}

Image planks() {
    Image im = tile_noise(128, 0.62f, 0.46f, 0.28f, 0.35f, 31);
    for (int j = 0; j < 128; ++j)
        for (int i = 0; i < 128; ++i)
            if (j % 32 < 2) outdoor::put(im, i, j, 0.30f, 0.22f, 0.14f, 1);
    return im;
}

// The bays' painted numbers: kMaxBays cells of 64 x 64 across, dark digits on worn gold.
Image bay_numbers() {
    const int cell = 64;
    Image im = tile_noise(cell * kMaxBays, 0.95f, 0.72f, 0.12f, 0.18f, 41);
    Image out = outdoor::blank(cell * kMaxBays, cell);
    for (int j = 0; j < cell; ++j)
        for (int i = 0; i < cell * kMaxBays; ++i) {
            const uint8_t* p = &im.rgba[(size_t(j) * size_t(im.width) + size_t(i)) * 4];
            outdoor::put(out, i, j, p[0] / 255.0f, p[1] / 255.0f, p[2] / 255.0f, 1);
        }
    for (int k = 0; k < kMaxBays; ++k) {
        const std::string t = std::to_string(k + 1);
        const int px = 6;
        outdoor::paint_text(out, t, k * cell + (cell - outdoor::text_width(t, px)) / 2, (cell - 7 * px) / 2, px, 0.14f, 0.11f, 0.08f, uint32_t(k + 1));
    }
    return out;
}

Image sign_board() {
    Image im = tile_noise(256, 0.84f, 0.67f, 0.16f, 0.22f, 51);
    for (int j = 0; j < 128; ++j)
        for (int i = 0; i < 256; ++i)
            if (i < 6 || i > 249 || j < 5 || j > 122) outdoor::put(im, i, j, 0.16f, 0.12f, 0.08f, 1);
    const std::string top = "TRUCK YARD", bottom = "DIESEL  PARKING  REPAIRS";
    outdoor::paint_text(im, top, (256 - outdoor::text_width(top, 4)) / 2, 22, 4, 0.14f, 0.11f, 0.08f, 2);
    outdoor::paint_text(im, bottom, (256 - outdoor::text_width(bottom, 2)) / 2, 84, 2, 0.14f, 0.11f, 0.08f, 3);
    return im;
}

Image for_sale() {
    Image im = outdoor::blank(64, 32);
    for (int j = 0; j < 32; ++j)
        for (int i = 0; i < 64; ++i) outdoor::put(im, i, j, 0.96f, 0.95f, 0.9f, 1);
    outdoor::paint_text(im, "FOR", (64 - outdoor::text_width("FOR", 2)) / 2, 2, 2, 0.75f, 0.1f, 0.08f, 5);
    outdoor::paint_text(im, "SALE", (64 - outdoor::text_width("SALE", 2)) / 2, 17, 2, 0.75f, 0.1f, 0.08f, 6);
    return im;
}

// A flat patch a hair above the ground (stripes, paint, stains).
void flat(Builder& b, float x0, float z0, float x1, float z1, float y, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) {
    b.quad({x0, y, z1}, {x1, y, z1}, {x1, y, z0}, {x0, y, z0}, u0, v0, u1, v1);
}

}  // namespace

float stall_z(int k) { return float(k) * kPitch; }

Mat4 stall_place(int row, int k, Vec3 mn, Vec3 mx, float rest) {
    const float cz = (mn.z + mx.z) * 0.5f;
    if (row == 0)  // faces +x: turned half round, so the model's front (min x) ends up at +x
        return translate({kNoseA, kGround, stall_z(k)}) * rotate({0, 1, 0}, kPi) * translate({-mn.x, -rest, -cz});
    return translate({kNoseB, kGround, stall_z(k)}) * translate({-mn.x, -rest, -cz});
}

Mat4 behind_place(int row, int k, float tractor_len, Vec3 mn, Vec3 mx, float rest, float gap) {
    const float cz = (mn.z + mx.z) * 0.5f;
    if (row == 0)
        return translate({kNoseA - tractor_len - gap, kGround, stall_z(k)}) * rotate({0, 1, 0}, kPi) * translate({-mn.x, -rest, -cz});
    return translate({kNoseB + tractor_len + gap, kGround, stall_z(k)}) * translate({-mn.x, -rest, -cz});
}

float used_price(float worth) { return std::max(100.0f, std::round(worth * 0.9f / 100.0f) * 100.0f); }

Scenery scenery_at(int row, int k, int bays, const std::vector<int>& sold) {
    Scenery s;
    if (row == 0 && k < bays) return s;  // the player's bay: whatever the player parks there
    if (std::find(sold.begin(), sold.end(), stall_id(row, k)) != sold.end()) return s;  // bought: empty for now
    std::mt19937 r(uint32_t(row * 97 + k * 13 + 7));
    const int roll = int(r() % 100);
    s.kind = roll < 14 ? 0 : roll < 64 ? 1 : roll < 80 ? 2 : 3;
    s.paint = int(r() % 8);
    s.van = int(r() % 5);
    s.for_sale = (s.kind == 1 || s.kind == 2) && r() % 5 == 0;
    return s;
}

Model make_dressing(int bays, const std::vector<int>& sold, const std::string& holiday) {
    bays = std::clamp(bays, kStartBays, kMaxBays);
    Builder b;
    std::vector<Image> tex;
    tex.push_back(tile_noise(256, 0.42f, 0.52f, 0.30f, 0.35f, 1));   // 0 grass
    tex.push_back(tile_noise(256, 0.34f, 0.34f, 0.35f, 0.22f, 2));   // 1 asphalt
    tex.push_back(bay_numbers());                                     // 2
    tex.push_back(bricks());                                          // 3
    tex.push_back(planks());                                          // 4
    tex.push_back(sign_board());                                      // 5
    tex.push_back(tile_noise(128, 0.70f, 0.70f, 0.68f, 0.2f, 7));    // 6 concrete
    tex.push_back(for_sale());                                        // 7
    const float g = kGround;
    const float zEnd = stall_z(kStalls - 1) + kPitch * 0.5f, zStart = -kPitch * 0.5f;

    b.begin("truckyard:grass", 1, 1, 1, 0);
    { const float R = 30000, t = 300; b.quad({-R, g - 2, R}, {R, g - 2, R}, {R, g - 2, -R}, {-R, g - 2, -R}, -R / t, R / t, R / t, -R / t); }
    b.begin("truckyard:asphalt", 1, 1, 1, 1);
    flat(b, -1500, -1400, 3000, 4500, g, -1500 / 240.0f, -1400 / 240.0f, 3000 / 240.0f, 4500 / 240.0f);

    // stall stripes, the lane dashes, and the player's gold numbered bays
    b.begin("truckyard:stripes", 0.86f, 0.84f, 0.74f);
    for (int k = 0; k <= kStalls; ++k) {
        const float z = zStart + float(k) * kPitch;
        flat(b, -1200, z - 6, kNoseA, z + 6, g + 0.8f);
        flat(b, kNoseB, z - 6, 2700, z + 6, g + 0.8f);
    }
    flat(b, kNoseA - 6, zStart, kNoseA + 6, zEnd, g + 0.8f);
    flat(b, kNoseB - 6, zStart, kNoseB + 6, zEnd, g + 0.8f);
    b.begin("truckyard:dashes", 0.85f, 0.70f, 0.15f);
    for (float z = -1200; z < 4200; z += 260) flat(b, kLaneX - 5, z, kLaneX + 5, z + 130, g + 0.8f);
    b.begin("truckyard:bays", 1, 1, 1, 2);
    for (int k = 0; k < bays; ++k) {
        const float z = stall_z(k), u0 = float(k) / kMaxBays, u1 = float(k + 1) / kMaxBays;
        const float xl = kNoseA + 15, xh = kNoseA + 185, zl = z - 85, zh = z + 85, y = g + 1;
        // read from the overview (it looks toward +z with -x on its right): top toward +z, left to right toward -x
        b.vert({xh, y, zh}, {0, 1, 0}, u0, 0); b.vert({xl, y, zl}, {0, 1, 0}, u1, 1); b.vert({xl, y, zh}, {0, 1, 0}, u1, 0);
        b.vert({xh, y, zh}, {0, 1, 0}, u0, 0); b.vert({xh, y, zl}, {0, 1, 0}, u0, 1); b.vert({xl, y, zl}, {0, 1, 0}, u1, 1);
    }
    b.begin("truckyard:chocks", 0.85f, 0.70f, 0.10f);
    for (int k = 0; k < bays; ++k)
        for (int side : {-1, 1}) b.box({kNoseA - 110, g, stall_z(k) + float(side) * 70 - 14}, {kNoseA - 80, g + 16, stall_z(k) + float(side) * 70 + 14});
    // FOR SALE boards on stands in front of the used rigs other haulers are selling
    for (int row = 0; row < 2; ++row)
        for (int k = 0; k < kStalls; ++k) {
            if (!scenery_at(row, k, bays, sold).for_sale) continue;
            const float x = row == 0 ? kNoseA + 60 : kNoseB - 60, z = stall_z(k) + 60, f = row == 0 ? 1.0f : -1.0f;
            b.begin("truckyard:salestand", 0.35f, 0.25f, 0.15f);
            b.box({x - 3, g, z - 40}, {x + 3, g + 70, z - 34});
            b.box({x - 3, g, z + 34}, {x + 3, g + 70, z + 40});
            b.begin("truckyard:saleboard", 1, 1, 1, 7);
            b.quad({x + 4 * f, g + 60, z + 44 * f}, {x + 4 * f, g + 60, z - 44 * f}, {x + 4 * f, g + 104, z - 44 * f}, {x + 4 * f, g + 104, z + 44 * f}, 0, 1, 1, 0);
        }
    // oil stains under where engines sit
    b.begin("truckyard:stains", 0.22f, 0.21f, 0.20f);
    std::mt19937 st(9);
    for (int k = 0; k < kStalls; ++k)
        for (float x : {kNoseA - 260, kNoseB + 260}) {
            const float cx = x + float(int(st() % 120) - 60), cz = stall_z(k) + float(int(st() % 80) - 40), r = 40 + float(st() % 50);
            for (int i = 0; i < 9; ++i) {
                const float a0 = 2 * kPi * i / 9, a1 = 2 * kPi * (i + 1) / 9;
                b.vert({cx, g + 0.9f, cz}, {0, 1, 0}, 0, 0);
                b.vert({cx + r * std::cos(a1), g + 0.9f, cz + r * 0.7f * std::sin(a1)}, {0, 1, 0}, 0, 0);
                b.vert({cx + r * std::cos(a0), g + 0.9f, cz + r * 0.7f * std::sin(a0)}, {0, 1, 0}, 0, 0);
            }
        }

    // office and fuel canopy at the far end
    b.begin("truckyard:office", 1, 1, 1, 3);
    b.box({1700, g, 3500}, {2600, g + 300, 4200});
    b.begin("truckyard:officeroof", 0.35f, 0.33f, 0.32f);
    b.box({1680, g + 300, 3480}, {2620, g + 330, 4220});
    b.begin("truckyard:windows", 0.35f, 0.50f, 0.60f);
    b.shiny();
    for (int i = 0; i < 4; ++i) b.box({1694, g + 110, 3580 + float(i) * 160}, {1702, g + 230, 3680 + float(i) * 160});
    b.begin("truckyard:door", 0.45f, 0.32f, 0.20f);
    b.box({1694, g, 3540}, {1701, g + 210, 3570});
    b.begin("truckyard:canopy", 0.92f, 0.92f, 0.94f);
    b.box({250, g + 430, 3700}, {1300, g + 470, 4150});
    b.begin("truckyard:canopyband", 0.70f, 0.12f, 0.10f);
    b.box({245, g + 400, 3695}, {1305, g + 430, 4155});
    b.begin("truckyard:canopylight", 1.0f, 0.96f, 0.85f);
    b.glow();
    for (float x : {450.0f, 775.0f, 1100.0f}) b.box({x - 60, g + 396, 3880}, {x + 60, g + 400, 3970});
    b.begin("truckyard:columns", 0.80f, 0.80f, 0.82f);
    for (float x : {350.0f, 1200.0f})
        for (float z : {3800.0f, 4050.0f}) b.cylinder({x, g, z}, 14, 430, 10);
    b.begin("truckyard:pumps", 0.75f, 0.15f, 0.12f);
    for (float x : {550.0f, 1000.0f}) b.box({x - 30, g, 3900}, {x + 30, g + 120, 3960});
    b.begin("truckyard:islands", 1, 1, 1, 6);
    for (float x : {550.0f, 1000.0f}) b.box({x - 70, g, 3880}, {x + 70, g + 12, 3980});
    b.begin("truckyard:tank", 0.85f, 0.85f, 0.82f);
    b.shiny();
    for (int i = 0; i < 18; ++i) {  // lying down: a cylinder along x
        const float a0 = 2 * kPi * i / 18, a1 = 2 * kPi * (i + 1) / 18, R = 90, cy = g + 110, cz = 3900;
        const Vec3 p0{1360, cy + R * std::cos(a0), cz + R * std::sin(a0)}, p1{1360, cy + R * std::cos(a1), cz + R * std::sin(a1)};
        b.quad(p0, p1, p1 + Vec3{280, 0, 0}, p0 + Vec3{280, 0, 0});
    }

    // light poles down the lane, fence, string lights on the far fence
    b.begin("truckyard:poles", 0.50f, 0.50f, 0.52f);
    for (float z : {1600.0f, 3200.0f}) { b.cylinder({kLaneX, g, z}, 8, 700, 8); b.box({kLaneX - 60, g + 690, z - 12}, {kLaneX + 60, g + 705, z + 12}); }
    b.begin("truckyard:polelamps", 1.0f, 0.95f, 0.8f);
    b.glow();
    for (float z : {1600.0f, 3200.0f}) b.box({kLaneX - 50, g + 686, z - 9}, {kLaneX + 50, g + 690, z + 9});
    b.begin("truckyard:fence", 0.55f, 0.55f, 0.57f);
    for (float z = -1400; z <= 4300; z += 250) b.cylinder({-1500, g, z}, 4, 160, 6);
    for (float x = -1500; x <= 3000; x += 250) b.cylinder({x, g, 4500}, 4, 160, 6);
    b.box({-1503, g + 150, -1400}, {-1497, g + 156, 4500});
    b.box({-1500, g + 150, 4497}, {3000, g + 156, 4503});
    b.box({-1503, g + 80, -1400}, {-1497, g + 84, 4500});
    b.box({-1500, g + 80, 4497}, {3000, g + 84, 4503});
    b.begin("truckyard:lightposts", 0.40f, 0.40f, 0.42f);
    for (float z = -1400; z <= 4300; z += 900) b.cylinder({-1450, g, z}, 7, 420, 8);
    b.begin("truckyard:wire", 0.1f, 0.1f, 0.1f);
    std::vector<Vec3> bulbs;
    for (float z = -1400; z + 900 <= 4400; z += 900) {
        const int n = 18;
        for (int i = 0; i < n; ++i) {
            const float t0 = float(i) / n, t1 = float(i + 1) / n;
            const Vec3 p{-1450, g + 410 - 60 * 4 * t0 * (1 - t0), z + 900 * t0}, q{-1450, g + 410 - 60 * 4 * t1 * (1 - t1), z + 900 * t1};
            b.box({p.x - 1, std::min(p.y, q.y) - 1, p.z}, {p.x + 1, std::max(p.y, q.y) + 1, q.z});
            bulbs.push_back(p - Vec3{0, 10, 0});
        }
    }
    b.begin("truckyard:bulbs", 1.0f, 0.86f, 0.45f);
    b.glow();
    for (const Vec3& p : bulbs) b.box(p - Vec3{6, 6, 6}, p + Vec3{6, 6, 6});

    // the roadside sign by the gate, with bulbs along its top
    const float SX = -1150, SZ = -350;
    b.begin("truckyard:signposts", 0.55f, 0.55f, 0.57f);
    b.cylinder({SX - 260, g, SZ}, 10, 620, 8);
    b.cylinder({SX + 260, g, SZ}, 10, 620, 8);
    b.begin("truckyard:signback", 0.30f, 0.30f, 0.32f);
    b.box({SX - 330, g + 400, SZ - 8}, {SX + 330, g + 640, SZ - 2});
    b.begin("truckyard:sign", 1, 1, 1, 5);
    b.quad({SX + 320, g + 410, SZ - 9}, {SX - 320, g + 410, SZ - 9}, {SX - 320, g + 630, SZ - 9}, {SX + 320, g + 630, SZ - 9}, 0, 1, 1, 0);
    b.quad({SX - 320, g + 410, SZ - 1}, {SX + 320, g + 410, SZ - 1}, {SX + 320, g + 630, SZ - 1}, {SX - 320, g + 630, SZ - 1}, 0, 1, 1, 0);
    b.begin("truckyard:signbulbs", 1.0f, 0.90f, 0.5f);
    b.glow();
    for (int k = 0; k < 6; ++k) b.box({SX - 300 + float(k) * 120 - 9, g + 642, SZ - 14}, {SX - 300 + float(k) * 120 + 9, g + 660, SZ + 4});

    // the steel maintenance shed, tires, drums, pallets, tool chest, dumpster, barriers
    b.begin("truckyard:shed", 0.62f, 0.64f, 0.66f);
    b.box({-1300, g, 3744}, {-200, g + 420, 3750});
    b.box({-1306, g, 3150}, {-1300, g + 420, 3750});
    b.begin("truckyard:shedposts", 0.45f, 0.45f, 0.48f);
    for (float x : {-1300.0f, -200.0f})
        for (float z : {3150.0f, 3750.0f}) b.box({x - 8, g, z - 8}, {x + 8, g + 420, z + 8});
    for (int i = 0; i * 30 <= 1100; ++i) {
        b.begin("truckyard:shedroof", i % 2 ? 0.72f : 0.60f, i % 2 ? 0.74f : 0.62f, i % 2 ? 0.76f : 0.64f);
        b.box({-1320 + float(i) * 30, g + 420, 3120}, {-1305 + float(i) * 30, g + 430, 3770});
    }
    auto tires = [&](float x, float z, int n) {
        for (int i = 0; i < n; ++i) {
            b.begin("truckyard:tires", 0.07f, 0.07f, 0.08f);
            b.cylinder({x, g + float(i) * 28, z}, 52, 27, 14, 28);
            b.begin("truckyard:tirehole", 0.03f, 0.03f, 0.03f);
            b.cylinder({x, g + float(i) * 28, z}, 28.5f, 26, 12);
        }
    };
    tires(-1350, 600, 5); tires(-1350, 700, 4); tires(-1250, 650, 6); tires(-1260, 760, 3); tires(-1340, 3450, 5);
    const std::array<std::array<float, 3>, 5> drums{{{0.12f, 0.3f, 0.7f}, {0.7f, 0.14f, 0.1f}, {0.12f, 0.3f, 0.7f}, {0.3f, 0.3f, 0.32f}, {0.2f, 0.5f, 0.2f}}};
    for (int i = 0; i < 5; ++i) {
        b.begin("truckyard:drums", drums[size_t(i)][0], drums[size_t(i)][1], drums[size_t(i)][2]);
        b.shiny();
        b.cylinder({-1380 + float(i % 2) * 60, g, 1000 + float(i) * 70}, 30, 90, 14);
    }
    b.begin("truckyard:pallets", 1, 1, 1, 4);
    auto pallet = [&](float x, float z, int h) { for (int i = 0; i < h; ++i) b.box({x - 60, g + float(i) * 18, z - 50}, {x + 60, g + float(i) * 18 + 14, z + 50}); };
    pallet(-1340, 1450, 3); pallet(-1340, 1580, 2); pallet(-1220, 1500, 1);
    b.begin("truckyard:toolchest", 0.65f, 0.12f, 0.10f);
    b.shiny();
    b.box({-1400, g, 1800}, {-1310, g + 170, 1920});
    b.begin("truckyard:dumpster", 0.15f, 0.38f, 0.20f);
    b.box({-1430, g, -150}, {-1250, g + 160, 150});
    b.begin("truckyard:dumpsterlid", 0.10f, 0.25f, 0.12f);
    b.box({-1440, g + 160, -160}, {-1240, g + 172, 160});
    b.begin("truckyard:barriers", 1, 1, 1, 6);
    for (float x = -900; x < 300; x += 260) b.box({x, g, -1300}, {x + 230, g + 80, -1260});

    // picnic table, vending machine and flag by the office; a service pickup by the shed
    b.begin("truckyard:picnic", 1, 1, 1, 4);
    b.box({1900, g + 70, 3200}, {2100, g + 78, 3300});
    for (float z : {3170.0f, 3330.0f}) b.box({1900, g + 42, z - 15}, {2100, g + 48, z + 15});
    b.begin("truckyard:picniclegs", 0.40f, 0.30f, 0.20f);
    for (float x : {1910.0f, 2080.0f}) b.box({x, g, 3210}, {x + 10, g + 70, 3290});
    b.begin("truckyard:vending", 0.75f, 0.12f, 0.12f);
    b.shiny();
    b.box({1660, g, 3350}, {1695, g + 190, 3450});
    b.begin("truckyard:vendingfront", 0.95f, 0.92f, 0.85f);
    b.glow();
    b.box({1655, g + 60, 3365}, {1660, g + 170, 3435});
    b.begin("truckyard:flagpole", 0.85f, 0.85f, 0.88f);
    b.shiny();
    b.cylinder({2700, g, 3300}, 6, 900, 10);
    b.begin("truckyard:flag", 0.75f, 0.12f, 0.12f);
    b.box({2706, g + 760, 3300}, {2711, g + 880, 3480});
    b.begin("truckyard:flagwhite", 0.95f, 0.95f, 0.95f);
    b.box({2705, g + 800, 3300}, {2712, g + 840, 3480});
    const float PX = -1300, PZ = 2300;
    b.begin("truckyard:pickup", 0.85f, 0.85f, 0.80f);
    b.shiny();
    b.box({PX - 200, g + 30, PZ - 80}, {PX + 200, g + 110, PZ + 80});
    b.box({PX - 20, g + 110, PZ - 75}, {PX + 110, g + 190, PZ + 75});
    b.begin("truckyard:pickupglass", 0.40f, 0.55f, 0.65f);
    b.shiny();
    b.box({PX + 108, g + 120, PZ - 70}, {PX + 112, g + 180, PZ + 70});
    b.begin("truckyard:pickuplight", 0.95f, 0.60f, 0.10f);
    b.glow();
    b.box({PX + 40, g + 190, PZ - 50}, {PX + 70, g + 204, PZ + 50});
    b.begin("truckyard:pickupwheels", 0.07f, 0.07f, 0.08f);
    for (float wx : {PX - 130, PX + 130})
        for (float wz : {PZ - 88, PZ + 76}) {
            for (int i = 0; i < 14; ++i) {  // on its side: a wheel along z
                const float a0 = 2 * kPi * i / 14, a1 = 2 * kPi * (i + 1) / 14, R = 36;
                const Vec3 p0{wx + R * std::cos(a0), g + 36 + R * std::sin(a0), wz}, p1{wx + R * std::cos(a1), g + 36 + R * std::sin(a1), wz};
                b.quad(p0, p1, p1 + Vec3{0, 0, 12}, p0 + Vec3{0, 0, 12});
                b.vert({wx, g + 36, wz + 12}, {0, 0, 1}, 0, 0);
                b.vert(p0 + Vec3{0, 0, 12}, {0, 0, 1}, 0, 0);
                b.vert(p1 + Vec3{0, 0, 12}, {0, 0, 1}, 0, 0);
            }
        }

    // the tree line far out, and a barn and silo on the next farm
    std::mt19937 tr(4);
    auto frand = [&](float a, float c) { return a + (c - a) * float(tr() % 10000) / 10000.0f; };
    for (int i = 0; i < 320; ++i) {
        float x, z;
        if (i < 220) { x = frand(-14000, 14000); z = frand(12000, 14500); }
        else { x = frand(-15000, -9000); z = frand(-2000, 12000); }
        const float s = frand(380, 650), gg = frand(0.16f, 0.26f);
        b.begin("truckyard:trees", 0.17f, gg + 0.1f, 0.10f);
        b.cylinder({x, g, z}, s * 0.15f, s * 0.8f, 6);
        b.cylinder({x, g + s * 0.6f, z}, s, s * 1.2f, 9);
        b.cylinder({x, g + s * 1.0f, z}, s * 0.7f, s * 0.9f, 8);
    }
    b.begin("truckyard:barn", 0.55f, 0.15f, 0.10f);
    b.box({5500, g, 10500}, {6600, g + 700, 11300});
    b.begin("truckyard:silo", 0.70f, 0.70f, 0.72f);
    b.cylinder({6900, g, 10900}, 260, 1300, 16);

    // Holiday dressing (holidaydeco): the canopy's front edge, the office door and roof edge, the sign, the lane
    // poles and the flagpole, the picnic table, the far fence, ground by the office and the gate. No bunting: the
    // side fence already has its string lights.
    if (!holiday.empty()) {
        using holidaydeco::Spot;
        using holidaydeco::SpotKind;
        const Vec3 view{0, 0, -1}, west{-1, 0, 0};
        const std::vector<Spot> spots = {
            {SpotKind::canopy_edge, {775, g + 400, 3693}, view, 1050, 1.8f},
            {SpotKind::banner, {775, g + 560, 3693}, view, 700, 1.8f},
            {SpotKind::door, {1693, g, 3555}, west, 60, 1.8f},
            {SpotKind::roof_edge, {1678, g + 330, 3850}, west, 700, 1.8f},
            {SpotKind::window, {1692, g + 110, 3790}, west, 100, 1.8f},
            {SpotKind::sign, {SX, g + 662, SZ - 4}, view, 640, 1.8f},
            {SpotKind::post, {kLaneX, g, 1600}, view, 60, 1.8f},
            {SpotKind::post, {kLaneX, g, 3200}, view, 60, 1.8f},
            {SpotKind::post, {2700, g, 3300}, view, 60, 1.8f},
            {SpotKind::table, {2000, g + 78, 3250}, view, 150, 1.8f},
            {SpotKind::fence, {700, g, 4495}, view, 2000, 1.8f},
            {SpotKind::ground, {2150, g, 2950}, view, 320, 1.8f},
            {SpotKind::ground, {-950, g, -900}, view, 320, 1.8f},
            {SpotKind::stack, {-1250, g + 168, 650}, view, 60, 1.8f},  // the tall tire stack
        };
        holidaydeco::add(b, tex, "truckyard", holiday, spots, 31);
    }

    Model m = b.finish("truckyard");
    m.textures = std::move(tex);
    return m;
}

Model make_van(int stripe) {
    Builder b;
    static const float bands[6][3] = {{0, 0, 0}, {0.12f, 0.25f, 0.6f}, {0.6f, 0.1f, 0.1f}, {0.15f, 0.4f, 0.22f}, {0.85f, 0.7f, 0.15f}, {0.3f, 0.3f, 0.32f}};
    const float L = 1000, W = 78, y0 = 80, y1 = 252;
    b.begin("van:body", 0.95f, 0.95f, 0.95f);
    b.shiny();
    b.box({-L / 2, y0, -W}, {L / 2, y1, W});
    b.begin("van:doors", 0.80f, 0.80f, 0.80f);
    b.box({L / 2, y0 + 4, -W + 4}, {L / 2 + 3, y1 - 4, W - 4});
    b.begin("van:frame", 0.18f, 0.18f, 0.19f);
    b.box({-L / 2 + 20, 56, -W + 10}, {L / 2 - 10, y0, W - 10});
    b.box({L / 2 - 20, 40, -W}, {L / 2, 50, W});  // the bumper
    b.begin("van:legs", 0.35f, 0.35f, 0.37f);
    for (float z : {-W + 16, W - 22}) b.box({-L / 2 + 280, 0, z}, {-L / 2 + 292, 60, z + 6});
    b.box({-L / 2 + 280, 0, -W + 10}, {-L / 2 + 300, 6, W - 10});
    const int st = std::clamp(stripe, 0, 5);
    if (st > 0) {
        b.begin("van:stripe", bands[st][0], bands[st][1], bands[st][2]);
        for (float z : {-W - 1.0f, W + 1.0f}) {
            const float zz = z < 0 ? z - 1 : z;
            b.box({-L / 2 + 40, 150, std::min(z, zz)}, {L / 2 - 60, 166, std::max(z, zz) + 0.5f});
        }
    }
    b.begin("van:tires", 0.07f, 0.07f, 0.08f);
    for (float x : {L / 2 - 210, L / 2 - 120})
        for (float z0 : {-W + 2, W - 30}) {
            for (int i = 0; i < 14; ++i) {
                const float a0 = 2 * kPi * i / 14, a1 = 2 * kPi * (i + 1) / 14, R = 32;
                const Vec3 p0{x + R * std::cos(a0), 32 + R * std::sin(a0), z0}, p1{x + R * std::cos(a1), 32 + R * std::sin(a1), z0};
                b.quad(p0, p1, p1 + Vec3{0, 0, 28}, p0 + Vec3{0, 0, 28});
                for (float zz : {z0, z0 + 28}) {
                    b.vert({x, 32, zz}, {0, 0, zz > z0 ? 1.0f : -1.0f}, 0, 0);
                    b.vert(zz > z0 ? p0 + Vec3{0, 0, 28} : p1, {0, 0, 1}, 0, 0);
                    b.vert(zz > z0 ? p1 + Vec3{0, 0, 28} : p0, {0, 0, 1}, 0, 0);
                }
            }
        }
    return b.finish("van");
}

namespace {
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

Camera overview(int bays) {
    // UI page 13a: eye (1150, 620, -700) looking at (100, 0, 1500), fov 46 degrees; all 10 bays pull it back
    const float back = bays >= kMaxBays ? 1.3f : 1.0f;
    const Vec3 target{100, 0, 1500};
    const Vec3 eye = target + (Vec3{1150, 620, -700} - target) * back;
    return cam_from(eye, target, 46.0f * kPi / 180.0f);
}

Camera bay_view(int bay) {
    // from the lane, a little above the cab, looking at the rig's front three quarters
    const float z = stall_z(std::clamp(bay, 0, kMaxBays - 1));
    return cam_from({kLaneX + 250, 330, z - 520}, {kNoseA - 280, 150, z}, 40.0f * kPi / 180.0f);
}

Camera walk_view(int bay, float rig_len) {
    // standing in the next stall, looking side-on at the whole rig
    const float z = stall_z(std::clamp(bay, 0, kMaxBays - 1));
    const float mid = kNoseA - std::max(400.0f, rig_len) * 0.5f;
    return cam_from({mid + 60, 170, z - std::max(700.0f, rig_len * 0.95f)}, {mid, 130, z}, 40.0f * kPi / 180.0f);
}

Camera glide(const Camera& from, const Camera& want, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    const float s = t * t * (3 - 2 * t);
    Camera c = want;
    c.target = from.target + (want.target - from.target) * s;
    float dy = want.yaw - from.yaw;
    while (dy > kPi) dy -= 2 * kPi;
    while (dy < -kPi) dy += 2 * kPi;
    c.yaw = from.yaw + dy * s;
    c.pitch = from.pitch + (want.pitch - from.pitch) * s;
    c.distance = from.distance + (want.distance - from.distance) * s;
    c.fov_y = from.fov_y + (want.fov_y - from.fov_y) * s;
    return c;
}

}  // namespace gh::truckyard
