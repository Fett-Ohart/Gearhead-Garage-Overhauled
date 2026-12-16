#include "storescene.h"

#include <algorithm>
#include <cmath>

#include "outdoor_build.h"

namespace gh {
namespace {

using outdoor::Builder;

constexpr float kPi = 3.14159265f;
constexpr float kDoorZone = 90.0f;   // z kept clear of side racks by the door (tire stacks stand there)
constexpr float kRowY[] = {8.0f, 88.0f, 138.0f, 188.0f};  // shelf tops: the low shelf, then three rows
constexpr float kRowH[] = {74.0f, 44.0f, 44.0f, 44.0f};   // clear height above each
constexpr float kRackTop = 238.0f;

Image noise_tile(int n, float r, float g, float b, float amt, uint32_t seed) {
    Image im = outdoor::blank(n, n);
    outdoor::Noise a(8, seed), c(48, seed + 7);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float u = (i + 0.5f) / n, v = (j + 0.5f) / n;
            const float k = 1 - amt + amt * (0.55f * a.at(u, v) + 0.45f * c.at(u, v));
            outdoor::put(im, i, j, r * k, g * k, b * k, 1);
        }
    return im;
}

Image block_wall() {  // painted cinder block, two courses a tile, mortar lines
    Image im = noise_tile(128, 0.66f, 0.66f, 0.62f, 0.22f, 21);
    for (int j = 0; j < 128; ++j)
        for (int i = 0; i < 128; ++i) {
            const int course = j / 64, off = course % 2 ? 64 : 0;
            if (j % 64 < 3 || (i + off) % 128 < 3) outdoor::put(im, i, j, 0.46f, 0.46f, 0.44f, 1);
        }
    return im;
}

Image floor_tile() {  // swept concrete with a seam, a few oil spots
    Image im = noise_tile(256, 0.56f, 0.55f, 0.52f, 0.25f, 33);
    outdoor::Rng r{5};
    for (int s = 0; s < 3; ++s) {
        const float cx = r.next() * 256, cy = r.next() * 256, rad = 8 + r.next() * 14;
        for (int j = 0; j < 256; ++j)
            for (int i = 0; i < 256; ++i) {
                const float d = std::hypot(i - cx, j - cy);
                if (d < rad) {
                    uint8_t* p = &im.rgba[(size_t(j) * 256 + size_t(i)) * 4];
                    const float k = 0.75f + 0.25f * d / rad;
                    p[0] = uint8_t(p[0] * k); p[1] = uint8_t(p[1] * k); p[2] = uint8_t(p[2] * k);
                }
            }
    }
    for (int j = 0; j < 256; ++j) for (int i = 0; i < 2; ++i) outdoor::put(im, i, j, 0.38f, 0.38f, 0.36f, 1);
    return im;
}

Image sign_board(const std::string& text) {  // stenciled board over the door
    Image im = noise_tile(256, 0.86f, 0.68f, 0.16f, 0.25f, 9);
    for (int j = 0; j < 256; ++j)
        for (int i = 0; i < 256; ++i)
            if (i < 6 || i > 249 || (j % 128) < 5 || (j % 128) > 122) outdoor::put(im, i, j, 0.16f, 0.13f, 0.10f, 1);
    const int px = std::max(2, std::min(5, 236 / std::max(1, outdoor::text_width(text, 1))));
    outdoor::paint_text(im, text, (256 - outdoor::text_width(text, px)) / 2, (128 - 7 * px) / 2, px, 0.14f, 0.12f, 0.10f, 3);
    return im;
}

Image tag_board(int n) {  // the little paper number tag on each rack set
    Image im = noise_tile(64, 0.92f, 0.88f, 0.76f, 0.12f, uint32_t(40 + n));
    const std::string t = std::to_string(n);
    outdoor::paint_text(im, t, (64 - outdoor::text_width(t, 4)) / 2, (64 - 28) / 2, 4, 0.16f, 0.14f, 0.12f, 2);
    return im;
}

// The rack sets: where each stands and which way it faces (from the floor plan, StoreLayout::racks).
struct Bay {
    Vec3 mid;    // middle of its footprint, on the floor
    float yaw;   // turns local +z (out of the wall, toward the room) into the world
};

float turn_yaw(int turn) { return kPi - float(turn & 3) * kPi / 2; }

std::vector<Bay> bays_of(const StoreLayout& lay) {
    std::vector<Bay> out;
    for (const auto& r : lay.racks) out.push_back({{float(r[0]) * kPlanCell, 0, float(r[1]) * kPlanCell}, turn_yaw(r[2])});
    return out;
}

Vec3 out_dir(float yaw) { return {std::sin(yaw), 0, std::cos(yaw)}; }
Vec3 along_dir(float yaw) { return {std::cos(yaw), 0, -std::sin(yaw)}; }

}  // namespace

