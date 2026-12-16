#include "bay.h"
#include "holidaydeco.h"

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace gh {
namespace {

constexpr float kUnitsPerMetre = 64;  // the cars' scale (a Mustang is about 315 units long)

struct Rng {
    uint32_t s;
    float next() {  // 0..1
        s ^= s << 13; s ^= s >> 17; s ^= s << 5;
        return float(s & 0xffffff) / float(0x1000000);
    }
};

// Smooth value noise on a wrapping grid of cells x cells, sampled at u,v in 0..1.
struct Noise {
    int cells;
    std::vector<float> v;
    Noise(int c, uint32_t seed) : cells(c), v(size_t(c * c)) {
        Rng r{seed};
        for (auto& x : v) x = r.next();
    }
    float at(float u, float w) const {
        float x = u * cells, y = w * cells;
        int x0 = int(std::floor(x)), y0 = int(std::floor(y));
        float fx = x - x0, fy = y - y0;
        fx = fx * fx * (3 - 2 * fx);
        fy = fy * fy * (3 - 2 * fy);
        auto g = [&](int i, int j) { return v[size_t(((j % cells + cells) % cells) * cells + (i % cells + cells) % cells)]; };
        float a = g(x0, y0) + (g(x0 + 1, y0) - g(x0, y0)) * fx;
        float b = g(x0, y0 + 1) + (g(x0 + 1, y0 + 1) - g(x0, y0 + 1)) * fx;
        return a + (b - a) * fy;
    }
};

void put(Image& im, int x, int y, float r, float g, float b) {
    auto c = [](float f) { return uint8_t(std::clamp(f, 0.0f, 1.0f) * 255.0f + 0.5f); };
    uint8_t* p = &im.rgba[(size_t(y) * size_t(im.width) + size_t(x)) * 4];
    p[0] = c(r); p[1] = c(g); p[2] = c(b); p[3] = 255;
}

Image blank(int w, int h) {
    Image im;
    im.width = w;
    im.height = h;
    im.rgba.assign(size_t(w) * size_t(h) * 4, 255);
    return im;
}

namespace { float g_painted_shadow = 0.45f; unsigned g_trophies = 0; }  // how dark the shadow painted into the floor is under the car

// Concrete covering the whole floor (u along x, v along z), with saw-cut joints, faint stains, a soft
// shadow under the car and darker corners along the walls.
// The floor reaches e past the walls, so a wall left out (the camera outside it) shows no edge.
Image floor_image(float x0, float z0, float x1, float z1, float e, Vec3 car_min, Vec3 car_max) {
    const int n = 1024;
    Image im = blank(n, n);
    Noise big(8, 11), mid(32, 23), fine(128, 37), stain(6, 51);
    const float joint = 3.0f * kUnitsPerMetre;
    const float cx = (car_min.x + car_max.x) * 0.5f, cz = (car_min.z + car_max.z) * 0.5f;
    const float hx = (car_max.x - car_min.x) * 0.5f, hz = (car_max.z - car_min.z) * 0.5f;
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float u = (i + 0.5f) / n, v = (j + 0.5f) / n;
            const float x = x0 - e + (x1 - x0 + 2 * e) * u, z = z0 - e + (z1 - z0 + 2 * e) * v;
            float g = 0.80f + 0.08f * big.at(u, v) + 0.06f * mid.at(u, v) + 0.06f * fine.at(u, v);
            // saw-cut joints on a 3 m grid, centered on the car
            float jx = std::fabs(std::remainder(x - cx, joint)), jz = std::fabs(std::remainder(z - cz, joint));
            if (jx < 0.9f || jz < 0.9f) g *= 0.82f;
            // old oil stains, mostly under the engine end
            float s = stain.at(u * 1.3f, v * 1.3f);
            if (s > 0.78f) g *= 1.0f - (s - 0.78f) * 0.5f;
            // soft shadow: distance outside the car's footprint, rounded
            float dx = std::max(std::fabs(x - cx) - hx * 0.92f, 0.0f), dz = std::max(std::fabs(z - cz) - hz * 0.85f, 0.0f);
            float d = std::sqrt(dx * dx + dz * dz);
            float shade = 1.0f - g_painted_shadow + g_painted_shadow * std::clamp(d / 55.0f, 0.0f, 1.0f);
            shade = shade * shade * (3 - 2 * shade);
            // darker along the walls
            float w = std::min(std::min(std::fabs(x - x0), std::fabs(x1 - x)), std::min(std::fabs(z - z0), std::fabs(z1 - z)));
            float ao = 0.80f + 0.20f * std::clamp(w / 40.0f, 0.0f, 1.0f);
            g *= shade * ao;
            put(im, i, j, g * 1.00f, g * 0.985f, g * 0.95f);
        }
    return im;
}

// Painted concrete blocks: one tile = 4 blocks across, 8 courses up (16 x 8 inch blocks).
Image block_image() {
    const int n = 256;
    Image im = blank(n, n);
    Noise fine(64, 7), blot(8, 9);
    Rng r{77};
    float shade[8][5];
    for (auto& row : shade)
        for (auto& b : row) b = 0.95f + 0.05f * r.next();
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const int course = j / 32, off = (course & 1) ? 32 : 0;
            const int ii = (i + off) % n;
            const int block = ii / 64;
            const bool mortar = (j % 32) < 2 || (ii % 64) < 2;
            float g = mortar ? 0.80f : shade[course][block];
            g *= 0.96f + 0.04f * fine.at((i + 0.5f) / n, (j + 0.5f) / n) + 0.02f * blot.at(i / float(n), j / float(n));
            put(im, i, j, g, g, g * 0.985f);
        }
    return im;
}

// Roll-up door: horizontal slats with a row of small windows, the whole door in one tile.
Image door_image() {
    const int w = 256, h = 256;
    Image im = blank(w, h);
    Noise fine(64, 5);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const int slat = j % 20;
            float g = 0.92f - 0.10f * std::fabs(slat - 10) / 10.0f;
            if (slat < 1) g = 0.62f;
            g *= 0.97f + 0.03f * fine.at((i + 0.5f) / w, (j + 0.5f) / h);
            float r = g, gg = g, b = g;
            // windows in the third slat from the top (v = 0 is the top of the door)
            if (j >= 42 && j < 56) {
                const int k = i % 40;
                if (k >= 6 && k < 34 && i >= 8 && i < w - 8) { r = 0.30f; gg = 0.34f; b = 0.40f; }
            }
            put(im, i, j, r, gg, b);
        }
    return im;
}

// Pegboard: a grid of holes on hardboard.
Image peg_image() {
    const int n = 128;
    Image im = blank(n, n);
    Noise fine(32, 3);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const int a = i % 16 - 8, b = j % 16 - 8;
            float g = (a * a + b * b < 5) ? 0.35f : 0.95f + 0.05f * fine.at((i + 0.5f) / n, (j + 0.5f) / n);
            put(im, i, j, g, g, g);
        }
    return im;
}

struct Builder {
    struct Piece {
        DrawPart part;
        std::vector<Vertex> v;
    };
    std::vector<Piece> pieces;
    Piece* cur = nullptr;