namespace {
struct Box2 { float x0, z0, x1, z1; };
Box2 foot(const std::array<int, 3>& r) {  // a rack's floor footprint
    const float cx = float(r[0]) * kPlanCell, cz = float(r[1]) * kPlanCell;
    const bool across = (r[2] & 1) == 0;  // faces -z/+z: runs along x
    const float hw = (across ? kRackBay : kRackDepth) / 2, hd = (across ? kRackDepth : kRackBay) / 2;
    return {cx - hw, cz - hd, cx + hw, cz + hd};
}
bool overlap(const Box2& a, const Box2& b) { return a.x0 < b.x1 && b.x0 < a.x1 && a.z0 < b.z1 && b.z0 < a.z1; }
std::vector<Box2> keep_clear(const StoreLayout& lay) {  // the door way and the tire stacks
    std::vector<Box2> v{{-55, 0, 55, 70}};
    for (const Vec3& p : tire_stacks(lay)) v.push_back({p.x - 23, p.z - 23, p.x + 23, p.z + 23});
    return v;
}
}  // namespace

std::vector<Vec3> tire_stacks(const StoreLayout& lay) {
    std::vector<Vec3> stacks = {{-150, 0, 34}, {-104, 0, 34}, {104, 0, 34}, {150, 0, 34}};
    if (lay.level >= 4)
        for (float z : {100.0f, 146.0f}) { stacks.push_back({-150, 0, z}); stacks.push_back({150, 0, z}); }
    return stacks;
}

bool store_rack_ok(const StoreLayout& lay, const std::vector<std::array<int, 3>>& racks, size_t i) {
    if (i >= racks.size()) return false;
    const Box2 f = foot(racks[i]);
    if (f.x0 < -lay.width / 2 - 0.1f || f.x1 > lay.width / 2 + 0.1f || f.z0 < -0.1f || f.z1 > lay.depth + 0.1f) return false;
    for (const Box2& k : keep_clear(lay)) if (overlap(f, k)) return false;
    for (size_t j = 0; j < racks.size(); ++j) if (j != i && overlap(f, foot(racks[j]))) return false;
    return true;
}

std::vector<std::array<int, 3>> store_default_racks(const StoreLayout& lay) {
    std::vector<std::array<int, 3>> out;
    const int back = std::min(lay.bays, 3), side = lay.bays - back;
    const int c = int(kPlanCell);
    for (int i = 0; i < back; ++i) out.push_back({(i - (back - 1) / 2) * 100 / c - ((back - 1) % 2) * 50 / c, int(lay.depth - 25) / c, 0});
    for (int k = 0; k < side; ++k) {
        const bool left = k % 2 == 0;
        out.push_back({(left ? -155 : 155) / c, int(lay.depth - 110 - float(k / 2) * kRackBay) / c, left ? 1 : 3});
    }
    return out;
}