    void begin(const std::string& node, float r, float g, float b, int tex = -1) {
        pieces.emplace_back();
        cur = &pieces.back();
        cur->part.node = node;
        cur->part.color[0] = r; cur->part.color[1] = g; cur->part.color[2] = b; cur->part.color[3] = 1;
        cur->part.texture = tex;
        cur->part.rubber = true;  // no shiny highlight on walls, floor and props
    }
    void rubber_off() { cur->part.rubber = false; }  // a shine (polished steel)
    void vert(Vec3 p, Vec3 n, float u, float w) {
        Vertex x;
        x.pos[0] = p.x; x.pos[1] = p.y; x.pos[2] = p.z;
        x.normal[0] = n.x; x.normal[1] = n.y; x.normal[2] = n.z;
        x.uv[0] = u; x.uv[1] = w;
        cur->v.push_back(x);
    }
    // Quad a-b-c-d (in order around); uv: a=(u0,v0) b=(u1,v0) c=(u1,v1) d=(u0,v1).
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d, float u0 = 0, float v0 = 0, float u1 = 1, float v1 = 1) {
        Vec3 n = normalize(cross(b - a, d - a));
        vert(a, n, u0, v0); vert(b, n, u1, v0); vert(c, n, u1, v1);
        vert(a, n, u0, v0); vert(c, n, u1, v1); vert(d, n, u0, v1);
    }
    void box(Vec3 lo, Vec3 hi) {
        Vec3 p[8] = {{lo.x, lo.y, lo.z}, {hi.x, lo.y, lo.z}, {hi.x, hi.y, lo.z}, {lo.x, hi.y, lo.z},
                     {lo.x, lo.y, hi.z}, {hi.x, lo.y, hi.z}, {hi.x, hi.y, hi.z}, {lo.x, hi.y, hi.z}};
        quad(p[0], p[1], p[2], p[3]); quad(p[5], p[4], p[7], p[6]);
        quad(p[4], p[0], p[3], p[7]); quad(p[1], p[5], p[6], p[2]);
        quad(p[3], p[2], p[6], p[7]); quad(p[4], p[5], p[1], p[0]);
    }
    // Upright cylinder; ring = true leaves a hole of radius inner (a tire seen from above).
    void cylinder(Vec3 base, float r, float h, int segs, float inner = 0) {
        for (int i = 0; i < segs; ++i) {
            float a0 = 6.2831853f * i / segs, a1 = 6.2831853f * (i + 1) / segs;
            Vec3 d0{std::cos(a0), 0, std::sin(a0)}, d1{std::cos(a1), 0, std::sin(a1)};
            Vec3 b0 = base + d0 * r, b1 = base + d1 * r, t0 = b0 + Vec3{0, h, 0}, t1 = b1 + Vec3{0, h, 0};
            // smooth side normals
            vert(b0, d0, 0, 1); vert(b1, d1, 0, 1); vert(t1, d1, 0, 0);
            vert(b0, d0, 0, 1); vert(t1, d1, 0, 0); vert(t0, d0, 0, 0);
            Vec3 top = base + Vec3{0, h, 0};
            if (inner > 0) {
                Vec3 i0 = top + d0 * inner, i1 = top + d1 * inner;
                quad(t0, i0, i1, t1);
            } else {
                vert(top, {0, 1, 0}, 0, 0); vert(t1, {0, 1, 0}, 0, 0); vert(t0, {0, 1, 0}, 0, 0);
            }
        }
    }
    // Cylinder lying along z from z0 to z1 with closed ends (rollers).
    void cylz(float x, float y, float r, float z0, float z1, int segs) {
        for (int i = 0; i < segs; ++i) {
            const float a0 = 6.2831853f * float(i) / float(segs), a1 = 6.2831853f * float(i + 1) / float(segs);
            const Vec3 d0{std::cos(a0), std::sin(a0), 0}, d1{std::cos(a1), std::sin(a1), 0};
            const Vec3 p0{x + d0.x * r, y + d0.y * r, z0}, p1{x + d1.x * r, y + d1.y * r, z0};
            const Vec3 q0{p0.x, p0.y, z1}, q1{p1.x, p1.y, z1};
            vert(p0, d0, 0, 0); vert(q0, d0, 1, 0); vert(q1, d1, 1, 1);
            vert(p0, d0, 0, 0); vert(q1, d1, 1, 1); vert(p1, d1, 0, 1);
            vert({x, y, z1}, {0, 0, 1}, 0, 0); vert(q1, {0, 0, 1}, 0, 0); vert(q0, {0, 0, 1}, 0, 0);
            vert({x, y, z0}, {0, 0, -1}, 0, 0); vert(p0, {0, 0, -1}, 0, 0); vert(p1, {0, 0, -1}, 0, 0);
        }
    }
    // Cylinder lying along x from x0 to x1 with closed ends (a driveshaft, the PTO dyno's drum).
    void cylx(float y, float z, float r, float x0, float x1, int segs) {
        for (int i = 0; i < segs; ++i) {
            const float a0 = 6.2831853f * float(i) / float(segs), a1 = 6.2831853f * float(i + 1) / float(segs);
            const Vec3 d0{0, std::cos(a0), std::sin(a0)}, d1{0, std::cos(a1), std::sin(a1)};
            const Vec3 p0{x0, y + d0.y * r, z + d0.z * r}, p1{x0, y + d1.y * r, z + d1.z * r};
            const Vec3 q0{x1, p0.y, p0.z}, q1{x1, p1.y, p1.z};
            vert(p0, d0, 0, 0); vert(q1, d1, 1, 1); vert(q0, d0, 1, 0);
            vert(p0, d0, 0, 0); vert(p1, d1, 0, 1); vert(q1, d1, 1, 1);
            vert({x1, y, z}, {1, 0, 0}, 0, 0); vert(q0, {1, 0, 0}, 0, 0); vert(q1, {1, 0, 0}, 0, 0);
            vert({x0, y, z}, {-1, 0, 0}, 0, 0); vert(p1, {-1, 0, 0}, 0, 0); vert(p0, {-1, 0, 0}, 0, 0);
        }
    }
    // Ring standing upright facing x (the fan's shroud): outer r, inner ri, depth along x.
    void ringx(Vec3 c, float r, float ri, float depth, int segs) {
        for (int i = 0; i < segs; ++i) {
            const float a0 = 6.2831853f * float(i) / float(segs), a1 = 6.2831853f * float(i + 1) / float(segs);
            const Vec3 d0{0, std::sin(a0), std::cos(a0)}, d1{0, std::sin(a1), std::cos(a1)};
            const Vec3 f{-depth * 0.5f, 0, 0}, k{depth * 0.5f, 0, 0};
            quad(c + f + d0 * ri, c + f + d1 * ri, c + f + d1 * r, c + f + d0 * r);
            quad(c + k + d1 * ri, c + k + d0 * ri, c + k + d0 * r, c + k + d1 * r);
            quad(c + f + d0 * r, c + f + d1 * r, c + k + d1 * r, c + k + d0 * r);
        }
    }
    // A flat strap from a to b, w wide (laid across in the floor plane), seen from both sides.
    void strap(Vec3 a, Vec3 b, float w) {
        const Vec3 dir = b - a;
        Vec3 side = cross(dir, Vec3{0, 1, 0});
        if (length(side) < 1e-3f) side = {0, 0, 1};
        side = normalize(side) * (w * 0.5f);
        quad(a - side, b - side, b + side, a + side);
        quad(a + side, b + side, b - side, a - side);
    }
    Model finish(const std::string& name) {
        Model m;
        m.name = name;
        for (auto& p : pieces) {
            p.part.first = uint32_t(m.vertices.size());
            p.part.count = uint32_t(p.v.size());
            m.vertices.insert(m.vertices.end(), p.v.begin(), p.v.end());
            m.parts.push_back(p.part);
        }
        for (const auto& v : m.vertices) {
            m.min.x = std::min(m.min.x, v.pos[0]); m.min.y = std::min(m.min.y, v.pos[1]); m.min.z = std::min(m.min.z, v.pos[2]);
            m.max.x = std::max(m.max.x, v.pos[0]); m.max.y = std::max(m.max.y, v.pos[1]); m.max.z = std::max(m.max.z, v.pos[2]);
        }
        return m;
    }
};


// The dyno cell's own things (make_bay with a DynoBay).
void add_dyno_cell(Builder& b, std::vector<Image>& textures, const DynoBay& d, Vec3 car_min, Vec3 car_max, float x0, float x1,
                   float z0, float z1, float y0, float y1, float band) {
    const float M = kUnitsPerMetre;
    const float cz = (car_min.z + car_max.z) * 0.5f, len = car_max.x - car_min.x, ht = car_max.y - y0;
    if (d.pto) {  // farm tractors (D1): the absorber stands behind the tractor, its shaft on the PTO stub
        const float py = y0 + d.wheel_r * 0.62f, ux0 = car_max.x + 0.45f * M, ux1 = ux0 + 0.7f * M, uw = 0.28f * M, uh = 0.32f * M;
        b.begin("bay:floor:ptoframe", 0.16f, 0.16f, 0.18f);  // frame and casters
        b.box({ux0 - 4, y0 + 6, cz - uw - 4}, {ux1 + 4, y0 + 10, cz + uw + 4});
        for (float x : {ux0, ux1 - 6})
            for (float z : {cz - uw - 2, cz + uw - 4}) b.cylz(x + 3, y0 + 3, 3, z, z + 6, 12);
        for (float x : {ux0 + 6, ux1 - 12}) b.box({x, y0 + 10, cz - 4}, {x + 6, py - uh, cz + 4});
        b.begin("bay:floor:ptounit", 0.20f, 0.36f, 0.62f);  // the absorber: a drum in a housing
        b.box({ux0 + 0.2f * M, py - uh, cz - uw}, {ux1, py + uh, cz + uw});
        b.cylx(py, cz, uh * 0.95f, ux0, ux0 + 0.2f * M, 28);
        b.begin("bay:floor:ptogauge", 0.85f, 0.85f, 0.80f);  // the load gauge on top
        b.box({ux0 + 0.35f * M, py + uh, cz - 7}, {ux0 + 0.55f * M, py + uh + 12, cz + 7});
        b.begin("bay:floor:ptoshaft", 0.62f, 0.63f, 0.66f);  // the driveshaft, its guard and the coupler
        b.rubber_off();
        b.cylx(py, cz, 2.2f, car_max.x - 0.12f * M, ux0, 16);
        b.begin("bay:floor:ptoguard", 0.93f, 0.70f, 0.08f);
        b.cylx(py, cz, 4.5f, car_max.x + 0.05f * M, ux0 - 0.08f * M, 16);
    } else {
    // Rollers: a pair under the driven wheels, just touching the tire, mostly below the floor
    const float R = d.wheel_r, rr = std::max(4.0f, R * 0.45f), poke = rr * 0.28f;
    const float vy = R + rr - poke, dx = std::sqrt(std::max(0.0f, (R + rr) * (R + rr) - vy * vy));
    const float rz0 = d.track_z0 - 8, rz1 = d.track_z1 + 8, ry = y0 - rr + poke;
    b.begin("bay:floor:rollers", 0.62f, 0.63f, 0.66f);
    b.rubber_off();
    for (float s : {-1.0f, 1.0f}) b.cylz(d.drive_x + s * dx, ry, rr, rz0, rz1, 28);
    b.begin("bay:floor:rollerends", 0.18f, 0.18f, 0.20f);
    for (float s : {-1.0f, 1.0f})
        for (float z : {rz0 - 4, rz1}) b.cylz(d.drive_x + s * dx, ry, rr * 0.55f, z, z + 4, 16);
    // the pit: a dark gap round the rollers, a steel frame, yellow and black edges
    const float px0 = d.drive_x - dx - rr - 6, px1 = d.drive_x + dx + rr + 6, pz0 = rz0 - 10, pz1 = rz1 + 10;
    b.begin("bay:floor:pit", 0.05f, 0.05f, 0.06f);
    b.quad({px0, y0 + 0.15f, pz0}, {px0, y0 + 0.15f, pz1}, {px1, y0 + 0.15f, pz1}, {px1, y0 + 0.15f, pz0});
    b.begin("bay:floor:pitframe", 0.40f, 0.41f, 0.43f);
    b.box({px0 - 5, y0, pz0 - 5}, {px1 + 5, y0 + 0.6f, pz0});
    b.box({px0 - 5, y0, pz1}, {px1 + 5, y0 + 0.6f, pz1 + 5});
    b.box({px0 - 5, y0, pz0}, {px0, y0 + 0.6f, pz1});
    b.box({px1, y0, pz0}, {px1 + 5, y0 + 0.6f, pz1});
    for (int k = 0; k < 2; ++k) {  // hazard stripes along the two long edges, in front of and behind the pit
        const float ex0 = k ? px1 + 5 : px0 - 13, ex1 = ex0 + 8;
        const int n = std::max(2, int((pz1 - pz0 + 10) / 8));
        for (int i = 0; i < n; ++i) {
            const float za = pz0 - 5 + (pz1 - pz0 + 10) * float(i) / float(n), zb = pz0 - 5 + (pz1 - pz0 + 10) * float(i + 1) / float(n);
            b.begin(i % 2 ? "bay:floor:hazard_dark" : "bay:floor:hazard", i % 2 ? 0.08f : 0.95f, i % 2 ? 0.08f : 0.74f, i % 2 ? 0.08f : 0.10f);
            b.box({ex0, y0, za}, {ex1, y0 + 0.4f, zb});
        }
    }
    }  // rollers and pit (not on the PTO dyno)
    // Straps: from each corner of the car down and out to an anchor in the floor
    const float zin0 = car_min.z + (car_max.z - car_min.z) * 0.18f, zin1 = car_max.z - (car_max.z - car_min.z) * 0.18f;
    for (int end = 0; end < 2; ++end)
        for (int side = 0; side < 2; ++side) {
            const float cxp = end ? car_max.x - len * 0.06f : car_min.x + len * 0.06f;
            const float zc = side ? zin1 : zin0;
            const Vec3 hook{cxp, y0 + std::min(ht * 0.22f, 0.45f * M), zc};
            const Vec3 anchor{end ? car_max.x + 0.55f * M : car_min.x - 0.55f * M, y0 + 1.5f, side ? zc + 0.35f * M : zc - 0.35f * M};
            b.begin("bay:floor:straps", 0.93f, 0.70f, 0.08f);
            b.strap(hook, anchor, 3.2f);
            b.begin("bay:floor:anchors", 0.20f, 0.21f, 0.23f);
            b.box({anchor.x - 3, y0, anchor.z - 3}, {anchor.x + 3, y0 + 2.5f, anchor.z + 3});
            const Vec3 mid = hook + (anchor - hook) * 0.55f;  // the ratchet
            b.box({mid.x - 3, mid.y - 1.5f, mid.z - 2}, {mid.x + 3, mid.y + 1.5f, mid.z + 2});
        }
    // Cooling fan at the nose: a square housing on legs, a round shroud and four blades
    {
        const float fx = std::max(x0 + 0.35f * M, car_min.x - 0.95f * M), fs = 0.55f * M, fyc = y0 + 0.22f * M + fs;
        b.begin("bay:front:fanbody", 0.20f, 0.36f, 0.62f);
        b.box({fx - 5, fyc - fs, cz - fs}, {fx + 5, fyc - fs + 4, cz + fs});
        b.box({fx - 5, fyc + fs - 4, cz - fs}, {fx + 5, fyc + fs, cz + fs});
        b.box({fx - 5, fyc - fs, cz - fs}, {fx + 5, fyc + fs, cz - fs + 4});
        b.box({fx - 5, fyc - fs, cz + fs - 4}, {fx + 5, fyc + fs, cz + fs});
        b.ringx({fx, fyc, cz}, fs * 0.92f, fs * 0.80f, 8, 32);
        b.begin("bay:front:fanlegs", 0.16f, 0.16f, 0.18f);
        for (float z : {cz - fs + 2, cz + fs - 6}) b.box({fx - 10, y0, z}, {fx + 10, fyc - fs, z + 4});
        b.begin("bay:front:fanblades", 0.30f, 0.31f, 0.33f);
        for (int k = 0; k < 4; ++k) {
            const float a = 0.4f + 1.5707963f * float(k);
            const Vec3 dir{0, std::sin(a), std::cos(a)}, perp{0, std::cos(a), -std::sin(a)};
            const Vec3 c{fx, fyc, cz};
            b.quad(c + perp * 6.0f, c + dir * (fs * 0.78f) + perp * 10.0f, c + dir * (fs * 0.78f) - perp * 10.0f, c - perp * 6.0f);
            b.quad(c - perp * 6.0f, c + dir * (fs * 0.78f) - perp * 10.0f, c + dir * (fs * 0.78f) + perp * 10.0f, c + perp * 6.0f);
        }
        b.begin("bay:front:fanhub", 0.70f, 0.70f, 0.72f);
        b.box({fx - 4, fyc - 5, cz - 5}, {fx + 4, fyc + 5, cz + 5});
    }
    // Console cart by the left wall: a monitor on a post showing the curve, and the printer
    {
        const float kx0 = car_min.x + len * 0.12f, kx1 = kx0 + 0.75f * M, kz0 = z0 + 0.25f * M, kz1 = kz0 + 0.5f * M, top = y0 + 0.85f * M;
        b.begin("bay:left:cart", 0.55f, 0.13f, 0.11f);
        b.box({kx0, y0 + 6, kz0}, {kx1, top, kz1});
        b.begin("bay:left:carttop", 0.22f, 0.22f, 0.24f);
        b.box({kx0 - 2, top, kz0 - 2}, {kx1 + 2, top + 2, kz1 + 2});
        b.begin("bay:left:casters", 0.10f, 0.10f, 0.10f);
        for (float x : {kx0 + 3, kx1 - 7})
            for (float z : {kz0 + 3, kz1 - 7}) b.box({x, y0, z}, {x + 4, y0 + 6, z + 4});
        // monitor: on a post at the back of the cart, its screen facing into the room (+z)
        const float mw = 0.62f * M, mh = mw * 80.0f / 128.0f, mx = (kx0 + kx1) * 0.5f, my0 = top + 0.32f * M, mz = kz0 + 6;
        b.begin("bay:left:monitorpost", 0.18f, 0.18f, 0.20f);
        b.box({mx - 2, top + 2, mz - 2}, {mx + 2, my0, mz + 2});
        b.begin("bay:left:monitor", 0.12f, 0.12f, 0.13f);
        b.box({mx - mw * 0.5f - 4, my0 - 4, mz - 4}, {mx + mw * 0.5f + 4, my0 + mh + 4, mz + 3});
        b.begin("bay:left:screen", 1.15f, 1.15f, 1.15f, int(textures.size()));
        textures.push_back(d.screen.width > 0 ? d.screen : blank(4, 4));
        // seen from inside the room (looking -z) x runs left to right
        b.quad({mx - mw * 0.5f, my0, mz + 3.2f}, {mx + mw * 0.5f, my0, mz + 3.2f}, {mx + mw * 0.5f, my0 + mh, mz + 3.2f},
               {mx - mw * 0.5f, my0 + mh, mz + 3.2f}, 0, 1, 1, 0);
        // printer at the front of the cart, a sheet coming out of it
        const float qx0 = kx1 - 0.32f * M, qx1 = kx1 - 4, qz0 = kz1 - 0.28f * M, qz1 = kz1 - 3;
        b.begin("bay:left:printer", 0.80f, 0.79f, 0.75f);
        b.box({qx0, top + 2, qz0}, {qx1, top + 12, qz1});
        b.begin("bay:left:printpaper", 0.97f, 0.96f, 0.92f);
        b.quad({qx0 + 3, top + 12.2f, qz0 + 6}, {qx1 - 3, top + 12.2f, qz0 + 6}, {qx1 - 3, top + 12.2f, qz1 + 6}, {qx0 + 3, top + 12.2f, qz1 + 6});
    }
    // The wall of best pulls: a steel board on the back wall with the shop's best sheets pinned in two rows
    {
        const size_t n = std::min<size_t>(d.sheets.size(), 8);
        const float pw = 0.30f * M, ph = pw * 128.0f / 96.0f, gap = 0.08f * M;
        const int cols = 4;
        const float bw = float(cols) * (pw + gap) + gap, bh = 2.0f * (ph + gap) + gap;
        const float bz0 = cz - bw * 0.5f, by0 = std::min(band + 0.2f * M, y1 - bh - 0.5f * M), x = x1 - 0.8f;
        b.begin("bay:back:sheetboard", 0.30f, 0.32f, 0.35f);
        b.box({x - 1.2f, by0, bz0}, {x1, by0 + bh, bz0 + bw});
        b.begin("bay:back:sheethead", 0.62f, 0.15f, 0.12f);  // a red header plate over the board
        b.box({x - 2.0f, by0 + bh, bz0}, {x1, by0 + bh + 0.14f * M, bz0 + bw});
        for (size_t i = 0; i < n; ++i) {
            const int r = int(i) / cols, c = int(i) % cols;
            const float zc = bz0 + bw - gap - float(c) * (pw + gap) - pw * 0.5f;  // best first, from the viewer's left
            const float yc = by0 + bh - gap - float(r) * (ph + gap) - ph * 0.5f;
            const float tilt = (float((i * 5) % 5) - 2.0f) * 0.03f;
            const float co = std::cos(tilt), si = std::sin(tilt);
            auto at = [&](float dz, float dy) { return Vec3{x - 1.6f, yc + dz * si + dy * co, zc + dz * co - dy * si}; };
            b.begin("bay:back:sheets", 1, 1, 1, int(textures.size()));
            textures.push_back(d.sheets[i]);
            b.quad(at(pw * 0.5f, -ph * 0.5f), at(-pw * 0.5f, -ph * 0.5f), at(-pw * 0.5f, ph * 0.5f), at(pw * 0.5f, ph * 0.5f), 0, 1, 1, 0);
            b.begin("bay:back:magnets", 0.15f, 0.15f, 0.16f);
            const Vec3 pin = at(0, ph * 0.5f - 2.0f);
            b.box({pin.x - 1.4f, pin.y - 1.4f, pin.z - 1.4f}, {pin.x, pin.y + 1.4f, pin.z + 1.4f});
        }
        // D4 pull night: the best tractor pulls on a strip under the board, behind a farm-green header
        const size_t pn = std::min<size_t>(d.pull_sheets.size(), 4);
        if (pn > 0) {
            const float sh = ph + 2.0f * gap, sy1 = by0 - 0.06f * M, sy0 = sy1 - sh;
            b.begin("bay:back:pullboard", 0.30f, 0.32f, 0.35f);
            b.box({x - 1.2f, sy0, bz0}, {x1, sy1, bz0 + bw});
            b.begin("bay:back:pullhead", 0.20f, 0.45f, 0.18f);
            b.box({x - 2.0f, sy1 - 0.02f * M, bz0}, {x1, sy1 + 0.04f * M, bz0 + bw});
            for (size_t i = 0; i < pn; ++i) {
                const float zc = bz0 + bw - gap - float(i) * (pw + gap) - pw * 0.5f, yc = sy0 + gap + ph * 0.5f;
                const float tilt = (float((i * 3) % 5) - 2.0f) * 0.03f, co = std::cos(tilt), si = std::sin(tilt);
                auto at = [&](float dz, float dy) { return Vec3{x - 1.6f, yc + dz * si + dy * co, zc + dz * co - dy * si}; };
                b.begin("bay:back:pullsheets", 1, 1, 1, int(textures.size()));
                textures.push_back(d.pull_sheets[i]);
                b.quad(at(pw * 0.5f, -ph * 0.5f), at(-pw * 0.5f, -ph * 0.5f), at(-pw * 0.5f, ph * 0.5f), at(pw * 0.5f, ph * 0.5f), 0, 1, 1, 0);
                b.begin("bay:back:magnets", 0.15f, 0.15f, 0.16f);
                const Vec3 pin = at(0, ph * 0.5f - 2.0f);
                b.box({pin.x - 1.4f, pin.y - 1.4f, pin.z - 1.4f}, {pin.x, pin.y + 1.4f, pin.z + 1.4f});
            }
        }
    }
}

}  // namespace