std::vector<std::array<int, 3>> store_fit_racks(const StoreLayout& lay, const std::vector<std::array<int, 3>>& saved) {
    std::vector<std::array<int, 3>> out;
    for (const auto& r : saved) {  // the player's racks, as far as they still fit
        if (int(out.size()) >= lay.bays) break;
        out.push_back(r);
        if (!store_rack_ok(lay, out, out.size() - 1)) out.pop_back();
    }
    const auto def = store_default_racks(lay);
    for (const auto& r : def) {  // new racks from a shelving step: their usual place, else the first free one
        if (int(out.size()) >= lay.bays) break;
        out.push_back(r);
        if (store_rack_ok(lay, out, out.size() - 1)) continue;
        bool placed = false;
        for (int turn : {r[2], (r[2] + 1) & 3, (r[2] + 2) & 3, (r[2] + 3) & 3})
            for (int z = int(lay.depth / kPlanCell); z >= 0 && !placed; --z)
                for (int x = int(-lay.width / 2 / kPlanCell); x <= int(lay.width / 2 / kPlanCell) && !placed; ++x) {
                    out.back() = {x, z, turn};
                    placed = store_rack_ok(lay, out, out.size() - 1);
                }
        if (!placed) out.back() = r;  // never happens with the shed sizes; overlapping beats missing
    }
    return out;
}

StoreLayout store_layout(int level, const std::vector<std::array<int, 3>>& racks) {
    StoreLayout lay;
    lay.level = std::clamp(level, 1, 5);
    static const int kSpots[] = {8, 24, 48, 96, 160};
    lay.bays = kSpots[lay.level - 1] / 8;
    const int side = std::max(0, lay.bays - 3), per_side = (side + 1) / 2;
    lay.width = 360;
    lay.depth = std::ceil(std::max(300.0f, kDoorZone + float(per_side) * kRackBay + kRackDepth + 24) / 10.0f) * 10.0f;
    lay.height = 280;
    lay.racks = store_fit_racks(lay, racks);
    const auto bays = bays_of(lay);
    for (int b = 0; b < int(bays.size()); ++b) {
        const Bay& bay = bays[size_t(b)];
        const Vec3 out = out_dir(bay.yaw), al = along_dir(bay.yaw);
        for (int row = 0; row < 4; ++row)
            for (int k = 0; k < 2; ++k) {
                ShelfSpot s;
                s.at = bay.mid + al * ((float(k) - 0.5f) * kRackBay / 2) + Vec3{0, kRowY[row] + 3, 0} + out * 2.0f;
                s.w = kRackBay / 2;
                s.d = kRackDepth;
                s.h = kRowH[row] - 3;
                s.low = row == 0;
                s.bay = b;
                s.row = row;
                s.facing = bay.yaw;
                lay.spots.push_back(s);
            }
    }
    const std::vector<Vec3> stacks = tire_stacks(lay);
    for (const Vec3& p : stacks) {
        ShelfSpot s;
        s.at = p;
        s.w = 42;
        s.d = 42;
        s.h = 120;
        s.tire = true;
        s.bay = -1;
        s.facing = p.x < 0 ? kPi / 2 : -kPi / 2;
        lay.spots.push_back(s);
    }
    return lay;
}