Image instant_photo(const Image& face) {
    const int W = 96, H = 116, S = 84, off = 6;
    Image im;
    im.width = W;
    im.height = H;
    im.rgba.assign(size_t(W * H * 4), 255);
    for (int y = 0; y < H; ++y)  // warm off-white card, a touch darker at the edge
        for (int x = 0; x < W; ++x) {
            const bool edge = x == 0 || y == 0 || x == W - 1 || y == H - 1;
            uint8_t* p = &im.rgba[size_t((y * W + x) * 4)];
            p[0] = edge ? 214 : 246; p[1] = edge ? 210 : 243; p[2] = edge ? 200 : 234; p[3] = 255;
        }
    if (face.width <= 0 || face.height <= 0 || face.rgba.size() < size_t(face.width * face.height * 4)) return im;
    // center square of the face, box-sampled down into the photo's square
    const int side = std::min(face.width, face.height), fx0 = (face.width - side) / 2, fy0 = (face.height - side) / 2;
    for (int y = 0; y < S; ++y)
        for (int x = 0; x < S; ++x) {
            const int sx0 = fx0 + x * side / S, sx1 = std::max(sx0 + 1, fx0 + (x + 1) * side / S);
            const int sy0 = fy0 + y * side / S, sy1 = std::max(sy0 + 1, fy0 + (y + 1) * side / S);
            unsigned r = 0, g = 0, bl = 0, n = 0;
            for (int yy = sy0; yy < sy1; ++yy)
                for (int xx = sx0; xx < sx1; ++xx) {
                    const uint8_t* q = &face.rgba[size_t((yy * face.width + xx) * 4)];
                    r += q[0]; g += q[1]; bl += q[2]; ++n;
                }
            uint8_t* p = &im.rgba[size_t(((y + off) * W + x + off) * 4)];
            // a faded print: a little warm and soft
            p[0] = uint8_t(std::min(255u, r / n * 92 / 100 + 14));
            p[1] = uint8_t(std::min(255u, g / n * 90 / 100 + 10));
            p[2] = uint8_t(std::min(255u, bl / n * 86 / 100 + 6));
            p[3] = 255;
        }
    return im;
}

bool dyno_bay_wheels(const Model& car, const std::vector<std::string>& hidden, DynoBay& out) {
    struct W { Vec3 lo, hi; };
    std::vector<W> wheels;
    for (const auto& p : car.parts) {
        if (p.photo_model || p.count == 0) continue;
        std::string n;
        for (char c : p.node) n += char(c >= 'A' && c <= 'Z' ? c + 32 : c);
        if (n.empty() || n[0] != '^' || n.find("spare") != std::string::npos || n.find("steer") != std::string::npos) continue;
        if (n.find("wheel") == std::string::npos && n.find("whl") == std::string::npos && n.find("tyre") == std::string::npos &&  // american-spelling: keep (node names say tyre)
            n.find("tire") == std::string::npos)
            continue;
        if (std::find(hidden.begin(), hidden.end(), p.node) != hidden.end()) continue;
        W w{{1e30f, 1e30f, 1e30f}, {-1e30f, -1e30f, -1e30f}};
        for (uint32_t i = p.first; i < p.first + p.count && i < car.vertices.size(); ++i) {
            const float* v = car.vertices[i].pos;
            w.lo = {std::min(w.lo.x, v[0]), std::min(w.lo.y, v[1]), std::min(w.lo.z, v[2])};
            w.hi = {std::max(w.hi.x, v[0]), std::max(w.hi.y, v[1]), std::max(w.hi.z, v[2])};
        }
        if (w.lo.x < w.hi.x) wheels.push_back(w);
    }
    if (wheels.empty()) return false;
    // the rear axle: wheels whose center is in the back half (+x is the back); a single wheel (a bike) is its own axle
    float cx = 0;
    for (const auto& w : wheels) cx += (w.lo.x + w.hi.x) * 0.5f;
    cx /= float(wheels.size());
    float best = -1e30f;
    for (const auto& w : wheels) best = std::max(best, (w.lo.x + w.hi.x) * 0.5f);
    const bool spread = wheels.size() > 1 && best > cx + 1;
    float sx = 0, r = 0, z0 = 1e30f, z1 = -1e30f;
    int n = 0;
    for (const auto& w : wheels) {
        const float x = (w.lo.x + w.hi.x) * 0.5f;
        if (spread ? x <= cx : false) continue;
        if (!spread && std::fabs(x - best) > 1e-3f && wheels.size() > 1) continue;
        sx += x;
        r = std::max(r, (w.hi.y - w.lo.y) * 0.5f);
        z0 = std::min(z0, w.lo.z);
        z1 = std::max(z1, w.hi.z);
        ++n;
    }
    if (!n) return false;
    out.drive_x = sx / float(n);
    out.wheel_r = std::max(4.0f, r);
    out.track_z0 = z0;
    out.track_z1 = z1;
    return true;
}

Vec3 bay_prop_spot(int i, Vec3 car_min, Vec3 car_max, float floor_y, float& facing, const char*& wall) {
    const float M = kUnitsPerMetre;  // the same room as make_bay
    const float cx = (car_min.x + car_max.x) * 0.5f, cz = (car_min.z + car_max.z) * 0.5f;
    const float len = car_max.x - car_min.x, wid = car_max.z - car_min.z;
    const float hx = std::max(4.0f * M, len * 0.5f + 1.6f * M);
    const float hz = std::max(3.0f * M, wid * 0.5f + 1.8f * M);
    const float x1 = cx + hx, z0 = cz - hz, z1 = cz + hz;
    switch (std::clamp(i, 0, kBayPropSpots - 1)) {
    case 0: facing = -1.5707963f; wall = "left"; return {cx - hx * 0.45f, floor_y, z0 + 0.6f * M};
    case 1: facing = 1.5707963f; wall = "right"; return {cx - hx * 0.45f, floor_y, z1 - 0.6f * M};
    case 2: facing = 3.14159265f; wall = "back"; return {x1 - 0.6f * M, floor_y, cz - hz * 0.55f};
    default: facing = 3.14159265f; wall = "back"; return {x1 - 0.6f * M, floor_y, cz + hz * 0.55f};
    }
}

void set_bay_painted_shadow(float depth) { g_painted_shadow = depth; }
void set_bay_trophies(unsigned flags) { g_trophies = flags; }

BayDoor bay_door(Vec3 car_min, Vec3 car_max, float floor_y) {  // the same sizes as make_bay
    const float M = kUnitsPerMetre;
    const float cx = (car_min.x + car_max.x) * 0.5f;
    const float len = car_max.x - car_min.x, wid = car_max.z - car_min.z;
    const float hx = std::max(4.0f * M, len * 0.5f + 1.6f * M);
    const float hz = std::max(3.0f * M, wid * 0.5f + 1.8f * M);
    const float hy = std::max(3.6f * M, (car_max.y - floor_y) + 1.2f * M);
    BayDoor d;
    d.x = cx - hx;
    d.bottom = floor_y;
    d.top = floor_y + std::min(2.7f * M, hy - 0.6f * M);
    d.width = std::min(3.2f * M, hz * 2 - 1.2f * M);
    return d;
}

Model make_bay(Vec3 car_min, Vec3 car_max, float floor_y, const std::vector<Image>& photos, const DynoBay* dyno,
               const std::string& holiday, const Image* calendar, const BayLooks& looks) {
    const float M = kUnitsPerMetre;
    const float cx = (car_min.x + car_max.x) * 0.5f, cz = (car_min.z + car_max.z) * 0.5f;
    const float len = car_max.x - car_min.x, wid = car_max.z - car_min.z;
    // a single bay about 8 x 6 m, 3.6 m high; bigger cars get room to spare
    const float hx = std::max(4.0f * M, len * 0.5f + 1.6f * M);
    const float hz = std::max(3.0f * M, wid * 0.5f + 1.8f * M);
    const float hy = std::max(3.6f * M, (car_max.y - floor_y) + 1.2f * M);
    const float x0 = cx - hx, x1 = cx + hx, z0 = cz - hz, z1 = cz + hz, y0 = floor_y, y1 = floor_y + hy;

    Model tex_holder;
    std::vector<Image> textures;
    const float apron = 4.0f * M;
    textures.push_back(floor_image(x0, z0, x1, z1, apron, car_min, car_max));  // 0
    if (looks.floor_paint && !dyno) {  // shop looks: a gray epoxy floor (the joints and shadow stay)
        Image& f = textures.back();
        for (size_t i = 0; i + 3 < f.rgba.size(); i += 4) {
            const float l = (0.30f * f.rgba[i] + 0.59f * f.rgba[i + 1] + 0.11f * f.rgba[i + 2]) / 255.0f;
            const float v = 0.25f + 0.55f * l;
            f.rgba[i] = uint8_t(std::clamp(v * 150.0f, 0.0f, 255.0f));
            f.rgba[i + 1] = uint8_t(std::clamp(v * 162.0f, 0.0f, 255.0f));
            f.rgba[i + 2] = uint8_t(std::clamp(v * 172.0f, 0.0f, 255.0f));
        }
    }
    textures.push_back(block_image());                                  // 1
    textures.push_back(door_image());                                   // 2
    textures.push_back(peg_image());                                    // 3

    Builder b;
    const float tile = 104;  // block texture tile: 4 blocks x 8 courses
    const float band = y0 + 1.2f * M;  // darker paint below
    // the dyno cell is painted: deep blue-gray below, cream above, a red line between
    static const float shop_lower[3] = {0.46f, 0.47f, 0.49f}, shop_upper[3] = {0.66f, 0.66f, 0.64f}, shop_trim[3] = {0.30f, 0.31f, 0.33f};
    static const float cell_lower[3] = {0.24f, 0.29f, 0.36f}, cell_upper[3] = {0.76f, 0.74f, 0.67f}, cell_trim[3] = {0.62f, 0.15f, 0.12f};
    const float* lower_c = dyno ? cell_lower : shop_lower;
    const float* upper_c = dyno ? cell_upper : shop_upper;
    const float* trim_c = dyno ? cell_trim : shop_trim;

    // Floor
    b.begin("bay:floor:slab", 0.66f, 0.65f, 0.63f, 0);
    b.quad({x0 - apron, y0, z0 - apron}, {x1 + apron, y0, z0 - apron}, {x1 + apron, y0, z1 + apron}, {x0 - apron, y0, z1 + apron}, 0, 0, 1, 1);

    // Walls: lower band darker, upper lighter. Each wall's quads face into the room.
    auto wall = [&](const std::string& id, Vec3 a, Vec3 c) {  // a = bottom-left corner, c = far end at the floor
        const float run = length(c - a);
        b.begin("bay:" + id + ":lower", lower_c[0], lower_c[1], lower_c[2], 1);
        b.quad(a, c, c + Vec3{0, band - y0, 0}, a + Vec3{0, band - y0, 0}, 0, (band - y0) / tile, run / tile, 0);
        b.begin("bay:" + id + ":upper", upper_c[0], upper_c[1], upper_c[2], 1);
        b.quad(a + Vec3{0, band - y0, 0}, c + Vec3{0, band - y0, 0}, c + Vec3{0, hy, 0}, a + Vec3{0, hy, 0},
               0, (hy - (band - y0)) / tile, run / tile, 0);
        // a thin trim line where the colors meet
        b.begin("bay:" + id + ":trim", trim_c[0], trim_c[1], trim_c[2]);
        Vec3 inward = normalize(cross(c - a, Vec3{0, 1, 0}));
        Vec3 lo = a + Vec3{0, band - y0 - 1.5f, 0} + inward * 0.6f, hi = c + Vec3{0, band - y0 + 1.5f, 0} + inward * 0.6f;
        b.quad(lo, Vec3{hi.x, lo.y, hi.z}, hi, Vec3{lo.x, hi.y, lo.z});
    };
    wall("back", {x1, y0, z0}, {x1, y0, z1});
    wall("left", {x0, y0, z0}, {x1, y0, z0});
    wall("right", {x1, y0, z1}, {x0, y0, z1});
    // Front wall (ahead of the car) with the roll-up door in it
    const float dw = std::min(3.2f * M, hz * 2 - 1.2f * M), dh = std::min(2.7f * M, hy - 0.6f * M);
    const float dz0 = cz - dw * 0.5f, dz1 = cz + dw * 0.5f;
    b.begin("bay:front:lower", lower_c[0], lower_c[1], lower_c[2], 1);
    b.quad({x0, y0, z1}, {x0, y0, dz1}, {x0, band, dz1}, {x0, band, z1}, 0, (band - y0) / tile, (z1 - dz1) / tile, 0);
    b.quad({x0, y0, dz0}, {x0, y0, z0}, {x0, band, z0}, {x0, band, dz0}, 0, (band - y0) / tile, (dz0 - z0) / tile, 0);
    b.begin("bay:front:upper", upper_c[0], upper_c[1], upper_c[2], 1);
    b.quad({x0, band, z1}, {x0, band, dz1}, {x0, y1, dz1}, {x0, y1, z1}, 0, (y1 - band) / tile, (z1 - dz1) / tile, 0);
    b.quad({x0, band, dz0}, {x0, band, z0}, {x0, y1, z0}, {x0, y1, dz0}, 0, (y1 - band) / tile, (dz0 - z0) / tile, 0);
    b.quad({x0, y0 + dh, dz1}, {x0, y0 + dh, dz0}, {x0, y1, dz0}, {x0, y1, dz1}, 0, (y1 - y0 - dh) / tile, dw / tile, 0);
    // Daylight outside the door: seen only while the door is rolled up (a finished car drives out, N10)
    b.begin("bay:front:sky", 0.93f, 0.95f, 0.98f);
    b.cur->part.glow = true;
    b.quad({x0 - 2.5f * M, y0, dz1 + 1.2f * M}, {x0 - 2.5f * M, y0, dz0 - 1.2f * M},
           {x0 - 2.5f * M, y0 + dh + 1.0f * M, dz0 - 1.2f * M}, {x0 - 2.5f * M, y0 + dh + 1.0f * M, dz1 + 1.2f * M});
    b.begin("bay:front:door", 0.80f, 0.81f, 0.82f, 2);
    b.quad({x0 + 1.5f, y0, dz1}, {x0 + 1.5f, y0, dz0}, {x0 + 1.5f, y0 + dh, dz0}, {x0 + 1.5f, y0 + dh, dz1}, 0, 1, 1, 0);
    b.begin("bay:front:doorframe", 0.32f, 0.33f, 0.35f);
    b.box({x0, y0, dz0 - 6}, {x0 + 4, y0 + dh + 6, dz0});
    b.box({x0, y0, dz1}, {x0 + 4, y0 + dh + 6, dz1 + 6});
    b.box({x0, y0 + dh, dz0 - 6}, {x0 + 4, y0 + dh + 6, dz1 + 6});
    b.box({x0, y0 + dh + 6, dz0 - 4}, {x0 + 14, y0 + dh + 22, dz1 + 4});  // the door's roll housing

    // Ceiling
    b.begin("bay:ceiling:panel", 0.40f, 0.40f, 0.41f);
    b.quad({x0, y1, z1}, {x1, y1, z1}, {x1, y1, z0}, {x0, y1, z0});

    // Two hanging shop lights over the car
    for (int k = 0; k < 2; ++k) {
        const float lx = cx + (k ? 0.28f : -0.28f) * hx * 1.3f, ly = y1 - 0.55f * M;
        b.begin("bay:ceiling:light" + std::to_string(k), 0.34f, 0.35f, 0.37f);
        b.box({lx - 0.65f * M, ly, cz - 0.12f * M}, {lx + 0.65f * M, ly + 4, cz + 0.12f * M});
        b.box({lx - 0.3f * M, ly + 4, cz - 0.4f}, {lx - 0.3f * M + 0.8f, y1, cz + 0.4f});  // chains
        b.box({lx + 0.3f * M, ly + 4, cz - 0.4f}, {lx + 0.3f * M + 0.8f, y1, cz + 0.4f});
        b.begin("bay:ceiling:tube" + std::to_string(k), 1.25f, 1.25f, 1.2f);
        b.box({lx - 0.6f * M, ly - 2.5f, cz - 0.07f * M}, {lx + 0.6f * M, ly, cz - 0.02f * M});
        b.box({lx - 0.6f * M, ly - 2.5f, cz + 0.02f * M}, {lx + 0.6f * M, ly, cz + 0.07f * M});
    }

    if (dyno) {
        add_dyno_cell(b, textures, *dyno, car_min, car_max, x0, x1, z0, z1, y0, y1, band);
        Model m = b.finish("bay");
        m.textures = std::move(textures);
        return m;
    }

    // Workbench along the right wall (+z), toward the back, with a pegboard and a few tools
    {
        const float bx0 = cx + hx * 0.05f, bx1 = bx0 + 2.0f * M, bz1 = z1 - 0.5f, bz0 = z1 - 0.7f * M, top = y0 + 0.9f * M;
        b.begin("bay:right:benchtop", 0.48f, 0.38f, 0.27f);
        b.box({bx0, top - 3, bz0}, {bx1, top, bz1});
        b.box({bx0 + 3, y0 + 0.18f * M, bz0 + 3}, {bx1 - 3, y0 + 0.18f * M + 2, bz1 - 2});  // lower shelf
        b.begin("bay:right:benchframe", 0.24f, 0.25f, 0.27f);
        for (float lx : {bx0 + 2, bx1 - 5})
            for (float lz : {bz0 + 2, bz1 - 5}) b.box({lx, y0, lz}, {lx + 3, top - 3, lz + 3});
        b.begin("bay:right:pegboard", 0.58f, 0.47f, 0.34f, 3);
        const float pb0 = top + 0.15f * M, pb1 = top + 1.1f * M;
        b.quad({bx1, pb0, z1 - 1}, {bx0, pb0, z1 - 1}, {bx0, pb1, z1 - 1}, {bx1, pb1, z1 - 1}, 0, (pb1 - pb0) / 16, (bx1 - bx0) / 16, 0);
        b.begin("bay:right:tools", 0.62f, 0.63f, 0.65f);
        Rng r{2024};
        for (int t = 0; t < 7; ++t) {  // wrenches and screwdrivers hanging in a row
            const float tx = bx0 + 12 + t * (bx1 - bx0 - 24) / 6.0f, len = 14 + 10 * r.next();
            b.box({tx - 1, pb1 - 14 - len, z1 - 3}, {tx + 1, pb1 - 14, z1 - 1.5f});
        }
        b.begin("bay:right:toolgrips", 0.55f, 0.20f, 0.15f);
        for (int t = 0; t < 3; ++t) {
            const float tx = bx0 + 22 + t * 30;
            b.box({tx - 1.6f, pb0 + 8, z1 - 3.5f}, {tx + 1.6f, pb0 + 18, z1 - 1.5f});
        }
        b.begin("bay:right:vise", 0.28f, 0.32f, 0.36f);
        b.box({bx1 - 22, top, bz0 + 6}, {bx1 - 8, top + 8, bz0 + 18});
        if (g_trophies & kTrophyPedalTractor) {  // L4: a kid's pedal tractor at the bench's front end, red with cream wheels
            const float px = bx0 + 18, pz = (bz0 + bz1) * 0.5f, py = top;
            b.begin("bay:right:pedaltractor", 0.72f, 0.10f, 0.08f);
            b.box({px - 4, py + 5, pz - 3}, {px + 12, py + 11, pz + 3});      // hood
            b.box({px - 12, py + 5, pz - 4}, {px - 3, py + 8, pz + 4});       // seat deck
            b.box({px - 13, py + 8, pz - 3}, {px - 10, py + 14, pz + 3});     // seat back
            b.begin("bay:right:pedalwheels", 0.92f, 0.88f, 0.78f);
            for (float s : {-1.0f, 1.0f}) {
                b.cylz(px - 9, py + 6, 6, pz + s * 5 - (s < 0 ? 2.5f : 0), pz + s * 5 + (s > 0 ? 2.5f : 0), 18);  // rear wheels
                b.cylz(px + 9, py + 3, 3, pz + s * 3.5f - (s < 0 ? 1.5f : 0), pz + s * 3.5f + (s > 0 ? 1.5f : 0), 14);  // fronts
            }
            b.begin("bay:right:pedalwheel", 0.12f, 0.12f, 0.13f);
            b.box({px - 1, py + 11, pz - 0.6f}, {px, py + 15, pz + 0.6f});    // steering post
            b.box({px - 1.5f, py + 15, pz - 2.5f}, {px + 0.5f, py + 15.6f, pz + 2.5f});  // wheel
        }
    }

    // Rolling tool chest on the left wall (-z), muted red with drawer lines and chrome handles
    {
        const float tx0 = cx + hx * 0.30f, tx1 = tx0 + 0.75f * M, tz0 = z0 + 0.5f, tz1 = z0 + 0.48f * M;
        const float th = 1.05f * M;
        if (looks.gold_chest) b.begin("bay:left:chest", 0.83f, 0.66f, 0.20f);  // K2: Owner gold
        else if (looks.vintage_chest) b.begin("bay:left:chest", 0.24f, 0.30f, 0.22f);  // U6: Old Hank's machinist green
        else b.begin("bay:left:chest", 0.50f, 0.17f, 0.15f);
        b.box({tx0, y0 + 6, tz0}, {tx1, y0 + th, tz1});
        b.begin("bay:left:chestlines", 0.22f, 0.08f, 0.07f);
        for (int d = 1; d < 7; ++d) {
            const float y = y0 + 6 + (th - 6) * d / 7.0f;
            b.box({tx0 + 2, y - 0.5f, tz1}, {tx1 - 2, y + 0.5f, tz1 + 0.4f});
        }
        if (looks.vintage_chest && !looks.gold_chest) b.begin("bay:left:chesthandles", 0.78f, 0.60f, 0.28f);  // brass
        else b.begin("bay:left:chesthandles", 0.80f, 0.80f, 0.82f);
        for (int d = 0; d < 7; ++d) {
            const float y = y0 + 6 + (th - 6) * (d + 0.75f) / 7.0f;
            b.box({tx0 + 8, y - 0.8f, tz1 + 0.4f}, {tx1 - 8, y + 0.8f, tz1 + 1.6f});
        }
        b.begin("bay:left:casters", 0.12f, 0.12f, 0.12f);
        for (float x : {tx0 + 3, tx1 - 7})
            for (float z : {tz0 + 3, tz1 - 7}) b.box({x, y0, z}, {x + 4, y0 + 6, z + 4});
    }

    // Stack of old tires in the back left corner, an oil drum in the back right
    {
        b.begin("bay:back:tires", 0.11f, 0.11f, 0.11f);
        const Vec3 base{x1 - 0.55f * M, y0, z0 + 0.55f * M};
        for (int t = 0; t < 4; ++t) b.cylinder(base + Vec3{float(t % 2) * 1.5f, t * 0.21f * M, 0}, 0.34f * M, 0.2f * M, 20, 0.2f * M);
        b.begin("bay:back:drum", 0.24f, 0.33f, 0.42f);
        b.cylinder({x1 - 0.5f * M, y0, z1 - 0.5f * M}, 0.29f * M, 0.88f * M, 20);
        b.begin("bay:back:drumrings", 0.17f, 0.24f, 0.31f);
        for (float h : {0.29f, 0.58f}) b.cylinder({x1 - 0.5f * M, y0 + h * M, z1 - 0.5f * M}, 0.295f * M, 2.5f, 20);
    }

    // Shop looks (Shop Plans, looks only). Each piece is named after its wall so it goes with the wall.
    {
        const float bx0 = cx + hx * 0.05f, bz0 = z1 - 0.7f * M, top = y0 + 0.9f * M;  // the bench, as above
        if (looks.radio) {  // an old shop radio at the bench's door end, its antenna up
            b.begin("bay:right:radio", 0.42f, 0.30f, 0.20f);
            b.box({bx0 + 8, top, bz0 + 14}, {bx0 + 30, top + 13, bz0 + 26});
            b.begin("bay:right:radiogrille", 0.15f, 0.15f, 0.15f);
            b.box({bx0 + 10, top + 3, bz0 + 13.4f}, {bx0 + 19, top + 11, bz0 + 14});
            b.begin("bay:right:radiodial", 0.85f, 0.75f, 0.45f);
            b.box({bx0 + 21, top + 6, bz0 + 13.4f}, {bx0 + 28, top + 9, bz0 + 14});
            b.begin("bay:right:antenna", 0.75f, 0.75f, 0.78f);
            b.box({bx0 + 27, top + 13, bz0 + 22}, {bx0 + 27.6f, top + 40, bz0 + 22.6f});
        }
        if (looks.coffee) {  // a coffee maker and a couple of mugs mid-bench
            const float mx = bx0 + 0.9f * M;
            b.begin("bay:right:coffee", 0.12f, 0.12f, 0.13f);
            b.box({mx, top, bz0 + 16}, {mx + 14, top + 22, bz0 + 30});
            b.begin("bay:right:carafe", 0.30f, 0.18f, 0.10f);
            b.cylinder({mx + 7, top + 1, bz0 + 12}, 4, 9, 12);
            b.begin("bay:right:mugs", 0.80f, 0.20f, 0.15f);
            b.cylinder({mx + 22, top, bz0 + 14}, 2.6f, 5, 10);
            b.begin("bay:right:mugs2", 0.92f, 0.90f, 0.85f);
            b.cylinder({mx + 29, top, bz0 + 18}, 2.6f, 5, 10);
        }
        if (looks.store_door && !dyno) {  // StoreRoom L3: a green steel door through to the shed, a mustard STORE plate on it
            const float a = cx + hx * 0.30f + 0.85f * M, bb = x1 - 1.0f * M;  // past the tool chest, short of the tires
            const float dw = std::min(0.9f * M, bb - a), xm = (a + bb) * 0.5f, dx0 = xm - dw / 2, dx1 = xm + dw / 2;
            const float dh = 2.05f * M, z = z0;
            b.begin("bay:left:storedoorframe", 0.30f, 0.33f, 0.31f);
            b.box({dx0 - 6, y0, z}, {dx0, y0 + dh + 6, z + 4});
            b.box({dx1, y0, z}, {dx1 + 6, y0 + dh + 6, z + 4});
            b.box({dx0 - 6, y0 + dh, z}, {dx1 + 6, y0 + dh + 6, z + 4});
            b.begin("bay:left:storedoor", 0.24f, 0.36f, 0.30f);
            b.box({dx0, y0, z}, {dx1, y0 + dh, z + 2.5f});
            b.begin("bay:left:storeplate", 0.85f, 0.62f, 0.12f);
            b.box({xm - 0.22f * M, y0 + dh * 0.72f, z + 2.5f}, {xm + 0.22f * M, y0 + dh * 0.72f + 0.12f * M, z + 3.2f});
            b.begin("bay:left:storeknob", 0.80f, 0.74f, 0.45f);
            b.rubber_off();
            b.box({dx0 + 8, y0 + 0.95f * M, z + 2.5f}, {dx0 + 13, y0 + 0.95f * M + 5, z + 6});
        }
        if (looks.fridge) {  // a round-shouldered shop fridge on the left wall by the door
            const float fx0 = cx - hx * 0.62f, fx1 = fx0 + 0.7f * M, fz0 = z0 + 0.5f, fz1 = z0 + 0.68f * M, fh = 1.45f * M;
            b.begin("bay:left:fridge", 0.86f, 0.84f, 0.78f);
            b.box({fx0, y0, fz0}, {fx1, y0 + fh, fz1});
            b.begin("bay:left:fridgeline", 0.55f, 0.54f, 0.50f);
            b.box({fx0 + 2, y0 + fh * 0.66f, fz1}, {fx1 - 2, y0 + fh * 0.66f + 1, fz1 + 0.4f});
            b.begin("bay:left:fridgehandle", 0.80f, 0.80f, 0.82f);
            b.rubber_off();
            b.box({fx1 - 9, y0 + fh * 0.42f, fz1 + 0.4f}, {fx1 - 6, y0 + fh * 0.6f, fz1 + 2.2f});
            b.box({fx1 - 9, y0 + fh * 0.72f, fz1 + 0.4f}, {fx1 - 6, y0 + fh * 0.86f, fz1 + 2.2f});
        }
        if (looks.posters) {  // two posters on the left wall over the chest: a hot rod sunset and a tire ad
            auto poster = [&](uint8_t r0, uint8_t g0, uint8_t b0, uint8_t r1, uint8_t g1, uint8_t b1, int kind) {
                Image im;
                im.width = 64; im.height = 96;
                im.rgba.resize(size_t(im.width * im.height * 4));
                for (int y = 0; y < im.height; ++y)
                    for (int x = 0; x < im.width; ++x) {
                        const float t = float(y) / float(im.height - 1);
                        float r = r0 + (r1 - r0) * t, g = g0 + (g1 - g0) * t, bl = b0 + (b1 - b0) * t;
                        const bool border = x < 3 || x >= im.width - 3 || y < 3 || y >= im.height - 3;
                        if (kind == 0) {  // a sun over a dark road, a car shape on it
                            const float dx = float(x) - 32, dy = float(y) - 40;
                            if (dx * dx + dy * dy < 170) { r = 250; g = 200; bl = 70; }
                            if (y > 62) { r *= 0.25f; g *= 0.22f; bl *= 0.25f; }
                            if (y > 54 && y < 62 && x > 14 && x < 50 && !(y < 58 && (x < 22 || x > 42))) { r = 20; g = 20; bl = 25; }
                        } else {  // a tire on a bold field, a stripe of "lettering"
                            const float dx = float(x) - 32, dy = float(y) - 44, d = std::sqrt(dx * dx + dy * dy);
                            if (d < 22 && d > 9) { r = 25; g = 25; bl = 25; }
                            if (d <= 9) { r = 190; g = 190; bl = 195; }
                            if (y > 74 && y < 84 && x > 10 && x < 54 && (x / 3) % 3 != 2) { r = 245; g = 240; bl = 220; }
                        }
                        if (border) { r = 240; g = 236; bl = 222; }
                        uint8_t* p = &im.rgba[size_t((y * im.width + x) * 4)];
                        p[0] = uint8_t(std::clamp(r, 0.0f, 255.0f)); p[1] = uint8_t(std::clamp(g, 0.0f, 255.0f));
                        p[2] = uint8_t(std::clamp(bl, 0.0f, 255.0f)); p[3] = 255;
                    }
                return im;
            };
            const float pw = 0.5f * M, ph = pw * 1.5f, yc = band + 0.75f * M, z = z0 + 0.8f;
            const float xs[2] = {cx + hx * 0.30f + 0.1f * M, cx - hx * 0.15f};
            for (int k = 0; k < 2; ++k) {
                textures.push_back(k == 0 ? poster(240, 120, 60, 120, 40, 90, 0) : poster(200, 30, 30, 120, 10, 10, 1));
                b.begin("bay:left:poster" + std::to_string(k), 1, 1, 1, int(textures.size()) - 1);
                const float xc = xs[k];
                // seen from inside the room (looking -z) x runs left to right... the left wall faces +z
                b.quad({xc - pw / 2, yc - ph / 2, z}, {xc + pw / 2, yc - ph / 2, z}, {xc + pw / 2, yc + ph / 2, z}, {xc - pw / 2, yc + ph / 2, z}, 1, 1, 0, 0);
            }
        }
        if (looks.certificate >= 1) {  // R4: the rank certificate, framed on the left wall over the fridge spot
            Image im;
            im.width = 96; im.height = 72;
            im.rgba.resize(size_t(im.width * im.height * 4));
            // seal colors by rank: Novice bronze, Handy silver, Expert gold, Mekada blue, Master red, Grand purple
            static const uint8_t seal[7][3] = {{150, 110, 60}, {170, 110, 60}, {185, 188, 195}, {225, 180, 60},
                                               {60, 110, 200}, {190, 40, 40}, {120, 60, 170}};
            const uint8_t* sc = seal[std::clamp(looks.certificate, 0, 6)];
            for (int y = 0; y < im.height; ++y)
                for (int x = 0; x < im.width; ++x) {
                    float r = 238, g = 230, bl = 205;  // cream paper
                    const int e = std::min({x, y, im.width - 1 - x, im.height - 1 - y});
                    if (e < 3) { r = 60; g = 40; bl = 25; }                                  // dark wood frame
                    else if (e == 6 || e == 8) { r = 175; g = 140; bl = 70; }                 // gold double rule
                    if (y >= 14 && y <= 18 && x > 22 && x < 74 && (x / 4) % 4 != 3) { r = 70; g = 55; bl = 45; }  // the heading
                    for (int row : {28, 34, 40})                                                    // lines of small print
                        if (y >= row && y <= row + 1 && x > 16 && x < 80 && (x / 3) % 5 != 4) { r = 120; g = 110; bl = 100; }
                    const float dx = float(x) - 24, dy = float(y) - 54;  // the seal, bottom left
                    if (dx * dx + dy * dy < 64) { r = sc[0]; g = sc[1]; bl = sc[2]; }
                    if (dx * dx + dy * dy < 20) { r = sc[0] * 0.8f; g = sc[1] * 0.8f; bl = sc[2] * 0.8f; }
                    for (int s = 0; s <= std::clamp(looks.cert_step, 0, 2); ++s) {  // a gold star for each step
                        const float sx = float(x) - (48 + 9 * s), sy = float(y) - 55;
                        if (std::fabs(sx) + std::fabs(sy) * 0.8f < 3.2f) { r = 220; g = 175; bl = 40; }
                    }
                    if (y == 60 && x > 58 && x < 82) { r = 40; g = 40; bl = 60; }  // the signature line
                    uint8_t* p = &im.rgba[size_t((y * im.width + x) * 4)];
                    p[0] = uint8_t(std::clamp(r, 0.0f, 255.0f)); p[1] = uint8_t(std::clamp(g, 0.0f, 255.0f));
                    p[2] = uint8_t(std::clamp(bl, 0.0f, 255.0f)); p[3] = 255;
                }
            for (int y = 0; y < im.height; ++y)  // the left wall's quad shows the picture mirrored: flip it back
                for (int x = 0; x < im.width / 2; ++x)
                    for (int c = 0; c < 4; ++c)
                        std::swap(im.rgba[size_t((y * im.width + x) * 4 + c)], im.rgba[size_t((y * im.width + im.width - 1 - x) * 4 + c)]);
            textures.push_back(std::move(im));
            const float cw = 0.5f * M, ch = cw * 0.75f, xc = cx - hx * 0.62f + 0.35f * M, yc = y0 + 1.95f * M, z = z0 + 0.8f;
            b.begin("bay:left:certificate", 1, 1, 1, int(textures.size()) - 1);
            b.quad({xc - cw / 2, yc - ch / 2, z}, {xc + cw / 2, yc - ch / 2, z}, {xc + cw / 2, yc + ch / 2, z}, {xc - cw / 2, yc + ch / 2, z}, 1, 1, 0, 0);
        }
        if (looks.lights) {  // two more fluorescent fixtures along the side walls
            for (int k = 0; k < 2; ++k) {
                const float lz = k ? z1 - 0.9f * M : z0 + 0.9f * M, ly = y1 - 0.35f * M;
                b.begin("bay:ceiling:extralight" + std::to_string(k), 0.34f, 0.35f, 0.37f);
                b.box({cx - 0.9f * M, ly, lz - 0.12f * M}, {cx + 0.9f * M, ly + 4, lz + 0.12f * M});
                b.box({cx - 0.4f * M, ly + 4, lz - 0.4f}, {cx - 0.4f * M + 0.8f, y1, lz + 0.4f});
                b.box({cx + 0.4f * M, ly + 4, lz - 0.4f}, {cx + 0.4f * M + 0.8f, y1, lz + 0.4f});
                b.begin("bay:ceiling:extratube" + std::to_string(k), 1.25f, 1.25f, 1.2f);
                b.box({cx - 0.85f * M, ly - 2.5f, lz - 0.07f * M}, {cx + 0.85f * M, ly, lz - 0.02f * M});
                b.box({cx - 0.85f * M, ly - 2.5f, lz + 0.02f * M}, {cx + 0.85f * M, ly, lz + 0.07f * M});
            }
        }
        if (looks.trophies) {  // a glass-front trophy cabinet on the back wall, gold cups on two shelves
            const float tz0 = cz + 1.1f * M, tz1 = tz0 + 0.85f * M, tx0 = x1 - 0.45f * M, th = 1.7f * M;  // between the cork board and the drum
            if (tz1 <= z1 - 0.82f * M) {
                b.begin("bay:back:cabinet", 0.36f, 0.24f, 0.15f);
                b.box({tx0, y0, tz0}, {x1 - 0.5f, y0 + 0.5f * M, tz1});            // cupboard below
                b.box({tx0, y0 + th - 4, tz0}, {x1 - 0.5f, y0 + th, tz1});         // top
                b.box({tx0, y0 + 0.5f * M, tz0}, {x1 - 0.5f, y0 + th, tz0 + 3});    // sides
                b.box({tx0, y0 + 0.5f * M, tz1 - 3}, {x1 - 0.5f, y0 + th, tz1});
                b.begin("bay:back:shelves", 0.80f, 0.85f, 0.88f);
                for (float sy : {0.9f, 1.3f}) b.box({tx0 + 2, y0 + sy * M, tz0 + 3}, {x1 - 1, y0 + sy * M + 1.2f, tz1 - 3});
                b.begin("bay:back:cups", 0.85f, 0.66f, 0.20f);
                b.rubber_off();
                for (int sh = 0; sh < 3; ++sh) {
                    const float sy = y0 + (sh == 0 ? 0.5f : sh == 1 ? 0.9f : 1.3f) * M + 1.2f;
                    for (int c = 0; c < 3; ++c) {
                        const float zc = tz0 + 0.18f * M + float(c) * 0.27f * M, xc = x1 - 0.25f * M;
                        b.cylinder({xc, sy, zc}, 3.5f, 2, 10);                      // base
                        b.cylinder({xc, sy + 2, zc}, 1.2f, 7 + 3 * float((c + sh) % 2), 8);  // stem
                        b.cylinder({xc, sy + 9 + 3 * float((c + sh) % 2), zc}, 5, 7, 12);    // cup
                    }
                }
            }
        }
    }

    // Customer photo wall (Enhanced): a cork board on the back wall, pinned instant photos of finished customers.
    if (!photos.empty()) {
        const size_t n = std::min(photos.size(), kBayPhotos);
        const float pw = 0.26f * M, ph = pw * 116.0f / 96.0f, gap = 0.07f * M;
        const int cols = int(std::min<size_t>(n, 6)), rows = n > 6 ? 2 : 1;
        const float bw = float(cols) * (pw + gap) + gap, bh = float(rows) * (ph + gap) + gap;
        const float bz0 = cz - bw * 0.5f, by0 = band + 0.25f * M, x = x1 - 0.8f;
        b.begin("bay:back:cork", 0.62f, 0.45f, 0.28f);
        b.box({x - 1.2f, by0, bz0}, {x1, by0 + bh, bz0 + bw});
        b.begin("bay:back:corkframe", 0.36f, 0.26f, 0.17f);
        b.box({x - 1.8f, by0 - 2, bz0 - 2}, {x1, by0, bz0 + bw + 2});
        b.box({x - 1.8f, by0 + bh, bz0 - 2}, {x1, by0 + bh + 2, bz0 + bw + 2});
        b.box({x - 1.8f, by0, bz0 - 2}, {x1, by0 + bh, bz0});
        b.box({x - 1.8f, by0, bz0 + bw}, {x1, by0 + bh, bz0 + bw + 2});
        for (size_t i = 0; i < n; ++i) {
            const int r = int(i) / 6, c = int(i) % 6;
            const float zc = bz0 + gap + float(c) * (pw + gap) + pw * 0.5f;
            const float yc = by0 + bh - gap - float(r) * (ph + gap) - ph * 0.5f;
            const float tilt = (float((i * 7) % 5) - 2.0f) * 0.045f;  // each one pinned a little crooked
            const float co = std::cos(tilt), si = std::sin(tilt);
            auto at = [&](float dz, float dy) { return Vec3{x - 1.6f, yc + dz * si + dy * co, zc + dz * co - dy * si}; };
            b.begin("bay:back:photos", 1, 1, 1, int(textures.size()));
            textures.push_back(instant_photo(photos[i]));
            // seen from inside the room (looking +x) z runs right to left, so the picture's left edge is at +z
            b.quad(at(pw * 0.5f, -ph * 0.5f), at(-pw * 0.5f, -ph * 0.5f), at(-pw * 0.5f, ph * 0.5f), at(pw * 0.5f, ph * 0.5f), 0, 1, 1, 0);
            b.begin("bay:back:pins", 0.75f, 0.12f, 0.1f);
            const Vec3 pin = at(0, ph * 0.5f - 1.6f);
            b.box({pin.x - 1.2f, pin.y - 0.8f, pin.z - 0.8f}, {pin.x, pin.y + 0.8f, pin.z + 0.8f});
        }
    }

    // U7: the keepsake shelf on the right wall, door side of the bench: a framed first dollar, plaques, cups,
    // ribbons and a signed poster, each earned along the way (keepsakes.h).
    if (!looks.keepsakes.empty() && !dyno) {
        const float sx0 = cx - hx * 0.45f, sx1 = cx - hx * 0.02f, sy = y0 + 1.55f * M, sd = 0.2f * M;
        b.begin("bay:right:keepshelf", 0.40f, 0.28f, 0.17f);
        b.box({sx0, sy - 2, z1 - sd}, {sx1, sy, z1 - 0.5f});
        b.begin("bay:right:keepbrackets", 0.22f, 0.22f, 0.24f);
        for (float bxp : {sx0 + 8, sx1 - 10}) b.box({bxp, sy - 12, z1 - sd * 0.7f}, {bxp + 2, sy - 2, z1 - 0.5f});
        const int n = int(looks.keepsakes.size());
        const float slot = (sx1 - sx0) / float(std::max(n, 4));
        const float zc = z1 - sd * 0.5f;
        for (int i = 0; i < n; ++i) {
            const auto& k = looks.keepsakes[size_t(i)];
            const float xc = sx1 - slot * (float(i) + 0.5f);  // from the bench end toward the door
            const std::string id = "bay:right:keep" + std::to_string(i);
            if (k.kind == 0 || k.kind == 4) {  // frame (first dollar) or poster: a picture standing at the back of the shelf
                Image im;
                const bool poster = k.kind == 4;
                im.width = poster ? 48 : 64; im.height = poster ? 64 : 48;
                im.rgba.resize(size_t(im.width * im.height * 4));
                for (int y = 0; y < im.height; ++y)
                    for (int x = 0; x < im.width; ++x) {
                        float r = 0, g = 0, bl = 0;
                        const int e = std::min({x, y, im.width - 1 - x, im.height - 1 - y});
                        if (poster) {  // a race poster: a bold field, a car stripe and a scrawled signature
                            r = 255 * k.r; g = 255 * k.g; bl = 255 * k.b;
                            if (y > 24 && y < 36) { r = 245; g = 240; bl = 225; }
                            if (y > 27 && y < 33 && x > 8 && x < 40) { r = 25; g = 25; bl = 30; }
                            const float sxp = float(x) - 24, syp = float(y) - (50 + 4 * std::sin(float(x) * 0.5f));
                            if (std::fabs(syp) < 1.2f && std::fabs(sxp) < 15) { r = 20; g = 20; bl = 90; }
                            if (e < 2) { r = 230; g = 225; bl = 210; }
                        } else {  // a dollar bill in a dark frame, the first one the shop ever made
                            r = 230; g = 226; bl = 210;  // mat
                            if (x > 9 && x < 55 && y > 12 && y < 36) { r = 140; g = 170; bl = 130; }
                            const float dx = float(x) - 32, dy = float(y) - 24;
                            if (x > 9 && x < 55 && y > 12 && y < 36 && dx * dx + dy * dy < 40) { r = 80; g = 110; bl = 80; }
                            if (e < 4) { r = 55; g = 36; bl = 22; }
                        }
                        uint8_t* p = &im.rgba[size_t((y * im.width + x) * 4)];
                        p[0] = uint8_t(std::clamp(r, 0.0f, 255.0f)); p[1] = uint8_t(std::clamp(g, 0.0f, 255.0f));
                        p[2] = uint8_t(std::clamp(bl, 0.0f, 255.0f)); p[3] = 255;
                    }
                textures.push_back(std::move(im));
                const float w = std::min(slot * 0.8f, poster ? 0.16f * M : 0.2f * M), h = w * (poster ? 1.33f : 0.75f);
                const float z = z1 - 2.5f;
                b.begin(id, 1, 1, 1, int(textures.size()) - 1);
                b.quad({xc + w / 2, sy, z}, {xc - w / 2, sy, z}, {xc - w / 2, sy + h, z}, {xc + w / 2, sy + h, z}, 0, 1, 1, 0);
            } else if (k.kind == 1) {  // plaque: a wood board with a metal plate, leaning on the wall
                const float w = std::min(slot * 0.75f, 0.17f * M), h = w * 1.25f;
                b.begin(id, 0.36f, 0.22f, 0.12f);
                b.box({xc - w / 2, sy, z1 - 4}, {xc + w / 2, sy + h, z1 - 1.5f});
                b.begin(id + "plate", k.r, k.g, k.b);
                b.rubber_off();
                b.box({xc - w * 0.35f, sy + h * 0.25f, z1 - 4.6f}, {xc + w * 0.35f, sy + h * 0.75f, z1 - 4});
            } else if (k.kind == 2) {  // cup: base, stem, bowl and two handles
                b.begin(id, k.r, k.g, k.b);
                b.rubber_off();
                b.cylinder({xc, sy, zc}, 4.5f, 3, 12);
                b.cylinder({xc, sy + 3, zc}, 1.4f, 7, 8);
                b.cylinder({xc, sy + 10, zc}, 6, 9, 14);
                b.box({xc - 8.5f, sy + 13, zc - 0.8f}, {xc - 6, sy + 17, zc + 0.8f});
                b.box({xc + 6, sy + 13, zc - 0.8f}, {xc + 8.5f, sy + 17, zc + 0.8f});
            } else if (k.kind == 5) {  // the Easter Bunny's mystery egg: a painted egg in bands, standing on the shelf
                const float bands[][3] = {{k.r, k.g, k.b}, {0.96f, 0.86f, 0.38f}, {0.55f, 0.82f, 0.66f}, {0.96f, 0.62f, 0.72f}};
                constexpr int kRings = 10;
                for (int i2 = 0; i2 < kRings; ++i2) {
                    const float t0 = float(i2) / kRings, t1 = float(i2 + 1) / kRings, tm = (t0 + t1) / 2;
                    const float h = 11.0f, y = sy + h * t0;
                    // an egg's outline: wider low, pointed at the top
                    const float r = 4.2f * std::sqrt(std::max(0.0f, 1 - (2 * tm - 1) * (2 * tm - 1))) * (1.05f - 0.25f * tm) + 0.4f;
                    const float* c = bands[(i2 / 2) % 4];
                    b.begin(i2 == 0 ? id : id + "b" + std::to_string(i2), c[0], c[1], c[2]);
                    b.rubber_off();
                    b.cylinder({xc, y, zc}, r, h * (t1 - t0) + 0.05f, 14);
                }
            } else {  // rosette: a round ribbon badge with two tails, pinned to the wall over the shelf
                const float ry = sy + 0.14f * M, z = z1 - 1.2f;
                b.begin(id, k.r, k.g, k.b);
                for (int t = 0; t < 2; ++t) {
                    const float tx = xc + (t ? 2.5f : -2.5f);
                    b.box({tx - 2, ry - 16, z - 0.6f}, {tx + 2, ry, z});
                }
                b.begin(id + "disc", k.r * 0.8f + 0.2f, k.g * 0.8f + 0.2f, k.b * 0.8f + 0.2f);
                for (int s2 = 0; s2 < 12; ++s2) {
                    const float a0 = 6.2831853f * float(s2) / 12, a1 = 6.2831853f * float(s2 + 1) / 12;
                    const Vec3 c0{xc, ry, z - 1}, p0{xc + 7 * std::cos(a0), ry + 7 * std::sin(a0), z - 1}, p1{xc + 7 * std::cos(a1), ry + 7 * std::sin(a1), z - 1};
                    b.quad(c0, p1, p1, p0);
                }
                b.begin(id + "button", 0.92f, 0.80f, 0.35f);
                b.box({xc - 2.5f, ry - 2.5f, z - 1.8f}, {xc + 2.5f, ry + 2.5f, z - 1});
            }
        }
    }

    // The shop's wall calendar (B1) on the right wall near the door, hung on a nail
    if (calendar && calendar->width > 0) {
        textures.push_back(*calendar);
        const float w = 0.55f * M, h = w * float(calendar->height) / float(calendar->width);
        const float xc = cx - hx * 0.62f, yc = y0 + 1.75f * M, z = z1 - 0.8f;
        b.begin("bay:right:calendar", 1, 1, 1, int(textures.size()) - 1);
        b.quad({xc + w / 2, yc - h / 2, z}, {xc - w / 2, yc - h / 2, z}, {xc - w / 2, yc + h / 2, z}, {xc + w / 2, yc + h / 2, z}, 0, 1, 1, 0);
        b.begin("bay:right:calendarnail", 0.35f, 0.35f, 0.37f);
        b.box({xc - 1, yc + h / 2 + 2, z - 3}, {xc + 1, yc + h / 2 + 4, z});
    }

    // Holiday dressing (holidaydeco, Holiday Events Full): a string of bulbs along the top of the back wall, cutouts
    // up on the walls, and small things on the bench, the tool chest and the tire stack. Each wall's pieces are
    // named after it ("bay:<wall>:holiday:<thing>") so they go with the wall when the camera moves past it.
    if (!holiday.empty()) {
        using holidaydeco::Spot;
        using holidaydeco::SpotKind;
        const Vec3 to_front{-1, 0, 0}, to_left{0, 0, -1}, to_right{0, 0, 1}, to_back{1, 0, 0};
        const float eye = y0 + 2.05f * M;
        std::vector<Spot> back = {{SpotKind::roof_edge, {x1 - 3, y1 - 0.25f * M, cz}, to_front, hz * 2 - 60}};
        std::vector<Spot> front = {{SpotKind::wall_in, {x0 + 1, eye, (z0 + dz0) * 0.5f}, to_back, std::max(40.0f, dz0 - z0 - 30)}};
        std::vector<Spot> left, right;
        // bunting high along the side walls, under the ceiling (the back wall has the bulbs)
        const float bunt_y = y1 - 0.35f * M;
        left.push_back({SpotKind::bunting, {cx, bunt_y, z0 + 3}, to_right, hx * 1.5f});
        right.push_back({SpotKind::bunting, {cx, bunt_y, z1 - 3}, to_left, hx * 1.5f});
        if (!dyno) {
            back.push_back({SpotKind::stack, {x1 - 0.55f * M, y0 + 0.83f * M, z0 + 0.55f * M}, to_front, 60});
            back.push_back({SpotKind::wall_in, {x1 - 1, eye, z0 + 0.9f * M}, to_front, 1.2f * M});
            const float bx0 = cx + hx * 0.05f, bx1 = bx0 + 2.0f * M, top = y0 + 0.9f * M;
            right.push_back({SpotKind::table, {bx1 - 0.35f * M, top, z1 - 0.35f * M}, to_left, 0.5f * M});
            right.push_back({SpotKind::wall_in, {(bx0 + bx1) * 0.5f, top + 1.45f * M, z1 - 1}, to_left, 1.6f * M});
            const float tx0 = cx + hx * 0.30f, tx1 = tx0 + 0.75f * M;
            left.push_back({SpotKind::table, {(tx0 + tx1) * 0.5f, y0 + 1.05f * M, z0 + 0.25f * M}, to_right, 0.5f * M});
            left.push_back({SpotKind::wall_in, {cx - hx * 0.35f, eye, z0 + 1}, to_right, 1.6f * M});
        } else {
            left.push_back({SpotKind::wall_in, {cx, eye, z0 + 1}, to_right, 1.6f * M});
            right.push_back({SpotKind::wall_in, {cx, eye, z1 - 1}, to_left, 1.6f * M});
        }
        outdoor::Builder hb;  // the prop kit builds with the outdoor builder; its pieces move over as they are
        holidaydeco::add(hb, textures, "bay:back", holiday, back, 11);
        holidaydeco::add(hb, textures, "bay:front", holiday, front, 12);
        holidaydeco::add(hb, textures, "bay:left", holiday, left, 13);
        holidaydeco::add(hb, textures, "bay:right", holiday, right, 14);
        for (auto& p : hb.pieces) b.pieces.push_back({p.part, std::move(p.v)});
        b.cur = b.pieces.empty() ? nullptr : &b.pieces.back();
    }

    Model m = b.finish("bay");
    m.textures = std::move(textures);
    return m;
}