Model make_store_room(const StoreLayout& lay) {
    Builder b;
    std::vector<Image> tex;
    tex.push_back(floor_tile());                 // 0
    tex.push_back(block_wall());                 // 1
    tex.push_back(sign_board("STOREROOM"));      // 2
    tex.push_back(noise_tile(64, 0.88f, 0.68f, 0.12f, 0.18f, 3));  // 3 rack yellow, a little worn
    tex.push_back(noise_tile(64, 0.58f, 0.59f, 0.60f, 0.20f, 4));  // 4 galvanized shelf
    tex.push_back(noise_tile(64, 0.42f, 0.30f, 0.20f, 0.30f, 5));  // 5 door wood
    const int tag0 = int(tex.size());
    const auto bays = bays_of(lay);
    for (int i = 0; i < int(bays.size()); ++i) tex.push_back(tag_board(i + 1));
    const float W = lay.width / 2, D = lay.depth, H = lay.height, T = 12;
    b.begin("store:floor:concrete", 1, 1, 1, 0);
    b.quad({-W, 0, D}, {W, 0, D}, {W, 0, 0}, {-W, 0, 0}, 0, D / 200, 2 * W / 200, 0);
    b.begin("store:ceiling:boards", 0.34f, 0.31f, 0.27f, 5);
    b.quad({-W, H, 0}, {W, H, 0}, {W, H, D}, {-W, H, D}, 0, 0, 2, D / 120);
    // walls: the inside face of each, the block texture at real size (about 40 x 20 a block)
    b.begin("store:back:wall", 1, 1, 1, 1);
    b.quad({W, 0, D}, {-W, 0, D}, {-W, H, D}, {W, H, D}, 0, H / 80, 2 * W / 80, 0);
    b.begin("store:left:wall", 1, 1, 1, 1);
    b.quad({-W, 0, D}, {-W, 0, 0}, {-W, H, 0}, {-W, H, D}, 0, H / 80, D / 80, 0);
    b.begin("store:right:wall", 1, 1, 1, 1);
    b.quad({W, 0, 0}, {W, 0, D}, {W, H, D}, {W, H, 0}, 0, H / 80, D / 80, 0);
    b.begin("store:front:wall", 1, 1, 1, 1);
    b.quad({-W, 0, 0}, {-45, 0, 0}, {-45, H, 0}, {-W, H, 0}, 0, H / 80, (W - 45) / 80, 0);
    b.quad({45, 0, 0}, {W, 0, 0}, {W, H, 0}, {45, H, 0}, 0, H / 80, (W - 45) / 80, 0);
    b.quad({-45, 210, 0}, {45, 210, 0}, {45, H, 0}, {-45, H, 0}, 0, (H - 210) / 80, 90 / 80.0f, 0);
    b.begin("store:front:door", 1, 1, 1, 5);
    b.box({-45, 0, -T}, {45, 210, -1});
    b.begin("store:front:frame", 0.22f, 0.20f, 0.18f);
    b.box({-50, 0, 0}, {-45, 214, 3});
    b.box({45, 0, 0}, {50, 214, 3});
    b.box({-50, 210, 0}, {50, 214, 3});
    b.begin("store:back:sign", 1, 1, 1, 2);
    b.quad({70, H - 34, D - 1}, {-70, H - 34, D - 1}, {-70, H - 6, D - 1}, {70, H - 6, D - 1}, 0, 0.5f, 1, 0);
    // racks: four yellow uprights, galvanized shelves, a cross brace at the back, a number tag on the top shelf edge
    for (int i = 0; i < int(bays.size()); ++i) {
        const Bay& bay = bays[size_t(i)];
        const Mat4 at = translate(bay.mid) * rotate({0, 1, 0}, bay.yaw);
        auto box = [&](Vec3 lo, Vec3 hi) {  // a box in the rack's own frame (x along, z out of the wall)
            Vec3 a = at.point(lo), c = at.point(hi);
            b.box({std::min(a.x, c.x), std::min(a.y, c.y), std::min(a.z, c.z)}, {std::max(a.x, c.x), std::max(a.y, c.y), std::max(a.z, c.z)});
        };
        const std::string pre = "store:rack" + std::to_string(i);
        const float hw = kRackBay / 2 - 2, hd = kRackDepth / 2;
        b.begin(pre + ":post", 1, 1, 1, 3);
        for (float x : {-hw, hw - 4}) for (float z : {-hd, hd - 4}) box({x, 0, z}, {x + 4, kRackTop + 4, z + 4});
        b.begin(pre + ":beam", 0.86f, 0.42f, 0.10f);  // orange step beams under each shelf front
        for (float y : {kRowY[0], kRowY[1], kRowY[2], kRowY[3], kRackTop})
            box({-hw, y - 6, hd - 4}, {hw, y, hd});
        b.begin(pre + ":shelf", 1, 1, 1, 4);
        for (float y : {kRowY[0], kRowY[1], kRowY[2], kRowY[3], kRackTop}) box({-hw + 2, y, -hd + 1}, {hw - 2, y + 3, hd - 1});
        b.begin(pre + ":brace", 0.45f, 0.45f, 0.47f);
        for (int k = 0; k < 6; ++k) {  // an X of flat strap at the back
            const float t0 = float(k) / 6, t1 = float(k + 1) / 6;
            for (int dir = 0; dir < 2; ++dir) {
                const float xa = dir ? hw - 2 * hw * t0 : -hw + 2 * hw * t0, xb = dir ? hw - 2 * hw * t1 : -hw + 2 * hw * t1;
                const float ya = 10 + (kRackTop - 10) * t0, yb = 10 + (kRackTop - 10) * t1;
                box({std::min(xa, xb), ya, -hd}, {std::max(xa, xb) + 1.5f, yb, -hd + 1});
            }
        }
        b.begin(pre + ":tag", 1, 1, 1, tag0 + i);
        {
            const Vec3 p0 = at.point({-8, kRackTop - 16, hd + 0.6f}), p1 = at.point({8, kRackTop - 16, hd + 0.6f});
            const Vec3 p2 = at.point({8, kRackTop - 1, hd + 0.6f}), p3 = at.point({-8, kRackTop - 1, hd + 0.6f});
            b.quad(p0, p1, p2, p3, 0, 1, 1, 0);
        }
    }
    // hanging work lights down the middle of the room
    for (float z = 90; z < D - 30; z += 220) {
        b.begin("store:ceiling:lampshade", 0.20f, 0.32f, 0.22f);
        b.shiny();
        b.cylinder({0, H - 40, z}, 22, 10, 14, 18);
        b.begin("store:ceiling:cord", 0.08f, 0.08f, 0.08f);
        b.box({-0.6f, H - 30, z - 0.6f}, {0.6f, H, z + 0.6f});
        b.begin("store:ceiling:bulb", 1.0f, 0.92f, 0.70f);
        b.glow();
        b.cylinder({0, H - 44, z}, 7, 6, 10);
    }
    // a step stool and a rolled-up hose by the door, so an empty room still reads as a storeroom
    b.begin("store:front:stool", 0.62f, 0.12f, 0.08f);
    b.box({-170, 0, 70}, {-140, 4, 100});
    b.box({-170, 26, 70}, {-140, 30, 100});
    b.box({-170, 0, 70}, {-167, 30, 73});
    b.box({-143, 0, 70}, {-140, 30, 73});
    b.box({-170, 0, 97}, {-167, 30, 100});
    b.box({-143, 0, 97}, {-140, 30, 100});
    Model m = b.finish("storeroom");
    m.textures = std::move(tex);
    return m;
}