void bay_hidden(const Model& bay, Vec3 eye, std::vector<std::string>& out) {
    out.clear();
    const float pad = 12;     // leave a wall out a little before the eye reaches it
    const float near = 110;   // and the things standing against it when the eye is this close
    struct Side { const char* id; float inside; };  // how far the eye is inside that wall
    // The room's own box: everything but the floor, which reaches past the walls.
    Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    for (const auto& p : bay.parts) {
        if (p.node.rfind("bay:floor:", 0) == 0 || p.node == "bay:front:sky") continue;
        for (uint32_t i = p.first; i < p.first + p.count && i < bay.vertices.size(); ++i) {
            const float* v = bay.vertices[i].pos;
            lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
            hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
        }
    }
    if (lo.x > hi.x) { lo = bay.min; hi = bay.max; }
    const Side sides[] = {{"front", eye.x - lo.x}, {"back", hi.x - eye.x}, {"left", eye.z - lo.z},
                          {"right", hi.z - eye.z}, {"ceiling", hi.y - eye.y}, {"floor", eye.y - bay.min.y - 2 + pad}};
    for (const auto& p : bay.parts)
        for (const auto& sd : sides) {
            const std::string pre = std::string("bay:") + sd.id + ":";
            if (p.node.compare(0, pre.size(), pre) != 0) continue;
            const std::string thing = p.node.substr(pre.size());
            const bool structure = thing == "lower" || thing == "upper" || thing == "trim" || thing == "door" ||
                                   thing == "doorframe" || thing == "slab" || thing == "panel";
            if (sd.inside < pad || (!structure && sd.inside < near)) out.push_back(p.node);
            break;
        }
}

}  // namespace gh