std::vector<int> store_assign(const StoreLayout& lay, const std::vector<int>& size_q, const std::vector<bool>& tire,
                              std::vector<int>* stack) {
    std::vector<int> out(size_q.size(), -1);
    if (stack) stack->assign(size_q.size(), 0);
    std::vector<int> used(lay.spots.size(), 0);  // spots: 1 taken; tire stacks: tires in it
    auto big = [&](size_t i) { return i < size_q.size() && size_q[i] > 4; };
    // big parts first, on the low shelves: each takes both low spots of a rack set
    for (size_t i = 0; i < size_q.size(); ++i) {
        if (!big(i) || (i < tire.size() && tire[i])) continue;
        for (size_t s = 0; s + 1 < lay.spots.size(); ++s) {
            const ShelfSpot& a = lay.spots[s];
            if (!a.low || a.tire || used[s] || used[s + 1] || lay.spots[s + 1].bay != a.bay || !lay.spots[s + 1].low) continue;
            out[i] = int(s);
            used[s] = used[s + 1] = 1;
            break;
        }
    }
    // tires and rims on the floor stacks, four high
    for (size_t i = 0; i < size_q.size(); ++i) {
        if (!(i < tire.size() && tire[i])) continue;
        for (size_t s = 0; s < lay.spots.size(); ++s)
            if (lay.spots[s].tire && used[s] < kTireStack) {
                out[i] = int(s);
                if (stack) (*stack)[i] = used[s];
                ++used[s];
                break;
            }
    }
    // the rest: the upper rows first, then any low spot still free; tires with no stack left go on a shelf too
    for (int pass = 0; pass < 2; ++pass)
        for (size_t i = 0; i < size_q.size(); ++i) {
            if (out[i] >= 0) continue;
            for (size_t s = 0; s < lay.spots.size(); ++s) {
                const ShelfSpot& a = lay.spots[s];
                if (a.tire || used[s] || (pass == 0 && a.low)) continue;
                out[i] = int(s);
                used[s] = 1;
                break;
            }
        }
    return out;
}

ShelfSpot store_big_spot(const StoreLayout& lay, int s) {
    ShelfSpot a = lay.spots.at(size_t(s));
    if (size_t(s) + 1 < lay.spots.size() && lay.spots[size_t(s) + 1].bay == a.bay && lay.spots[size_t(s) + 1].low) {
        a.at = (a.at + lay.spots[size_t(s) + 1].at) * 0.5f;
        a.w = kRackBay - 6;
    }
    return a;
}

void store_view(const StoreLayout& lay, const ShelfSpot& s, Vec3& target, float& yaw, float& pitch, float& distance) {
    target = s.at + Vec3{0, std::min(s.h, 30.0f) * 0.5f, 0};
    const Vec3 out = out_dir(s.facing);
    yaw = std::atan2(out.z, out.x);
    pitch = s.tire ? 0.55f : std::clamp(0.30f - (s.at.y - 100.0f) * 0.004f, -0.12f, 0.55f);
    distance = s.tire ? 150.0f : 125.0f;
    // stay inside the room: pull in until the eye is inside the walls
    for (int k = 0; k < 20; ++k) {
        const float cp = std::cos(pitch);
        const Vec3 e = target + Vec3{std::cos(yaw) * cp, std::sin(pitch), std::sin(yaw) * cp} * distance;
        if (e.x > -lay.width / 2 + 12 && e.x < lay.width / 2 - 12 && e.z > 12 && e.z < lay.depth - 12 && e.y < lay.height - 12) break;
        distance *= 0.88f;
    }
    distance = std::max(distance, 45.0f);
}

void store_overview(const StoreLayout& lay, Vec3& target, float& yaw, float& pitch, float& distance) {
    target = {0, 100, lay.depth * 0.6f};
    yaw = -kPi / 2;  // from the door end, looking in
    pitch = 0.18f;
    distance = std::min(lay.depth * 0.6f - 20, 330.0f);
}

Mat4 store_part_place(const ShelfSpot& s, Vec3 lo, Vec3 hi, int stack) {
    const Vec3 c = (lo + hi) * 0.5f;
    Vec3 size = hi - lo;
    Mat4 m = translate(c * -1.0f);
    if (size.z > size.x) {  // longest flat side along the shelf
        m = rotate({0, 1, 0}, kPi / 2) * m;
        std::swap(size.x, size.z);
    }
    const bool lay_flat = s.tire;                                   // tires lie flat in a stack
    const bool on_edge = !s.tire && size.y < std::max(size.x, size.z) * 0.18f && size.x > s.h;  // panels stand on edge
    if (lay_flat && size.z < size.y && size.z < size.x) {  // the wheel's axle (its thin side) goes upright
        m = rotate({1, 0, 0}, kPi / 2) * m;
        std::swap(size.y, size.z);
    } else if (on_edge) {
        m = rotate({1, 0, 0}, -kPi / 2) * m;
        std::swap(size.y, size.z);
    }
    const float fit = std::min({1.0f, (s.w - 4) / std::max(1.0f, size.x), (s.h - 2) / std::max(1.0f, size.y),
                                (s.d - 4) / std::max(1.0f, size.z)});
    Mat4 sc;
    sc.at(0, 0) = sc.at(1, 1) = sc.at(2, 2) = s.tire ? std::min(1.0f, (s.w - 2) / std::max(1.0f, std::max(size.x, size.z))) : fit;
    const float k = sc.at(0, 0);
    const float y = size.y * k * 0.5f + (s.tire ? float(stack) * size.y * k : 0.0f);
    return translate(s.at + Vec3{0, y, 0}) * rotate({0, 1, 0}, s.facing) * sc * m;
}

}  // namespace gh
