#include "modeler.h"

#include "engine_sound.h"
#include "kinds.h"
#include "stance.h"
#include "tyregen.h"

#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <ctime>
#include <array>
#include <cctype>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <tuple>

#include "draw2d.h"
#include "font.h"
#include "cardef.h"
#include "tags.h"
#include "u8path.h"
#include "model.h"
#include "editor.h"
#include <stb/stb_image.h>

namespace gh {
bool deformed(const MPiece& p);


namespace fs = std::filesystem;

namespace {
SDL_Color kPage{242, 244, 252, 255}, kWhite{255, 255, 255, 255}, kBlue{92, 104, 200, 255},  // (New Design: modeler_warm_look)
    kHeader{214, 220, 246, 255}, kPick{196, 206, 246, 255}, kPickAlso{222, 228, 250, 255}, kInk{24, 24, 32, 255};
constexpr int kRowStep = 19;
// The shape panel: 3 buttons a row; slot = row * 3 + column. Rows 0-2 add things, rows 3-4 act on the chosen piece.
struct ShapeButton { int slot; const char* id; const char* label; };
constexpr ShapeButton kShapeButtons[] = {
    {0, "add:box", "BOX"}, {1, "add:round", "ROUND"}, {2, "add:wheel", "WHEEL"},
    {3, "add:wedge", "WEDGE"}, {4, "add:ball", "BALL"}, {5, "add:outline", "OUTLINE"},
    {6, "add:shell", "SHELL"}, {7, "add:tube", "TUBE"}, {8, "ready", "READY PART"},
    {9, "copy", "COPY"}, {10, "mirror", "MIRROR"}, {11, "delete", "DELETE"},
    {12, "link", "LINK SIDES"}, {13, "snap", "SNAP"}, {14, "smooth", "SMOOTH"},
    {15, "savepart", "SAVE PART"}, {16, "tools", "TOOLS"}};
// Row r of the shape panel, from the panel's top: rows 0-2 add, rows 3-5 (under the THIS PIECE label) act.
constexpr int shape_row_y(int r) { return ModelCreator::kHeaderH + 4 + r * 20 + (r >= 3 ? 12 : 0); }
constexpr float kPi = 3.14159265f;
struct Vec2 { float x, y; };

SDL_FRect fr(const SDL_Rect& r) { return {float(r.x), float(r.y), float(r.w), float(r.h)}; }

struct M3 {
    float m[3][3];
    Vec3 operator*(Vec3 v) const {
        return {m[0][0] * v.x + m[0][1] * v.y + m[0][2] * v.z, m[1][0] * v.x + m[1][1] * v.y + m[1][2] * v.z,
                m[2][0] * v.x + m[2][1] * v.y + m[2][2] * v.z};
    }
    M3 operator*(const M3& o) const {
        M3 r{};
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                for (int k = 0; k < 3; ++k) r.m[i][j] += m[i][k] * o.m[k][j];
        return r;
    }
};
M3 rot_x(float a) { float c = std::cos(a), s = std::sin(a); return {{{1, 0, 0}, {0, c, -s}, {0, s, c}}}; }
M3 rot_y(float a) { float c = std::cos(a), s = std::sin(a); return {{{c, 0, s}, {0, 1, 0}, {-s, 0, c}}}; }
M3 rot_z(float a) { float c = std::cos(a), s = std::sin(a); return {{{c, -s, 0}, {s, c, 0}, {0, 0, 1}}}; }
M3 piece_rot(const MPiece& p) {
    const float k = kPi / 180;
    return rot_y(p.rot.y * k) * rot_x(p.rot.x * k) * rot_z(p.rot.z * k);
}

// Unit shapes in [-0.5, 0.5]^3, as triangle corners with normals.
void tri(std::vector<Vertex>& out, Vec3 a, Vec3 b, Vec3 c, Vec2 ua = {0, 0}, Vec2 ub = {1, 0}, Vec2 uc = {1, 1}) {
    Vec3 n = normalize(cross(b - a, c - a));
    for (auto [p, uv] : {std::pair{a, ua}, std::pair{b, ub}, std::pair{c, uc}})
        out.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, {uv.x, uv.y}});
}
void quad(std::vector<Vertex>& out, Vec3 a, Vec3 b, Vec3 c, Vec3 d) {  // counter-clockwise seen from outside
    tri(out, a, b, c, {0, 0}, {1, 0}, {1, 1});
    tri(out, a, c, d, {0, 0}, {1, 1}, {0, 1});
}
std::vector<Vertex> unit_box() {
    std::vector<Vertex> v;
    const float h = 0.5f;
    quad(v, {h, -h, -h}, {h, h, -h}, {h, h, h}, {h, -h, h});      // +x
    quad(v, {-h, -h, h}, {-h, h, h}, {-h, h, -h}, {-h, -h, -h});  // -x
    quad(v, {-h, h, -h}, {-h, h, h}, {h, h, h}, {h, h, -h});      // +y
    quad(v, {-h, -h, h}, {-h, -h, -h}, {h, -h, -h}, {h, -h, h});  // -y
    quad(v, {-h, -h, h}, {h, -h, h}, {h, h, h}, {-h, h, h});      // +z
    quad(v, {h, -h, -h}, {-h, -h, -h}, {-h, h, -h}, {h, h, -h});  // -z
    return v;
}
std::vector<Vertex> unit_wedge() {  // full height at -x, sloping down to nothing at +x
    std::vector<Vertex> v;
    const float h = 0.5f;
    quad(v, {-h, -h, h}, {-h, h, h}, {-h, h, -h}, {-h, -h, -h});  // back (-x)
    quad(v, {-h, -h, h}, {-h, -h, -h}, {h, -h, -h}, {h, -h, h});  // bottom
    quad(v, {-h, h, -h}, {-h, h, h}, {h, -h, h}, {h, -h, -h});    // slope
    tri(v, {-h, -h, h}, {h, -h, h}, {-h, h, h});                  // sides
    tri(v, {-h, -h, -h}, {-h, h, -h}, {h, -h, -h});
    return v;
}
// A round along the given axis (1 = y upright, 2 = z sideways like a wheel), radius r, length 1.
std::vector<Vertex> unit_round(int axis, float r = 0.5f, float len = 1.0f, int seg = 20, bool side = true) {
    std::vector<Vertex> v;
    auto P = [&](float a, float t) -> Vec3 {
        float c = std::cos(a) * r, s = std::sin(a) * r;
        return axis == 1 ? Vec3{c, t, s} : Vec3{c, s, t};
    };
    const float h = len / 2;
    const float flip = axis == 1 ? -1.0f : 1.0f;  // keep the winding outward for both axes
    for (int i = 0; i < seg; ++i) {
        float a0 = 2 * kPi * float(i) / float(seg), a1 = 2 * kPi * float(i + 1) / float(seg);
        if (flip > 0) {
            if (side) quad(v, P(a0, -h), P(a1, -h), P(a1, h), P(a0, h));
            tri(v, axis == 1 ? Vec3{0, h, 0} : Vec3{0, 0, h}, P(a0, h), P(a1, h));
            tri(v, axis == 1 ? Vec3{0, -h, 0} : Vec3{0, 0, -h}, P(a1, -h), P(a0, -h));
        } else {
            if (side) quad(v, P(a0, -h), P(a0, h), P(a1, h), P(a1, -h));
            tri(v, Vec3{0, h, 0}, P(a1, h), P(a0, h));
            tri(v, Vec3{0, -h, 0}, P(a0, -h), P(a1, -h));
        }
    }
    return v;
}
// A round pipe of radius r through the points (full size), with smooth (radial) normals and closed ends.
// round_bends: Catmull-Rom points between each pair, so bends curve; otherwise the rings meet at a miter.
std::vector<Vertex> sweep_tube(std::vector<Vec3> pts, float r, int seg, bool round_bends, bool caps = true) {
    std::vector<Vertex> v;
    for (size_t i = 1; i < pts.size();)  // drop repeated points
        if (length(pts[i] - pts[i - 1]) < 1e-4f) pts.erase(pts.begin() + long(i)); else ++i;
    if (pts.size() < 2 || r <= 0) return v;
    if (round_bends && pts.size() > 2) {
        std::vector<Vec3> c;
        for (size_t i = 0; i + 1 < pts.size(); ++i) {
            const Vec3 p0 = pts[i ? i - 1 : 0], p1 = pts[i], p2 = pts[i + 1], p3 = pts[std::min(i + 2, pts.size() - 1)];
            for (int k = 0; k < 6; ++k) {
                const float t = float(k) / 6, t2 = t * t, t3 = t2 * t;
                c.push_back((p1 * 2 + (p2 - p0) * t + (p0 * 2 - p1 * 5 + p2 * 4 - p3) * t2 + (p1 * 3 - p0 - p2 * 3 + p3) * t3) * 0.5f);
            }
        }
        c.push_back(pts.back());
        pts = std::move(c);
    }
    const size_t n = pts.size();
    std::vector<Vec3> dir(n);  // the direction at each point (average of the two segments)
    for (size_t i = 0; i < n; ++i) {
        const Vec3 a = i > 0 ? normalize(pts[i] - pts[i - 1]) : Vec3{0, 0, 0};
        const Vec3 b = i + 1 < n ? normalize(pts[i + 1] - pts[i]) : Vec3{0, 0, 0};
        dir[i] = normalize(a + b);
        if (length(dir[i]) < 0.5f) dir[i] = b.x || b.y || b.z ? b : a;
    }
    // A frame carried along the pipe without twisting (parallel transport).
    Vec3 up = std::fabs(dir[0].y) < 0.9f ? Vec3{0, 1, 0} : Vec3{1, 0, 0};
    Vec3 side = normalize(cross(dir[0], up));
    up = cross(side, dir[0]);
    std::vector<std::vector<Vec3>> rings(n), norms(n);
    for (size_t i = 0; i < n; ++i) {
        if (i > 0) {
            side = side - dir[i] * dot(side, dir[i]);
            if (length(side) < 1e-4f) side = normalize(cross(dir[i], up)); else side = normalize(side);
            up = cross(side, dir[i]);
        }
        // a mitred joint stays round in the pipe's own thickness: stretch across the bend
        float stretch = 1;
        if (i > 0 && i + 1 < n) {
            const float c = dot(normalize(pts[i] - pts[i - 1]), dir[i]);
            stretch = 1.0f / std::max(0.35f, c);
        }
        for (int k = 0; k < seg; ++k) {
            const float a = 2 * kPi * float(k) / float(seg);
            const Vec3 nrm = side * std::cos(a) + up * std::sin(a);
            Vec3 off = nrm * r;
            if (stretch > 1.001f && i > 0) {  // lengthen the part of the offset that lies along the bend
                const Vec3 bend = normalize(normalize(pts[i] - pts[i - 1]) - normalize(pts[i + 1] - pts[i]));
                if (length(bend) > 0.5f) off = off + bend * (dot(off, bend) * (stretch - 1));
            }
            rings[i].push_back(pts[i] + off);
            norms[i].push_back(nrm);
        }
    }
    auto put = [&](Vec3 p, Vec3 nrm, float u, float w) { v.push_back({{p.x, p.y, p.z}, {nrm.x, nrm.y, nrm.z}, {u, w}}); };
    for (size_t i = 0; i + 1 < n; ++i)
        for (int k = 0; k < seg; ++k) {
            const int k2 = (k + 1) % seg;
            const float u0 = float(i) / float(n - 1), u1 = float(i + 1) / float(n - 1);
            const float w0 = float(k) / float(seg), w1 = float(k + 1) / float(seg);
            put(rings[i][k], norms[i][k], u0, w0); put(rings[i + 1][k2], norms[i + 1][k2], u1, w1); put(rings[i][k2], norms[i][k2], u0, w1);
            put(rings[i][k], norms[i][k], u0, w0); put(rings[i + 1][k], norms[i + 1][k], u1, w0); put(rings[i + 1][k2], norms[i + 1][k2], u1, w1);
        }
    if (caps)
        for (int end = 0; end < 2; ++end) {
            const size_t i = end ? n - 1 : 0;
            const Vec3 nrm = end ? dir[i] : dir[i] * -1.0f;
            for (int k = 0; k < seg; ++k) {
                const int k2 = (k + 1) % seg;
                put(pts[i], nrm, 0.5f, 0.5f);
                if (end) { put(rings[i][k], nrm, 0, 0); put(rings[i][k2], nrm, 1, 0); }
                else { put(rings[i][k2], nrm, 1, 0); put(rings[i][k], nrm, 0, 0); }
            }
        }
    return v;
}
// A ring around the z axis: center radius R, tube radius r (a round tire).
std::vector<Vertex> torus_z(float R, float r, int seg = 40, int sides = 12) {
    std::vector<Vertex> v;
    auto P = [&](int i, int j, Vec3& nrm) {
        const float a = 2 * kPi * float(i) / float(seg), b = 2 * kPi * float(j) / float(sides);
        nrm = {std::cos(a) * std::cos(b), std::sin(a) * std::cos(b), std::sin(b)};
        return Vec3{std::cos(a) * (R + r * std::cos(b)), std::sin(a) * (R + r * std::cos(b)), r * std::sin(b)};
    };
    for (int i = 0; i < seg; ++i)
        for (int j = 0; j < sides; ++j) {
            Vec3 na, nb, nc, nd;
            const Vec3 a = P(i, j, na), b = P(i + 1, j, nb), c = P(i + 1, j + 1, nc), d = P(i, j + 1, nd);
            const float u0 = float(i) / float(seg) * 8, u1 = float(i + 1) / float(seg) * 8;  // tread repeats round the tire
            const float w0 = float(j) / float(sides), w1 = float(j + 1) / float(sides);
            for (auto [q, nq, u, w] : {std::tuple{a, na, u0, w0}, std::tuple{b, nb, u1, w0}, std::tuple{c, nc, u1, w1},
                                      std::tuple{a, na, u0, w0}, std::tuple{c, nc, u1, w1}, std::tuple{d, nd, u0, w1}})
                v.push_back({{q.x, q.y, q.z}, {nq.x, nq.y, nq.z}, {u, w}});
        }
    return v;
}
// A wire-spoked wheel at full size: {round tire, rim + hub + spokes}. Diameter size.x (tire outside), width size.z.
std::vector<std::vector<Vertex>> spoked_wheel(Vec3 size, int spokes, int only = 0) {
    const float R = std::max(size.x, size.y) / 2, W = std::max(size.z, 1.0f);
    const float tr = std::min(W / 2, R * 0.25f);       // tire section radius
    const float rim_r = R - tr * 2;                     // where the rim sits, inside the tire
    std::vector<Vertex> tire = torus_z(R - tr, tr);
    std::vector<Vertex> metal;
    auto add = [&](const std::vector<Vertex>& x) { metal.insert(metal.end(), x.begin(), x.end()); };
    // rim: a short pipe ring hugging the inside of the tire
    std::vector<Vec3> ring;
    for (int i = 0; i <= 40; ++i) { const float a = 2 * kPi * float(i) / 40; ring.push_back({std::cos(a) * rim_r, std::sin(a) * rim_r, 0}); }
    for (float z : {-tr * 0.45f, tr * 0.45f}) {
        std::vector<Vec3> r2 = ring;
        for (auto& q : r2) q.z = z;
        add(sweep_tube(r2, std::max(0.35f, tr * 0.28f), 8, false, false));
    }
    const float hub_r = std::max(1.0f, R * 0.11f), hub_w = W * 0.9f;
    std::vector<Vec3> hub{{0, 0, -hub_w / 2}, {0, 0, hub_w / 2}};
    add(sweep_tube(hub, hub_r, 16, false));
    const int n = std::clamp(spokes, 3, 72);
    if (n <= 8) {  // a cast wheel: a few flat spokes straight out from the hub, a wider rim band
        std::vector<Vec3> band = ring;
        add(sweep_tube(band, std::max(0.5f, tr * 0.5f), 8, false, false));
        for (int i = 0; i < n; ++i) {
            const float a = 2 * kPi * float(i) / float(n);
            add(sweep_tube({{std::cos(a) * hub_r, std::sin(a) * hub_r, 0}, {std::cos(a) * rim_r, std::sin(a) * rim_r, 0}},
                           std::max(0.6f, R * 0.055f), 6, false, false));
        }
        if (only == 1) return {tire, {}};
        if (only == 2) return {{}, metal};
        return {tire, metal};
    }
    const float sd = std::max(kMinPieceSize, R * 0.028f);  // spoke radius (chunky, like the cars)
    for (int i = 0; i < n; ++i) {
        // laced: alternate sides of the hub, each spoke leaving the hub a little off-center (tangential)
        const float side = (i % 2 ? 1.0f : -1.0f) * hub_w * 0.42f;
        const float a = 2 * kPi * float(i) / float(n), lean = (i % 4 < 2 ? 1.0f : -1.0f) * 0.35f;
        const Vec3 at_hub{std::cos(a + lean) * hub_r * 1.3f, std::sin(a + lean) * hub_r * 1.3f, side};
        const Vec3 at_rim{std::cos(a) * rim_r, std::sin(a) * rim_r, side * 0.15f};
        add(sweep_tube({at_hub, at_rim}, sd, 5, false, false));
    }
    if (only == 1) return {tire, {}};
    if (only == 2) return {{}, metal};
    return {tire, metal};
}
std::vector<Vertex> unit_ball(int seg = 16, int rings = 10) {
    std::vector<Vertex> v;
    auto P = [&](int i, int j) -> Vec3 {
        float th = kPi * float(j) / float(rings), ph = 2 * kPi * float(i) / float(seg);
        return {0.5f * std::sin(th) * std::cos(ph), 0.5f * std::cos(th), 0.5f * std::sin(th) * std::sin(ph)};
    };
    for (int j = 0; j < rings; ++j)
        for (int i = 0; i < seg; ++i) {
            Vec3 a = P(i, j), b = P(i + 1, j), c = P(i + 1, j + 1), d = P(i, j + 1);
            if (j > 0) tri(v, a, b, c);
            if (j < rings - 1) tri(v, a, c, d);
        }
    // smooth normals for a ball
    for (auto& x : v) {
        Vec3 n = normalize(Vec3{x.pos[0], x.pos[1], x.pos[2]});
        x.normal[0] = n.x; x.normal[1] = n.y; x.normal[2] = n.z;
    }
    return v;
}

// A box of the given full size with edges rounded to radius r (seg steps per quarter round), centered at 0, in
// real units (not scaled afterwards, so the rounding stays round).
std::vector<Vertex> rounded_box(Vec3 size, float r, int seg = 4) {
    const Vec3 h = size * 0.5f;
    r = std::clamp(r, 0.0f, std::min({h.x, h.y, h.z}));
    auto coords = [&](float half) {
        std::vector<float> t;
        for (int k = 0; k <= seg; ++k) t.push_back(-half + r * float(k) / float(seg));
        for (int k = 0; k <= seg; ++k) t.push_back(half - r + r * float(k) / float(seg));
        return t;
    };
    const std::vector<float> cx = coords(h.x), cy = coords(h.y), cz = coords(h.z);
    auto bend = [&](Vec3 v, Vec3& n) {
        const Vec3 in{std::clamp(v.x, -(h.x - r), h.x - r), std::clamp(v.y, -(h.y - r), h.y - r), std::clamp(v.z, -(h.z - r), h.z - r)};
        Vec3 d = v - in;
        const float len = std::sqrt(dot(d, d));
        if (len < 1e-6f) return v;
        n = d * (1.0f / len);
        return in + n * r;
    };
    std::vector<Vertex> out;
    // each face: a grid over the two other axes; u, w index the grid, the face sits at +-half on its axis
    for (int axis = 0; axis < 3; ++axis)
        for (int sgn : {-1, 1}) {
            const int a1 = (axis + 1) % 3, a2 = (axis + 2) % 3;
            const std::vector<float>& c1 = a1 == 0 ? cx : a1 == 1 ? cy : cz;
            const std::vector<float>& c2 = a2 == 0 ? cx : a2 == 1 ? cy : cz;
            const float face = float(sgn) * (axis == 0 ? h.x : axis == 1 ? h.y : h.z);
            auto P = [&](size_t i, size_t j, Vec3& n) {
                float v[3];
                v[axis] = face; v[a1] = c1[i]; v[a2] = c2[j];
                float fn[3] = {0, 0, 0};
                fn[axis] = float(sgn);
                n = {fn[0], fn[1], fn[2]};
                return bend({v[0], v[1], v[2]}, n);
            };
            for (size_t i = 0; i + 1 < c1.size(); ++i)
                for (size_t j = 0; j + 1 < c2.size(); ++j) {
                    if (c1[i + 1] - c1[i] < 1e-6f || c2[j + 1] - c2[j] < 1e-6f) continue;  // r = 0: zero-width strips
                    Vec3 n[4];
                    Vec3 q[4] = {P(i, j, n[0]), P(i + 1, j, n[1]), P(i + 1, j + 1, n[2]), P(i, j + 1, n[3])};
                    int order[6] = {0, 1, 2, 0, 2, 3};
                    if (sgn < 0) { order[1] = 2; order[2] = 1; order[4] = 3; order[5] = 2; }
                    for (int k : order) out.push_back({{q[k].x, q[k].y, q[k].z}, {n[k].x, n[k].y, n[k].z}, {0, 0}});
                }
        }
    // texture coordinates: projected on the face's own plane, one texture across the piece
    for (auto& v : out) {
        const float ax = std::abs(v.normal[0]), ay = std::abs(v.normal[1]), az = std::abs(v.normal[2]);
        float u, w;
        if (ax >= ay && ax >= az) { u = v.pos[2] / size.z; w = v.pos[1] / size.y; }
        else if (ay >= az) { u = v.pos[0] / size.x; w = v.pos[2] / size.z; }
        else { u = v.pos[0] / size.x; w = v.pos[1] / size.y; }
        v.uv[0] = u + 0.5f; v.uv[1] = 0.5f - w;
    }
    return out;
}

// Smooth shading: each corner gets the average normal of the faces around its position that bend less than
// crease degrees away from its own face; sharper bends keep their own normal.
// Each corner's normal: the faces round it that meet its own face at less than crease_deg, weighted by the angle
// each face has at that corner (12.35: was a plain average, so a fan of thin triangles on one side of a corner
// out-voted one big triangle on the other and curved panels shaded lumpy wherever the triangles were uneven).
void smooth_normals(std::vector<Vertex>& v, float crease_deg = 50.0f) {
    const float cos_limit = std::cos(crease_deg * kPi / 180.0f);
    std::vector<Vec3> face(v.size() / 3);
    std::vector<float> corner(v.size(), 0.0f);
    for (size_t t = 0; t + 2 < v.size(); t += 3) {
        const Vec3 a{v[t].pos[0], v[t].pos[1], v[t].pos[2]}, b{v[t + 1].pos[0], v[t + 1].pos[1], v[t + 1].pos[2]},
            c{v[t + 2].pos[0], v[t + 2].pos[1], v[t + 2].pos[2]};
        Vec3 n = cross(b - a, c - a);
        const float len = std::sqrt(dot(n, n));
        face[t / 3] = len > 1e-9f ? n * (1.0f / len) : Vec3{0, 1, 0};
        if (len <= 1e-9f) continue;  // a degenerate triangle has no say
        const Vec3 p[3] = {a, b, c};
        for (int k = 0; k < 3; ++k) {
            const Vec3 e1 = p[(k + 1) % 3] - p[k], e2 = p[(k + 2) % 3] - p[k];
            const float l = std::sqrt(dot(e1, e1) * dot(e2, e2));
            corner[t + size_t(k)] = l > 1e-12f ? std::acos(std::clamp(dot(e1, e2) / l, -1.0f, 1.0f)) : 0.0f;
        }
    }
    std::map<std::array<int, 3>, std::vector<size_t>> at;
    auto key = [&](const Vertex& x) {
        return std::array<int, 3>{int(std::lround(x.pos[0] * 64)), int(std::lround(x.pos[1] * 64)), int(std::lround(x.pos[2] * 64))};
    };
    for (size_t i = 0; i < v.size(); ++i) at[key(v[i])].push_back(i);
    std::vector<Vec3> out(v.size());
    for (size_t i = 0; i < v.size(); ++i) {
        const Vec3 fi = face[i / 3];
        Vec3 sum{0, 0, 0};
        for (size_t j : at[key(v[i])])
            if (dot(face[j / 3], fi) >= cos_limit) sum = sum + face[j / 3] * corner[j];
        const float len = std::sqrt(dot(sum, sum));
        out[i] = len > 1e-9f ? sum * (1.0f / len) : fi;
    }
    for (size_t i = 0; i < v.size(); ++i) { v[i].normal[0] = out[i].x; v[i].normal[1] = out[i].y; v[i].normal[2] = out[i].z; }
}

void deform_local(std::vector<Vertex>& v, const MPiece& p);

// Turns and moves corners that are already at full size (rounded boxes, outlines).
std::vector<Vertex> place_sized(std::vector<Vertex> v, const MPiece& p) {
    if (deformed(p)) deform_local(v, p);
    const M3 r = piece_rot(p);
    for (auto& x : v) {
        Vec3 q = r * Vec3{x.pos[0], x.pos[1], x.pos[2]} + p.pos;
        Vec3 n = r * Vec3{x.normal[0], x.normal[1], x.normal[2]};
        x.pos[0] = q.x; x.pos[1] = q.y; x.pos[2] = q.z;
        x.normal[0] = n.x; x.normal[1] = n.y; x.normal[2] = n.z;
    }
    return v;
}

std::vector<Vertex> place(std::vector<Vertex> v, const MPiece& p) {
    const Vec3 s{std::max(p.size.x, 0.01f), std::max(p.size.y, 0.01f), std::max(p.size.z, 0.01f)};
    if (deformed(p)) {  // to full size first, then taper / bend, then turn and move as place_sized does
        for (auto& x : v) {
            x.pos[0] *= s.x; x.pos[1] *= s.y; x.pos[2] *= s.z;
            Vec3 n = normalize(Vec3{x.normal[0] / s.x, x.normal[1] / s.y, x.normal[2] / s.z});
            x.normal[0] = n.x; x.normal[1] = n.y; x.normal[2] = n.z;
        }
        return place_sized(std::move(v), p);
    }
    const M3 r = piece_rot(p);
    for (auto& x : v) {
        Vec3 q = r * Vec3{x.pos[0] * s.x, x.pos[1] * s.y, x.pos[2] * s.z} + p.pos;
        Vec3 n = normalize(r * Vec3{x.normal[0] / s.x, x.normal[1] / s.y, x.normal[2] / s.z});
        x.pos[0] = q.x; x.pos[1] = q.y; x.pos[2] = q.z;
        x.normal[0] = n.x; x.normal[1] = n.y; x.normal[2] = n.z;
    }
    return v;
}

constexpr float kTyre[3] = {0.09f, 0.09f, 0.10f}, kHub[3] = {0.78f, 0.78f, 0.80f};

std::string swap_side(std::string n) {
    for (auto [a, b] : {std::pair<std::string, std::string>{"Left", "Right"}, {"Right", "Left"}, {"left", "right"}, {"right", "left"}})
        if (auto k = n.find(a); k != std::string::npos) return n.replace(k, a.size(), b);
    return n;
}
}  // namespace

void modeler_warm_look(bool on) {
    kPage = on ? SDL_Color{222, 210, 182, 255} : SDL_Color{242, 244, 252, 255};
    kWhite = on ? SDL_Color{250, 244, 228, 255} : SDL_Color{255, 255, 255, 255};
    kBlue = on ? SDL_Color{150, 112, 48, 255} : SDL_Color{92, 104, 200, 255};
    kHeader = on ? SDL_Color{236, 214, 160, 255} : SDL_Color{214, 220, 246, 255};
    kPick = on ? SDL_Color{246, 206, 110, 255} : SDL_Color{196, 206, 246, 255};
    kPickAlso = on ? SDL_Color{250, 230, 180, 255} : SDL_Color{222, 228, 250, 255};
    kInk = on ? SDL_Color{42, 33, 24, 255} : SDL_Color{24, 24, 32, 255};
}

const char* shape_name(Shape s) {
    switch (s) {
        case Shape::box: return "Box";
        case Shape::round: return "Round";
        case Shape::wheel: return "Wheel";
        case Shape::wedge: return "Wedge";
        case Shape::ball: return "Ball";
        case Shape::outline: return "Outline";
        case Shape::shell: return "Shell";
        case Shape::mesh: return "Original";
        case Shape::tube: return "Tube";
        case Shape::spin: return "Spin";
    }
    return "?";
}

std::string feet_inches(float units) {
    const float inches = std::max(0.0f, units) / kUnitsPerMetre * 39.3701f;
    int total = int(std::lround(inches));
    return std::to_string(total / 12) + "'" + std::to_string(total % 12) + "\"";
}

namespace {
struct Box3 { Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; };
Box3 piece_bounds(const MPiece& p) {
    Box3 b;
    if (p.shape == Shape::mesh && p.detail > 0) {  // the outline never moves with detail
        MPiece q = p;
        q.detail = 0;
        return piece_bounds(q);
    }
    for (const auto& t : piece_triangles(p))
        for (const auto& v : t) {
            b.lo = {std::min(b.lo.x, v.pos[0]), std::min(b.lo.y, v.pos[1]), std::min(b.lo.z, v.pos[2])};
            b.hi = {std::max(b.hi.x, v.pos[0]), std::max(b.hi.y, v.pos[1]), std::max(b.hi.z, v.pos[2])};
        }
    return b;
}
float comp(const Vec3& v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }
}  // namespace

const char* finish_name(int f) {
    static const char* n[kFinishes] = {"Plain", "Grille", "Light", "Tread", "Glass", "Metal", "Cast", "Vinyl", "Gauge", "Rubber",
                                          "Wood", "Canvas", "Carbon", "Plate", "Rust"};
    return f >= 0 && f < kFinishes ? n[f] : "Plain";
}

namespace {
float grain(int x, int y) {  // a fixed speckle, 0..1, the same on every run
    uint32_t h = uint32_t(x & 63) * 374761393u + uint32_t(y & 63) * 668265263u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return float((h ^ (h >> 16)) & 0xffff) / 65535.0f;
}
}  // namespace

const Image& finish_image(int f) {
    static Image imgs[kFinishes];
    static bool made = false;
    if (!made) {
        made = true;
        for (int k = 1; k < kFinishes; ++k) {
            Image& im = imgs[k];
            im.width = im.height = 64;
            im.rgba.assign(64 * 64 * 4, 255);
            for (int y = 0; y < 64; ++y)
                for (int x = 0; x < 64; ++x) {
                    float v = 1;
                    const float cx = float(x) - 31.5f, cy = float(y) - 31.5f, r = std::sqrt(cx * cx + cy * cy);
                    switch (k) {
                        case 1: v = (y % 8 < 4 || x < 3 || x > 60 || y < 3 || y > 60) ? 0.85f : 0.12f; break;  // bars
                        case 2: v = r < 22 ? 1.0f - r / 80 : r < 27 ? 0.55f : 0.8f; break;                     // lens
                        case 3: v = ((x + (y / 8 % 2) * 4) % 8 < 3) ? 0.25f : 0.6f; break;                      // tread
                        case 4: v = (std::abs(float(x - y) - 10) < 5 || std::abs(float(x - y) + 18) < 2) ? 1.0f : 0.72f; break;  // glass
                        // The car-style ones look painted like the official cars' pictures: soft bands and a little grain.
                        case 5: {  // metal: chrome reflecting sky over a dark horizon, like the cars' bumpers
                            const float t = float(y) / 63;
                            v = t < 0.42f ? 0.98f - t * 0.5f : t < 0.52f ? 0.5f : 0.62f + (t - 0.52f) * 0.55f;
                            v += (grain(x, y) - 0.5f) * 0.025f;
                            break;
                        }
                        case 6: v = 0.8f + (grain(x / 2, y / 2) - 0.5f) * 0.12f + (grain(x, y) - 0.5f) * 0.05f - (r > 40 ? 0.06f : 0); break;  // cast
                        case 7: v = (y % 16 < 2 ? 0.62f : 0.86f) + (x % 6 < 1 && y % 16 == 2 ? -0.2f : 0) + (grain(x, y) - 0.5f) * 0.06f; break;  // vinyl
                        case 8: v = r < 25 ? ((r > 20 && int(std::atan2(cy, cx) * 6) % 2 == 0) ? 0.25f : 0.95f -
                                               (std::abs(cx + cy) < 1.5f && cx < 0 && r < 18 ? 0.75f : 0))
                                           : r < 29 ? 0.55f : 0.8f; break;  // gauge: dial face, ticks, needle, bezel
                        case 9: v = (x % 10 < 2 ? 0.55f : 0.85f) + (grain(x, y) - 0.5f) * 0.08f; break;  // rubber: fine grooves
                        case 10: {  // wood: planks with wavy grain lines and a dark seam
                            const float w = std::sin((float(y) + std::sin(float(x) * 0.15f + float(y / 16) * 2.0f) * 2.5f) * 0.9f);
                            v = (y % 16 == 0 ? 0.45f : 0.78f + w * 0.08f) + (grain(x / 4, y) - 0.5f) * 0.08f;
                            break;
                        }
                        case 11: v = 0.8f + ((x + y) % 4 < 2 ? 0.05f : -0.05f) * ((x % 4 < 2) ? 1 : -1) + (grain(x, y) - 0.5f) * 0.1f; break;  // canvas weave
                        case 12: {  // carbon fiber: a twill of small diagonal blocks with a soft sheen
                            const bool a = ((x / 4) + (y / 4)) % 2 == 0;
                            v = (a ? (0.35f + float(x % 4) * 0.06f) : (0.35f + float(y % 4) * 0.06f)) + float(y) / 63 * 0.12f;
                            break;
                        }
                        case 13: {  // diamond plate: raised slanted bumps on bright metal
                            const int gx = x % 16, gy = y % 16, hx = (x + 8) % 16, hy = (y + 8) % 16;
                            const bool b1 = std::abs(gx - gy) < 2 && gx > 3 && gx < 12;
                            const bool b2 = std::abs(hx - (15 - hy)) < 2 && hx > 3 && hx < 12;
                            v = (b1 || b2) ? 0.98f : 0.7f + (grain(x, y) - 0.5f) * 0.05f;
                            break;
                        }
                        case 14: {  // rust: blotchy patches and pits (pick a brown color)
                            const float n = grain(x / 8, y / 8) * 0.5f + grain(x / 3, y / 3) * 0.3f + grain(x, y) * 0.2f;
                            v = 0.45f + n * 0.5f - (grain(x * 3, y * 5) > 0.93f ? 0.25f : 0);
                            break;
                        }
                    }
                    uint8_t c = uint8_t(std::clamp(v, 0.0f, 1.0f) * 255);
                    uint8_t* px = &im.rgba[size_t(y * 64 + x) * 4];
                    px[0] = px[1] = px[2] = c;
                }
        }
    }
    return imgs[f >= 0 && f < kFinishes ? f : 0];
}

// ---------------- pictures on pieces ----------------

const char* picture_uv_name(int uv) {
    static const char* n[kPictureUVs] = {"Fit", "Front", "Side", "Top"};
    return uv >= 0 && uv < kPictureUVs ? n[uv] : "Fit";
}

std::string base64_encode(const std::string& in) {
    static const char* k = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    out.reserve((in.size() + 2) / 3 * 4);
    size_t i = 0;
    for (; i + 2 < in.size(); i += 3) {
        const uint32_t n = uint32_t(uint8_t(in[i])) << 16 | uint32_t(uint8_t(in[i + 1])) << 8 | uint8_t(in[i + 2]);
        out += k[n >> 18 & 63]; out += k[n >> 12 & 63]; out += k[n >> 6 & 63]; out += k[n & 63];
    }
    if (i + 1 == in.size()) {
        const uint32_t n = uint32_t(uint8_t(in[i])) << 16;
        out += k[n >> 18 & 63]; out += k[n >> 12 & 63]; out += "==";
    } else if (i + 2 == in.size()) {
        const uint32_t n = uint32_t(uint8_t(in[i])) << 16 | uint32_t(uint8_t(in[i + 1])) << 8;
        out += k[n >> 18 & 63]; out += k[n >> 12 & 63]; out += k[n >> 6 & 63]; out += '=';
    }
    return out;
}

std::string base64_decode(const std::string& in) {
    std::string out;
    out.reserve(in.size() / 4 * 3);
    uint32_t acc = 0;
    int bits = 0;
    for (char ch : in) {
        int v;
        if (ch >= 'A' && ch <= 'Z') v = ch - 'A';
        else if (ch >= 'a' && ch <= 'z') v = ch - 'a' + 26;
        else if (ch >= '0' && ch <= '9') v = ch - '0' + 52;
        else if (ch == '+' || ch == '-') v = 62;
        else if (ch == '/' || ch == '_') v = 63;
        else continue;  // padding, line breaks
        acc = acc << 6 | uint32_t(v);
        bits += 6;
        if (bits >= 8) { bits -= 8; out += char(acc >> bits & 0xff); }
    }
    return out;
}

bool decode_picture(const std::string& bytes, Image& out) {
    if (bytes.empty() || bytes.size() > (32u << 20)) return false;
    int w = 0, h = 0, n = 0;
    uint8_t* px = stbi_load_from_memory(reinterpret_cast<const uint8_t*>(bytes.data()), int(bytes.size()), &w, &h, &n, 4);
    if (!px) return false;
    if (w <= 0 || h <= 0 || w > 2048 || h > 2048) { stbi_image_free(px); return false; }
    out.width = w;
    out.height = h;
    out.rgba.assign(px, px + size_t(w) * size_t(h) * 4);
    stbi_image_free(px);
    return true;
}

namespace {
// A small drawing canvas for the built-in pictures: soft shapes in linear 0..1 color.
struct Canvas {
    int n;
    std::vector<float> c;  // rgb
    explicit Canvas(int size, std::array<float, 3> bg) : n(size), c(size_t(size) * size * 3) {
        for (size_t i = 0; i < c.size(); ++i) c[i] = bg[i % 3];
    }
    void blend(int x, int y, std::array<float, 3> col, float a) {
        if (x < 0 || y < 0 || x >= n || y >= n || a <= 0) return;
        a = std::min(a, 1.0f);
        float* p = &c[size_t(y * n + x) * 3];
        for (int k = 0; k < 3; ++k) p[k] = p[k] * (1 - a) + col[k] * a;
    }
    // A shape given as a signed distance (negative inside, in pixels), with a one-pixel soft edge.
    template <class F> void shape(F dist, std::array<float, 3> col, float alpha = 1) {
        for (int y = 0; y < n; ++y)
            for (int x = 0; x < n; ++x) {
                const float d = dist(float(x) + 0.5f, float(y) + 0.5f);
                if (d < 1) blend(x, y, col, alpha * std::clamp(0.5f - d, 0.0f, 1.0f));
            }
    }
    void rect(float x0, float y0, float x1, float y1, std::array<float, 3> col, float r = 0, float alpha = 1) {
        shape([=](float x, float y) {
            const float cx = (x0 + x1) / 2, cy = (y0 + y1) / 2, hx = (x1 - x0) / 2 - r, hy = (y1 - y0) / 2 - r;
            const float dx = std::max(std::abs(x - cx) - hx, 0.0f), dy = std::max(std::abs(y - cy) - hy, 0.0f);
            const float out = std::sqrt(dx * dx + dy * dy) - r;
            const float in = std::min(std::max(std::abs(x - cx) - hx, std::abs(y - cy) - hy), 0.0f);
            return out + in;
        }, col, alpha);
    }
    void ring(float cx, float cy, float r0, float r1, std::array<float, 3> col, float alpha = 1) {
        shape([=](float x, float y) {
            const float r = std::hypot(x - cx, y - cy);
            return std::max(r0 - r, r - r1);
        }, col, alpha);
    }
    // A vertical sheen: lighter at the top third, darker below (chrome).
    void sheen(float x0, float y0, float x1, float y1, float lo, float hi) {
        for (int y = int(y0); y < int(y1); ++y)
            for (int x = int(x0); x < int(x1); ++x) {
                const float t = (float(y) - y0) / std::max(1.0f, y1 - y0);
                const float v = t < 0.3f ? lo + (hi - lo) * (t / 0.3f) : hi - (hi - lo) * 1.2f * (t - 0.3f);
                blend(x, y, {v, v, v * 1.02f}, 1);
            }
    }
    Image image() const {
        Image im;
        im.width = im.height = n;
        im.rgba.resize(size_t(n) * n * 4);
        for (int i = 0; i < n * n; ++i) {
            for (int k = 0; k < 3; ++k) im.rgba[size_t(i) * 4 + k] = uint8_t(std::clamp(c[size_t(i) * 3 + k], 0.0f, 1.0f) * 255 + 0.5f);
            im.rgba[size_t(i) * 4 + 3] = 255;
        }
        return im;
    }
};

// 5x7 letters for plates and badges (digits, capitals, space and '-').
const uint8_t* glyph(char ch) {
    static const std::map<char, std::array<uint8_t, 7>> g = {
        {'0', {14, 17, 19, 21, 25, 17, 14}}, {'1', {4, 12, 4, 4, 4, 4, 14}}, {'2', {14, 17, 1, 2, 4, 8, 31}},
        {'3', {31, 2, 4, 2, 1, 17, 14}}, {'4', {2, 6, 10, 18, 31, 2, 2}}, {'5', {31, 16, 30, 1, 1, 17, 14}},
        {'6', {6, 8, 16, 30, 17, 17, 14}}, {'7', {31, 1, 2, 4, 8, 8, 8}}, {'8', {14, 17, 17, 14, 17, 17, 14}},
        {'9', {14, 17, 17, 15, 1, 2, 12}}, {'A', {14, 17, 17, 31, 17, 17, 17}}, {'B', {30, 17, 17, 30, 17, 17, 30}},
        {'C', {14, 17, 16, 16, 16, 17, 14}}, {'D', {30, 17, 17, 17, 17, 17, 30}}, {'E', {31, 16, 16, 30, 16, 16, 31}},
        {'G', {14, 17, 16, 23, 17, 17, 15}}, {'H', {17, 17, 17, 31, 17, 17, 17}}, {'K', {17, 18, 20, 24, 20, 18, 17}},
        {'R', {30, 17, 17, 30, 20, 18, 17}}, {'S', {15, 16, 16, 14, 1, 1, 30}}, {'T', {31, 4, 4, 4, 4, 4, 4}},
        {'-', {0, 0, 0, 31, 0, 0, 0}}};
    auto it = g.find(ch);
    return it == g.end() ? nullptr : it->second.data();
}
void text(Canvas& cv, const std::string& s, float x, float y, float px, std::array<float, 3> col) {
    for (char ch : s) {
        if (const uint8_t* rows = glyph(ch))
            for (int r = 0; r < 7; ++r)
                for (int k = 0; k < 5; ++k)
                    if (rows[r] >> (4 - k) & 1) cv.rect(x + k * px, y + r * px, x + (k + 1) * px, y + (r + 1) * px, col);
        x += 6 * px;
    }
}

std::vector<std::pair<std::string, Image>> make_builtin_pictures() {
    using C = std::array<float, 3>;
    const C black{0.05f, 0.05f, 0.06f}, dark{0.13f, 0.13f, 0.14f}, chrome{0.86f, 0.87f, 0.90f}, gray{0.55f, 0.56f, 0.58f};
    const int N = 128;
    std::vector<std::pair<std::string, Image>> out;
    {   // honeycomb-ish mesh behind a chrome surround
        Canvas cv(N, black);
        for (int y = 0; y < N; y += 8)
            for (int x = (y / 8 % 2) * 6; x < N; x += 12) cv.rect(float(x) + 1, float(y) + 1, float(x) + 9, float(y) + 6, dark, 1.5f);
        cv.rect(0, 0, N, 6, chrome); cv.rect(0, N - 6, N, N, gray); cv.rect(0, 0, 6, N, gray); cv.rect(N - 6, 0, N, N, gray);
        out.push_back({"Grille Mesh", cv.image()});
    }
    {   // chrome bars
        Canvas cv(N, black);
        for (int k = 0; k < 6; ++k) { const float y = 10 + k * 20.0f; cv.sheen(4, y, N - 4, y + 9, 0.45f, 0.95f); }
        cv.rect(0, 0, 5, N, gray); cv.rect(N - 5, 0, N, N, gray);
        out.push_back({"Grille Bars", cv.image()});
    }
    {   // a clear lamp: chrome bowl, bulb, lens ribs
        Canvas cv(N, {0.62f, 0.64f, 0.68f});
        cv.rect(6, 10, 122, 118, {0.80f, 0.82f, 0.86f}, 14);
        cv.ring(64, 64, 0, 44, {0.93f, 0.94f, 0.96f});
        cv.ring(64, 64, 30, 44, {0.70f, 0.72f, 0.76f}, 0.7f);
        cv.ring(64, 64, 0, 12, {1, 1, 0.97f});
        for (int k = 0; k < 9; ++k) cv.rect(12.0f + k * 12, 14, 13.0f + k * 12, 114, {0.95f, 0.96f, 1}, 0, 0.35f);
        cv.rect(14, 16, 60, 30, {1, 1, 1}, 6, 0.5f);
        out.push_back({"Headlight", cv.image()});
    }
    {   // a round sealed beam
        Canvas cv(N, dark);
        cv.ring(64, 64, 0, 58, chrome);
        cv.ring(64, 64, 0, 50, {0.88f, 0.90f, 0.93f});
        cv.ring(64, 64, 20, 50, {0.76f, 0.78f, 0.82f}, 0.6f);
        for (int k = -3; k <= 3; ++k) cv.rect(60.0f + k * 12, 18, 62.0f + k * 12, 110, {0.97f, 0.98f, 1}, 0, 0.3f);
        cv.ring(64, 64, 0, 9, {1, 1, 0.96f});
        out.push_back({"Round Headlight", cv.image()});
    }
    {   // a red lamp with a reverse block and reflector dots
        Canvas cv(N, {0.40f, 0.03f, 0.03f});
        cv.rect(4, 6, 124, 122, {0.80f, 0.10f, 0.08f}, 8);
        cv.rect(10, 12, 118, 58, {0.95f, 0.30f, 0.24f}, 6);
        cv.rect(76, 70, 118, 116, {0.94f, 0.94f, 0.92f}, 5);
        for (int y = 72; y < 114; y += 8)
            for (int x = 14; x < 70; x += 8) cv.ring(float(x) + 3, float(y) + 3, 0, 2.4f, {0.62f, 0.05f, 0.05f});
        cv.rect(8, 8, 120, 16, {1, 0.75f, 0.7f}, 4, 0.45f);
        out.push_back({"Tail Light", cv.image()});
    }
    {   // a license plate
        Canvas cv(N, {0.10f, 0.10f, 0.11f});
        cv.rect(4, 30, 124, 98, {0.94f, 0.94f, 0.89f}, 5);
        cv.rect(8, 34, 120, 44, {0.72f, 0.14f, 0.14f}, 2);
        text(cv, "GH-2002", 12, 52, 2.6f, {0.12f, 0.18f, 0.44f});
        out.push_back({"License Plate", cv.image()});
    }
    {   // a full wheel cover
        Canvas cv(N, black);
        cv.ring(64, 64, 0, 62, {0.16f, 0.16f, 0.17f});
        cv.ring(64, 64, 0, 44, chrome);
        cv.ring(64, 64, 34, 40, {0.62f, 0.63f, 0.66f});
        for (int k = 0; k < 12; ++k) {
            const float a = float(k) * kPi / 6, cx = 64 + 30 * std::cos(a), cy = 64 + 30 * std::sin(a);
            cv.ring(cx, cy, 0, 3, {0.45f, 0.46f, 0.49f});
        }
        cv.ring(64, 64, 0, 12, {0.95f, 0.95f, 0.97f});
        cv.ring(64, 64, 9, 12, gray);
        out.push_back({"Hubcap", cv.image()});
    }
    {   // a five spoke alloy
        Canvas cv(N, black);
        cv.ring(64, 64, 0, 62, {0.15f, 0.15f, 0.16f});
        cv.ring(64, 64, 0, 44, {0.74f, 0.76f, 0.80f});
        for (int k = 0; k < 5; ++k) {
            const float a = float(k) * 2 * kPi / 5 + kPi / 5;
            cv.shape([=](float x, float y) {
                const float dx = x - 64, dy = y - 64, r = std::hypot(dx, dy);
                float d = std::atan2(dy, dx) - a;
                while (d > kPi) d -= 2 * kPi;
                while (d < -kPi) d += 2 * kPi;
                return std::max({std::abs(d) * r - 11.0f, 15.0f - r, r - 38.0f});
            }, {0.10f, 0.10f, 0.11f});
        }
        cv.ring(64, 64, 41, 44, {0.95f, 0.96f, 0.98f});
        cv.ring(64, 64, 0, 9, {0.90f, 0.91f, 0.94f});
        out.push_back({"Alloy Wheel", cv.image()});
    }
    {   // a black steel wheel with slots and a chrome cap
        Canvas cv(N, black);
        cv.ring(64, 64, 0, 62, {0.15f, 0.15f, 0.16f});
        cv.ring(64, 64, 0, 42, {0.24f, 0.24f, 0.26f});
        for (int k = 0; k < 8; ++k) {
            const float a = float(k) * kPi / 4, cx = 64 + 28 * std::cos(a), cy = 64 + 28 * std::sin(a);
            cv.ring(cx, cy, 0, 5, black);
        }
        cv.ring(64, 64, 0, 14, chrome);
        out.push_back({"Steel Wheel", cv.image()});
    }
    {   // a tire's side wall: gray band with raised letters
        Canvas cv(N, {0.12f, 0.12f, 0.13f});
        cv.ring(64, 64, 0, 62, {0.17f, 0.17f, 0.18f});
        cv.ring(64, 64, 46, 56, {0.21f, 0.21f, 0.22f});
        for (int k = 0; k < 22; ++k) {
            if (k % 11 > 7) continue;
            const float a = float(k) * 2 * kPi / 22, cx = 64 + 51 * std::cos(a), cy = 64 + 51 * std::sin(a);
            cv.rect(cx - 2, cy - 2, cx + 2, cy + 2, {0.45f, 0.45f, 0.46f}, 1);
        }
        cv.ring(64, 64, 0, 44, {0.30f, 0.30f, 0.32f});
        out.push_back({"Tire Wall", cv.image()});
    }
    {   // chrome strip
        Canvas cv(N, chrome);
        cv.sheen(0, 0, N, N, 0.42f, 0.98f);
        out.push_back({"Chrome", cv.image()});
    }
    {   // a door handle with a keyhole
        Canvas cv(N, {0.50f, 0.51f, 0.54f});
        cv.sheen(0, 0, N, N, 0.50f, 0.95f);
        cv.rect(10, 70, 96, 90, {0.20f, 0.20f, 0.22f}, 8, 0.8f);
        cv.ring(110, 64, 0, 10, {0.80f, 0.80f, 0.82f});
        cv.rect(108, 58, 112, 70, black, 1);
        out.push_back({"Door Handle", cv.image()});
    }
    {   // a chrome oval badge
        Canvas cv(N, dark);
        cv.shape([](float x, float y) { return std::hypot((x - 64) / 60, (y - 64) / 36) * 36 - 36; }, chrome);
        cv.shape([](float x, float y) { return std::hypot((x - 64) / 54, (y - 64) / 30) * 30 - 30; }, {0.14f, 0.20f, 0.45f});
        text(cv, "GH", 46, 50, 3.4f, chrome);
        out.push_back({"Badge", cv.image()});
    }
    // Interior pictures (M1 standard interior, like tools/parts/interior_tex.py): dials, radios, carpet, cloth.
    auto grain = [](int x, int y, int seed) {  // 0..1, the same every run
        uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(seed) * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return float((h ^ (h >> 16)) & 0xffff) / 65535.0f;
    };
    auto dial = [&](const char* name, C face, C mark, C needle, bool bezel) {
        Canvas cv(N, black);
        if (bezel) cv.ring(64, 64, 0, 62, {0.80f, 0.81f, 0.84f});
        cv.ring(64, 64, 0, bezel ? 56.0f : 60.0f, face);
        for (int k = 0; k <= 10; ++k) {  // ticks round 270 degrees
            const float a = kPi * 0.75f + float(k) * kPi * 1.5f / 10, c = std::cos(a), sn = std::sin(a);
            const float r0 = k % 5 == 0 ? 38.0f : 44.0f;
            for (float r = r0; r < 50; r += 0.5f) cv.ring(64 + r * c, 64 + r * sn, 0, k % 5 == 0 ? 2.2f : 1.4f, mark);
        }
        const float a = kPi * 0.75f + kPi * 1.5f * 0.34f;
        for (float r = 0; r < 44; r += 0.5f) cv.ring(64 + r * std::cos(a), 64 + r * std::sin(a), 0, 1.8f, needle);
        cv.ring(64, 64, 0, 6, {0.25f, 0.25f, 0.27f});
        out.push_back({name, cv.image()});
    };
    dial("Interior Gauge", {0.07f, 0.07f, 0.08f}, {0.88f, 0.88f, 0.84f}, {0.94f, 0.43f, 0.12f}, false);
    dial("Interior White Gauge", {0.93f, 0.92f, 0.89f}, {0.08f, 0.08f, 0.09f}, {0.82f, 0.12f, 0.08f}, true);
    {   // the stock radio: chrome face, tuning window with a red pointer, two knobs, push buttons
        Canvas cv(N, chrome);
        cv.sheen(0, 0, N, N, 0.55f, 0.92f);
        cv.rect(30, 30, 98, 58, {0.12f, 0.11f, 0.08f}, 3);
        for (int k = 0; k < 9; ++k) cv.rect(36.0f + k * 7, 36, 37.0f + k * 7, 44, {0.85f, 0.80f, 0.62f});
        cv.rect(58, 32, 60, 56, {0.90f, 0.15f, 0.10f});
        cv.ring(16, 46, 0, 11, dark); cv.ring(112, 46, 0, 11, dark);
        for (int k = 0; k < 5; ++k) cv.rect(28.0f + k * 15, 74, 40.0f + k * 15, 92, {0.20f, 0.20f, 0.22f}, 2);
        out.push_back({"Interior Radio", cv.image()});
    }
    {   // the custom stereo: black head unit, glowing blue display, big volume knob, disc slot
        Canvas cv(N, {0.06f, 0.06f, 0.07f});
        cv.rect(8, 22, 84, 56, {0.10f, 0.30f, 0.70f}, 3);
        cv.rect(12, 26, 80, 52, {0.30f, 0.65f, 1.0f}, 2, 0.6f);
        text(cv, "88-5", 22, 30, 2.6f, {0.85f, 0.95f, 1.0f});
        cv.ring(106, 40, 0, 16, {0.18f, 0.18f, 0.20f}); cv.ring(106, 40, 12, 16, chrome);
        cv.rect(8, 70, 120, 74, {0.01f, 0.01f, 0.01f}, 1);
        for (int k = 0; k < 6; ++k) cv.rect(8.0f + k * 19, 86, 23.0f + k * 19, 100, {0.16f, 0.16f, 0.18f}, 2);
        out.push_back({"Interior Head Unit", cv.image()});
    }
    auto pile = [&](const char* name, C base, float amount, int tuft, int seed) {  // carpet: grainy tufts
        Canvas cv(N, base);
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                const float g = grain(x / tuft, y / tuft, seed) * 0.6f + grain(x, y, seed + 1) * 0.4f;
                const float v = 1 + (g - 0.5f) * amount;
                cv.blend(x, y, {base[0] * v, base[1] * v, base[2] * v}, 1);
            }
        out.push_back({name, cv.image()});
    };
    pile("Interior Carpet", {0.20f, 0.18f, 0.16f}, 0.5f, 1, 3);
    pile("Interior Plush Carpet", {0.50f, 0.07f, 0.08f}, 0.9f, 3, 5);
    {   // black rubber floor mat with raised ribs
        Canvas cv(N, {0.07f, 0.07f, 0.08f});
        for (int x = 6; x < N - 6; x += 8) cv.rect(float(x), 8, float(x) + 3, N - 8, {0.14f, 0.14f, 0.15f}, 1);
        cv.rect(0, 0, N, 4, {0.04f, 0.04f, 0.05f}); cv.rect(0, N - 4, N, N, {0.04f, 0.04f, 0.05f});
        out.push_back({"Interior Rubber Mat", cv.image()});
    }
    {   // black and white checkered mat
        Canvas cv(N, {0.92f, 0.92f, 0.90f});
        for (int y = 0; y < 8; ++y)
            for (int x = 0; x < 8; ++x)
                if ((x + y) % 2) cv.rect(x * 16.0f, y * 16.0f, x * 16.0f + 16, y * 16.0f + 16, {0.06f, 0.06f, 0.07f});
        out.push_back({"Interior Checker Mat", cv.image()});
    }
    {   // brushed aluminum: fine streaks along it
        Canvas cv(N, {0.72f, 0.73f, 0.75f});
        for (int y = 0; y < N; ++y) {
            const float g = grain(0, y, 21);
            cv.rect(0, float(y), N, float(y) + 1, {0.62f + g * 0.25f, 0.63f + g * 0.25f, 0.66f + g * 0.25f}, 0, 0.7f);
        }
        out.push_back({"Interior Brushed Aluminum", cv.image()});
    }
    {   // walnut woodgrain: wavy dark lines on warm brown
        Canvas cv(N, {0.42f, 0.24f, 0.12f});
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                const float w = std::sin((y + 6 * std::sin(x * 0.05f) + 3 * std::sin(x * 0.13f)) * 0.55f);
                if (w > 0.75f) cv.blend(x, y, {0.24f, 0.12f, 0.05f}, 0.7f);
            }
        out.push_back({"Interior Woodgrain", cv.image()});
    }
    {   // perforated cloth headliner with soft bows across it
        Canvas cv(N, {0.73f, 0.71f, 0.67f});
        for (int y = 2; y < N; y += 5)
            for (int x = 2 + (y / 5 % 2) * 2; x < N; x += 5) cv.ring(float(x), float(y), 0, 0.8f, {0.58f, 0.56f, 0.52f});
        for (int k = 0; k < 4; ++k) cv.rect(0, 14.0f + k * 32, N, 17.0f + k * 32, {0.62f, 0.60f, 0.56f}, 1, 0.8f);
        out.push_back({"Interior Headliner", cv.image()});
    }
    {   // black suede with a diamond stitch
        Canvas cv(N, {0.09f, 0.09f, 0.10f});
        for (int y = 0; y < N; ++y)
            for (int x = 0; x < N; ++x) {
                const float g = grain(x, y, 9);
                cv.blend(x, y, {0.11f + g * 0.04f, 0.11f + g * 0.04f, 0.12f + g * 0.04f}, 1);
                if ((x + y) % 32 == 0 || (x - y + N) % 32 == 0) cv.blend(x, y, {0.30f, 0.30f, 0.32f}, 0.8f);
            }
        out.push_back({"Interior Suede", cv.image()});
    }
    {   // the stock door card: smooth top band, chrome strip, pleated lower half
        Canvas cv(N, {0.19f, 0.18f, 0.18f});
        cv.rect(0, 46, N, 52, chrome);
        for (int x = 0; x < N; x += 8) cv.rect(float(x), 54, float(x) + 2, N, {0.13f, 0.12f, 0.12f});
        out.push_back({"Interior Door Card", cv.image()});
    }
    {   // tuck and roll: fat red rolls with a bright top and deep seams, a chrome band on top
        Canvas cv(N, {0.52f, 0.07f, 0.09f});
        for (int k = 0; k < 8; ++k) {
            const float y0 = 12.0f + k * 14.5f;
            cv.rect(0, y0 + 2, N, y0 + 6, {0.80f, 0.25f, 0.24f}, 2, 0.8f);
            cv.rect(0, y0 + 12.5f, N, y0 + 14.5f, {0.20f, 0.02f, 0.03f});
        }
        cv.rect(0, 0, N, 8, chrome);
        out.push_back({"Interior Tuck and Roll", cv.image()});
    }
    {   // cream sheepskin: soft lumpy wool
        Canvas cv(N, {0.86f, 0.82f, 0.72f});
        for (int k = 0; k < 420; ++k) {
            const float x = grain(k, 1, 11) * N, y = grain(k, 2, 11) * N, r = 2 + grain(k, 3, 11) * 4;
            const float v = 0.78f + grain(k, 4, 11) * 0.2f;
            cv.ring(x, y, 0, r, {v, v * 0.95f, v * 0.84f}, 0.7f);
        }
        out.push_back({"Interior Sheepskin", cv.image()});
    }
    {   // a woven saddle blanket: bold stripes and a stepped diamond band
        Canvas cv(N, {0.62f, 0.12f, 0.10f});
        const C cream{0.90f, 0.85f, 0.72f}, ink{0.08f, 0.07f, 0.07f}, turq{0.15f, 0.62f, 0.62f};
        for (float y : {6.0f, 110.0f}) { cv.rect(0, y, N, y + 6, cream); cv.rect(0, y + 8, N, y + 11, ink); }
        cv.rect(0, 40, N, 88, cream);
        for (int k = 0; k < 4; ++k)
            for (int st = 0; st < 4; ++st) {
                const float cx = 16.0f + k * 32, w = 14.0f - st * 4, y = 46.0f + st * 4;
                cv.rect(cx - w, y, cx + w, 82 - st * 4.0f, st % 2 ? turq : ink);
            }
        for (int y = 0; y < N; y += 2) cv.rect(0, float(y), N, float(y) + 1, ink, 0, 0.08f);
        out.push_back({"Interior Saddle Blanket", cv.image()});
    }
    return out;
}

const std::vector<std::pair<std::string, Image>>& builtin_pictures() {
    static const auto pics = make_builtin_pictures();
    return pics;
}
}  // namespace

const std::vector<std::string>& builtin_picture_names() {
    static const std::vector<std::string> names = [] {
        std::vector<std::string> n;
        for (const auto& [k, v] : builtin_pictures()) n.push_back(k);
        return n;
    }();
    return names;
}

const Image* builtin_picture(const std::string& name) {
    for (const auto& [k, v] : builtin_pictures())
        if (k == name) return &v;
    // names from before the American spelling, still in older saved models
    static const std::map<std::string, std::string> old = {{"Licence Plate", "License Plate"}, {"Tyre Wall", "Tire Wall"}};
    if (auto it = old.find(name); it != old.end()) return builtin_picture(it->second);
    return nullptr;
}

const Image* piece_picture(const ModelDoc& doc, const MPiece& p) {
    if (p.picture.empty()) return nullptr;
    const std::string pre = kBuiltInPicture;
    if (p.picture.rfind(pre, 0) == 0) return builtin_picture(p.picture.substr(pre.size()));
    for (const auto& pic : doc.pictures)
        if (pic.name == p.picture) return pic.image.width > 0 ? &pic.image : nullptr;
    return nullptr;
}

bool resolve_piece_pictures(ModelDoc& doc, const std::string& dir) {
    bool all = true;
    for (auto& pic : doc.pictures) {
        if (pic.image.width > 0 || pic.file.empty()) continue;
        std::ifstream f(u8path(dir) / u8path(pic.file), std::ios::binary);
        std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        if (!f.good() && bytes.empty()) { all = false; continue; }
        if (!decode_picture(bytes, pic.image)) all = false;
    }
    return all;
}

std::string add_picture_file(ModelDoc& doc, const std::string& path) {
    std::ifstream f(u8path(path), std::ios::binary);
    std::string bytes((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    PiecePicture pic;
    if (!decode_picture(bytes, pic.image)) return {};
    for (const auto& q : doc.pictures)  // the same file again: the one already there
        if (q.png == bytes) return q.name;
    std::string stem = u8str(u8path(path).stem());
    if (stem.empty()) stem = "Picture";
    stem = stem.substr(0, 32);
    std::string name = stem;
    for (int k = 2;; ++k) {
        bool taken = false;
        for (const auto& q : doc.pictures) taken = taken || q.name == name;
        if (!taken) break;
        name = stem + " " + std::to_string(k);
    }
    pic.name = name;
    pic.png = std::move(bytes);
    doc.pictures.push_back(std::move(pic));
    return name;
}

void picture_uvs(const MPiece& p, std::vector<Vertex>& v) {
    if (v.size() < 3) return;
    // In car space, over the piece's own box there: a lamp or a plate built any way round (an outline drawn from
    // above and stood up, a disc turned to face forward) shows its picture upright.
    std::vector<Vec3> l(v.size());
    Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    for (size_t i = 0; i < v.size(); ++i) {
        l[i] = {v[i].pos[0], v[i].pos[1], v[i].pos[2]};
        lo = {std::min(lo.x, l[i].x), std::min(lo.y, l[i].y), std::min(lo.z, l[i].z)};
        hi = {std::max(hi.x, l[i].x), std::max(hi.y, l[i].y), std::max(hi.z, l[i].z)};
    }
    const Vec3 ext{std::max(hi.x - lo.x, 1e-4f), std::max(hi.y - lo.y, 1e-4f), std::max(hi.z - lo.z, 1e-4f)};
    const int mode = std::clamp(p.uv, 0, kPictureUVs - 1);
    for (size_t t = 0; t + 2 < v.size(); t += 3) {
        const Vec3 n = cross(l[t + 1] - l[t], l[t + 2] - l[t]);
        int axis;  // the axis the picture is seen along: 0 front (x), 1 top (y), 2 side (z)
        if (mode == int(PictureUV::fit)) {
            const float ax = std::abs(n.x), ay = std::abs(n.y), az = std::abs(n.z);
            axis = ax >= ay && ax >= az ? 0 : az >= ay ? 2 : 1;
        } else {
            axis = mode == int(PictureUV::front) ? 0 : mode == int(PictureUV::side) ? 2 : 1;
        }
        for (size_t k = t; k < t + 3; ++k) {
            const Vec3 q = l[k];
            const float nx = (q.x - lo.x) / ext.x, ny = (q.y - lo.y) / ext.y, nz = (q.z - lo.z) / ext.z;
            float u, w;
            if (axis == 0) { u = n.x > 0 ? 1 - nz : nz; w = 1 - ny; }       // seen from +x the right hand is -z
            else if (axis == 2) { u = n.z < 0 ? 1 - nx : nx; w = 1 - ny; }  // seen from +z the right hand is +x
            else { u = n.y < 0 ? 1 - nz : nz; w = 1 - nx; }                 // from above, front (+x) at the top
            v[k].uv[0] = u;
            v[k].uv[1] = w;
        }
    }
}

// Bike ready parts, placed for the starter bike: axles at x 50 (front) / -46 (rear), steering head at x 30, about
// 1.1 m up; the engine sits between the wheels. Tubes are given in bike space and centered on their own box.
namespace {
constexpr float kBXF = 50, kBXR = -46, kBRF = 21.5f, kBRR = 22;

MPiece bike_piece(const char* name, Shape s, int region, Vec3 pos, Vec3 size, std::array<float, 3> col, Vec3 rot = {0, 0, 0},
                  const char* part = "", bool smooth = true) {
    MPiece p;
    p.name = name; p.shape = s; p.region = region; p.pos = pos; p.size = size; p.rot = rot; p.part = part; p.smooth = smooth;
    std::copy(col.begin(), col.end(), p.color);
    return p;
}

MPiece bike_tube(const char* name, std::vector<std::array<float, 3>> pts, float thick, std::array<float, 3> col, int region = 3,
                 const char* part = "") {
    MPiece p;
    p.name = name; p.shape = Shape::tube; p.region = region; p.thick = thick; p.part = part; p.smooth = true;
    std::copy(col.begin(), col.end(), p.color);
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (const auto& q : pts)
        for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], q[size_t(k)]); hi[k] = std::max(hi[k], q[size_t(k)]); }
    const float c[3] = {(lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2, (lo[2] + hi[2]) / 2};
    for (auto& q : pts)
        for (int k = 0; k < 3; ++k) q[size_t(k)] -= c[k];
    p.path = std::move(pts);
    p.pos = {c[0], c[1], c[2]};
    fit_tube_size(p);
    return p;
}

// An arc of a fender over a wheel (outline in the piece's x/y plane).
MPiece bike_fender(const char* name, float x, float y, float r, float w, float a0, float a1) {
    MPiece p;
    p.name = name; p.shape = Shape::outline; p.region = 2; p.paint = true; p.smooth = true;
    const int n = 14;
    const float ro = r + 3.5f, ri = r + 1.6f;
    std::vector<std::array<float, 2>> pts;
    for (int i = 0; i <= n; ++i) {
        const float a = (a0 + (a1 - a0) * float(i) / n) * kPi / 180;
        pts.push_back({ro * std::cos(a), ro * std::sin(a)});
    }
    for (int i = n; i >= 0; --i) {
        const float a = (a0 + (a1 - a0) * float(i) / n) * kPi / 180;
        pts.push_back({ri * std::cos(a), ri * std::sin(a)});
    }
    std::reverse(pts.begin(), pts.end());  // counter-clockwise
    float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
    for (const auto& q : pts)
        for (int k = 0; k < 2; ++k) { lo[k] = std::min(lo[k], q[size_t(k)]); hi[k] = std::max(hi[k], q[size_t(k)]); }
    const float cx = (lo[0] + hi[0]) / 2, cy = (lo[1] + hi[1]) / 2;
    for (auto& q : pts) { q[0] -= cx; q[1] -= cy; }
    p.points = pts;
    fit_outline_size(p);
    p.size.z = w;
    p.pos = {x + cx, y + cy, 0};
    return p;
}

// Cooling fins up a cylinder leaning `ang` degrees (forward is negative), one part with the cylinder.
void bike_cylinder(std::vector<MPiece>& v, const std::string& nm, float bx, float by, float ang, float bore, int fins,
                   std::array<float, 3> fin, std::array<float, 3> head, std::array<float, 3> cover) {
    const float a = ang * kPi / 180, ux = -std::sin(a), uy = std::cos(a);
    v.push_back(bike_piece((nm).c_str(), Shape::round, 1, {bx + ux * 10, by + uy * 10, 0}, {bore * 0.75f, 18, bore * 0.75f}, fin,
                           {0, 0, ang}));
    for (int k = 0; k < fins; ++k) {
        const float t = 3 + float(k) * 2.6f, s = bore - float(k) * 0.15f;
        v.push_back(bike_piece((nm + " Fin " + std::to_string(k + 1)).c_str(), Shape::round, 1, {bx + ux * t, by + uy * t, 0},
                               {s, 1, s}, fin, {0, 0, ang}, nm.c_str()));
    }
    const float h = 3 + float(fins) * 2.6f + 2;
    v.push_back(bike_piece((nm + " Head").c_str(), Shape::box, 1, {bx + ux * h, by + uy * h, 0}, {bore + 0.5f, 6, bore + 0.5f}, head,
                           {0, 0, ang}, "", false));
    v.back().edge = 2;
    v.push_back(bike_piece((nm + " Rocker Cover").c_str(), Shape::ball, 1, {bx + ux * (h + 4), by + uy * (h + 4), 0},
                           {bore - 0.5f, 5, bore - 2.5f}, cover, {0, 0, ang}));
}
}  // namespace

namespace {
// The same style pass as tools/carmodels/bikestyle.py (the shipped bikes), so made bikes sit with the Enhanced cars:
// light gray chrome, soft blacks, chunkier tubes, fewer thicker spokes and fins, car-style detail textures.
void bike_style(std::vector<MPiece>& v) {
    auto gray = [](const float* c) { return std::max({c[0], c[1], c[2]}) - std::min({c[0], c[1], c[2]}) <= 0.05f; };
    std::map<std::string, int> fins;
    std::vector<MPiece> keep;
    for (MPiece p : v) {
        float* c = p.color;
        const float lo = std::min({c[0], c[1], c[2]}), hi = std::max({c[0], c[1], c[2]});
        const bool white = lo >= 0.94f;
        if (!p.paint && p.finish != 2 && p.finish != 4) {
            if (gray(c) && lo >= 0.8f && !white) { c[0] = 0.66f; c[1] = 0.66f; c[2] = 0.69f; }
            else if (gray(c) && hi < 0.12f && p.tire != 1) { c[0] = 0.17f; c[1] = 0.17f; c[2] = 0.18f; }
            else if (gray(c) && lo >= 0.6f && lo < 0.8f) for (int k = 0; k < 3; ++k) c[k] *= 0.9f;
        }
        if (p.finish == 0 && !p.paint) {
            const std::string& n = p.name;
            const float l2 = std::min({c[0], c[1], c[2]}), h2 = std::max({c[0], c[1], c[2]});
            if (p.tire == 1 || (p.shape == Shape::wheel && p.spokes > 0 && h2 < 0.3f)) p.finish = 9;
            else if (n.find("Speedometer") != std::string::npos || n.find("Gauge") != std::string::npos) {
                p.finish = 8;
                c[0] = 0.92f; c[1] = 0.92f; c[2] = 0.9f;
            } else if (n.find("Seat") != std::string::npos && h2 < 0.6f && p.shape != Shape::tube) p.finish = 7;
            else if (gray(c) && l2 >= 0.6f) p.finish = 5;
            else if (p.region == 1 && gray(c) && l2 >= 0.25f && l2 < 0.6f) p.finish = 6;
        }
        if (p.shape == Shape::tube) { p.thick = std::max(p.thick * 1.25f, 2.2f); fit_tube_size(p); }
        if (p.shape == Shape::wheel && p.spokes > 8) p.spokes = std::max(12, (p.spokes / 2) / 4 * 4);
        if (auto k = p.name.find(" Fin "); k != std::string::npos) {
            const int i = fins[p.name.substr(0, k)]++;
            if (i % 2) continue;
            p.size.y *= 2;
        }
        keep.push_back(std::move(p));
    }
    v = std::move(keep);
}
}  // namespace

const std::vector<ReadyPart>& bike_ready_parts() {
    static const std::vector<ReadyPart> parts = [] {
        std::vector<ReadyPart> v;
        const float g = kGroundY;
        const std::array<float, 3> dark{0.30f, 0.30f, 0.32f}, chrome{0.85f, 0.85f, 0.88f}, black{0.09f, 0.09f, 0.10f},
            gray{0.55f, 0.55f, 0.57f}, red{0.75f, 0.12f, 0.10f}, white{0.95f, 0.95f, 0.95f}, amber{0.95f, 0.50f, 0.10f},
            tire{0.22f, 0.22f, 0.24f};
        const float yf = g + kBRF, yr = g + kBRR;
        const float hx = 29, hy = g + 74;  // top of the fork
        {  // frame: a double cradle with a backbone, seat rails, rear stays and a kickstand
            std::vector<MPiece> f;
            f.push_back(bike_tube("Backbone", {{30, g + 68, 0}, {8, g + 64, 0}, {-16, g + 60, 0}}, 4, black, 3, "Frame"));
            f.push_back(bike_piece("Steering Head", Shape::round, 3, {30, g + 66, 0}, {6, 12, 6}, black, {0, 0, -30}, "Frame"));
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 5}, {"Right", -5}}) {
                const std::string s = side;
                f.push_back(bike_tube((s + " Down Tube").c_str(), {{29, g + 64, z * 0.4f}, {20, g + 30, z}, {14, g + 10, z},
                                                                   {-14, g + 10, z}, {-16, g + 30, z}, {-16, g + 60, z * 0.6f}},
                                      3.2f, black, 3, "Frame"));
                f.push_back(bike_tube((s + " Seat Rail").c_str(), {{-16, g + 60, z * 0.8f}, {-40, g + 60, z * 1.2f}, {-62, g + 56, z * 1.2f}},
                                      2.6f, black, 3, "Frame"));
                f.push_back(bike_tube((s + " Rear Stay").c_str(), {{-24, g + 34, z * 1.2f}, {-46, yr + 3, z * 1.4f}, {-62, g + 56, z * 1.2f}},
                                      2.6f, black, 3, "Frame"));
            }
            f.push_back(bike_tube("Kickstand", {{-4, g + 14, 8}, {-1, g + 1, 19}}, 1.6f, black, 3));
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 8}, {"Right", -8}})
                f.push_back(bike_tube((std::string(side) + " Footpeg").c_str(), {{6, g + 16, z}, {6, g + 16, z * 2.2f}}, 2.2f, black, 3));
            v.push_back({"Frame (cradle, rails, kickstand, footpegs)", f, true});
        }
        {  // wire wheels: a round tire on a thin rim with laced spokes
            MPiece fw = bike_piece("Front Wheel", Shape::wheel, 3, {kBXF, yf, 0}, {2 * kBRF, 2 * kBRF, 6}, tire, {0, 0, 0}, "", false);
            fw.spokes = 36;
            MPiece rw = bike_piece("Rear Wheel", Shape::wheel, 3, {kBXR, yr, 0}, {2 * kBRR, 2 * kBRR, 8.5f}, tire, {0, 0, 0}, "", false);
            rw.spokes = 40;
            v.push_back({"Wire Wheels (pair)", {fw, rw}, true});
        }
        {  // cast wheels for sport bikes: solid wheel, six chrome spokes each side
            std::vector<MPiece> w;
            for (const auto& [nm, x, y, r, wd] : {std::tuple<const char*, float, float, float, float>{"Front Wheel", kBXF, yf, kBRF, 7},
                                                   {"Rear Wheel", kBXR, yr, kBRR, 10}}) {
                w.push_back(bike_piece(nm, Shape::wheel, 3, {x, y, 0}, {2 * r, 2 * r, wd}, tire, {0, 0, 0}, "", false));
                for (int side = -1; side <= 1; side += 2)
                    for (int i = 0; i < 6; ++i) {
                        const float a = float(i) * 60, ar = a * kPi / 180, rr = r * 0.62f;
                        w.push_back(bike_piece((std::string(nm) + " Spoke " + std::to_string(i + 1) + (side > 0 ? " L" : " R")).c_str(),
                                               Shape::box, 3, {x + rr / 2 * std::sin(ar), y + rr / 2 * std::cos(ar), float(side) * (wd / 2 + 0.3f)},
                                               {2.2f, rr, 0.6f}, chrome, {0, 0, -a}, nm, false));
                    }
            }
            v.push_back({"Cast Wheels (pair)", w, true});
        }
        {  // telescopic fork raked 30 degrees, triple clamps and axle
            std::vector<MPiece> f;
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 6}, {"Right", -6}}) {
                const std::string leg = std::string(side) + " Fork Leg";
                f.push_back(bike_tube(leg.c_str(), {{kBXF, yf, z}, {kBXF + (hx - kBXF) * 0.45f, yf + (hy - yf) * 0.45f, z}}, 4.6f, gray, 3));
                f.push_back(bike_tube((std::string(side) + " Fork Tube").c_str(),
                                      {{kBXF + (hx - kBXF) * 0.4f, yf + (hy - yf) * 0.4f, z}, {hx, hy, z}}, 3.4f, chrome, 3, leg.c_str()));
            }
            for (const auto& [nm, t] : {std::pair<const char*, float>{"Lower Triple Clamp", 0.8f}, {"Upper Triple Clamp", 0.97f}}) {
                MPiece c = bike_piece(nm, Shape::box, 3, {kBXF + (hx - kBXF) * t, yf + (hy - yf) * t, 0}, {7, 2.5f, 16}, chrome, {0, 0, -30},
                                      "Triple Clamps", false);
                c.edge = 1;
                f.push_back(c);
            }
            f.push_back(bike_piece("Front Axle", Shape::round, 3, {kBXF, yf, 0}, {2, 16, 2}, chrome, {90, 0, 0}, "Front Wheel"));
            v.push_back({"Front Fork", f, true});
        }
        {
            std::vector<MPiece> h;
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 1.0f}, {"Right", -1.0f}}) {
                h.push_back(bike_tube((std::string(side) + " Handlebar").c_str(),
                                      {{hx - 1, hy + 2, 0}, {hx - 2, hy + 7, z * 6}, {hx - 10, hy + 9, z * 14}, {hx - 14, hy + 8, z * 17}},
                                      2.2f, chrome, 3, "Handlebars"));
                h.push_back(bike_piece((std::string(side) + " Grip").c_str(), Shape::round, 3, {hx - 15.5f, hy + 8, z * 19.5f}, {2.8f, 6, 2.8f},
                                       black, {90, 0, 0}, "Handlebars"));
                h.push_back(bike_piece((std::string(side) + " Mirror").c_str(), Shape::round, 2, {hx - 9, hy + 18, z * 13}, {5, 1.2f, 4},
                                       chrome, {0, 0, 80}));
                h.push_back(bike_tube((std::string(side) + " Mirror Stem").c_str(), {{hx - 9, hy + 9.5f, z * 13}, {hx - 9, hy + 16.5f, z * 13}},
                                      0.7f, chrome, 2, (std::string(side) + " Mirror").c_str()));
            }
            h.push_back(bike_piece("Speedometer", Shape::round, 2, {hx - 2, hy + 5, 0}, {6, 3, 6}, chrome, {0, 0, -30}));
            v.push_back({"Handlebars, Grips, Mirrors", h, true});
        }
        {  // painted teardrop tank
            MPiece t = bike_piece("Fuel Tank", Shape::shell, 2, {6, g + 70, 0}, {40, 16, 22}, {0.7f, 0.7f, 0.7f});
            t.paint = true;
            t.sections = {{-20, -6, 4, 6, 5, 0.9f}, {-10, -8, 7, 10, 8, 0.85f}, {6, -8, 8, 11, 9, 0.85f}, {18, -6, 6, 9, 7, 0.9f}, {22, -3, 3, 5, 4, 0.9f}};
            fit_shell_size(t);
            v.push_back({"Teardrop Tank", {t, bike_piece("Gas Cap", Shape::round, 2, {8, g + 78.5f, 0}, {5, 1.2f, 5}, chrome)}, true});
        }
        {  // sport tank: longer, flatter, wider at the knees
            MPiece t = bike_piece("Fuel Tank", Shape::shell, 2, {4, g + 70, 0}, {46, 16, 26}, {0.7f, 0.7f, 0.7f});
            t.paint = true;
            t.sections = {{-23, -7, 3, 8, 6, 0.7f}, {-8, -8, 7, 12, 9, 0.7f}, {10, -8, 8, 13, 10, 0.7f}, {23, -4, 6, 9, 6, 0.8f}};
            fit_shell_size(t);
            v.push_back({"Sport Tank", {t, bike_piece("Gas Cap", Shape::round, 2, {2, g + 78.5f, 0}, {6, 1.2f, 6}, chrome)}, true});
        }
        {
            MPiece s = bike_piece("Seat", Shape::shell, 2, {-30, g + 63, 0}, {36, 9, 22}, black);
            s.sections = {{-16, -2, 6, 9, 9, 0.9f}, {-4, -3, 3, 11, 10, 0.9f}, {8, -3, 3, 8, 7, 0.9f}, {18, -3, 4, 4, 3, 0.9f}};
            fit_shell_size(s);
            v.push_back({"Dual Seat", {s}, true});
            MPiece solo = bike_piece("Seat", Shape::shell, 2, {-24, g + 64, 0}, {24, 8, 20}, black);
            solo.sections = {{-12, -2, 6, 10, 10, 0.9f}, {0, -3, 3, 10, 9, 0.9f}, {12, -3, 2, 5, 4, 0.9f}};
            fit_shell_size(solo);
            v.push_back({"Solo Seat", {solo, bike_tube("Seat Spring Left", {{-34, g + 58, 6}, {-34, g + 62, 6}}, 2, chrome, 2, "Seat"),
                                       bike_tube("Seat Spring Right", {{-34, g + 58, -6}, {-34, g + 62, -6}}, 2, chrome, 2, "Seat")},
                         true});
        }
        {
            MPiece lens = bike_piece("Headlight Lens", Shape::round, 2, {hx + 12.6f, hy - 3, 0}, {10, 1.2f, 10}, white, {0, 0, -90}, "Headlight");
            lens.finish = 2;
            std::vector<MPiece> l{bike_piece("Headlight Bucket", Shape::ball, 2, {hx + 7, hy - 3, 0}, {13, 12, 12}, chrome, {0, 0, 0}, "Headlight"), lens};
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 1.0f}, {"Right", -1.0f}}) {
                MPiece s = bike_piece((std::string(side) + " Front Turn Signal").c_str(), Shape::ball, 2, {hx + 3, hy - 6, z * 8}, {4, 3, 3}, amber);
                s.finish = 2;
                l.push_back(s);
            }
            v.push_back({"Headlight and Signals", l, true});
            MPiece tl = bike_piece("Tail Light", Shape::box, 2, {-60, g + 56, 0}, {3, 3, 7}, red, {0, 0, 30}, "", false);
            tl.finish = 2;
            tl.edge = 1;
            v.push_back({"Tail Light", {tl}, true});
        }
        v.push_back({"Fenders", {bike_fender("Front Fender", kBXF, yf, kBRF, 10, 25, 150), bike_fender("Rear Fender", kBXR, yr, kBRR, 13, 10, 175)}, true});
        {  // engines sit with the crank at about (2, g + 26)
            const float ex = 2, ey = g + 26;
            std::vector<MPiece> e;
            e.push_back(bike_piece("Crankcase", Shape::ball, 1, {ex, ey, 0}, {32, 20, 15}, gray));
            e.back().special = 1;
            e.push_back(bike_piece("Primary Cover", Shape::round, 1, {ex - 12, ey - 1, 9}, {28, 2.5f, 12}, chrome, {90, 0, 0}));
            for (const auto& [nm, ang] : {std::pair<const char*, float>{"Front Cylinder", -22.5f}, {"Rear Cylinder", 22.5f}}) {
                const float a = ang * kPi / 180;
                bike_cylinder(e, nm, ex - std::sin(a) * 8, ey + std::cos(a) * 8, ang, 13.5f, 7, gray, gray, chrome);
            }
            MPiece carb = bike_piece("Carburetor", Shape::box, 1, {ex, ey + 22, -6}, {6, 6, 6}, gray, {0, 0, 0}, "", false);
            carb.edge = 1;
            e.push_back(carb);
            e.push_back(bike_piece("Air Cleaner", Shape::round, 1, {ex, ey + 22, -11}, {14, 3, 14}, chrome, {90, 0, 0}));
            e.push_back(bike_piece("Starter Motor", Shape::round, 1, {ex - 13, ey + 6, -6}, {6, 12, 6}, dark, {0, 0, 90}));
            e.back().special = 2;
            MPiece gb = bike_piece("Gearbox", Shape::box, 1, {ex - 16, ey + 1, 0}, {12, 13, 12}, gray, {0, 0, 0}, "", false);
            gb.edge = 2;
            e.push_back(gb);
            v.push_back({"V-Twin Engine", e, true});

            std::vector<MPiece> f;  // across-the-frame four, leaning forward
            MPiece cc = bike_piece("Crankcase", Shape::box, 1, {ex, ey, 0}, {26, 16, 30}, gray, {0, 0, 0}, "", false);
            cc.edge = 4; cc.special = 1;
            f.push_back(cc);
            MPiece blk = bike_piece("Cylinder Block", Shape::box, 1, {ex + 3, ey + 16, 0}, {16, 16, 28}, gray, {0, 0, -20}, "", false);
            blk.edge = 2;
            f.push_back(blk);
            for (int k = 0; k < 5; ++k) {
                MPiece fin = bike_piece(("Block Fin " + std::to_string(k + 1)).c_str(), Shape::box, 1,
                                        {ex + 3 + 0.34f * (float(k) * 3 - 6), ey + 10 + float(k) * 3, 0}, {19, 0.8f, 30}, gray, {0, 0, -20},
                                        "Cylinder Block", false);
                f.push_back(fin);
            }
            MPiece hd = bike_piece("Cylinder Head", Shape::box, 1, {ex + 6.5f, ey + 26, 0}, {16, 6, 29}, gray, {0, 0, -20}, "", false);
            hd.edge = 2;
            f.push_back(hd);
            MPiece cam = bike_piece("Cam Cover", Shape::box, 1, {ex + 8, ey + 30, 0}, {13, 3, 26}, chrome, {0, 0, -20}, "", false);
            cam.edge = 1.2f;
            f.push_back(cam);
            for (int k = 0; k < 4; ++k) {
                const float z = -10.5f + float(k) * 7;
                f.push_back(bike_tube(("Header " + std::to_string(k + 1)).c_str(),
                                      {{ex + 13, ey + 20, z}, {ex + 19, ey + 8, z * 0.9f}, {ex + 12, g + 8, z * 0.4f}, {ex - 14, g + 9, -8}},
                                      2.6f, chrome, 1, "Exhaust Headers"));
            }
            f.push_back(bike_piece("Starter Motor", Shape::round, 1, {ex - 8, ey + 10, 10}, {6, 12, 6}, dark, {90, 0, 0}));
            f.back().special = 2;
            v.push_back({"Inline-Four Engine", f, true});

            std::vector<MPiece> s;  // a big single (thumper or two-stroke)
            s.push_back(bike_piece("Crankcase", Shape::ball, 1, {ex, ey, 0}, {26, 18, 13}, gray));
            s.back().special = 1;
            bike_cylinder(s, "Cylinder", ex + 3, ey + 7, -12, 14, 8, gray, gray, gray);
            MPiece sc = bike_piece("Carburetor", Shape::box, 1, {ex - 10, ey + 18, 0}, {7, 6, 6}, gray, {0, 0, 0}, "", false);
            sc.edge = 1;
            s.push_back(sc);
            s.push_back(bike_piece("Kick Starter", Shape::box, 1, {ex - 10, ey - 2, -9}, {16, 2, 2}, chrome, {0, 0, -30}, "", false));
            s.back().special = 2;
            v.push_back({"Single Engine (finned)", s, true});
        }
        {
            std::vector<MPiece> x;
            x.push_back(bike_tube("Exhaust Pipe", {{10, g + 44, -7}, {14, g + 30, -11}, {4, g + 14, -12}, {-40, g + 15, -12}}, 3.4f, chrome, 1));
            x.push_back(bike_piece("Muffler", Shape::round, 1, {-44, g + 16, -13}, {5.5f, 26, 5.5f}, chrome, {0, 0, 92}));
            v.push_back({"Exhaust and Muffler", x, true});
            std::vector<MPiece> ec;  // two-stroke expansion chamber
            ec.push_back(bike_tube("Expansion Chamber", {{12, g + 36, 0}, {18, g + 22, -2}, {6, g + 12, -8}, {-18, g + 14, -11}}, 5, black, 1));
            ec.push_back(bike_piece("Chamber Belly", Shape::ball, 1, {-4, g + 13, -10}, {24, 9, 9}, black, {0, 0, -3}, "Expansion Chamber"));
            ec.push_back(bike_piece("Muffler", Shape::round, 1, {-36, g + 20, -11}, {5, 24, 5}, gray, {0, 0, 80}));
            v.push_back({"Expansion Chamber", ec, true});
        }
        {
            std::vector<MPiece> c;
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 7}, {"Right", -7}})
                c.push_back(bike_tube((std::string(side) + " Swingarm").c_str(), {{-12, g + 25, z * 0.9f}, {kBXR, yr, z * 1.3f}}, 3.2f, black, 3,
                                      "Swingarm"));
            v.push_back({"Swingarm", c, true});
            std::vector<MPiece> sh;
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 7}, {"Right", -7}}) {
                const std::string nm = std::string(side) + " Rear Shock";
                sh.push_back(bike_tube(nm.c_str(), {{kBXR + 6, yr + 3, z * 1.6f}, {-24, g + 56, z * 1.3f}}, 3.2f, chrome, 3));
                sh.push_back(bike_tube((nm + " Spring").c_str(), {{kBXR + 8, yr + 6, z * 1.6f}, {-25, g + 52, z * 1.35f}}, 4.4f, black, 3,
                                       nm.c_str()));
            }
            v.push_back({"Coil Shocks (pair)", sh, true});
            std::vector<MPiece> ch{bike_piece("Rear Sprocket", Shape::wheel, 3, {kBXR, yr, -6}, {17, 17, 0.8f}, gray, {0, 0, 0}, "", false),
                                   bike_piece("Front Sprocket", Shape::wheel, 3, {-13, g + 24, -6}, {7, 7, 1}, gray, {0, 0, 0}, "Chain", false),
                                   bike_tube("Chain Top", {{-13, g + 27.5f, -6}, {kBXR, yr + 8.5f, -6}}, 1.1f, dark, 3, "Chain"),
                                   bike_tube("Chain Bottom", {{-13, g + 20.5f, -6}, {kBXR, yr - 8.5f, -6}}, 1.1f, dark, 3, "Chain")};
            v.push_back({"Chain and Sprockets", ch, true});
            MPiece disc = bike_piece("Front Brake Disc", Shape::wheel, 3, {kBXF, yf, 5}, {24, 24, 0.8f}, chrome, {0, 0, 0}, "", false);
            MPiece cal = bike_piece("Front Brake Caliper", Shape::box, 3, {kBXF - 7, yf + 9, 6}, {7, 9, 3}, dark, {0, 0, 0}, "", false);
            cal.edge = 1;
            v.push_back({"Disc Brake", {disc, cal}, true});
            v.push_back({"Drum Brake", {bike_piece("Rear Brake Drum", Shape::round, 3, {kBXR, yr, -5}, {14, 4, 14}, gray, {90, 0, 0}),
                                        bike_tube("Brake Arm", {{kBXR, yr + 5, -7}, {kBXR + 18, yr + 2, -7}}, 1.2f, dark, 3, "Rear Brake Drum")},
                         true});
            MPiece batt = bike_piece("Battery", Shape::box, 1, {-20, g + 46, 1}, {7, 9, 8}, black, {0, 0, 0}, "", false);
            batt.edge = 1;
            MPiece cover = bike_piece("Left Side Cover", Shape::ball, 2, {-18, g + 44, 9}, {16, 13, 3}, {0.7f, 0.7f, 0.7f});
            cover.paint = true;
            v.push_back({"Battery and Side Cover", {batt, cover, bike_piece("Oil Tank", Shape::round, 1, {-18, g + 44, -8}, {11, 16, 11}, chrome)}, true});
        }
        {  // sport fairing: a painted shell nose with a screen
            MPiece fr = bike_piece("Fairing", Shape::shell, 2, {hx + 8, hy - 8, 0}, {30, 34, 28}, {0.7f, 0.7f, 0.7f});
            fr.paint = true;
            fr.sections = {{-15, -17, 12, 14, 12, 0.6f}, {0, -16, 15, 14, 11, 0.6f}, {12, -10, 8, 9, 6, 0.7f}, {15, -4, 2, 4, 3, 0.8f}};
            fit_shell_size(fr);
            MPiece scr = bike_piece("Windshield", Shape::box, 2, {hx + 6, hy + 12, 0}, {2, 14, 20}, {0.55f, 0.75f, 0.85f}, {0, 0, 35}, "", false);
            scr.finish = 4;
            scr.edge = 0.8f;
            v.push_back({"Sport Fairing", {fr, scr}, true});
        }
        {  // sidecar on the right: a painted tub on a tube chassis, its own wheel outboard (needs "Stands on its own")
            const float sz = -50, wz = -72, wx = -10, wr = 17, wy = g + wr;
            std::vector<MPiece> s;
            MPiece tub = bike_piece("Sidecar Tub", Shape::box, 2, {-4, g + 36, sz}, {62, 22, 28}, {0.7f, 0.7f, 0.7f}, {0, 0, 0}, "", false);
            tub.paint = true;
            tub.edge = 9;
            s.push_back(tub);
            MPiece nose = bike_piece("Sidecar Nose", Shape::ball, 2, {26, g + 36, sz}, {22, 20, 26}, {0.7f, 0.7f, 0.7f}, {0, 0, 0}, "Sidecar Tub");
            nose.paint = true;
            s.push_back(nose);
            MPiece cush = bike_piece("Sidecar Seat", Shape::box, 2, {-14, g + 47.5f, sz}, {22, 3, 22}, black, {0, 0, 0}, "", false);
            cush.edge = 1.2f;
            s.push_back(cush);
            MPiece scr = bike_piece("Sidecar Screen", Shape::box, 2, {12, g + 53, sz}, {2, 10, 22}, {0.55f, 0.75f, 0.85f}, {0, 0, 30}, "", false);
            scr.finish = 4;
            scr.edge = 0.6f;
            s.push_back(scr);
            MPiece sw = bike_piece("Sidecar Wheel", Shape::wheel, 3, {wx, wy, wz}, {2 * wr, 2 * wr, 7}, tire, {0, 0, 0}, "", false);
            sw.spokes = 36;
            s.push_back(sw);
            MPiece sf = bike_fender("Sidecar Fender", wx, wy, wr, 9, 15, 165);
            sf.pos.z = wz;
            s.push_back(sf);
            s.push_back(bike_tube("Sidecar Front Strut", {{20, g + 12, -5}, {22, g + 20, sz + 8}}, 2.6f, black, 3, "Sidecar Chassis"));
            s.push_back(bike_tube("Sidecar Rear Strut", {{-30, g + 14, -5}, {-30, g + 20, sz + 8}}, 2.6f, black, 3, "Sidecar Chassis"));
            s.push_back(bike_tube("Sidecar Top Strut", {{-40, g + 56, -5}, {-28, g + 26, sz + 8}}, 2.2f, black, 3, "Sidecar Chassis"));
            s.push_back(bike_tube("Sidecar Rail", {{30, g + 20, sz + 8}, {-36, g + 20, sz + 8}}, 2.8f, black, 3, "Sidecar Chassis"));
            s.push_back(bike_tube("Sidecar Axle", {{wx, wy, sz + 8}, {wx, wy, wz - 4}}, 2.2f, chrome, 3, "Sidecar Wheel"));
            v.push_back({"Sidecar (tub, chassis, wheel)", s, true});
        }
        {  // trike rear: an axle with two wheels and a painted body between them, in place of the rear wheel (needs "Stands on its own")
            const float rx = kBXR, rr = 20, ry = g + rr, wz = 30;
            std::vector<MPiece> t;
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 1.0f}, {"Right", -1.0f}}) {
                const std::string sd = side;
                MPiece w = bike_piece((sd + " Rear Wheel").c_str(), Shape::wheel, 3, {rx, ry, z * wz}, {2 * rr, 2 * rr, 12}, tire, {0, 0, 0}, "", false);
                w.spokes = 6;
                t.push_back(w);
                MPiece f = bike_fender((sd + " Rear Fender").c_str(), rx, ry, rr, 15, 10, 170);
                f.pos.z = z * wz;
                t.push_back(f);
                MPiece tl = bike_piece((sd + " Tail Light").c_str(), Shape::box, 2, {rx - 26, g + 44, z * 16}, {3, 4, 8}, red, {0, 0, 0}, "", false);
                tl.finish = 2;
                tl.edge = 1;
                t.push_back(tl);
                t.push_back(bike_tube((sd + " Subframe").c_str(), {{-16, g + 25, z * 5}, {rx + 8, ry + 2, z * 16}}, 3, black, 3, "Rear Subframe"));
            }
            t.push_back(bike_piece("Rear Axle", Shape::round, 3, {rx, ry, 0}, {4, 2 * wz, 4}, dark, {90, 0, 0}));
            t.push_back(bike_piece("Differential", Shape::ball, 3, {rx, ry, 0}, {12, 12, 12}, gray, {0, 0, 0}, "Rear Axle"));
            MPiece body = bike_piece("Trike Body", Shape::box, 2, {rx - 4, g + 40, 0}, {46, 22, 44}, {0.7f, 0.7f, 0.7f}, {0, 0, 0}, "", false);
            body.paint = true;
            body.edge = 8;
            t.push_back(body);
            MPiece lid = bike_piece("Trunk Lid", Shape::box, 2, {rx - 6, g + 51.5f, 0}, {34, 2, 34}, {0.7f, 0.7f, 0.7f}, {0, 0, 0}, "", false);
            lid.paint = true;
            lid.edge = 1;
            t.push_back(lid);
            v.push_back({"Trike Rear (axle, wheels, body)", t, true});
        }
        {  // scooter: step-through body on small wheels, its engine swinging with the rear wheel
            const float fx = 40, rx = -34, r = 12, y = g + r;
            std::vector<MPiece> b;
            const std::array<float, 3> body{0.7f, 0.7f, 0.7f};
            auto painted = [&](MPiece p, float edge) { p.paint = true; p.edge = edge; return p; };
            b.push_back(painted(bike_piece("Legshield", Shape::box, 2, {28, g + 40, 0}, {4, 46, 36}, body, {0, 0, -15}, "", false), 3));
            b.push_back(painted(bike_piece("Floorboard", Shape::box, 2, {6, g + 16, 0}, {40, 3, 30}, body, {0, 0, 0}, "", false), 1));
            b.push_back(bike_piece("Floor Mat", Shape::box, 2, {6, g + 17.8f, 0}, {34, 0.8f, 24}, black, {0, 0, 0}, "Floorboard", false));
            b.push_back(painted(bike_piece("Rear Body", Shape::box, 2, {-30, g + 34, 0}, {44, 24, 34}, body, {0, 0, 0}, "", false), 10));
            MPiece seat = bike_piece("Seat", Shape::box, 2, {-26, g + 49, 0}, {36, 6, 26}, black, {0, 0, 0}, "", false);
            seat.edge = 3;
            b.push_back(seat);
            MPiece ff = bike_fender("Front Fender", fx, y, r, 9, 20, 160);
            ff.paint = true;
            b.push_back(ff);
            MPiece tl = bike_piece("Tail Light", Shape::box, 2, {-53, g + 38, 0}, {3, 4, 10}, red, {0, 0, 0}, "", false);
            tl.finish = 2;
            tl.edge = 1;
            b.push_back(tl);
            b.push_back(bike_tube("Kickstand", {{-6, g + 8, 8}, {-3, g + 1, 16}}, 1.4f, black, 3));
            v.push_back({"Scooter Body (legshield, floor, panels)", b, true});
            std::vector<MPiece> w;
            for (const auto& [nm, x, wd] : {std::tuple<const char*, float, float>{"Front Wheel", fx, 8}, {"Rear Wheel", rx, 9}}) {
                MPiece p = bike_piece(nm, Shape::wheel, 3, {x, y, 0}, {2 * r, 2 * r, wd}, tire, {0, 0, 0}, "", false);
                p.spokes = 5;
                w.push_back(p);
            }
            v.push_back({"Small Wheels (pair)", w, true});
            std::vector<MPiece> e;
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 5}, {"Right", -5}})
                e.push_back(bike_tube((std::string(side) + " Fork Leg").c_str(), {{fx, y, z}, {31, g + 50, z * 0.6f}}, 3, gray, 3, "Front Fork"));
            e.push_back(bike_tube("Steering Column", {{31, g + 50, 0}, {27, g + 66, 0}}, 3.2f, gray, 3, "Front Fork"));
            MPiece cowl = bike_piece("Handlebar Cowl", Shape::box, 2, {26, g + 70, 0}, {12, 8, 30}, body, {0, 0, 0}, "", false);
            cowl.paint = true;
            cowl.edge = 3;
            e.push_back(cowl);
            for (const auto& [side, z] : {std::pair<const char*, float>{"Left", 1.0f}, {"Right", -1.0f}})
                e.push_back(bike_piece((std::string(side) + " Grip").c_str(), Shape::round, 3, {25, g + 70, z * 19}, {2.8f, 7, 2.8f}, black, {90, 0, 0},
                                       "Handlebar Cowl"));
            MPiece lens = bike_piece("Headlight", Shape::round, 2, {32.2f, g + 70, 0}, {7, 1.2f, 7}, white, {0, 0, -90}, "", false);
            lens.finish = 2;
            e.push_back(lens);
            MPiece cs = bike_piece("Engine Case", Shape::box, 1, {-24, g + 14, -8}, {30, 12, 10}, gray, {0, 0, 0}, "", false);
            cs.edge = 3;
            cs.special = 1;
            e.push_back(cs);
            MPiece cvt = bike_piece("CVT Cover", Shape::box, 1, {-24, g + 14, -13.8f}, {28, 10, 1.6f}, chrome, {0, 0, 0}, "", false);
            cvt.edge = 1;
            e.push_back(cvt);
            e.push_back(bike_piece("Muffler", Shape::round, 1, {-38, g + 12, 11}, {5, 18, 5}, chrome, {0, 0, 90}));
            e.push_back(bike_tube("Rear Shock", {{-44, g + 14, -9}, {-38, g + 36, -9}}, 2.8f, chrome, 3));
            e.push_back(bike_piece("Starter Motor", Shape::round, 1, {-14, g + 20, -6}, {4, 8, 4}, dark, {0, 0, 90}));
            e.back().special = 2;
            v.push_back({"Scooter Engine and Fork", e, true});
        }
        for (auto& rp : v) bike_style(rp.pieces);
        return v;
    }();
    return parts;
}

const std::vector<std::string>& bike_starter_names() {
    static const std::vector<std::string> names{"Cruiser", "Standard", "Sport", "Dirt", "Scooter", "Sidecar Rig", "Trike"};
    return names;
}

ModelDoc starter_bike(int type) {
    ModelDoc d;
    d.name = "My Bike";
    d.kind = "bike";
    type = std::clamp(type, 0, int(bike_starter_names().size()) - 1);
    const std::vector<const char*> cruiser{"Frame (cradle, rails, kickstand, footpegs)", "Wire Wheels (pair)", "Front Fork",
                                           "Handlebars, Grips, Mirrors", "Teardrop Tank", "Dual Seat", "Headlight and Signals", "Tail Light",
                                           "Fenders", "V-Twin Engine", "Exhaust and Muffler", "Swingarm", "Coil Shocks (pair)",
                                           "Chain and Sprockets", "Battery and Side Cover"};
    std::vector<const char*> want;
    std::set<std::string> drop;  // pieces left out of the parts above
    d.engine = "vtwin";
    switch (type) {
    case 1:
        want = {"Frame (cradle, rails, kickstand, footpegs)", "Wire Wheels (pair)", "Front Fork", "Handlebars, Grips, Mirrors", "Teardrop Tank",
                "Dual Seat", "Headlight and Signals", "Tail Light", "Fenders", "Inline-Four Engine", "Exhaust and Muffler", "Swingarm",
                "Coil Shocks (pair)", "Chain and Sprockets", "Disc Brake", "Battery and Side Cover"};
        d.engine = "inline4";
        break;
    case 2:
        want = {"Frame (cradle, rails, kickstand, footpegs)", "Cast Wheels (pair)", "Front Fork", "Handlebars, Grips, Mirrors", "Sport Tank",
                "Solo Seat", "Tail Light", "Fenders", "Inline-Four Engine", "Exhaust and Muffler", "Swingarm", "Coil Shocks (pair)",
                "Chain and Sprockets", "Disc Brake", "Sport Fairing"};
        d.engine = "inline4";
        break;
    case 3:
        want = {"Frame (cradle, rails, kickstand, footpegs)", "Wire Wheels (pair)", "Front Fork", "Handlebars, Grips, Mirrors", "Sport Tank",
                "Solo Seat", "Tail Light", "Fenders", "Single Engine (finned)", "Expansion Chamber", "Swingarm", "Coil Shocks (pair)",
                "Chain and Sprockets", "Drum Brake"};
        drop = {"Left Mirror", "Right Mirror", "Left Mirror Stem", "Right Mirror Stem"};
        d.engine = "twostroke";
        break;
    case 4:
        want = {"Scooter Body (legshield, floor, panels)", "Small Wheels (pair)", "Scooter Engine and Fork"};
        d.engine = "scooter";
        break;
    case 5:
        want = cruiser;
        want.push_back("Sidecar (tub, chassis, wheel)");
        d.upright = true;
        break;
    case 6:  // the cruiser's front half on a trike rear
        want = {"Frame (cradle, rails, kickstand, footpegs)", "Wire Wheels (pair)", "Front Fork", "Handlebars, Grips, Mirrors", "Teardrop Tank",
                "Dual Seat", "Headlight and Signals", "Fenders", "V-Twin Engine", "Exhaust and Muffler", "Battery and Side Cover",
                "Trike Rear (axle, wheels, body)"};
        drop = {"Kickstand", "Rear Wheel", "Rear Fender"};
        d.upright = true;
        break;
    default: want = cruiser;
    }
    for (const char* w : want)
        for (const auto& rp : bike_ready_parts())
            if (rp.name == w)
                for (const auto& p : rp.pieces)
                    if (!drop.count(p.name)) d.pieces.push_back(p);
    return d;
}

const std::vector<ReadyPart>& ready_parts() {
    static const std::vector<ReadyPart> parts = [] {
        std::vector<ReadyPart> v;
        const float g = kGroundY;
        auto P = [](const char* name, Shape s, int region, Vec3 pos, Vec3 size, std::array<float, 3> col, int finish = 0,
                    int special = 0, Vec3 rot = {0, 0, 0}) {
            MPiece p;
            p.name = name; p.shape = s; p.region = region; p.pos = pos; p.size = size; p.rot = rot;
            std::copy(col.begin(), col.end(), p.color);
            p.finish = finish; p.special = special;
            return p;
        };
        const std::array<float, 3> dark{0.30f, 0.30f, 0.32f}, chrome{0.85f, 0.85f, 0.88f}, black{0.09f, 0.09f, 0.10f},
            red{0.75f, 0.12f, 0.10f}, white{0.95f, 0.95f, 0.95f}, tan{0.55f, 0.38f, 0.22f}, glass{0.55f, 0.75f, 0.85f};
        v.push_back({"Engine (block, heads, filter, fan, starter)", {
            P("Block", Shape::box, 1, {100, g + 50, 0}, {70, 40, 46}, dark, 0, 1),
            P("Left Head", Shape::box, 1, {100, g + 76, -18}, {66, 12, 18}, red),
            P("Right Head", Shape::box, 1, {100, g + 76, 18}, {66, 12, 18}, red),
            P("Air Filter", Shape::round, 1, {100, g + 90, 0}, {40, 10, 40}, chrome),
            P("Fan", Shape::wheel, 1, {142, g + 52, 0}, {36, 36, 4}, dark, 0, 3, {0, 90, 0}),
            P("Starter", Shape::round, 1, {78, g + 36, 30}, {12, 26, 12}, dark, 0, 2, {0, 0, 90})}});
        v.push_back({"Radiator", {P("Radiator", Shape::box, 1, {150, g + 52, 0}, {6, 40, 70}, dark, 1)}});
        v.push_back({"Battery", {P("Battery", Shape::box, 1, {120, g + 62, 46}, {20, 16, 16}, black)}});
        v.push_back({"Exhaust", {P("Exhaust Pipe", Shape::round, 3, {-30, g + 18, 38}, {6, 200, 6}, chrome, 0, 0, {0, 0, 90}),
                                 P("Muffler", Shape::round, 3, {-50, g + 18, 38}, {14, 60, 14}, dark, 0, 0, {0, 0, 90})}});
        v.push_back({"Seats", {P("Left Seat", Shape::box, 2, {-20, g + 46, -26}, {36, 10, 34}, tan),
                               P("Left Seat Back", Shape::box, 2, {-38, g + 64, -26}, {8, 34, 34}, tan, 0, 0, {0, 0, 10}),
                               P("Right Seat", Shape::box, 2, {-20, g + 46, 26}, {36, 10, 34}, tan),
                               P("Right Seat Back", Shape::box, 2, {-38, g + 64, 26}, {8, 34, 34}, tan, 0, 0, {0, 0, 10})}});
        v.push_back({"Steering Wheel", {P("Steering Wheel", Shape::wheel, 2, {14, g + 74, -26}, {26, 26, 3}, black, 0, 0, {0, 90, -30})}});
        v.push_back({"Bumpers", {P("Front Bumper", Shape::box, 2, {155, g + 34, 0}, {8, 10, 136}, chrome),
                                 P("Rear Bumper", Shape::box, 2, {-155, g + 34, 0}, {8, 10, 136}, chrome)}});
        v.push_back({"Headlights", {P("Left Headlight", Shape::round, 2, {150, g + 54, -48}, {16, 4, 16}, white, 2, 0, {0, 0, 90}),
                                    P("Right Headlight", Shape::round, 2, {150, g + 54, 48}, {16, 4, 16}, white, 2, 0, {0, 0, 90})}});
        v.push_back({"Tail Lights", {P("Left Tail Light", Shape::box, 2, {-151, g + 54, -50}, {3, 8, 18}, red, 2),
                                     P("Right Tail Light", Shape::box, 2, {-151, g + 54, 50}, {3, 8, 18}, red, 2)}});
        v.push_back({"Grille", {P("Grille", Shape::box, 2, {151, g + 50, 0}, {3, 16, 60}, chrome, 1)}});
        v.push_back({"Windshield", {P("Windshield", Shape::box, 2, {48, g + 82, 0}, {3, 30, 112}, glass, 4, 0, {0, 0, 40})}});
        v.push_back({"Spoiler", {P("Spoiler", Shape::wedge, 2, {-140, g + 76, 0}, {30, 10, 130}, black)}});
        // Detail kit: small finishing touches, placed for the starter model's size.
        auto R = [&](MPiece p, float edge, const char* part = "", bool smooth = false) { p.edge = edge; p.part = part; p.smooth = smooth; return p; };
        const std::array<float, 3> blue{0.15f, 0.25f, 0.70f}, amber{0.95f, 0.50f, 0.10f};
        v.push_back({"Door Handles", {R(P("Left Door Handle", Shape::box, 2, {10, g + 56, 65.5f}, {10, 2.5f, 2}, chrome), 1),
                                      R(P("Right Door Handle", Shape::box, 2, {10, g + 56, -65.5f}, {10, 2.5f, 2}, chrome), 1)}});
        v.push_back({"Side Mirrors", {R(P("Left Mirror", Shape::box, 2, {50, g + 74, 71}, {8, 7, 12}, black), 2.5f),
                                      R(P("Left Mirror Glass", Shape::box, 2, {45.5f, g + 74, 71}, {1, 5, 9}, glass, 4), 0, "Left Mirror"),
                                      R(P("Right Mirror", Shape::box, 2, {50, g + 74, -71}, {8, 7, 12}, black), 2.5f),
                                      R(P("Right Mirror Glass", Shape::box, 2, {45.5f, g + 74, -71}, {1, 5, 9}, glass, 4), 0, "Right Mirror")}});
        v.push_back({"Wipers", {R(P("Left Wiper", Shape::box, 2, {56, g + 66, 22}, {2, 1.5f, 40}, black, 0, 0, {0, 12, 0}), 0, "Wipers"),
                                R(P("Right Wiper", Shape::box, 2, {56, g + 66, -22}, {2, 1.5f, 40}, black, 0, 0, {0, 12, 0}), 0, "Wipers")}});
        v.push_back({"Exhaust Tips", {R(P("Exhaust Tip", Shape::round, 3, {-155, g + 20, -42}, {5, 14, 5}, chrome, 0, 0, {0, 0, 90}), 0, "Exhaust Tips", true),
                                      R(P("Exhaust Tip 2", Shape::round, 3, {-155, g + 20, -51}, {5, 14, 5}, chrome, 0, 0, {0, 0, 90}), 0, "Exhaust Tips", true)}});
        v.push_back({"Badge", {R(P("Badge", Shape::round, 2, {151, g + 52, 0}, {6, 1, 14}, chrome, 0, 0, {0, 0, 90}), 0, "", true)}});
        v.push_back({"Fog Lights", {R(P("Left Fog Light", Shape::round, 2, {152, g + 32, 45}, {8, 2, 8}, white, 2, 0, {0, 0, 90}), 0, "", true),
                                    R(P("Right Fog Light", Shape::round, 2, {152, g + 32, -45}, {8, 2, 8}, white, 2, 0, {0, 0, 90}), 0, "", true)}});
        {
            MPiece scoop = R(P("Hood Scoop", Shape::box, 2, {100, g + 68, 0}, {40, 8, 30}, chrome), 3);
            scoop.paint = true;
            v.push_back({"Hood Scoop", {scoop, R(P("Hood Scoop Grille", Shape::box, 2, {120.5f, g + 68, 0}, {1, 5, 24}, black, 1), 0, "Hood Scoop")}});
        }
        v.push_back({"Roof Rack", {R(P("Left Roof Rail", Shape::box, 2, {-20, g + 100, 50}, {110, 3, 3}, black), 1, "Roof Rack"),
                                   R(P("Right Roof Rail", Shape::box, 2, {-20, g + 100, -50}, {110, 3, 3}, black), 1, "Roof Rack"),
                                   R(P("Front Cross Bar", Shape::box, 2, {20, g + 102.5f, 0}, {3, 2, 104}, black), 0.5f, "Roof Rack"),
                                   R(P("Rear Cross Bar", Shape::box, 2, {-60, g + 102.5f, 0}, {3, 2, 104}, black), 0.5f, "Roof Rack")}});
        v.push_back({"Mud Flaps", {P("Left Mud Flap", Shape::box, 2, {-128, g + 14, 58}, {1, 18, 16}, black),
                                   P("Right Mud Flap", Shape::box, 2, {-128, g + 14, -58}, {1, 18, 16}, black)}});
        v.push_back({"Antenna", {P("Antenna", Shape::round, 2, {-130, g + 84, 55}, {1.2f, 40, 1.2f}, black, 0, 0, {0, 0, 8})}});
        v.push_back({"Light Bar", {R(P("Light Bar", Shape::box, 2, {-10, g + 101, 0}, {16, 5, 100}, black), 1.5f),
                                   R(P("Light Bar Red", Shape::box, 2, {-10, g + 104.5f, 26}, {14, 4, 44}, red, 2), 1, "Light Bar"),
                                   R(P("Light Bar Blue", Shape::box, 2, {-10, g + 104.5f, -26}, {14, 4, 44}, blue, 2), 1, "Light Bar"),
                                   R(P("Light Bar Amber", Shape::box, 2, {-10, g + 104.5f, 0}, {14, 4, 6}, amber, 2), 1, "Light Bar")}});
        {
            std::vector<MPiece> w{P("Left Front Wheel", Shape::wheel, 3, {100, g + 24, 62}, {48, 48, 20}, {0.7f, 0.7f, 0.7f})};
            for (int k = 0; k < 5; ++k) {  // five spokes on the outer face, turning with the wheel
                const float a = float(k) * 72.0f, ar = a * kPi / 180;
                w.push_back(R(P(("Left Front Spoke " + std::to_string(k + 1)).c_str(), Shape::box, 3,
                                {100 + 8 * std::sin(ar), g + 24 + 8 * std::cos(ar), 72.6f}, {3.5f, 15, 1.5f}, chrome, 0, 0, {0, 0, -a}),
                              0.6f, "Left Front Wheel"));
            }
            v.push_back({"Spoked Wheel", w});
        }
        {  // Pontoon fenders (retro: hot rods, SSR, PT Cruiser): a rounded teardrop over each wheel, painted
            std::vector<MPiece> f;
            for (int i = 0; i < 4; ++i) {
                const bool fr = i < 2;
                const float side = i % 2 == 0 ? 1.0f : -1.0f;
                const char* nm[4] = {"Left Front Fender", "Right Front Fender", "Left Rear Fender", "Right Rear Fender"};
                MPiece p = P(nm[i], Shape::shell, 2, {fr ? 102.0f : -98.0f, g + 40, 64 * side}, {90, 26, 28}, {0.7f, 0.7f, 0.7f});
                p.paint = true;
                p.smooth = true;
                // front fenders sweep forward and down; rear ones trail back (the teardrop's tail)
                if (fr) p.sections = {{-34, -6, 6, 12, 10, 0.9f}, {-22, -8, 15, 13, 12, 0.85f}, {0, -8, 18, 13, 12, 0.85f},
                                      {22, -7, 13, 12, 11, 0.85f}, {40, -4, 4, 9, 7, 0.9f}, {46, -2, 0, 5, 4, 0.9f}};
                else p.sections = {{-48, -2, 0, 5, 4, 0.9f}, {-40, -4, 5, 9, 8, 0.9f}, {-22, -7, 14, 12, 11, 0.85f},
                                   {0, -8, 18, 13, 12, 0.85f}, {22, -8, 15, 13, 12, 0.85f}, {34, -6, 6, 12, 10, 0.9f}};
                fit_shell_size(p);
                f.push_back(p);
            }
            v.push_back({"Pontoon Fenders", f});
        }
        {  // Wrap-round bumpers: a chrome bar that curves round the corners and back along the sides
            auto wrap = [&](const char* name, float x, float dir) {
                std::vector<std::array<float, 3>> pts;
                for (float z : {-70.0f, -66.0f, -58.0f, -44.0f, 0.0f, 44.0f, 58.0f, 66.0f, 70.0f}) {
                    const float az = std::fabs(z);
                    const float back = az >= 66 ? (az >= 70 ? 22.0f : 12.0f) : az >= 58 ? 5.0f : az >= 44 ? 1.5f : 0.0f;
                    pts.push_back({x - dir * back, g + 32, z});
                }
                MPiece p = bike_tube(name, pts, 9, chrome, 2);
                p.region = 2;
                return p;
            };
            v.push_back({"Wrap-round Bumpers", {wrap("Front Bumper", 156, 1), wrap("Rear Bumper", -156, -1)}});
        }
        {   // D3: pre-war parts kit (Model T era): wood and wire spoke wheels, running boards, separate fenders, crank,
            // brass lamps, radiator shell and bulb horn, placed for the starter model's size
            const std::array<float, 3> brass{0.80f, 0.62f, 0.26f}, wood{0.55f, 0.36f, 0.18f}, cream{0.90f, 0.86f, 0.74f};
            const char* wn[4] = {"Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"};
            auto spoked = [&](bool wire) {
                std::vector<MPiece> w;
                for (int i = 0; i < 4; ++i) {
                    const float x = i < 2 ? 100.0f : -100.0f, side = i % 2 == 0 ? 1.0f : -1.0f, y = g + 24;
                    MPiece tire = P(wn[i], Shape::wheel, 3, {x, y, 62 * side}, {48, 48, 14}, wire ? cream : black);
                    w.push_back(tire);
                    const int n = wire ? 16 : 12;
                    for (int k = 0; k < n; ++k) {
                        const float a = float(k) * 360.0f / float(n), ar = a * kPi / 180;
                        const float face = 62 * side + side * (wire ? 7.4f : 7.8f);  // just outside the tire's face (width 14)
                        MPiece sp = wire ? R(P((std::string(wn[i]) + " Spoke " + std::to_string(k + 1)).c_str(), Shape::round, 3,
                                                 {x + 8.5f * std::sin(ar), y + 8.5f * std::cos(ar), face}, {0.7f, 15, 0.7f}, chrome, 5, 0,
                                                 {0, 0, -a + (k % 2 ? 8.0f : -8.0f)}), 0, wn[i])
                                         : R(P((std::string(wn[i]) + " Spoke " + std::to_string(k + 1)).c_str(), Shape::box, 3,
                                                 {x + 8 * std::sin(ar), y + 8 * std::cos(ar), face}, {2.6f, 14, 2.2f}, wood, 10, 0, {0, 0, -a}), 0.4f, wn[i]);
                        w.push_back(sp);
                    }
                    w.push_back(R(P((std::string(wn[i]) + " Hub").c_str(), Shape::round, 3, {x, y, 62 * side + side * 8.6f}, {6, 3, 6},
                                    wire ? chrome : brass, 5, 0, {90, 0, 0}), 0, wn[i], true));
                }
                return w;
            };
            v.push_back({"Wood Spoke Wheels", spoked(false)});
            v.push_back({"Wire Wheels", spoked(true)});
            v.push_back({"Running Boards", {R(P("Left Running Board", Shape::box, 2, {0, g + 16, 66}, {130, 2, 14}, black, 9), 0.5f),
                                            R(P("Right Running Board", Shape::box, 2, {0, g + 16, -66}, {130, 2, 14}, black, 9), 0.5f)}});
            {   // separate fenders: a thin arch over each wheel; the fronts sweep back and down to the running boards
                std::vector<MPiece> f;
                const char* fnm[4] = {"Left Front Fender", "Right Front Fender", "Left Rear Fender", "Right Rear Fender"};
                for (int i = 0; i < 4; ++i) {
                    const bool fr = i < 2;
                    const float side = i % 2 == 0 ? 1.0f : -1.0f;
                    MPiece p = P(fnm[i], Shape::shell, 2, {fr ? 92.0f : -100.0f, g + 40, 64 * side}, {80, 22, 18}, black);
                    p.paint = true;
                    p.smooth = true;
                    if (fr) p.sections = {{-40, -24, -22, 8, 8, 0.6f}, {-26, -16, -12, 8, 8, 0.6f}, {-10, -2, 4, 8, 8, 0.7f},
                                          {6, 2, 8, 8, 8, 0.7f}, {22, -2, 4, 8, 8, 0.7f}, {34, -10, -6, 7, 7, 0.7f}};
                    else p.sections = {{-34, -10, -6, 7, 7, 0.7f}, {-22, -2, 4, 8, 8, 0.7f}, {-6, 2, 8, 8, 8, 0.7f},
                                       {10, -2, 4, 8, 8, 0.7f}, {26, -16, -12, 8, 8, 0.6f}, {36, -24, -22, 8, 8, 0.6f}};
                    fit_shell_size(p);
                    f.push_back(p);
                }
                v.push_back({"Separate Fenders", f});
            }
            {
                MPiece crank = bike_tube("Crank Handle", {{140, g + 30, 0}, {152, g + 30, 0}, {152, g + 22, 0}, {152, g + 22, 6}}, 1.6f, dark, 1);
                v.push_back({"Crank Handle", {crank, R(P("Crank Grip", Shape::round, 1, {152, g + 22, 9}, {3, 7, 3}, wood, 10, 0, {90, 0, 0}), 0, "Crank Handle", true)}});
            }
            v.push_back({"Brass Lamps", {R(P("Left Headlight", Shape::round, 2, {150, g + 62, 46}, {16, 12, 16}, brass, 5, 0, {0, 0, 90}), 0, "", true),
                                         R(P("Left Headlight Lens", Shape::round, 2, {156.5f, g + 62, 46}, {13, 1, 13}, white, 2, 0, {0, 0, 90}), 0, "Left Headlight", true),
                                         R(P("Right Headlight", Shape::round, 2, {150, g + 62, -46}, {16, 12, 16}, brass, 5, 0, {0, 0, 90}), 0, "", true),
                                         R(P("Right Headlight Lens", Shape::round, 2, {156.5f, g + 62, -46}, {13, 1, 13}, white, 2, 0, {0, 0, 90}), 0, "Right Headlight", true),
                                         R(P("Left Cowl Lamp", Shape::round, 2, {40, g + 70, 60}, {7, 9, 7}, brass, 5), 0, "Cowl Lamps", true),
                                         R(P("Right Cowl Lamp", Shape::round, 2, {40, g + 70, -60}, {7, 9, 7}, brass, 5), 0, "Cowl Lamps", true)}});
            v.push_back({"Brass Radiator Shell", {R(P("Radiator Shell", Shape::box, 1, {148, g + 62, 0}, {6, 46, 42}, brass, 5), 1.5f),
                                                  R(P("Radiator Core", Shape::box, 1, {151, g + 60, 0}, {1, 38, 34}, dark, 1), 0, "Radiator Shell"),
                                                  R(P("Radiator Cap", Shape::round, 1, {148, g + 88, 0}, {6, 4, 6}, brass, 5), 0, "Radiator Shell", true)}});
            v.push_back({"Bulb Horn", {R(P("Horn Trumpet", Shape::round, 2, {70, g + 70, 58}, {4, 34, 4}, brass, 5, 0, {0, 0, 80}), 0, "Bulb Horn", true),
                                       R(P("Horn Bulb", Shape::ball, 2, {52, g + 72, 58}, {9, 9, 9}, black, 9), 0, "Bulb Horn", true)}});
            v.push_back({"Side-Mount Spare", {R(P("Side-Mount Spare", Shape::wheel, 3, {70, g + 40, 70}, {44, 44, 12}, black, 0, 0, {0, 0, 0}), 0),
                                              R(P("Spare Strap", Shape::box, 3, {70, g + 62, 70}, {3, 2, 13}, dark), 0, "Side-Mount Spare")}});
        }
        for (const auto& bp : bike_ready_parts()) v.push_back(bp);
        {   // G1: ready parts for the other vehicle types, placed by shares of the model's size (ReadyPart::fit)
            const std::array<float, 3> steel{0.55f, 0.56f, 0.58f}, amber2{0.95f, 0.55f, 0.10f}, tint{0.12f, 0.14f, 0.16f},
                canvas{0.80f, 0.74f, 0.60f}, propane{0.92f, 0.92f, 0.90f};
            auto F = [&](const char* name, const char* part, Shape s, int region, Vec3 share, Vec3 size, std::array<float, 3> col,
                         int finish = 0, Vec3 rot = {0, 0, 0}) {
                MPiece p = P(name, s, region, share, size, col, finish, 0, rot);
                p.part = part;
                return p;
            };
            auto add = [&](const char* name, std::vector<std::string> kinds, std::vector<MPiece> pieces, bool ground = false) {
                ReadyPart rp;
                rp.name = name;
                rp.kinds = std::move(kinds);
                rp.fit = true;
                rp.ground = ground;
                rp.pieces = std::move(pieces);
                v.push_back(std::move(rp));
            };
            const std::vector<std::string> rig{"rig"}, living{"camper", "rv"}, towed{"trailer", "camper"}, small{"atv", "kart"};
            // semis
            add("Fifth Wheel", rig, {F("Fifth Wheel", "Fifth Wheel", Shape::round, 3, {-0.62f, 0.27f, 0}, {48, 5, 48}, black),
                                    F("Fifth Wheel Jaws", "Fifth Wheel", Shape::box, 3, {-0.68f, 0.30f, 0}, {14, 4, 10}, steel, 5),
                                    F("Fifth Wheel Mount", "Fifth Wheel", Shape::box, 3, {-0.62f, 0.23f, 0}, {40, 8, 54}, dark)});
            add("Exhaust Stacks", rig, {F("Left Exhaust Stack", "Exhaust Stacks", Shape::round, 1, {-0.12f, 0.72f, 0.78f}, {8, 150, 8}, chrome, 5),
                                       F("Right Exhaust Stack", "Exhaust Stacks", Shape::round, 1, {-0.12f, 0.72f, -0.78f}, {8, 150, 8}, chrome, 5),
                                       F("Left Stack Heat Shield", "Exhaust Stacks", Shape::round, 1, {-0.12f, 0.55f, 0.78f}, {10, 40, 10}, steel, 5),
                                       F("Right Stack Heat Shield", "Exhaust Stacks", Shape::round, 1, {-0.12f, 0.55f, -0.78f}, {10, 40, 10}, steel, 5)});
            add("Saddle Fuel Tanks", rig, {F("Left Fuel Tank", "Left Fuel Tank", Shape::round, 3, {0.05f, 0.18f, 0.82f}, {26, 70, 26}, chrome, 5, {0, 0, 90}),
                                          F("Right Fuel Tank", "Right Fuel Tank", Shape::round, 3, {0.05f, 0.18f, -0.82f}, {26, 70, 26}, chrome, 5, {0, 0, 90})});
            add("Air Horns", rig, {F("Left Air Horn", "Air Horns", Shape::round, 2, {0.10f, 0.99f, 0.25f}, {4, 34, 4}, chrome, 5, {0, 0, 90}),
                                  F("Right Air Horn", "Air Horns", Shape::round, 2, {0.10f, 0.99f, -0.25f}, {4, 26, 4}, chrome, 5, {0, 0, 90})});
            add("Sun Visor", rig, {F("Sun Visor", "Sun Visor", Shape::box, 2, {0.30f, 0.86f, 0}, {14, 3, 96}, black, 0, {0, 0, 12})});
            add("Bug Deflector", rig, {F("Bug Deflector", "Bug Deflector", Shape::box, 2, {0.80f, 0.52f, 0}, {3, 10, 86}, tint, 4, {0, 0, 20})});
            add("Cab Marker Lights", rig, {F("Cab Marker Light 1", "Cab Marker Lights", Shape::box, 2, {0.28f, 0.97f, 0.20f}, {4, 3, 6}, amber2, 2),
                                          F("Cab Marker Light 2", "Cab Marker Lights", Shape::box, 2, {0.28f, 0.97f, 0.10f}, {4, 3, 6}, amber2, 2),
                                          F("Cab Marker Light 3", "Cab Marker Lights", Shape::box, 2, {0.28f, 0.97f, 0}, {4, 3, 6}, amber2, 2),
                                          F("Cab Marker Light 4", "Cab Marker Lights", Shape::box, 2, {0.28f, 0.97f, -0.10f}, {4, 3, 6}, amber2, 2),
                                          F("Cab Marker Light 5", "Cab Marker Lights", Shape::box, 2, {0.28f, 0.97f, -0.20f}, {4, 3, 6}, amber2, 2)});
            add("Truck Mud Flaps", rig, {F("Left Truck Mud Flap", "Mud Flaps", Shape::box, 2, {-0.92f, 0.12f, 0.80f}, {1.5f, 34, 30}, black),
                                        F("Right Truck Mud Flap", "Mud Flaps", Shape::box, 2, {-0.92f, 0.12f, -0.80f}, {1.5f, 34, 30}, black),
                                        F("Left Flap Weight", "Mud Flaps", Shape::box, 2, {-0.92f, 0.03f, 0.80f}, {2, 3, 30}, chrome, 5),
                                        F("Right Flap Weight", "Mud Flaps", Shape::box, 2, {-0.92f, 0.03f, -0.80f}, {2, 3, 30}, chrome, 5)});
            // campers and RVs
            add("Awning", living, {F("Awning Roll", "Awning", Shape::round, 2, {0, 0.86f, 0.98f}, {7, 200, 7}, canvas, 11, {0, 0, 90}),
                                   F("Awning Front Arm", "Awning", Shape::box, 2, {0.42f, 0.55f, 0.98f}, {2.5f, 70, 2.5f}, steel, 5),
                                   F("Awning Rear Arm", "Awning", Shape::box, 2, {-0.42f, 0.55f, 0.98f}, {2.5f, 70, 2.5f}, steel, 5)});
            add("Propane Bottles", living, {F("Left Propane Bottle", "Propane Tank", Shape::round, 1, {0.92f, 0.32f, 0.22f}, {18, 30, 18}, propane),
                                            F("Right Propane Bottle", "Propane Tank", Shape::round, 1, {0.92f, 0.32f, -0.22f}, {18, 30, 18}, propane),
                                            F("Propane Cover", "Propane Tank", Shape::box, 1, {0.92f, 0.42f, 0}, {20, 4, 48}, black)});
            add("Roof Air Conditioner", living, {F("Roof Air Conditioner", "Air Conditioner", Shape::box, 1, {-0.05f, 1.0f, 0}, {48, 16, 40}, white, 0)});
            add("Roof Vents", living, {F("Front Roof Vent", "Roof Vent", Shape::box, 2, {0.45f, 1.0f, 0}, {22, 5, 22}, white),
                                       F("Rear Roof Vent", "Roof Vent", Shape::box, 2, {-0.55f, 1.0f, 0}, {22, 5, 22}, white)});
            add("Rear Ladder", living, {F("Left Ladder Rail", "Ladder", Shape::round, 2, {-1.01f, 0.55f, -0.30f}, {2.5f, 150, 2.5f}, steel, 5),
                                        F("Right Ladder Rail", "Ladder", Shape::round, 2, {-1.01f, 0.55f, -0.52f}, {2.5f, 150, 2.5f}, steel, 5),
                                        F("Ladder Rungs", "Ladder", Shape::box, 2, {-1.01f, 0.55f, -0.41f}, {2, 120, 14}, steel, 1)});
            add("Spare Tire Carrier", living, {F("Spare Tire", "Spare Tire", Shape::wheel, 3, {-1.04f, 0.35f, 0}, {44, 44, 16}, black, 0, {0, 90, 0}),
                                               F("Spare Tire Cover", "Spare Tire", Shape::round, 3, {-1.07f, 0.35f, 0}, {46, 3, 46}, white, 0, {0, 0, 90})});
            add("Entry Step", living, {F("Entry Step", "Entry Step", Shape::box, 2, {0.10f, 0.06f, 0.98f}, {30, 3, 14}, steel, 5)});
            add("Leveling Jacks", living, {F("Left Front Jack", "Leveling Jacks", Shape::box, 3, {0.70f, 0.08f, 0.70f}, {5, 26, 5}, dark),
                                           F("Right Front Jack", "Leveling Jacks", Shape::box, 3, {0.70f, 0.08f, -0.70f}, {5, 26, 5}, dark),
                                           F("Left Rear Jack", "Leveling Jacks", Shape::box, 3, {-0.85f, 0.08f, 0.70f}, {5, 26, 5}, dark),
                                           F("Right Rear Jack", "Leveling Jacks", Shape::box, 3, {-0.85f, 0.08f, -0.70f}, {5, 26, 5}, dark)});
            add("Corner Marker Lights", living, {F("Left Front Marker", "Marker Lights", Shape::box, 2, {0.99f, 0.95f, 0.95f}, {3, 4, 6}, amber2, 2),
                                                 F("Right Front Marker", "Marker Lights", Shape::box, 2, {0.99f, 0.95f, -0.95f}, {3, 4, 6}, amber2, 2),
                                                 F("Left Rear Marker", "Marker Lights", Shape::box, 2, {-0.99f, 0.95f, 0.95f}, {3, 4, 6}, red, 2),
                                                 F("Right Rear Marker", "Marker Lights", Shape::box, 2, {-0.99f, 0.95f, -0.95f}, {3, 4, 6}, red, 2)});
            // trailers and towed campers
            add("Tongue and Coupler", towed, {F("Left Tongue Rail", "Tongue and Coupler", Shape::box, 3, {1.08f, 0.16f, 0.12f}, {70, 5, 5}, dark, 0, {0, 18, 0}),
                                              F("Right Tongue Rail", "Tongue and Coupler", Shape::box, 3, {1.08f, 0.16f, -0.12f}, {70, 5, 5}, dark, 0, {0, -18, 0}),
                                              F("Coupler", "Tongue and Coupler", Shape::box, 3, {1.30f, 0.17f, 0}, {14, 6, 7}, steel, 5)});
            add("Tongue Jack", towed, {F("Tongue Jack", "Tongue Jack", Shape::round, 3, {1.15f, 0.12f, 0}, {5, 34, 5}, steel, 5),
                                       F("Tongue Jack Foot", "Tongue Jack", Shape::round, 3, {1.15f, 0.0f, 0}, {9, 2, 9}, dark)});
            add("Safety Chains", towed, {F("Left Safety Chain", "Safety Chains", Shape::box, 3, {1.22f, 0.13f, 0.05f}, {26, 1.5f, 1.5f}, steel, 5, {0, 0, -15}),
                                         F("Right Safety Chain", "Safety Chains", Shape::box, 3, {1.22f, 0.13f, -0.05f}, {26, 1.5f, 1.5f}, steel, 5, {0, 0, -15})});
            add("Trailer Fenders", {"trailer"}, {F("Left Trailer Fender", "Trailer Fenders", Shape::box, 2, {0, 0.36f, 0.95f}, {54, 3, 16}, steel, 5),
                                                 F("Right Trailer Fender", "Trailer Fenders", Shape::box, 2, {0, 0.36f, -0.95f}, {54, 3, 16}, steel, 5)});
            // G2: truck and trailer wheels (22.5 inch steel truck rims with hand holes, duals at the back; small
            // trailer wheels). y is the height of the axle above the ground.
            // a wheel with its hub and hand holes on the outer face (side +1 left, -1 right); y = axle height above the ground,
            // dz shifts the face pieces out to the wheel's outer side (units, kept in Vec3 rot of the face pieces' size)
            auto truck_wheel = [&](std::vector<MPiece>& out, const char* name, const char* part, float sx, float sz, float side,
                                   float r, float w, bool holes) {
                out.push_back(F(name, part, Shape::wheel, 3, {sx, r, sz}, {2 * r, 2 * r, w}, {0.62f, 0.62f, 0.64f}));
                MPiece hub = F((std::string(name) + " Hub").c_str(), part, Shape::round, 3, {sx, r, sz}, {r * 0.7f, 3, r * 0.7f},
                               holes ? steel : chrome, 5, {90, 0, 0});
                hub.edge = side * (w * 0.5f + 0.5f);  // out to the face (add_ready moves it; fit pieces only)
                out.push_back(hub);
                for (int k = 0; holes && k < 5; ++k) {  // hand holes round the rim face
                    const float a = float(k) * 72 * kPi / 180;
                    MPiece hole = F((std::string(name) + " Hand Hole " + std::to_string(k + 1)).c_str(), part, Shape::round, 3,
                                    {sx, r + r * 0.42f * std::cos(a), sz}, {5, 1, 5}, black, 0, {90, 0, 0});
                    hole.edge = side * (w * 0.5f + 0.8f);
                    hole.bend = r * 0.42f * std::sin(a);  // its place along x round the hub (add_ready moves it)
                    out.push_back(hole);
                }
            };
            {
                std::vector<MPiece> st;
                truck_wheel(st, "Left Steer Wheel", "Left Steer Wheel", 0.64f, 0.84f, 1, 32, 18, true);
                truck_wheel(st, "Right Steer Wheel", "Right Steer Wheel", 0.64f, -0.84f, -1, 32, 18, true);
                add("Truck Steer Wheels", rig, st, true);
                std::vector<MPiece> dr;
                truck_wheel(dr, "Left Outer Drive Wheel", "Left Drive Wheels", -0.62f, 0.86f, 1, 32, 18, true);
                truck_wheel(dr, "Left Inner Drive Wheel", "Left Drive Wheels", -0.62f, 0.56f, 1, 32, 18, false);
                truck_wheel(dr, "Right Outer Drive Wheel", "Right Drive Wheels", -0.62f, -0.86f, -1, 32, 18, true);
                truck_wheel(dr, "Right Inner Drive Wheel", "Right Drive Wheels", -0.62f, -0.56f, -1, 32, 18, false);
                add("Truck Dual Drive Wheels", rig, dr, true);
                std::vector<MPiece> tw;
                truck_wheel(tw, "Left Trailer Wheel", "Left Trailer Wheel", -0.1f, 0.84f, 1, 21, 13, false);
                truck_wheel(tw, "Right Trailer Wheel", "Right Trailer Wheel", -0.1f, -0.84f, -1, 21, 13, false);
                add("Trailer Wheels", {"trailer", "camper"}, tw, true);
            }
            // tractors: weights as their own parts (M3), so made tractors can carry them
            const std::vector<std::string> farm{"tractor"};
            add("Front Weights", farm, {F("Weight Bracket", "Weight Bracket", Shape::box, 2, {1.02f, 0.26f, 0}, {10, 6, 30}, dark),
                                        F("Suitcase Weights", "Front Weights", Shape::box, 2, {1.08f, 0.34f, 0}, {14, 16, 28}, dark)});
            add("Wheel Weights", farm, {F("Left Wheel Weight", "Wheel Weights", Shape::round, 3, {-0.40f, 0.36f, 0.86f}, {60, 4, 60}, dark, 0, {90, 0, 0}),
                                        F("Right Wheel Weight", "Wheel Weights", Shape::round, 3, {-0.40f, 0.36f, -0.86f}, {60, 4, 60}, dark, 0, {90, 0, 0})});
            add("Canopy", farm, {F("Canopy Roof", "Canopy", Shape::box, 2, {-0.40f, 1.05f, 0}, {70, 2, 90}, black),
                                 F("Left ROPS Post", "ROPS Frame", Shape::round, 2, {-0.62f, 0.75f, 0.70f}, {3, 90, 3}, black),
                                 F("Right ROPS Post", "ROPS Frame", Shape::round, 2, {-0.62f, 0.75f, -0.70f}, {3, 90, 3}, black)});
            add("Exhaust Stack", farm, {F("Stack Pipe", "Exhaust Stack", Shape::round, 1, {0.40f, 0.92f, -0.10f}, {5, 40, 5}, black),
                                        F("Rain Cap", "Exhaust Stack", Shape::box, 1, {0.41f, 1.08f, -0.10f}, {6, 1, 6}, dark, 0, {0, 0, 25})});
            // ATVs and karts
            add("Front Rack", small, {F("Front Rack", "Front Rack", Shape::box, 2, {0.70f, 0.62f, 0}, {30, 2, 50}, black),
                                      F("Front Rack Rail", "Front Rack", Shape::box, 2, {0.86f, 0.66f, 0}, {2, 6, 50}, black)});
            add("Rear Rack", small, {F("Rear Rack", "Rear Rack", Shape::box, 2, {-0.72f, 0.64f, 0}, {34, 2, 52}, black),
                                     F("Rear Rack Rail", "Rear Rack", Shape::box, 2, {-0.90f, 0.68f, 0}, {2, 6, 52}, black)});
            add("Winch", small, {F("Winch Drum", "Winch", Shape::round, 3, {0.92f, 0.28f, 0}, {8, 22, 8}, dark, 0, {90, 0, 0}),
                                 F("Winch Hook", "Winch", Shape::box, 3, {0.99f, 0.26f, 0}, {3, 4, 2}, red)});
            add("Bumper Guard", small, {F("Bumper Guard", "Bumper Guard", Shape::box, 2, {1.0f, 0.30f, 0}, {4, 16, 44}, black, 0)});
            add("Nerf Bars", small, {F("Left Nerf Bar", "Nerf Bars", Shape::round, 3, {0, 0.16f, 0.95f}, {3, 70, 3}, chrome, 5, {0, 0, 90}),
                                     F("Right Nerf Bar", "Nerf Bars", Shape::round, 3, {0, 0.16f, -0.95f}, {3, 70, 3}, chrome, 5, {0, 0, 90})});
        }
        v.push_back({"Four Wheels", {P("Left Front Wheel", Shape::wheel, 3, {100, g + 24, 62}, {48, 48, 20}, {0.7f, 0.7f, 0.7f}),
                                     P("Right Front Wheel", Shape::wheel, 3, {100, g + 24, -62}, {48, 48, 20}, {0.7f, 0.7f, 0.7f}),
                                     P("Left Rear Wheel", Shape::wheel, 3, {-100, g + 24, 62}, {48, 48, 20}, {0.7f, 0.7f, 0.7f}),
                                     P("Right Rear Wheel", Shape::wheel, 3, {-100, g + 24, -62}, {48, 48, 20}, {0.7f, 0.7f, 0.7f})}});
        return v;
    }();
    return parts;
}

const std::vector<std::array<float, 3>>& ModelCreator::palette() {
    static const std::vector<std::array<float, 3>> p = {
        {0.70f, 0.70f, 0.70f}, {0.30f, 0.30f, 0.32f}, {0.09f, 0.09f, 0.10f}, {0.95f, 0.95f, 0.95f}, {0.85f, 0.85f, 0.88f},
        {0.75f, 0.12f, 0.10f}, {0.15f, 0.25f, 0.70f}, {0.95f, 0.80f, 0.15f}, {0.20f, 0.55f, 0.20f}, {0.55f, 0.38f, 0.22f},
        {0.55f, 0.75f, 0.85f}, {0.95f, 0.50f, 0.10f}};
    return p;
}

std::string piece_node(const MPiece& p) {
    if (!p.node.empty()) return p.node;
    const char pre = p.region == 1 ? '#' : p.region == 3 ? '^' : '$';
    return std::string(1, pre) + (p.part.empty() ? p.name : p.part);
}

ModelDoc starter_for_kind(const AssetPack& pack, const std::string& kind_in) {
    std::string kind = kind_in, file;
    std::string label;
    if (const size_t hash = kind_in.find('#'); hash != std::string::npos) {
        kind = kind_in.substr(0, hash);
        const KindProfile& kp = kind_profile(kind);
        const int n = std::atoi(kind_in.c_str() + hash + 1);
        if (n >= 0 && size_t(n) < kp.starters.size()) { label = kp.starters[size_t(n)].first; file = kp.starters[size_t(n)].second; }
    }
    const KindProfile& k = kind_profile(kind);
    if (file.empty()) file = k.starter;
    ModelDoc d;
    bool loaded = false;
    if (!file.empty()) {
        if (auto j = pack.load_json("kinds/" + file)) {
            std::string err;
            loaded = model_from_json(*j, d, err);
        }
    }
    if (!loaded) d = k.id == "trailer" ? starter_trailer() : k.base == VehicleKind::bike ? starter_bike(0) : starter_model();
    d.kind = k.id;
    d.name = "My " + (label.empty() ? k.label : label);
    d.car_folder.clear();
    return d;
}

ModelDoc starter_model() {
    ModelDoc d;
    MPiece body;
    body.name = "Body";
    body.size = {300, 40, 130};
    body.pos = {0, kGroundY + 24 + 20, 0};
    body.paint = true;
    d.pieces.push_back(body);
    MPiece cab;
    cab.name = "Roof";
    cab.size = {130, 34, 116};
    cab.pos = {-20, kGroundY + 24 + 40 + 17, 0};
    cab.paint = true;
    d.pieces.push_back(cab);
    const char* names[4] = {"Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"};
    for (int i = 0; i < 4; ++i) {
        MPiece w;
        w.name = names[i];
        w.shape = Shape::wheel;
        w.region = 3;
        w.size = {48, 48, 20};
        w.pos = {i < 2 ? 100.0f : -100.0f, kGroundY + 24, (i % 2 == 0) ? 62.0f : -62.0f};
        d.pieces.push_back(w);
    }
    return d;
}

const char* move_name(int k) {
    static const char* n[kMoveKinds] = {"Doesn't move", "Lifts, hinged at the back (hood)", "Swings out, hinged at the front (door)",
                                        "Lifts, hinged at the front (trunk lid)", "Drops, hinged at the bottom (tailgate)",
                                        "Slides back (sliding door)"};
    return k >= 0 && k < kMoveKinds ? n[k] : n[0];
}

std::vector<NodeMove> node_moves(const ModelDoc& doc) {
    std::vector<NodeMove> out;
    std::set<std::string> done;
    for (const auto& p : doc.pieces) {
        if (p.moves <= 0 || p.hidden || p.shape == Shape::mesh) continue;
        const std::string node = piece_node(p);
        if (!done.insert(node).second) continue;
        const M3 r = piece_rot(p);
        const float sx = p.size.x / 2, sy = p.size.y / 2, sz = p.size.z / 2;
        const float deg = (p.move_amount != 0 ? p.move_amount : (p.moves == 2 ? 65.0f : p.moves == 4 ? 85.0f : p.moves == 5 ? 60.0f : 60.0f));
        const float a = deg * 3.14159265f / 180;
        NodeMove m;
        m.node = node;
        Vec3 lp{0, 0, 0}, la{0, 0, 1};
        switch (p.moves) {
            case 1: lp = {-sx, sy, 0}; la = {0, 0, 1}; m.angle = a; break;   // front edge comes up
            case 2: {                                                         // back edge swings out to its side
                const float side = p.pos.z >= 0 ? 1.0f : -1.0f;
                lp = {sx, 0, sz * side}; la = {0, 1, 0}; m.angle = a * side;
                break;
            }
            case 3: lp = {sx, sy, 0}; la = {0, 0, 1}; m.angle = -a; break;   // back edge comes up
            case 4: lp = {0, -sy, 0}; la = {0, 0, 1}; m.angle = a; break;    // top falls back
            case 5: m.slide = r * Vec3{-deg, 0, 0}; break;
        }
        m.pivot = p.pos + r * lp;
        m.axis = r * la;
        out.push_back(m);
    }
    return out;
}

ModelDoc starter_trailer() {
    ModelDoc d;
    d.kind = "trailer";
    d.name = "My Trailer";
    auto box = [&](const char* name, Vec3 size, Vec3 pos, bool paint, int region = 2) {
        MPiece p;
        p.name = name;
        p.size = size;
        p.pos = pos;
        p.paint = paint;
        p.region = region;
        d.pieces.push_back(p);
        return int(d.pieces.size()) - 1;
    };
    const float g = kGroundY, axle = g + 22;
    box("Deck", {240, 8, 150}, {0, axle + 26, 0}, true);
    box("Frame", {250, 10, 110}, {0, axle + 16, 0}, false, 3);
    d.pieces.back().color[0] = d.pieces.back().color[1] = d.pieces.back().color[2] = 0.25f;
    box("Front Rail", {6, 30, 150}, {117, axle + 45, 0}, true);
    box("Tongue", {110, 8, 10}, {175, axle + 16, 0}, false, 3);
    d.pieces.back().color[0] = d.pieces.back().color[1] = d.pieces.back().color[2] = 0.25f;
    MPiece coupler;
    coupler.name = "Coupler";
    coupler.shape = Shape::round;
    coupler.size = {14, 10, 14};
    coupler.pos = {232, axle + 16, 0};
    coupler.region = 3;
    coupler.hitch = true;
    coupler.color[0] = coupler.color[1] = coupler.color[2] = 0.35f;
    d.pieces.push_back(coupler);
    for (int s = 0; s < 2; ++s) {
        const float z = s ? -82.0f : 82.0f;
        MPiece w;
        w.name = s ? "Right Wheel" : "Left Wheel";
        w.shape = Shape::wheel;
        w.region = 3;
        w.size = {44, 44, 16};
        w.pos = {-10, axle, z};
        d.pieces.push_back(w);
        box(s ? "Right Fender" : "Left Fender", {60, 4, 22}, {-10, axle + 26, s ? -82.0f : 82.0f}, true);
    }
    return d;
}

ModelDoc starter_prop() {
    ModelDoc d;
    d.name = "My Sign";
    d.prop = true;
    d.link_sides = false;
    MPiece board;
    board.name = "Board";
    board.size = {4, 60, 140};
    board.pos = {0, kGroundY + 70 + 30, 0};
    board.color[0] = 0.92f; board.color[1] = 0.90f; board.color[2] = 0.84f;
    d.pieces.push_back(board);
    for (int i = 0; i < 2; ++i) {
        MPiece post;
        post.name = i ? "Right Post" : "Left Post";
        post.size = {6, 100, 6};
        post.pos = {-5, kGroundY + 50, i ? -60.0f : 60.0f};
        post.color[0] = 0.45f; post.color[1] = 0.32f; post.color[2] = 0.2f;
        post.finish = 10;  // wood
        d.pieces.push_back(post);
    }
    return d;
}

MPiece new_piece(Shape s, const ModelDoc& doc) {
    MPiece p;
    p.shape = s;
    std::set<std::string> taken;
    for (const auto& q : doc.pieces) taken.insert(q.name);
    for (int n = 1;; ++n) {
        std::string nm = std::string(shape_name(s)) + " " + std::to_string(n);
        if (!taken.count(nm)) { p.name = nm; break; }
    }
    switch (s) {
        case Shape::box: p.size = {60, 30, 40}; break;
        case Shape::round: p.size = {30, 40, 30}; break;
        case Shape::wheel: p.size = {48, 48, 20}; p.region = 3; break;
        case Shape::wedge: p.size = {60, 30, 100}; break;
        case Shape::ball: p.size = {30, 30, 30}; break;
        case Shape::outline:  // a fender-like side shape to start from
            p.points = {{-45, -15}, {45, -15}, {45, 3}, {30, 15}, {-45, 15}};
            fit_outline_size(p);
            p.size.z = 20;
            p.paint = true;
            break;
        case Shape::shell:  // a small car body to start from
            p.sections = {{-100, -20, 8, 50, 44, 0.4f}, {-40, -20, 30, 52, 40, 0.4f}, {60, -20, 12, 52, 48, 0.4f}, {110, -18, 2, 48, 44, 0.5f}};
            fit_shell_size(p);
            p.paint = true;
            p.smooth = true;
            break;
        case Shape::mesh: break;  // only from an official car
        case Shape::spin:  // a lamp bowl to start from (a side profile: radius, height)
            p.points = {{0, -8}, {12, -6}, {15, 0}, {14, 6}, {0, 7}};
            p.sides = 24;
            p.smooth = true;
            fit_spin_size(p);
            break;
        case Shape::tube:  // a bent bar to start from: up, along, down
            p.path = {{-30, -12, 0}, {-22, 10, 0}, {22, 10, 0}, {30, -12, 0}};
            p.thick = 4;
            p.smooth = true;
            p.color[0] = p.color[1] = p.color[2] = 0.85f;
            fit_tube_size(p);
            break;
    }
    p.pos = {0, kGroundY + p.size.y / 2 + 40, 0};
    return p;
}

namespace {
// Crowned outlines: normals on the outer face lean out toward its rim (up at the top, down at the bottom, forward and
// back at the ends) by up to p.crown degrees, so a flat panel shades like a gently curved one.
void crown_normals(const MPiece& p, std::vector<Vertex>& v) {
    if (v.empty()) return;
    const M3 r = piece_rot(p);
    auto to_local = [&](Vec3 d) {
        return Vec3{r.m[0][0] * d.x + r.m[1][0] * d.y + r.m[2][0] * d.z, r.m[0][1] * d.x + r.m[1][1] * d.y + r.m[2][1] * d.z,
                    r.m[0][2] * d.x + r.m[1][2] * d.y + r.m[2][2] * d.z};
    };
    const Vec3 zdir = r * Vec3{0, 0, 1};
    const int faces = std::abs(p.pos.z) < 1.0f || std::abs(zdir.z) < 0.3f ? 3 : zdir.z * p.pos.z > 0 ? 1 : 2;
    Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    std::vector<Vec3> loc(v.size());
    for (size_t i = 0; i < v.size(); ++i) {
        loc[i] = to_local(Vec3{v[i].pos[0], v[i].pos[1], v[i].pos[2]} - p.pos);
        lo = {std::min(lo.x, loc[i].x), std::min(lo.y, loc[i].y), lo.z};
        hi = {std::max(hi.x, loc[i].x), std::max(hi.y, loc[i].y), hi.z};
    }
    const float hx = std::max((hi.x - lo.x) / 2, 0.5f), hy = std::max((hi.y - lo.y) / 2, 0.5f);
    const float cx = (lo.x + hi.x) / 2, cy = (lo.y + hi.y) / 2;
    const float k = std::tan(std::clamp(p.crown, 0.0f, 45.0f) * kPi / 180.0f);
    for (size_t i = 0; i < v.size(); ++i) {
        const Vec3 n = to_local({v[i].normal[0], v[i].normal[1], v[i].normal[2]});
        const float s = n.z > 0.5f && (faces & 1) ? 1.0f : n.z < -0.5f && (faces & 2) ? -1.0f : 0.0f;
        if (s == 0) continue;
        const float fy = std::clamp((loc[i].y - cy) / hy, -1.0f, 1.0f), fx = std::clamp((loc[i].x - cx) / hx, -1.0f, 1.0f);
        const Vec3 bent = normalize(n + Vec3{fx * k * 0.5f, fy * k, 0} * std::abs(n.z));
        const Vec3 w = r * bent;
        v[i].normal[0] = w.x; v[i].normal[1] = w.y; v[i].normal[2] = w.z;
    }
}
}  // namespace

void fit_spin_size(MPiece& p) {
    float r = 0.5f, lo = 1e9f, hi = -1e9f;
    for (const auto& q : p.points) { r = std::max(r, q[0]); lo = std::min(lo, q[1]); hi = std::max(hi, q[1]); }
    if (lo > hi) lo = hi = 0;
    p.size = {2 * r, std::max(hi - lo, kMinPieceSize), 2 * r};
}

void stretch_spin(MPiece& p, int axis, float new_size) {
    fit_spin_size(p);
    const float old = axis == 1 ? p.size.y : p.size.x;
    if (old <= 0 || new_size <= 0) return;
    const float k = new_size / old;
    for (auto& q : p.points) (axis == 1 ? q[1] : q[0]) *= k;
    fit_spin_size(p);
}

bool deformed(const MPiece& p) {
    return p.shape != Shape::mesh && (std::fabs(p.taper[0] - 1) > 1e-4f || std::fabs(p.taper[1] - 1) > 1e-4f || std::fabs(p.bend) > 1e-3f ||
                                      p.fastback > 1e-3f || p.rake > 1e-3f);
}

float rake_drop(const MPiece& p, float px, float py, float rake) {
    // the top falls away from 35% back from the front (+x) end; the bottom stays put
    const float len = std::max(p.size.x, 0.01f), h = std::max(p.size.y, 0.01f), x0 = len * 0.15f;
    const float s = std::clamp((px - x0) / (len * 0.5f - x0), 0.0f, 1.0f);
    return std::clamp(rake, 0.0f, 1.0f) * 0.6f * std::max(0.0f, py + h * 0.5f) * s * s;  // steepest at the nose
}

namespace {
// Taper and bend in the piece's own space (full size, before turning): splits triangles first when bending so
// the bend is smooth, then flat normals (smoothing, when on, runs after).
void deform_local(std::vector<Vertex>& v, const MPiece& p) {
    const float len = std::max(p.size.x, 0.01f);
    if (std::fabs(p.bend) > 1e-3f || p.fastback > 1e-3f || p.rake > 1e-3f) {
        for (int pass = 0; pass < (std::fabs(p.bend) > 1e-3f ? 3 : 2) && v.size() < 60000; ++pass) {
            std::vector<Vertex> out;
            out.reserve(v.size() * 4);
            auto mid = [](const Vertex& a, const Vertex& b) {
                Vertex m = a;
                for (int i = 0; i < 3; ++i) m.pos[i] = (a.pos[i] + b.pos[i]) / 2;
                for (int i = 0; i < 2; ++i) m.uv[i] = (a.uv[i] + b.uv[i]) / 2;
                return m;
            };
            for (size_t i = 0; i + 2 < v.size(); i += 3) {
                const Vertex &a = v[i], &b = v[i + 1], &c = v[i + 2];
                const Vertex ab = mid(a, b), bc = mid(b, c), ca = mid(c, a);
                for (const Vertex* t : {&a, &ab, &ca, &ab, &b, &bc, &ca, &bc, &c, &ab, &bc, &ca}) out.push_back(*t);
            }
            v = std::move(out);
        }
    }
    const float theta = p.bend * kPi / 180;
    for (auto& x : v) {
        float px = x.pos[0], py = x.pos[1], pz = x.pos[2];
        if (p.fastback > 1e-3f) {  // the top falls away from a quarter back from the front to the back end
            const float h = std::max(p.size.y, 0.01f), x0 = len * 0.25f;
            const float s = std::clamp((x0 - px) / (x0 + len * 0.5f), 0.0f, 1.0f);
            py -= std::min(p.fastback, 1.0f) * 0.98f * (py + h * 0.5f) * s;
        }
        if (p.rake > 1e-3f) py -= rake_drop(p, px, py, p.rake);  // A6
        const float t = std::clamp(px / len + 0.5f, 0.0f, 1.0f);
        py *= 1 + (p.taper[0] - 1) * t;
        pz *= 1 + (p.taper[1] - 1) * t;
        if (std::fabs(theta) > 1e-5f) {
            const float R = len / theta;  // the bend's radius; the piece's middle stays put
            const float phi = px / R;
            px = (R + py) * std::sin(phi);
            py = (R + py) * std::cos(phi) - R;
        }
        x.pos[0] = px; x.pos[1] = py; x.pos[2] = pz;
    }
    for (size_t i = 0; i + 2 < v.size(); i += 3) {
        const Vec3 a{v[i].pos[0], v[i].pos[1], v[i].pos[2]}, b{v[i + 1].pos[0], v[i + 1].pos[1], v[i + 1].pos[2]},
                   c{v[i + 2].pos[0], v[i + 2].pos[1], v[i + 2].pos[2]};
        Vec3 n = cross(b - a, c - a);
        if (dot(n, n) < 1e-12f) continue;
        n = normalize(n);
        for (size_t k = 0; k < 3; ++k) { v[i + k].normal[0] = n.x; v[i + k].normal[1] = n.y; v[i + k].normal[2] = n.z; }
    }
}
}  // namespace

namespace {
// The shoulder line (MPiece::shoulder): triangles crossing the line y = shoulder_y + shoulder_slope * x are cut along
// it (so the line is straight and sharp, not a saw-tooth through the triangles), then the corners above it on faces
// looking out to the side get normals leaning up by p.shoulder degrees.
void shoulder_normals(const MPiece& p, std::vector<Vertex>& v) {
    const float k = std::tan(std::clamp(p.shoulder, -45.0f, 45.0f) * kPi / 180.0f);
    auto side = [](const Vertex& x) { return std::abs(x.normal[2]) >= 0.35f && x.normal[2] * x.pos[2] > 0; };
    auto dist = [&](const Vertex& x) { return x.pos[1] - (p.shoulder_y + p.shoulder_slope * x.pos[0]); };
    auto lerp = [](const Vertex& a, const Vertex& b, float t) {
        Vertex r = a;
        for (int i = 0; i < 3; ++i) { r.pos[i] = a.pos[i] + (b.pos[i] - a.pos[i]) * t; r.normal[i] = a.normal[i] + (b.normal[i] - a.normal[i]) * t; }
        for (int i = 0; i < 2; ++i) r.uv[i] = a.uv[i] + (b.uv[i] - a.uv[i]) * t;
        const Vec3 n = normalize(Vec3{r.normal[0], r.normal[1], r.normal[2]});
        r.normal[0] = n.x; r.normal[1] = n.y; r.normal[2] = n.z;
        return r;
    };
    auto lean = [&](Vertex& x) {
        // 12.35: the lean fades in as a face turns to the side (|z| of its normal 0.35..0.65) instead of switching on
        // at 0.5, so a rounded top or rim doesn't show a dark seam where it crosses that angle
        if (x.normal[2] * x.pos[2] <= 0) return;
        float w = std::clamp((std::abs(x.normal[2]) - 0.35f) / 0.3f, 0.0f, 1.0f);
        w = w * w * (3 - 2 * w);
        if (w <= 0) return;
        const Vec3 n = normalize(Vec3{x.normal[0], x.normal[1] + w * k * std::hypot(x.normal[0], x.normal[2]), x.normal[2]});
        x.normal[0] = n.x; x.normal[1] = n.y; x.normal[2] = n.z;
    };
    // corners within half a unit of the line move onto it (every copy of a corner moves the same way, so nothing
    // cracks): fewer triangles need cutting, and a corner on the line cuts its triangles once instead of twice
    for (auto& x : v) {
        const float d = dist(x);
        if (std::abs(d) < 0.5f) x.pos[1] -= d;
    }
    std::vector<Vertex> out;
    out.reserve(v.size() + v.size() / 8);
    auto emit = [&](Vertex a, Vertex b, Vertex c, bool above) {
        if (above) { lean(a); lean(b); lean(c); }
        out.push_back(a); out.push_back(b); out.push_back(c);
    };
    for (size_t i = 0; i + 2 < v.size(); i += 3) {
        const Vertex* t[3] = {&v[i], &v[i + 1], &v[i + 2]};
        const float d[3] = {dist(*t[0]), dist(*t[1]), dist(*t[2])};
        const bool any_side = side(*t[0]) || side(*t[1]) || side(*t[2]);
        const int up = (d[0] > 1e-4f) + (d[1] > 1e-4f) + (d[2] > 1e-4f), down = (d[0] < -1e-4f) + (d[1] < -1e-4f) + (d[2] < -1e-4f);
        if (!any_side || up == 0 || down == 0) {  // wholly on one side (corners on the line go with the rest)
            emit(*t[0], *t[1], *t[2], down == 0 && up > 0);
            continue;
        }
        // rotate so corner 0 is alone on its side (the other two on the other side or on the line)
        int lone = 0;
        for (int j = 0; j < 3; ++j) {
            const bool a = d[j] > 0, b1 = d[(j + 1) % 3] > 0, b2 = d[(j + 2) % 3] > 0;
            if (std::abs(d[j]) > 1e-4f && a != b1 && a != b2) { lone = j; break; }
            if (std::abs(d[j]) > 1e-4f && ((a != b1 && std::abs(d[(j + 2) % 3]) <= 1e-4f) || (a != b2 && std::abs(d[(j + 1) % 3]) <= 1e-4f))) { lone = j; break; }
        }
        const Vertex &A = *t[lone], &B = *t[(lone + 1) % 3], &C = *t[(lone + 2) % 3];
        const float da = d[lone], db = d[(lone + 1) % 3], dc = d[(lone + 2) % 3];
        const bool a_up = da > 0;
        if (std::abs(dc) <= 1e-4f) {  // C on the line: one cut, on AB
            const Vertex m = lerp(A, B, da / (da - db));
            emit(A, m, C, a_up);
            emit(m, B, C, !a_up);
        } else if (std::abs(db) <= 1e-4f) {  // B on the line: one cut, on CA
            const Vertex m = lerp(A, C, da / (da - dc));
            emit(A, B, m, a_up);
            emit(m, B, C, !a_up);
        } else {
            const Vertex mb = lerp(A, B, da / (da - db)), mc = lerp(A, C, da / (da - dc));
            emit(A, mb, mc, a_up);
            emit(mb, B, C, !a_up);
            emit(mb, C, mc, !a_up);
        }
    }
    v = std::move(out);
}
}  // namespace

static void bulge_normals(const MPiece& p, std::vector<Vertex>& v);

std::vector<std::vector<Vertex>> piece_triangles(const MPiece& p) {
    std::vector<std::vector<Vertex>> out = shape_triangles(p);
    if (p.smooth)
        for (auto& t : out) { smooth_normals(t, p.crease > 0.01f ? p.crease : 50.0f); bulge_normals(p, t); }
    if (p.shape == Shape::outline && p.crown > 0.01f)
        for (auto& t : out) crown_normals(p, t);
    if (std::abs(p.shoulder) > 0.01f)
        for (auto& t : out) shoulder_normals(p, t);
    return out;
}

namespace {
using P2 = std::array<float, 2>;
float area2(const std::vector<P2>& v) {
    float a = 0;
    for (size_t i = 0; i < v.size(); ++i) {
        const P2& p = v[i]; const P2& q = v[(i + 1) % v.size()];
        a += p[0] * q[1] - q[0] * p[1];
    }
    return a;
}
std::vector<P2> chaikin(const std::vector<P2>& v, int rounds) {
    std::vector<P2> cur = v;
    for (int r = 0; r < rounds && cur.size() >= 3 && cur.size() < 1024; ++r) {
        std::vector<P2> next;
        for (size_t i = 0; i < cur.size(); ++i) {
            const P2& a = cur[i]; const P2& b = cur[(i + 1) % cur.size()];
            next.push_back({0.75f * a[0] + 0.25f * b[0], 0.75f * a[1] + 0.25f * b[1]});
            next.push_back({0.25f * a[0] + 0.75f * b[0], 0.25f * a[1] + 0.75f * b[1]});
        }
        cur = std::move(next);
    }
    return cur;
}
// Takes a circle out of a counter-clockwise outline where it crosses the edge: the part of the outline inside the
// circle is replaced by the circle's own curve. A circle wholly inside (a hole) or outside changes nothing.
std::vector<P2> cut_circle(const std::vector<P2>& v, float cx, float cy, float r) {
    const size_t n = v.size();
    auto inside = [&](const P2& p) { return (p[0] - cx) * (p[0] - cx) + (p[1] - cy) * (p[1] - cy) < r * r; };
    bool any_in = false, any_out = false;
    for (const auto& p : v) (inside(p) ? any_in : any_out) = true;
    // crossing points along each edge, in order
    struct Cross { size_t edge; float t; bool entering; };
    std::vector<Cross> xs;
    for (size_t i = 0; i < n; ++i) {
        const P2& a = v[i]; const P2& b = v[(i + 1) % n];
        const float dx = b[0] - a[0], dy = b[1] - a[1], fx = a[0] - cx, fy = a[1] - cy;
        const float A = dx * dx + dy * dy, B = 2 * (fx * dx + fy * dy), C = fx * fx + fy * fy - r * r;
        const float disc = B * B - 4 * A * C;
        if (A < 1e-9f || disc <= 0) continue;
        const float s = std::sqrt(disc);
        float ts[2] = {(-B - s) / (2 * A), (-B + s) / (2 * A)};
        for (float t : ts)
            if (t > 1e-5f && t < 1 - 1e-5f) xs.push_back({i, t, t == ts[0]});
    }
    if (xs.size() < 2 || (!any_out)) return v;
    (void)any_in;
    // Walk the outline; between an entering and the next leaving crossing, follow the circle clockwise.
    std::vector<P2> out;
    auto at = [&](const Cross& c) {
        const P2& a = v[c.edge]; const P2& b = v[(c.edge + 1) % n];
        return P2{a[0] + (b[0] - a[0]) * c.t, a[1] + (b[1] - a[1]) * c.t};
    };
    // start from a vertex outside the circle
    size_t start = 0;
    while (start < n && inside(v[start])) ++start;
    if (start == n) return v;
    std::vector<std::vector<Cross>> by_edge(n);
    for (const auto& x : xs) by_edge[x.edge].push_back(x);
    for (auto& e : by_edge) std::sort(e.begin(), e.end(), [](const Cross& a, const Cross& b) { return a.t < b.t; });
    bool in = false;
    P2 entry{0, 0};
    for (size_t k = 0; k < n; ++k) {
        const size_t i = (start + k) % n;
        if (!in) out.push_back(v[i]);
        for (const auto& x : by_edge[i]) {
            const P2 p = at(x);
            if (!in && x.entering) { out.push_back(p); entry = p; in = true; }
            else if (in && !x.entering) {
                float a0 = std::atan2(entry[1] - cy, entry[0] - cx), a1 = std::atan2(p[1] - cy, p[0] - cx);
                while (a1 >= a0) a1 -= 2 * kPi;  // clockwise from entry to exit
                const int steps = std::max(2, int((a0 - a1) / (kPi / 16)));
                for (int s = 1; s < steps; ++s) {
                    const float a = a0 + (a1 - a0) * float(s) / float(steps);
                    out.push_back({cx + r * std::cos(a), cy + r * std::sin(a)});
                }
                out.push_back(p);
                in = false;
            }
        }
    }
    return out.size() >= 3 ? out : v;
}
// Ear clipping: triangles (as point indices) covering a simple counter-clockwise polygon.
std::vector<std::array<size_t, 3>> triangulate(const std::vector<P2>& v) {
    std::vector<std::array<size_t, 3>> tris;
    std::vector<size_t> idx(v.size());
    for (size_t i = 0; i < v.size(); ++i) idx[i] = i;
    auto cr = [&](const P2& a, const P2& b, const P2& c) { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };
    size_t guard = 0;
    while (idx.size() > 3 && guard++ < 100000) {
        bool cut = false;
        for (size_t k = 0; k < idx.size(); ++k) {
            const size_t ia = idx[(k + idx.size() - 1) % idx.size()], ib = idx[k], ic = idx[(k + 1) % idx.size()];
            const P2 &a = v[ia], &b = v[ib], &c = v[ic];
            if (cr(a, b, c) <= 1e-7f) continue;  // reflex or flat
            bool empty = true;
            for (size_t m : idx) {
                if (m == ia || m == ib || m == ic) continue;
                const P2& p = v[m];
                if (cr(a, b, p) >= 0 && cr(b, c, p) >= 0 && cr(c, a, p) >= 0) { empty = false; break; }
            }
            if (!empty) continue;
            tris.push_back({ia, ib, ic});
            idx.erase(idx.begin() + std::ptrdiff_t(k));
            cut = true;
            break;
        }
        if (!cut) {  // a twisted drawing: take the next corner anyway so something is drawn
            tris.push_back({idx[idx.size() - 1], idx[0], idx[1]});
            idx.erase(idx.begin());
        }
    }
    if (idx.size() == 3) tris.push_back({idx[0], idx[1], idx[2]});
    return tris;
}
std::vector<Vertex> extrude_outline(const std::vector<P2>& v, float depth, Vec3 size) {
    std::vector<Vertex> out;
    const float h = depth / 2;
    auto uv = [&](const P2& p) { return Vec2{p[0] / std::max(size.x, 1.0f) + 0.5f, 0.5f - p[1] / std::max(size.y, 1.0f)}; };
    for (const auto& t : triangulate(v)) {
        const P2 &a = v[t[0]], &b = v[t[1]], &c = v[t[2]];
        tri(out, {a[0], a[1], h}, {b[0], b[1], h}, {c[0], c[1], h}, uv(a), uv(b), uv(c));      // front (+z)
        tri(out, {a[0], a[1], -h}, {c[0], c[1], -h}, {b[0], b[1], -h}, uv(a), uv(c), uv(b));   // back (-z)
    }
    float run = 0, total = 0;
    for (size_t i = 0; i < v.size(); ++i) {
        const P2& a = v[i]; const P2& b = v[(i + 1) % v.size()];
        total += std::hypot(b[0] - a[0], b[1] - a[1]);
    }
    for (size_t i = 0; i < v.size(); ++i) {
        const P2& a = v[i]; const P2& b = v[(i + 1) % v.size()];
        const float len = std::hypot(b[0] - a[0], b[1] - a[1]);
        if (len < 1e-5f) continue;
        const float u0 = run / std::max(total, 1.0f), u1 = (run + len) / std::max(total, 1.0f);
        run += len;
        // counter-clockwise outline: outward is to the right of a->b
        tri(out, {a[0], a[1], -h}, {b[0], b[1], -h}, {b[0], b[1], h}, {u0, 1}, {u1, 1}, {u1, 0});
        tri(out, {a[0], a[1], -h}, {b[0], b[1], h}, {a[0], a[1], h}, {u0, 1}, {u1, 0}, {u0, 0});
    }
    return out;
}
}  // namespace

namespace {
// The outline moved in by s (counter-clockwise: inward is to the left of each edge), corners mitred (capped).
std::vector<P2> inset_outline(const std::vector<P2>& v, float s) {
    const size_t n = v.size();
    std::vector<P2> out(n);
    for (size_t i = 0; i < n; ++i) {
        const P2 &a = v[(i + n - 1) % n], &b = v[i], &c = v[(i + 1) % n];
        auto inward = [](const P2& p, const P2& q) {
            const float dx = q[0] - p[0], dy = q[1] - p[1], l = std::max(std::hypot(dx, dy), 1e-6f);
            return P2{-dy / l, dx / l};
        };
        const P2 n1 = inward(a, b), n2 = inward(b, c);
        const float k = 1.0f + n1[0] * n2[0] + n1[1] * n2[1];
        P2 m = k > 1e-3f ? P2{(n1[0] + n2[0]) / k, (n1[1] + n2[1]) / k} : n1;
        const float ml = std::hypot(m[0], m[1]);
        if (ml > 2.5f) { m[0] *= 2.5f / ml; m[1] *= 2.5f / ml; }
        out[i] = {b[0] + m[0] * s, b[1] + m[1] * s};
    }
    return out;
}
bool simple_outline(const std::vector<P2>& v) {  // counter-clockwise, no edge crossing another
    if (v.size() < 3 || area2(v) <= 0) return false;
    auto cr = [](const P2& a, const P2& b, const P2& c) { return (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0]); };
    const size_t n = v.size();
    for (size_t i = 0; i < n; ++i)
        for (size_t j = i + 2; j < n; ++j) {
            if (i == 0 && j == n - 1) continue;
            const P2 &a = v[i], &b = v[(i + 1) % n], &c = v[j], &d = v[(j + 1) % n];
            if (cr(a, b, c) * cr(a, b, d) < 0 && cr(c, d, a) * cr(c, d, b) < 0) return false;
        }
    return true;
}
}  // namespace

// Outlines with rounded edges: the face(s) given (1 the +z face, 2 the -z face, 3 both) turn down to the side wall
// in a quarter round of radius r (steps rings), so panels read like pressed metal and two panels side by side show a
// soft seam. r shrinks where the drawing is too tight for it (none at all if it still doesn't fit).
static std::vector<Vertex> extrude_outline_round(const std::vector<P2>& v, float depth, Vec3 size, float r, int steps, int faces) {
    const float h = depth / 2;
    r = std::min(r, h * (faces == 3 ? 0.95f : 1.9f));
    std::vector<P2> inner;
    for (int tries = 0; tries < 4 && r > 0.05f; ++tries, r *= 0.5f) {
        inner = inset_outline(v, r);
        if (simple_outline(inner)) break;
        inner.clear();
    }
    if (inner.empty() || r <= 0.05f) return extrude_outline(v, depth, size);
    steps = std::clamp(steps, 1, 8);
    struct Ring { std::vector<P2> pts; float z, vv; };
    std::vector<Ring> rings;  // from the -z face to the +z face
    auto ring_at = [&](float th, bool top) {
        const float in = r * (1 - std::cos(th)), dz = r * std::sin(th);
        Ring g{in < 1e-4f ? v : inset_outline(v, in), top ? h - r + dz : -(h - r + dz), 0};
        return g;
    };
    if (faces & 2) for (int k = steps; k >= 0; --k) rings.push_back(ring_at(0.5f * kPi * float(k) / float(steps), false));
    else rings.push_back({v, -h, 0});
    if (faces & 1) for (int k = 0; k <= steps; ++k) rings.push_back(ring_at(0.5f * kPi * float(k) / float(steps), true));
    else rings.push_back({v, h, 0});
    for (size_t i = 0; i < rings.size(); ++i) rings[i].vv = 1.0f - float(i) / float(rings.size() - 1);
    std::vector<Vertex> out;
    auto uv = [&](const P2& p) { return Vec2{p[0] / std::max(size.x, 1.0f) + 0.5f, 0.5f - p[1] / std::max(size.y, 1.0f)}; };
    const std::vector<P2>& top = rings.back().pts;
    const std::vector<P2>& bot = rings.front().pts;
    for (const auto& t : triangulate(top)) {
        const P2 &a = top[t[0]], &b = top[t[1]], &c = top[t[2]];
        tri(out, {a[0], a[1], h}, {b[0], b[1], h}, {c[0], c[1], h}, uv(a), uv(b), uv(c));
    }
    for (const auto& t : triangulate(bot)) {
        const P2 &a = bot[t[0]], &b = bot[t[1]], &c = bot[t[2]];
        tri(out, {a[0], a[1], -h}, {c[0], c[1], -h}, {b[0], b[1], -h}, uv(a), uv(c), uv(b));
    }
    float total = 0;
    for (size_t i = 0; i < v.size(); ++i) total += std::hypot(v[(i + 1) % v.size()][0] - v[i][0], v[(i + 1) % v.size()][1] - v[i][1]);
    for (size_t g = 0; g + 1 < rings.size(); ++g) {
        const Ring &lo = rings[g], &hi = rings[g + 1];
        if (std::abs(hi.z - lo.z) < 1e-5f && lo.pts == hi.pts) continue;
        float run = 0;
        for (size_t i = 0; i < v.size(); ++i) {
            const size_t j = (i + 1) % v.size();
            const float len = std::hypot(v[j][0] - v[i][0], v[j][1] - v[i][1]);
            if (len < 1e-5f) continue;
            const float u0 = run / std::max(total, 1.0f), u1 = (run + len) / std::max(total, 1.0f);
            run += len;
            const Vec3 a0{lo.pts[i][0], lo.pts[i][1], lo.z}, b0{lo.pts[j][0], lo.pts[j][1], lo.z},
                       a1{hi.pts[i][0], hi.pts[i][1], hi.z}, b1{hi.pts[j][0], hi.pts[j][1], hi.z};
            auto ok = [](Vec3 p, Vec3 q, Vec3 w) { Vec3 x = cross(q - p, w - p); return dot(x, x) > 1e-12f; };
            if (ok(a0, b0, b1)) tri(out, a0, b0, b1, {u0, lo.vv}, {u1, lo.vv}, {u1, hi.vv});
            if (ok(a0, b1, a1)) tri(out, a0, b1, a1, {u0, lo.vv}, {u1, hi.vv}, {u0, hi.vv});
        }
    }
    return out;
}

void fit_outline_size(MPiece& p) {
    if (p.points.empty()) return;
    float lx = 1e9f, hx = -1e9f, ly = 1e9f, hy = -1e9f;
    for (const auto& q : p.points) { lx = std::min(lx, q[0]); hx = std::max(hx, q[0]); ly = std::min(ly, q[1]); hy = std::max(hy, q[1]); }
    p.size.x = std::max(1.0f, hx - lx);
    p.size.y = std::max(1.0f, hy - ly);
}

void fit_tube_size(MPiece& p) {
    if (p.path.empty()) return;
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (const auto& q : p.path)
        for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], q[size_t(k)]); hi[k] = std::max(hi[k], q[size_t(k)]); }
    const float t = std::max(p.thick, kMinPieceSize);
    p.size = {hi[0] - lo[0] + t, hi[1] - lo[1] + t, hi[2] - lo[2] + t};
}

void stretch_tube(MPiece& p, int axis, float new_size) {
    if (axis < 0 || axis > 2 || p.path.empty()) return;
    fit_tube_size(p);
    const float t = std::max(p.thick, kMinPieceSize);
    const float old = (axis == 0 ? p.size.x : axis == 1 ? p.size.y : p.size.z) - t;
    const float want = std::max(0.0f, new_size - t);
    if (old < 1e-3f) return;  // a flat path can't be stretched across its flat side
    const float k = want / old;
    for (auto& q : p.path) q[size_t(axis)] *= k;
    fit_tube_size(p);
}

void stretch_outline(MPiece& p, int axis, float new_size) {
    if (axis > 1 || p.points.empty()) return;
    fit_outline_size(p);
    const float old = axis == 0 ? p.size.x : p.size.y;
    const float k = std::max(1.0f, new_size) / std::max(old, 1e-3f);
    for (auto& q : p.points) q[size_t(axis)] *= k;
    for (auto& c : p.cuts) c[size_t(axis)] *= k;  // the cut keeps its radius
    fit_outline_size(p);
}

namespace {
using Sec = std::array<float, 6>;
Sec lerp_sec(const Sec& a, const Sec& b, float t) {
    Sec s{};
    for (size_t k = 0; k < 6; ++k) s[k] = a[k] + (b[k] - a[k]) * t;
    return s;
}
// One cross-section as a ring of (z, y) points: a trapezoid with rounded corners, the same count for every section.
constexpr int kCornerSteps = 4;
constexpr int kSideSteps = 5;  // points along each straight side of a bulged / bowed shell's cross-section
// bulge: the right and left sides bow out as a parabola; bow: the top bows up and the bottom down (a crowned roof
// or hood). Each at most 12% of its side's length; with either set every section has the extra points.
std::vector<P2> section_ring(const Sec& s, float bulge = 0, float bow = 0) {
    const float y0 = s[1], y1 = s[2], w0 = s[3], w1 = s[4];
    const float h = y1 - y0;
    const float r = std::max(0.01f, std::clamp(s[5], 0.0f, 1.0f) * 0.5f * std::min({h, 2 * w0, 2 * w1}));
    // corners going round: bottom right (+z), top right, top left, bottom left; each a quarter (roughly) round
    struct C { float z, y, a0; };
    const C cs[4] = {{w0 - r, y0 + r, -kPi / 2}, {w1 - r, y1 - r, 0}, {-(w1 - r), y1 - r, kPi / 2}, {-(w0 - r), y0 + r, kPi}};
    std::vector<P2> ring;
    auto side = [&](const P2 a, const P2 b, float amount, P2 out) {  // by value: ring grows below
        const float len = std::hypot(b[0] - a[0], b[1] - a[1]);
        const float d = std::clamp(amount, -0.12f * len, 0.12f * len);
        for (int k = 1; k <= kSideSteps; ++k) {
            const float t = float(k) / float(kSideSteps + 1), f = d * 4 * t * (1 - t);
            ring.push_back({a[0] + (b[0] - a[0]) * t + out[0] * f, a[1] + (b[1] - a[1]) * t + out[1] * f});
        }
    };
    auto start = [&](int ci) { const C& n = cs[ci % 4]; return P2{n.z + r * std::cos(n.a0), n.y + r * std::sin(n.a0)}; };
    for (int ci = 0; ci < 4; ++ci) {
        const C& c = cs[ci];
        for (int k = 0; k <= kCornerSteps; ++k) {
            const float a = c.a0 + (kPi / 2) * float(k) / float(kCornerSteps);
            ring.push_back({c.z + r * std::cos(a), c.y + r * std::sin(a)});
        }
        const bool sides = ci == 0 || ci == 2;  // after corners 0 and 2 come the right and left sides
        if (sides && bulge != 0) side(ring.back(), start(ci + 1), bulge, {ci == 0 ? 1.0f : -1.0f, 0});
        if (!sides && bow != 0) side(ring.back(), start(ci + 1), bow, {0, ci == 1 ? 1.0f : -1.0f});  // top, bottom
    }
    return ring;
}
}  // namespace

std::vector<std::array<float, 6>> shell_sections(const MPiece& p) {
    std::vector<Sec> s = p.sections;
    std::sort(s.begin(), s.end(), [](const Sec& a, const Sec& b) { return a[0] < b[0]; });
    if (!p.smooth || s.size() < 3) return s;
    // Smooth: 3 extra sections between each pair, on a Catmull-Rom curve through the sections.
    std::vector<Sec> out;
    for (size_t i = 0; i + 1 < s.size(); ++i) {
        const Sec& p0 = s[i == 0 ? 0 : i - 1]; const Sec& p1 = s[i]; const Sec& p2 = s[i + 1]; const Sec& p3 = s[std::min(i + 2, s.size() - 1)];
        for (int k = 0; k < 4; ++k) {
            const float t = float(k) / 4, t2 = t * t, t3 = t2 * t;
            Sec q{};
            for (size_t m = 0; m < 6; ++m)
                q[m] = 0.5f * ((2 * p1[m]) + (-p0[m] + p2[m]) * t + (2 * p0[m] - 5 * p1[m] + 4 * p2[m] - p3[m]) * t2 +
                               (-p0[m] + 3 * p1[m] - 3 * p2[m] + p3[m]) * t3);
            if (k > 0) q[0] = p1[0] + (p2[0] - p1[0]) * t;  // keep the spacing even along the car
            q[2] = std::max(q[2], q[1] + 0.5f); q[3] = std::max(q[3], 0.5f); q[4] = std::max(q[4], 0.5f); q[5] = std::clamp(q[5], 0.0f, 1.0f);
            out.push_back(q);
        }
    }
    out.push_back(s.back());
    return out;
}

void fit_shell_size(MPiece& p) {
    if (p.sections.empty()) return;
    float lx = 1e9f, hx = -1e9f, ly = 1e9f, hy = -1e9f, hz = 0;
    for (const auto& s : p.sections) {
        lx = std::min(lx, s[0]); hx = std::max(hx, s[0]); ly = std::min(ly, s[1]); hy = std::max(hy, s[2]);
        hz = std::max({hz, s[3], s[4]});
    }
    p.size = {std::max(1.0f, hx - lx), std::max(1.0f, hy - ly), std::max(1.0f, 2 * hz)};
}

void stretch_shell(MPiece& p, int axis, float new_size) {
    if (p.sections.empty()) return;
    fit_shell_size(p);
    const float old = axis == 0 ? p.size.x : axis == 1 ? p.size.y : p.size.z;
    const float k = std::max(1.0f, new_size) / std::max(old, 1e-3f);
    for (auto& s : p.sections) {
        if (axis == 0) s[0] *= k;
        else if (axis == 1) { s[1] *= k; s[2] *= k; }
        else { s[3] *= k; s[4] *= k; }
    }
    fit_shell_size(p);
}

std::vector<std::array<float, 2>> outline_shape(const MPiece& p) {
    std::vector<P2> v = p.points;
    if (v.size() < 3) return v;
    if (area2(v) < 0) std::reverse(v.begin(), v.end());
    if (p.smooth) v = chaikin(v, 2);
    for (const auto& c : p.cuts) v = cut_circle(v, c[0], c[1], c[2]);
    return v;
}

namespace {
// Splits every triangle in 4, `levels` times. New corners on an inside edge are bent out onto the smooth surface the
// corner normals describe (Phong tessellation, 3/4 strength); edges on the piece's rim or along a crease (where the
// two sides' normals differ) stay straight, so the piece's outline and its seams with other pieces never open.
std::vector<Vertex> phong_split(std::vector<Vertex> v, int levels) {
    using Key = std::array<int, 3>;
    auto key = [](const float* p) { return Key{int(std::lround(p[0] * 256)), int(std::lround(p[1] * 256)), int(std::lround(p[2] * 256))}; };
    for (int level = 0; level < levels; ++level) {
        // Each edge's corner normals, as seen by every triangle that has it.
        struct EdgeInfo { int uses = 0; bool crease = false; Vec3 na, nb; bool has = false; };
        std::map<std::pair<Key, Key>, EdgeInfo> edges;
        std::map<Key, Vec3> avg;
        auto nrm = [](const Vertex& x) { return Vec3{x.normal[0], x.normal[1], x.normal[2]}; };
        for (size_t t = 0; t + 2 < v.size(); t += 3)
            for (int e = 0; e < 3; ++e) {
                const Vertex& a = v[t + size_t(e)];
                const Vertex& b = v[t + size_t((e + 1) % 3)];
                Key ka = key(a.pos), kb = key(b.pos);
                Vec3 na = nrm(a), nb = nrm(b);
                if (kb < ka) { std::swap(ka, kb); std::swap(na, nb); }
                EdgeInfo& ei = edges[{ka, kb}];
                ++ei.uses;
                if (!ei.has) { ei.na = na; ei.nb = nb; ei.has = true; }
                else if (dot(ei.na, na) < 0.999f || dot(ei.nb, nb) < 0.999f) ei.crease = true;
                avg[key(a.pos)] = avg[key(a.pos)] + na;
            }
        for (auto& [k, n] : avg) n = length(n) > 1e-6f ? normalize(n) : Vec3{0, 1, 0};
        auto mid = [&](const Vertex& a, const Vertex& b) {
            Vertex m;
            for (int i = 0; i < 3; ++i) m.pos[i] = (a.pos[i] + b.pos[i]) / 2;
            for (int i = 0; i < 2; ++i) m.uv[i] = (a.uv[i] + b.uv[i]) / 2;
            Vec3 n = nrm(a) + nrm(b);
            n = length(n) > 1e-6f ? normalize(n) : nrm(a);
            m.normal[0] = n.x; m.normal[1] = n.y; m.normal[2] = n.z;
            Key ka = key(a.pos), kb = key(b.pos);
            if (kb < ka) std::swap(ka, kb);
            const EdgeInfo& ei = edges[{ka, kb}];
            if (ei.uses == 2 && !ei.crease) {
                const Vec3 pa{a.pos[0], a.pos[1], a.pos[2]}, pb{b.pos[0], b.pos[1], b.pos[2]}, p{m.pos[0], m.pos[1], m.pos[2]};
                const Vec3 na = avg[key(a.pos)], nb = avg[key(b.pos)];
                const Vec3 qa = p - na * dot(p - pa, na), qb = p - nb * dot(p - pb, nb);
                const Vec3 q = p * 0.25f + (qa + qb) * 0.375f;
                m.pos[0] = q.x; m.pos[1] = q.y; m.pos[2] = q.z;
            }
            return m;
        };
        std::vector<Vertex> out;
        out.reserve(v.size() * 4);
        for (size_t t = 0; t + 2 < v.size(); t += 3) {
            const Vertex &a = v[t], &b = v[t + 1], &c = v[t + 2];
            const Vertex ab = mid(a, b), bc = mid(b, c), ca = mid(c, a);
            for (const Vertex* q : {&a, &ab, &ca, &ab, &b, &bc, &ca, &bc, &c, &ab, &bc, &ca}) out.push_back(*q);
        }
        v = std::move(out);
    }
    return v;
}

Vec3 mesh_scale(const MPiece& p) {
    auto f = [](float size, float base) { return base > 0.5f ? std::max(size, 0.01f) / base : 1.0f; };
    return {f(p.size.x, p.base.x), f(p.size.y, p.base.y), f(p.size.z, p.base.z)};
}

// The closest point to p on triangle abc, as weights of a, b, c (Ericson, Real-Time Collision Detection 5.1.5).
std::array<float, 3> closest_weights(Vec3 p, Vec3 a, Vec3 b, Vec3 c) {
    const Vec3 ab = b - a, ac = c - a, ap = p - a;
    const float d1 = dot(ab, ap), d2 = dot(ac, ap);
    if (d1 <= 0 && d2 <= 0) return {1, 0, 0};
    const Vec3 bp = p - b;
    const float d3 = dot(ab, bp), d4 = dot(ac, bp);
    if (d3 >= 0 && d4 <= d3) return {0, 1, 0};
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) { const float t = d1 / (d1 - d3); return {1 - t, t, 0}; }
    const Vec3 cp = p - c;
    const float d5 = dot(ab, cp), d6 = dot(ac, cp);
    if (d6 >= 0 && d5 <= d6) return {0, 0, 1};
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) { const float t = d2 / (d2 - d6); return {1 - t, 0, t}; }
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) { const float t = (d4 - d3) / ((d4 - d3) + (d5 - d6)); return {0, 1 - t, t}; }
    const float den = 1.0f / (va + vb + vc);
    const float w1 = vb * den, w2 = vc * den;
    return {1 - w1 - w2, w1, w2};
}

// A new piece that joined an original piece's node wears that piece's look: each triangle goes with the original
// piece closest to it, and every corner takes the picture spot of the closest point on that piece.
struct SkinSource { const MPiece* piece; std::vector<Vertex> tris; };
std::vector<SkinSource> skin_sources(const ModelDoc& doc, const std::string& node) {
    std::vector<SkinSource> out;
    for (const auto& q : doc.pieces)
        if (q.shape == Shape::mesh && piece_node(q) == node) {
            SkinSource s{&q, {}};
            for (auto& t : shape_triangles(q)) s.tris.insert(s.tris.end(), t.begin(), t.end());
            if (!s.tris.empty()) out.push_back(std::move(s));
        }
    return out;
}
std::vector<std::pair<const MPiece*, std::vector<Vertex>>> apply_skin(const std::vector<Vertex>& tris,
                                                                      const std::vector<SkinSource>& srcs) {
    std::vector<std::pair<const MPiece*, std::vector<Vertex>>> out;
    if (srcs.empty()) return out;
    for (const auto& s : srcs) out.push_back({s.piece, {}});
    auto P = [](const Vertex& x) { return Vec3{x.pos[0], x.pos[1], x.pos[2]}; };
    auto nearest = [&](Vec3 p, size_t& si, size_t& ti, std::array<float, 3>& w) {
        float best = 1e30f;
        for (size_t k = 0; k < srcs.size(); ++k)
            for (size_t t = 0; t + 2 < srcs[k].tris.size(); t += 3) {
                const Vec3 a = P(srcs[k].tris[t]), b = P(srcs[k].tris[t + 1]), c = P(srcs[k].tris[t + 2]);
                const auto ww = closest_weights(p, a, b, c);
                const Vec3 q = a * ww[0] + b * ww[1] + c * ww[2];
                const float d = dot(q - p, q - p);
                if (d < best) { best = d; si = k; ti = t; w = ww; }
            }
    };
    for (size_t t = 0; t + 2 < tris.size(); t += 3) {
        size_t si = 0, ti = 0;
        std::array<float, 3> w{};
        nearest((P(tris[t]) + P(tris[t + 1]) + P(tris[t + 2])) * (1.0f / 3), si, ti, w);
        const auto& src = srcs[si].tris;
        for (int k = 0; k < 3; ++k) {
            Vertex v = tris[t + size_t(k)];
            // the corner's own closest point, on the triangles of the same original piece
            size_t ck = si, ct = ti;
            std::array<float, 3> cw{};
            float best = 1e30f;
            for (size_t u = 0; u + 2 < src.size(); u += 3) {
                const Vec3 a = P(src[u]), b = P(src[u + 1]), c = P(src[u + 2]);
                const auto ww = closest_weights(P(v), a, b, c);
                const Vec3 q = a * ww[0] + b * ww[1] + c * ww[2];
                const float d = dot(q - P(v), q - P(v));
                if (d < best) { best = d; ct = u; cw = ww; }
            }
            (void)ck;
            for (int i = 0; i < 2; ++i) v.uv[i] = src[ct].uv[i] * cw[0] + src[ct + 1].uv[i] * cw[1] + src[ct + 2].uv[i] * cw[2];
            out[si].second.push_back(v);
        }
    }
    return out;
}
}  // namespace

namespace {
// Curved outlines (bulge / bow): the drawing's edges get extra points so no edge crosses more than one band of
// height (hy) or length (hx); each face's triangles are then split along their inner edges (both triangles on an
// edge at once, so no cracks) until every edge fits a band; the extruded piece is then bent out as a whole.
std::vector<P2> densify_outline(const std::vector<P2>& v, float hx, float hy) {
    std::vector<P2> out;
    for (size_t i = 0; i < v.size(); ++i) {
        const P2& a = v[i]; const P2& b = v[(i + 1) % v.size()];
        out.push_back(a);
        const int n = std::min(64, std::max(int(std::ceil(std::abs(b[0] - a[0]) / hx - 1e-3f)), int(std::ceil(std::abs(b[1] - a[1]) / hy - 1e-3f))));
        for (int k = 1; k < n; ++k) out.push_back({a[0] + (b[0] - a[0]) * float(k) / float(n), a[1] + (b[1] - a[1]) * float(k) / float(n)});
    }
    return out;
}
}  // namespace

namespace {
// Lawson flips (12.35): every inside edge whose two triangles break the empty-circle rule is turned to the other
// diagonal of their quad (when the quad is convex), so ear-clipped fans and long slivers become near-even triangles.
// The rim (edges with one triangle) never changes, so the face still meets the piece's walls and rounded rim.
void delaunay_flips(const std::vector<P2>& pts, std::vector<std::array<size_t, 3>>& tris) {
    auto cr = [&](size_t a, size_t b, size_t c) {
        return (double(pts[b][0]) - pts[a][0]) * (double(pts[c][1]) - pts[a][1]) - (double(pts[b][1]) - pts[a][1]) * (double(pts[c][0]) - pts[a][0]);
    };
    auto in_circle = [&](size_t a, size_t b, size_t c, size_t d) {  // d strictly inside the circle through a, b, c (ccw)
        const double ax = pts[a][0] - double(pts[d][0]), ay = pts[a][1] - double(pts[d][1]);
        const double bx = pts[b][0] - double(pts[d][0]), by = pts[b][1] - double(pts[d][1]);
        const double cx = pts[c][0] - double(pts[d][0]), cy = pts[c][1] - double(pts[d][1]);
        const double det = (ax * ax + ay * ay) * (bx * cy - cx * by) - (bx * bx + by * by) * (ax * cy - cx * ay) +
                           (cx * cx + cy * cy) * (ax * by - bx * ay);
        const double scale = (ax * ax + ay * ay + bx * bx + by * by + cx * cx + cy * cy);
        return det > 1e-9 * scale * scale;
    };
    for (int pass = 0; pass < 64; ++pass) {
        std::map<std::pair<size_t, size_t>, std::vector<std::pair<size_t, int>>> edges;  // edge -> (triangle, corner)
        for (size_t t = 0; t < tris.size(); ++t)
            for (int k = 0; k < 3; ++k) {
                const size_t a = tris[t][k], b = tris[t][(k + 1) % 3];
                edges[{std::min(a, b), std::max(a, b)}].push_back({t, k});
            }
        std::vector<char> used(tris.size(), 0);
        bool any = false;
        for (const auto& [e, ts] : edges) {
            if (ts.size() != 2 || used[ts[0].first] || used[ts[1].first]) continue;
            auto& t1 = tris[ts[0].first];
            auto& t2 = tris[ts[1].first];
            const size_t a = t1[ts[0].second], b = t1[(ts[0].second + 1) % 3], c = t1[(ts[0].second + 2) % 3];
            const size_t d = t2[(ts[1].second + 2) % 3];  // t2 runs b, a, d
            if (t2[ts[1].second] != b || t2[(ts[1].second + 1) % 3] != a) continue;  // mixed winding: leave it
            if (cr(a, b, c) <= 0 || !in_circle(a, b, c, d)) continue;
            if (cr(a, d, c) <= 1e-9 || cr(d, b, c) <= 1e-9) continue;  // the quad a d b c is not convex
            t1 = {a, d, c};
            t2 = {d, b, c};
            used[ts[0].first] = used[ts[1].first] = 1;
            any = true;
        }
        if (!any) break;
    }
}
// Splits inside edges longer than h (or crossing more than one band hx / hy) at their middles, both triangles at
// once, re-flipping after every round, until the face is covered by even triangles about h across.
void even_face(std::vector<P2>& pts, std::vector<std::array<size_t, 3>>& tris, float h, float hx, float hy) {
    delaunay_flips(pts, tris);
    auto bad = [&](size_t a, size_t b) {
        const float dx = std::abs(pts[a][0] - pts[b][0]), dy = std::abs(pts[a][1] - pts[b][1]);
        return dx > hx * 1.01f || dy > hy * 1.01f || dx * dx + dy * dy > h * h * 1.02f;
    };
    for (int pass = 0; pass < 32 && tris.size() < 6000; ++pass) {
        std::vector<std::pair<float, std::pair<size_t, size_t>>> todo;
        std::map<std::pair<size_t, size_t>, std::vector<size_t>> edges;
        for (size_t t = 0; t < tris.size(); ++t)
            for (int k = 0; k < 3; ++k) {
                const size_t a = tris[t][k], b = tris[t][(k + 1) % 3];
                edges[{std::min(a, b), std::max(a, b)}].push_back(t);
            }
        for (const auto& [e, ts] : edges)
            if (ts.size() == 2 && bad(e.first, e.second))
                todo.push_back({std::hypot(pts[e.first][0] - pts[e.second][0], pts[e.first][1] - pts[e.second][1]), e});
        if (todo.empty()) break;
        std::sort(todo.begin(), todo.end(), [](const auto& x, const auto& y) { return x.first > y.first; });  // longest first
        std::vector<char> used(tris.size(), 0);
        std::vector<std::array<size_t, 3>> add;
        for (const auto& [len, e] : todo) {
            const auto& ts = edges[e];
            if (used[ts[0]] || used[ts[1]]) continue;
            const size_t m = pts.size();
            pts.push_back({(pts[e.first][0] + pts[e.second][0]) / 2, (pts[e.first][1] + pts[e.second][1]) / 2});
            for (size_t t : ts) {
                auto& tr = tris[t];
                int k = 0;
                while (k < 3 && !((tr[k] == e.first && tr[(k + 1) % 3] == e.second) || (tr[k] == e.second && tr[(k + 1) % 3] == e.first))) ++k;
                if (k == 3) continue;
                const size_t p0 = tr[k], p1 = tr[(k + 1) % 3], o = tr[(k + 2) % 3];
                tr = {p0, m, o};
                add.push_back({m, p1, o});
                used[t] = 1;
            }
        }
        tris.insert(tris.end(), add.begin(), add.end());
        delaunay_flips(pts, tris);
    }
}
// The bend of a curved outline (MPiece bulge / bow) in the piece's own space: how far a point of the drawing at
// (x, y) moves out along the piece's z, and the slope of that move, so the faces' normals can be the curved
// surface's own instead of an average of its flat triangles.
struct BulgeField {
    float sgn = 1, ym = 0, yh = 1, xm = 0, xh = 1, bulge = 0, bow = 0;
    float at(float x, float y) const {
        const float sy = std::clamp((y - ym) / yh, -1.0f, 1.0f), sx = std::clamp((x - xm) / xh, -1.0f, 1.0f);
        return sgn * (bulge * (1 - sy * sy) + bow * (1 - sx * sx));
    }
    std::array<float, 2> slope(float x, float y) const {  // d(at)/dx, d(at)/dy
        const float sy = (y - ym) / yh, sx = (x - xm) / xh;
        return {std::abs(sx) < 1 ? sgn * bow * -2 * sx / xh : 0.0f, std::abs(sy) < 1 ? sgn * bulge * -2 * sy / yh : 0.0f};
    }
};
struct BulgeBox { float by0, by1, bx0, bx1; };
BulgeBox bulge_box(const MPiece& p, const std::vector<P2>& v) {
    float lx = 1e9f, hxx = -1e9f, ly = 1e9f, hyy = -1e9f;
    for (const auto& q : v) { lx = std::min(lx, q[0]); hxx = std::max(hxx, q[0]); ly = std::min(ly, q[1]); hyy = std::max(hyy, q[1]); }
    return {p.bulge_y[0] != p.bulge_y[1] ? std::min(p.bulge_y[0], p.bulge_y[1]) : ly,
            p.bulge_y[0] != p.bulge_y[1] ? std::max(p.bulge_y[0], p.bulge_y[1]) : hyy,
            p.bow_x[0] != p.bow_x[1] ? std::min(p.bow_x[0], p.bow_x[1]) : lx,
            p.bow_x[0] != p.bow_x[1] ? std::max(p.bow_x[0], p.bow_x[1]) : hxx};
}
BulgeField bulge_field(const MPiece& p, const BulgeBox& b) {
    const Vec3 zdir = piece_rot(p) * Vec3{0, 0, 1};
    BulgeField f;
    f.sgn = std::abs(p.pos.z) < 1.0f || zdir.z * p.pos.z >= 0 ? 1.0f : -1.0f;
    f.ym = (b.by0 + b.by1) / 2; f.yh = std::max((b.by1 - b.by0) / 2, 0.5f);
    f.xm = (b.bx0 + b.bx1) / 2; f.xh = std::max((b.bx1 - b.bx0) / 2, 0.5f);
    f.bulge = p.bulge; f.bow = p.bow;
    return f;
}
}  // namespace

static std::vector<Vertex> bulged_outline(const MPiece& p) {
    std::vector<P2> v = outline_shape(p);
    if (v.size() < 3) return {};
    const BulgeBox bb = bulge_box(p, v);
    float lx = 1e9f, hxx = -1e9f, ly = 1e9f, hyy = -1e9f;
    for (const auto& q : v) { lx = std::min(lx, q[0]); hxx = std::max(hxx, q[0]); ly = std::min(ly, q[1]); hyy = std::max(hyy, q[1]); }
    const float hy = p.bulge != 0 ? std::max(1.5f, (bb.by1 - bb.by0) / 10) : 1e9f;
    const float hx = p.bow != 0 ? std::max(3.0f, (bb.bx1 - bb.bx0) / 16) : 1e9f;
    // 12.35: the outward face is cut into even triangles about h across (it was split only where an edge crossed a
    // band, which left ear-clipped fans and slivers: lumpy normals and streaky shading on doors and fenders)
    const float h = std::clamp(std::max(hxx - lx, hyy - ly) / 12, 3.0f, 8.0f);
    v = densify_outline(v, std::min(std::max(hx, 3.0f), h), std::min(hy, h));
    // the piece as an unbulged outline from the denser drawing, then its flat faces cut again finer
    std::vector<Vertex> out;
    const float depth = std::max(p.size.z, 1.0f);
    {
        const Vec3 zdir = piece_rot(p) * Vec3{0, 0, 1};
        const int faces = std::abs(p.pos.z) < 1.0f || std::abs(zdir.z) < 0.3f ? 3 : zdir.z * p.pos.z > 0 ? 1 : 2;
        out = p.edge > 0.01f ? extrude_outline_round(v, depth, p.size, p.edge, p.steps > 0 ? p.steps : 2, faces)
                             : extrude_outline(v, depth, p.size);
    }
    // re-cut the flat faces: every triangle whose normal is along z is replaced by the split triangulation of its face
    std::vector<Vertex> keep;
    for (size_t i = 0; i + 2 < out.size(); i += 3) {
        if (std::abs(out[i].normal[2]) > 0.999f && std::abs(out[i].pos[2] - out[i + 1].pos[2]) < 1e-4f &&
            std::abs(out[i].pos[2] - out[i + 2].pos[2]) < 1e-4f && std::abs(std::abs(out[i].pos[2]) - depth / 2) < 1e-3f)
            continue;
        keep.insert(keep.end(), out.begin() + std::ptrdiff_t(i), out.begin() + std::ptrdiff_t(i + 3));
    }
    // the face outlines are the rim rings at +-depth/2: rebuild them as extrude_outline_round does
    auto face_ring = [&](bool top) -> std::vector<P2> {
        if (p.edge <= 0.01f) return v;
        const Vec3 zdir = piece_rot(p) * Vec3{0, 0, 1};
        const int faces = std::abs(p.pos.z) < 1.0f || std::abs(zdir.z) < 0.3f ? 3 : zdir.z * p.pos.z > 0 ? 1 : 2;
        if (!(faces & (top ? 1 : 2))) return v;
        // the face's own edge: the drawing moved in by the rounding, as extrude_outline_round finds it
        std::vector<P2> ring;
        float r = std::min(p.edge, depth / 2 * (faces == 3 ? 0.95f : 1.9f));
        for (int tries = 0; tries < 4 && r > 0.05f; ++tries, r *= 0.5f) {
            ring = inset_outline(v, r);
            if (simple_outline(ring)) break;
            ring.clear();
        }
        if (ring.empty() || r <= 0.05f) return v;
        return ring;
    };
    auto uvf = [&](const P2& a) { return Vec2{a[0] / std::max(p.size.x, 1.0f) + 0.5f, 0.5f - a[1] / std::max(p.size.y, 1.0f)}; };
    const Vec3 zd = piece_rot(p) * Vec3{0, 0, 1};
    const int outer = std::abs(p.pos.z) < 1.0f || std::abs(zd.z) < 0.3f ? 3 : zd.z * p.pos.z > 0 ? 1 : 2;
    for (int top = 0; top < 2; ++top) {
        std::vector<P2> pts = face_ring(top == 1);
        auto tris = triangulate(pts);
        if (outer & (top ? 1 : 2)) even_face(pts, tris, h, hx, hy);  // the face toward the car's middle stays coarse
        const float z = top ? depth / 2 : -depth / 2;
        for (const auto& t : tris) {
            const P2 &a = pts[t[0]], &b = pts[t[1]], &c = pts[t[2]];
            if (top) tri(keep, {a[0], a[1], z}, {b[0], b[1], z}, {c[0], c[1], z}, uvf(a), uvf(b), uvf(c));
            else tri(keep, {a[0], a[1], z}, {c[0], c[1], z}, {b[0], b[1], z}, uvf(a), uvf(c), uvf(b));
        }
    }
    // bend out: toward the side away from the car's middle line
    const BulgeField f = bulge_field(p, bb);
    for (auto& x : keep) x.pos[2] += f.at(x.pos[0], x.pos[1]);
    for (size_t i = 0; i + 2 < keep.size(); i += 3) {
        const Vec3 a{keep[i].pos[0], keep[i].pos[1], keep[i].pos[2]}, b{keep[i + 1].pos[0], keep[i + 1].pos[1], keep[i + 1].pos[2]},
                   c{keep[i + 2].pos[0], keep[i + 2].pos[1], keep[i + 2].pos[2]};
        Vec3 n = cross(b - a, c - a);
        if (dot(n, n) < 1e-12f) continue;
        n = normalize(n);
        for (size_t k = 0; k < 3; ++k) { keep[i + k].normal[0] = n.x; keep[i + k].normal[1] = n.y; keep[i + k].normal[2] = n.z; }
    }
    return keep;
}

// Smooth curved outlines (12.35): the triangles of both faces get the curved surface's own normals, worked out from
// the bend, instead of an average of their neighbors. Panels side by side on one curved side (the same car-space
// bulge and bow ranges) then have the same normal on both sides of their seam, so a reflection runs straight across
// a door gap, and no triangle pattern shows in the shading. Walls and rounded rims keep their smoothed normals.
static void bulge_normals(const MPiece& p, std::vector<Vertex>& v) {
    if (p.shape != Shape::outline || (p.bulge == 0 && p.bow == 0) || deformed(p) || v.empty()) return;
    const std::vector<P2> drawing = outline_shape(p);
    if (drawing.size() < 3) return;
    const BulgeField f = bulge_field(p, bulge_box(p, drawing));
    const float half = std::max(p.size.z, 1.0f) / 2;
    const M3 r = piece_rot(p);
    auto to_local = [&](Vec3 d) {
        return Vec3{r.m[0][0] * d.x + r.m[1][0] * d.y + r.m[2][0] * d.z, r.m[0][1] * d.x + r.m[1][1] * d.y + r.m[2][1] * d.z,
                    r.m[0][2] * d.x + r.m[1][2] * d.y + r.m[2][2] * d.z};
    };
    const float tol = std::max(1e-3f, half * 2e-4f);
    for (size_t i = 0; i + 2 < v.size(); i += 3) {
        Vec3 q[3];
        int face = 0;  // +1: all three corners on the +z face, -1: on the -z face
        for (int k = 0; k < 3; ++k) {
            q[k] = to_local(Vec3{v[i + k].pos[0], v[i + k].pos[1], v[i + k].pos[2]} - p.pos);
            const float z0 = q[k].z - f.at(q[k].x, q[k].y);
            const int on = std::abs(z0 - half) < tol ? 1 : std::abs(z0 + half) < tol ? -1 : 0;
            if (on == 0 || (k > 0 && on != face)) { face = 0; break; }
            face = on;
        }
        if (face == 0) continue;
        for (int k = 0; k < 3; ++k) {
            const auto s = f.slope(q[k].x, q[k].y);
            const Vec3 n = r * normalize(Vec3{-s[0], -s[1], 1.0f} * float(face));
            v[i + k].normal[0] = n.x; v[i + k].normal[1] = n.y; v[i + k].normal[2] = n.z;
        }
    }
}

std::vector<std::vector<Vertex>> shape_triangles(const MPiece& p) {
    switch (p.shape) {
        case Shape::mesh: {
            std::vector<Vertex> v = phong_split(p.mesh, std::clamp(p.detail, 0, 3));
            const Vec3 k = mesh_scale(p);
            for (auto& x : v) {
                x.pos[0] *= k.x; x.pos[1] *= k.y; x.pos[2] *= k.z;
                Vec3 n = normalize(Vec3{x.normal[0] / k.x, x.normal[1] / k.y, x.normal[2] / k.z});
                x.normal[0] = n.x; x.normal[1] = n.y; x.normal[2] = n.z;
            }
            return {place_sized(std::move(v), p)};
        }
        case Shape::shell: {
            const auto secs = shell_sections(p);
            if (secs.size() < 2) return {};
            std::vector<std::vector<P2>> rings;
            for (const auto& s : secs) rings.push_back(section_ring(s, p.bulge, p.bow));
            std::vector<Vertex> out;
            const size_t n = rings[0].size();
            auto V = [&](size_t i, size_t k) { return Vec3{secs[i][0], rings[i][k][1], rings[i][k][0]}; };
            const float len = std::max(1.0f, secs.back()[0] - secs.front()[0]);
            for (size_t i = 0; i + 1 < secs.size(); ++i)
                for (size_t k = 0; k < n; ++k) {
                    const size_t k2 = (k + 1) % n;
                    const Vec3 a = V(i, k), b = V(i, k2), c = V(i + 1, k2), d = V(i + 1, k);
                    const float u0 = (secs[i][0] - secs.front()[0]) / len, u1 = (secs[i + 1][0] - secs.front()[0]) / len;
                    const float v0 = float(k) / float(n), v1 = float(k + 1) / float(n);
                    auto ok = [](Vec3 p, Vec3 q, Vec3 r) { Vec3 x = cross(q - p, r - p); return dot(x, x) > 1e-10f; };
                    if (ok(a, b, c)) tri(out, a, c, b, {u0, v0}, {u1, v1}, {u0, v1});
                    if (ok(a, c, d)) tri(out, a, d, c, {u0, v0}, {u1, v0}, {u1, v1});
                }
            // end caps: a fan from each end section's middle
            for (int end = 0; end < 2; ++end) {
                const size_t i = end == 0 ? 0 : secs.size() - 1;
                const Vec3 mid{secs[i][0], (secs[i][1] + secs[i][2]) / 2, 0};
                for (size_t k = 0; k < n; ++k) {
                    const Vec3 a = V(i, k), b = V(i, (k + 1) % n);
                    Vec3 x = cross(a - mid, b - mid);
                    if (dot(x, x) < 1e-10f) continue;
                    if (end == 0) tri(out, mid, a, b); else tri(out, mid, b, a);
                }
            }
            return {place_sized(out, p)};
        }
        case Shape::outline: {
            if (p.bulge != 0 || p.bow != 0) return {place_sized(bulged_outline(p), p)};
            const auto v = outline_shape(p);
            if (v.size() < 3) return {};
            if (p.edge > 0.01f) {  // rounded edges on the face away from the car's middle line (both on the line)
                const Vec3 zdir = piece_rot(p) * Vec3{0, 0, 1};
                const float out_z = zdir.z * p.pos.z;
                const int faces = std::abs(p.pos.z) < 1.0f || std::abs(zdir.z) < 0.3f ? 3 : out_z > 0 ? 1 : 2;
                return {place_sized(extrude_outline_round(v, std::max(p.size.z, 1.0f), p.size, p.edge, p.steps > 0 ? p.steps : 2, faces), p)};
            }
            return {place_sized(extrude_outline(v, std::max(p.size.z, 1.0f), p.size), p)};
        }
        case Shape::box:
            if (p.edge > 0.01f)
                return {place_sized(rounded_box({std::max(p.size.x, 1.0f), std::max(p.size.y, 1.0f), std::max(p.size.z, 1.0f)}, p.edge,
                                                 p.steps > 0 ? p.steps : 4), p)};
            return {place(unit_box(), p)};
        case Shape::round: return {place(unit_round(1), p)};
        case Shape::wedge: return {place(unit_wedge(), p)};
        case Shape::ball: return {place(unit_ball(), p)};
        case Shape::spin: {  // the profile turned round y
            std::vector<Vertex> out;
            const int n = std::clamp(p.sides, 3, 64);
            const auto& pr = p.points;
            for (size_t i = 0; i + 1 < pr.size(); ++i)
                for (int k = 0; k < n; ++k) {
                    const float a0 = 2 * kPi * float(k) / float(n), a1 = 2 * kPi * float(k + 1) / float(n);
                    auto P = [&](size_t j, float a) { return Vec3{pr[j][0] * std::cos(a), pr[j][1], pr[j][0] * std::sin(a)}; };
                    const Vec3 A = P(i, a0), B = P(i, a1), C = P(i + 1, a1), D = P(i + 1, a0);
                    const float u0 = float(k) / float(n), u1 = float(k + 1) / float(n);
                    const float v0 = float(i) / float(pr.size() - 1), v1 = float(i + 1) / float(pr.size() - 1);
                    auto ok = [](Vec3 a, Vec3 b, Vec3 c) { Vec3 x = cross(b - a, c - a); return dot(x, x) > 1e-10f; };
                    if (ok(A, C, B)) tri(out, A, C, B, {u0, v0}, {u1, v1}, {u1, v0});
                    if (ok(A, D, C)) tri(out, A, D, C, {u0, v0}, {u0, v1}, {u1, v1});
                }
            return {place_sized(std::move(out), p)};
        }
        case Shape::tube: {
            std::vector<Vec3> pts;
            for (const auto& q : p.path) pts.push_back({q[0], q[1], q[2]});
            return {place_sized(sweep_tube(pts, std::max(p.thick, kMinPieceSize) / 2, p.thick < 3 ? 8 : 14, p.smooth), p)};
        }
        case Shape::wheel: {
            if (p.spokes > 0) {
                auto parts = spoked_wheel(p.size, p.spokes, p.tire);
                return {place_sized(std::move(parts[0]), p), place_sized(std::move(parts[1]), p)};
            }
            auto tire = place(unit_round(2, 0.5f, 1.0f, 24), p);
            auto hub = place(unit_round(2, 0.3f, 1.04f, 16, false), p);
            return {tire, hub};
        }
    }
    return {};
}

Model build_model(const ModelDoc& doc, bool ground, const Image* side, const Image* top, int show) {
    Model m;
    m.name = doc.name;
    int tex_of[kFinishes];
    for (int k = 0; k < kFinishes; ++k) tex_of[k] = -1;
    auto texture = [&](int f) {
        if (f <= 0 || f >= kFinishes) return -1;
        if (tex_of[f] < 0) { tex_of[f] = int(m.textures.size()); m.textures.push_back(finish_image(f)); }
        return tex_of[f];
    };
    std::map<std::string, int> picture_of;  // pieces' pictures, by name, each loaded once
    auto picture_tex = [&](const std::string& name, const Image& img) {
        auto it = picture_of.find(name);
        if (it != picture_of.end()) return it->second;
        m.textures.push_back(img);
        return picture_of[name] = int(m.textures.size()) - 1;
    };
    int next_tex = -1;  // the texture for the next add()
    auto add = [&](const std::string& node, const std::vector<Vertex>& v, const float* col, bool paint, const MPiece* p) {
        if (v.empty()) return;
        DrawPart dp;
        dp.texture = next_tex;
        next_tex = -1;
        dp.node = node;
        dp.first = uint32_t(m.vertices.size());
        dp.count = uint32_t(v.size());
        dp.color[0] = col[0]; dp.color[1] = col[1]; dp.color[2] = col[2]; dp.color[3] = 1;
        dp.paint = paint;
        if (p) {
            dp.pivot = p->pos;
            dp.axis = piece_rot(*p) * Vec3{0, 0, 1};
        }
        m.vertices.insert(m.vertices.end(), v.begin(), v.end());
        m.parts.push_back(dp);
    };
    // The original car's pictures (remodeling): after the finish textures.
    int first_image = -1;
    if (doc.images && !doc.images->empty()) {
        first_image = int(m.textures.size());
        m.textures.insert(m.textures.end(), doc.images->begin(), doc.images->end());
    }
    auto image_of = [&](const MPiece& q) {
        return first_image >= 0 && q.texture >= 0 && q.texture < int(doc.images->size()) ? first_image + q.texture : -1;
    };
    std::set<std::string> mesh_nodes;
    for (const auto& p : doc.pieces) if (p.shape == Shape::mesh) mesh_nodes.insert(piece_node(p));
    for (size_t i = 0; i < doc.pieces.size(); ++i) {
        const MPiece& p = doc.pieces[i];
        if (!in_trim(p, doc, doc.trim)) continue;
        if (p.shape == Shape::mesh) {
            if (p.hidden && int(i) != show) continue;
            if (p.spare && int(i) != show) continue;
            const Image* pic = image_of(p) < 0 ? piece_picture(doc, p) : nullptr;  // parts library: its picture, own uvs
            for (const auto& t : piece_triangles(p)) {
                next_tex = pic ? picture_tex(p.picture, *pic) : image_of(p);
                add(piece_node(p), t, p.color, pic ? false : p.paint, &p);
            }
            continue;
        }
        auto tris = piece_triangles(p);
        if (mesh_nodes.count(piece_node(p))) {  // joined an original piece: wears its look
            const auto srcs = skin_sources(doc, piece_node(p));
            std::vector<Vertex> all;
            for (auto& t : tris) all.insert(all.end(), t.begin(), t.end());
            for (auto& [src, v] : apply_skin(all, srcs)) { next_tex = image_of(*src); add(piece_node(p), v, src->color, src->paint, &p); }
            continue;
        }
        if (const Image* pic = piece_picture(doc, p)) {  // its own picture (never painted)
            const int tex = picture_tex(p.picture, *pic);
            if (p.shape == Shape::wheel && tris.size() == 2) {
                next_tex = texture(3);
                add(piece_node(p), tris[0], kTyre, false, &p);
                picture_uvs(p, tris[1]);
                next_tex = tex;
                add(piece_node(p), tris[1], p.color, false, &p);
            } else {
                for (auto& t : tris) { picture_uvs(p, t); next_tex = tex; add(piece_node(p), t, p.color, false, &p); }
            }
        } else if (p.shape == Shape::wheel && tris.size() == 2) {
            next_tex = texture(3);  // tires always have tread
            add(piece_node(p), tris[0], kTyre, false, &p);
            next_tex = texture(p.finish);
            add(piece_node(p), tris[1], p.paint ? p.color : (p.color[0] == 0.7f && p.color[1] == 0.7f ? kHub : p.color), p.paint, &p);
        } else {
            for (const auto& t : tris) { next_tex = texture(p.finish); add(piece_node(p), t, p.color, p.paint, &p); }
        }
    }
    for (const auto& v : m.vertices) {
        m.min = {std::min(m.min.x, v.pos[0]), std::min(m.min.y, v.pos[1]), std::min(m.min.z, v.pos[2])};
        m.max = {std::max(m.max.x, v.pos[0]), std::max(m.max.y, v.pos[1]), std::max(m.max.z, v.pos[2])};
    }
    if (m.vertices.empty()) { m.min = {-160, kGroundY, -70}; m.max = {160, 40, 70}; }
    if (ground) {  // a grid on the ground to build on (left out of the car)
        std::vector<Vertex> g;
        const float y = kGroundY - 0.3f, half = 240, step = 20, w = 0.8f;
        auto line = [&](Vec3 a, Vec3 b, Vec3 side) {
            quad(g, a - side, a + side, b + side, b - side);
        };
        for (float t = -half; t <= half + 0.1f; t += step) {
            line({-half, y, t}, {half, y, t}, {0, 0, w});
            line({t, y, -half}, {t, y, half}, {w, 0, 0});
        }
        for (auto& v : g) { v.normal[0] = 0; v.normal[1] = 1; v.normal[2] = 0; }
        const float col[3] = {0.42f, 0.42f, 0.46f};
        add("~ground", g, col, false, nullptr);
    }
    if (doc.show_open)  // A5 preview: moving parts drawn open
        for (const auto& mv : node_moves(doc)) {
            const Mat4 mm = node_move_matrix(mv, 1);
            for (const auto& dp : m.parts) {
                if (dp.node != mv.node) continue;
                for (uint32_t k = dp.first; k < dp.first + dp.count; ++k) {
                    Vertex& v = m.vertices[k];
                    const Vec3 pp = mm.point({v.pos[0], v.pos[1], v.pos[2]});
                    const Vec3 nn = normalize(mm.direction({v.normal[0], v.normal[1], v.normal[2]}));
                    v.pos[0] = pp.x; v.pos[1] = pp.y; v.pos[2] = pp.z;
                    v.normal[0] = nn.x; v.normal[1] = nn.y; v.normal[2] = nn.z;
                }
            }
        }
    // Blueprints: a typical vehicle of the model's type across (A3: data/kinds "length"; a car 315 units, a bike
    // 140), the picture's own shape.
    const float white[3] = {1, 1, 1};
    const float blen = doc.prop ? 315.0f : std::max(20.0f, kind_profile(doc.kind).length);
    if (side && side->width > 0 && side->height > 0) {
        const float hw = blen / 2, h = blen * float(side->height) / float(side->width), z = -std::max(130.0f, blen * 0.42f), y0 = kGroundY;
        std::vector<Vertex> q;
        tri(q, {-hw, y0, z}, {hw, y0, z}, {hw, y0 + h, z}, {0, 1}, {1, 1}, {1, 0});
        tri(q, {-hw, y0, z}, {hw, y0 + h, z}, {-hw, y0 + h, z}, {0, 1}, {1, 0}, {0, 0});
        next_tex = int(m.textures.size());
        m.textures.push_back(*side);
        add("~blueprint", q, white, false, nullptr);
    }
    if (top && top->width > 0 && top->height > 0) {
        const float hw = blen / 2, hd = blen / 2 * float(top->height) / float(top->width), y = kGroundY - 0.1f;
        std::vector<Vertex> q;
        tri(q, {-hw, y, hd}, {hw, y, hd}, {hw, y, -hd}, {0, 1}, {1, 1}, {1, 0});
        tri(q, {-hw, y, hd}, {hw, y, -hd}, {-hw, y, -hd}, {0, 1}, {1, 0}, {0, 0});
        next_tex = int(m.textures.size());
        m.textures.push_back(*top);
        add("~blueprint", q, white, false, nullptr);
    }
    return m;
}

// Painted pieces share one paint texture. Each side of each painted piece (left, right, top, bottom, front, back,
// picked by the triangle's own facing) gets its own patch of it, sized by the piece's real size, so a tank stripe,
// a spray or a decal lands only where it was put and never shows up on another piece or the other side.
void layout_paint(ImportedModel& im, const std::vector<size_t>& painted) {
    struct Patch { size_t mesh; int dir; float w, h, x = 0, y = 0; Vec3 lo; };
    static constexpr int kU[3] = {2, 0, 0}, kV[3] = {1, 2, 1};  // facing x: (z, y); y: (x, z); z: (x, y)
    auto at = [](const Vertex& v, int i) { return v.pos[i]; };
    auto facing = [](const Vertex* t) {
        const Vec3 a{t[0].pos[0], t[0].pos[1], t[0].pos[2]}, b{t[1].pos[0], t[1].pos[1], t[1].pos[2]},
                   c{t[2].pos[0], t[2].pos[1], t[2].pos[2]};
        const Vec3 n = cross(b - a, c - a);
        const float ax = std::abs(n.x), ay = std::abs(n.y), az = std::abs(n.z);
        const int axis = ax >= ay && ax >= az ? 0 : ay >= az ? 1 : 2;
        const float sgn = axis == 0 ? n.x : axis == 1 ? n.y : n.z;
        return axis * 2 + (sgn < 0 ? 1 : 0);
    };
    std::vector<Patch> patches;
    for (size_t mi : painted) {
        const auto& v = im.meshes[mi].verts;
        if (v.size() < 3) continue;
        Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        for (const auto& q : v) {
            lo = {std::min(lo.x, q.pos[0]), std::min(lo.y, q.pos[1]), std::min(lo.z, q.pos[2])};
            hi = {std::max(hi.x, q.pos[0]), std::max(hi.y, q.pos[1]), std::max(hi.z, q.pos[2])};
        }
        bool used[6] = {};
        for (size_t i = 0; i + 2 < v.size(); i += 3) used[facing(&v[i])] = true;
        const float ext[3] = {std::max(hi.x - lo.x, 0.5f), std::max(hi.y - lo.y, 0.5f), std::max(hi.z - lo.z, 0.5f)};
        for (int d = 0; d < 6; ++d)
            if (used[d]) patches.push_back({mi, d, ext[kU[d / 2]], ext[kV[d / 2]], 0, 0, lo});
    }
    if (patches.empty()) return;
    std::vector<size_t> order(patches.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return patches[a].h > patches[b].h; });
    const float gap = 2.0f / 256.0f;  // two texels apart, so filtering never bleeds one patch into the next
    auto pack = [&](float scale) {  // shelf packing; false when it runs off the texture
        float x = gap, y = gap, shelf = 0;
        for (size_t i : order) {
            Patch& p = patches[i];
            const float w = p.w * scale, h = p.h * scale;
            if (w + 2 * gap > 1.0f) return false;
            if (x + w + gap > 1.0f) { x = gap; y += shelf + gap; shelf = 0; }
            if (y + h + gap > 1.0f) return false;
            p.x = x; p.y = y;
            x += w + gap;
            shelf = std::max(shelf, h);
        }
        return true;
    };
    float lo = 0, hi = 1;
    while (pack(hi)) hi *= 2;
    for (int it = 0; it < 30; ++it) { const float mid = (lo + hi) / 2; (pack(mid) ? lo : hi) = mid; }
    pack(lo);
    std::map<std::pair<size_t, int>, const Patch*> find;
    for (const auto& p : patches) find[{p.mesh, p.dir}] = &p;
    for (size_t mi : painted) {
        auto& v = im.meshes[mi].verts;
        for (size_t i = 0; i + 2 < v.size(); i += 3) {
            const int d = facing(&v[i]);
            const Patch* p = find.at({mi, d});
            const float lo3[3] = {p->lo.x, p->lo.y, p->lo.z};
            const int u = kU[d / 2], w = kV[d / 2];
            for (size_t k = i; k < i + 3; ++k) {
                v[k].uv[0] = p->x + (at(v[k], u) - lo3[u]) * lo;
                v[k].uv[1] = p->y + (at(v[k], w) - lo3[w]) * lo;
            }
        }
    }
}

ImportedModel to_imported(const ModelDoc& doc) {
    ImportedModel im;
    im.game_units = true;
    std::set<std::string> mesh_nodes;
    for (const auto& p : doc.pieces) if (p.shape == Shape::mesh) mesh_nodes.insert(piece_node(p));
    auto original_material = [&](const MPiece& q) {
        ImportMaterial mat;
        mat.name = q.name;
        mat.color[0] = q.color[0]; mat.color[1] = q.color[1]; mat.color[2] = q.color[2];
        mat.paint = q.paint;
        if (doc.images && q.texture >= 0 && q.texture < int(doc.images->size())) {
            mat.image = (*doc.images)[size_t(q.texture)];
            mat.image_key = "original " + std::to_string(q.texture);
        }
        return mat;
    };
    std::vector<size_t> painted;  // meshes that wear the paint texture; laid out on it at the end
    for (const auto& p : doc.pieces) {
        if (p.shape == Shape::mesh) {
            const M3 r = piece_rot(p);
            const Vec3 k = mesh_scale(p);
            im.pivots[piece_node(p)] = p.pos + r * Vec3{p.pivot.x * k.x, p.pivot.y * k.y, p.pivot.z * k.z};
            if (p.hidden) continue;
            for (auto& t : piece_triangles(p)) {
                if (t.empty()) continue;
                ImportMesh mesh;
                mesh.name = piece_node(p);
                mesh.verts = std::move(t);
                mesh.material = int(im.materials.size());
                ImportMaterial mat = original_material(p);
                if (mat.image_key.empty())
                    if (const Image* pic = piece_picture(doc, p)) {  // a built part (parts library): its picture on its own uvs
                        mat.image = *pic;
                        mat.image_key = "picture " + p.picture;
                        mat.paint = false;
                    }
                im.materials.push_back(std::move(mat));
                im.meshes.push_back(std::move(mesh));
            }
            continue;
        }
        auto tris = piece_triangles(p);
        if (mesh_nodes.count(piece_node(p))) {
            std::vector<Vertex> all;
            for (auto& t : tris) all.insert(all.end(), t.begin(), t.end());
            for (auto& [src, v] : apply_skin(all, skin_sources(doc, piece_node(p)))) {
                if (v.empty()) continue;
                ImportMesh mesh;
                mesh.name = piece_node(p);
                mesh.verts = std::move(v);
                mesh.material = int(im.materials.size());
                im.materials.push_back(original_material(*src));
                im.meshes.push_back(std::move(mesh));
            }
            continue;
        }
        const Image* pic = piece_picture(doc, p);
        for (size_t k = 0; k < tris.size(); ++k) {
            ImportMaterial mat;
            const bool tire = p.shape == Shape::wheel && k == 0;
            if (pic && !tire) {  // its own picture: the color shades it, never painted
                picture_uvs(p, tris[k]);
                mat.name = p.name + " picture";
                mat.color[0] = p.color[0]; mat.color[1] = p.color[1]; mat.color[2] = p.color[2];
                mat.image = *pic;
                mat.image_key = "picture " + p.picture;
                mat.tag = p.material;
                mat.lamp = p.lamp;
                ImportMesh mesh;
                mesh.name = piece_node(p);
                mesh.verts = std::move(tris[k]);
                mesh.material = int(im.materials.size());
                im.materials.push_back(std::move(mat));
                im.meshes.push_back(std::move(mesh));
                continue;
            }
            const float* c = tire ? kTyre : (p.shape == Shape::wheel && !p.paint && p.color[0] == 0.7f && p.color[1] == 0.7f) ? kHub : p.color;
            mat.name = p.name + (tire ? " tire" : "");
            mat.color[0] = c[0]; mat.color[1] = c[1]; mat.color[2] = c[2];
            mat.paint = p.paint && !tire;
            const int f = tire ? 3 : p.finish;
            if (f > 0 && !mat.paint) { mat.image = finish_image(f); mat.name += std::string(" ") + finish_name(f); }
            if (!tire) { mat.tag = p.material; mat.lamp = p.lamp; }  // F1, F2 (a tire stays rubber)
            ImportMesh mesh;
            mesh.name = piece_node(p);
            mesh.verts = std::move(tris[k]);
            if (mat.paint) painted.push_back(im.meshes.size());
            mesh.material = int(im.materials.size());
            im.materials.push_back(std::move(mat));
            im.meshes.push_back(std::move(mesh));
        }
        if (!im.axes.count(piece_node(p))) im.axes[piece_node(p)] = piece_rot(p) * Vec3{0, 0, 1};
    }
    for (const auto& p : doc.pieces)  // original pieces keep their own spin axis
        if (p.shape == Shape::mesh) im.axes[piece_node(p)] = piece_rot(p) * p.axis;
    layout_paint(im, painted);
    return im;
}

bool in_trim(const MPiece& p, const ModelDoc& doc, int trim) {
    if (trim < 0 || trim >= int(doc.trims.size()) || p.only.empty()) return true;
    return std::find(p.only.begin(), p.only.end(), doc.trims[size_t(trim)]) != p.only.end();
}

ModelDoc doc_for_trim(const ModelDoc& doc, int trim) {
    ModelDoc d = doc;
    if (trim < 0 || trim >= int(doc.trims.size())) return d;
    d.pieces.clear();
    for (const auto& p : doc.pieces)
        if (in_trim(p, doc, trim)) { d.pieces.push_back(p); d.pieces.back().only.clear(); }
    d.name = doc.name + " " + doc.trims[size_t(trim)];
    d.car_folder = trim < int(doc.trim_cars.size()) ? doc.trim_cars[size_t(trim)] : std::string();
    d.trims.clear();
    d.trim_cars.clear();
    d.trim = -1;
    return d;
}

nlohmann::json model_to_json(const ModelDoc& doc) {
    nlohmann::json pieces = nlohmann::json::array();
    for (const auto& p : doc.pieces) {
        nlohmann::json e = {{"name", p.name}, {"shape", shape_name(p.shape)}, {"region", p.region},
                          {"pos", {p.pos.x, p.pos.y, p.pos.z}}, {"rot", {p.rot.x, p.rot.y, p.rot.z}},
                          {"size", {p.size.x, p.size.y, p.size.z}}, {"color", {p.color[0], p.color[1], p.color[2]}},
                          {"paint", p.paint}, {"finish", p.finish}, {"special", p.special}, {"part", p.part}, {"smooth", p.smooth},
                          {"edge", p.edge}, {"points", p.points}, {"cuts", p.cuts}, {"sections", p.sections}};
        if (!p.node.empty()) e["node"] = p.node;
        if (!p.only.empty()) e["only"] = p.only;
        if (p.steps > 0) e["steps"] = p.steps;
        if (p.shape == Shape::tube) { e["path"] = p.path; e["thick"] = p.thick; }
        if (p.shape == Shape::spin) e["sides"] = p.sides;
        if (p.taper[0] != 1 || p.taper[1] != 1) e["taper"] = p.taper;
        if (p.bend != 0) e["bend"] = p.bend;
        if (p.fastback > 0) e["fastback"] = p.fastback;
        if (p.rake > 0) e["rake"] = p.rake;
        if (p.roof) e["roof"] = true;
        if (!p.zone.empty()) e["zone"] = p.zone;
        if (!p.material.empty()) e["material"] = p.material;
        if (!p.lamp.empty()) e["lamp"] = p.lamp;
        if (p.with_wheel) e["with_wheel"] = true;
        if (p.decal) e["decal"] = true;
        if (p.interior) e["interior"] = true;
        if (p.moves > 0) { e["moves"] = p.moves; e["move_amount"] = p.move_amount; }
        if (p.hitch) e["hitch"] = true;
        if (p.steers) e["steers"] = true;
        if (p.spokes > 0) e["spokes"] = p.spokes;
        if (p.tire > 0) e["tire"] = p.tire;
        if (!p.picture.empty()) { e["picture"] = p.picture; e["uv"] = p.uv; }
        if (p.crown > 0) e["crown"] = p.crown;
        if (p.crease > 0) e["crease"] = p.crease;
        if (p.shoulder != 0) e["shoulder"] = {p.shoulder_y, p.shoulder_slope, p.shoulder};
        if (p.bulge != 0) { e["bulge"] = p.bulge; if (p.bulge_y[0] != p.bulge_y[1]) e["bulge_y"] = p.bulge_y; }
        if (p.bow != 0) { e["bow"] = p.bow; if (p.bow_x[0] != p.bow_x[1]) e["bow_x"] = p.bow_x; }
        if (p.shape == Shape::mesh) {
            std::vector<float> pos, nrm, uv;
            for (const auto& v : p.mesh) {
                pos.insert(pos.end(), v.pos, v.pos + 3);
                nrm.insert(nrm.end(), v.normal, v.normal + 3);
                uv.insert(uv.end(), v.uv, v.uv + 2);
            }
            e["mesh"] = {{"pos", pos}, {"normal", nrm}, {"uv", uv}};
            e["base"] = {p.base.x, p.base.y, p.base.z};
            e["pivot"] = {p.pivot.x, p.pivot.y, p.pivot.z};
            e["axis"] = {p.axis.x, p.axis.y, p.axis.z};
            e["texture"] = p.texture;
            e["hidden"] = p.hidden;
            e["spare"] = p.spare;
            e["detail"] = p.detail;
        }
        pieces.push_back(std::move(e));
    }
    nlohmann::json j = {{"format", 1}, {"name", doc.name}, {"pieces", pieces}, {"car", doc.car_folder},
            {"blueprint_side", doc.blueprint_side}, {"blueprint_top", doc.blueprint_top}, {"link_sides", doc.link_sides}};
    if (!doc.source_car.empty()) { j["remodel"] = doc.source_car; j["textures"] = doc.texture_files; }
    if (!doc.kind.empty() && doc.kind != "car") j["kind"] = doc.kind;
    if (!doc.kind.empty() && doc.kind != "car" && doc.upright) j["upright"] = true;
    if (!doc.engine.empty()) j["engine"] = doc.engine;
    if (doc.prop) {
        j["prop"] = {{"place", doc.place}, {"spot", doc.spot}, {"turn", doc.turn}};
        if (!doc.prop_unlock.empty()) j["prop"]["unlock"] = doc.prop_unlock;
    }
    if (doc.stripe_set) j["stripe_guide"] = {{"centre_z", doc.stripe_z}, {"body_line_y", doc.stripe_y}};
    if (!doc.trims.empty()) { j["trims"] = doc.trims; j["trim_cars"] = doc.trim_cars; j["trim"] = doc.trim; }
    if (!doc.rules.empty()) {
        nlohmann::json rules = nlohmann::json::object();
        for (const auto& [name, r] : doc.rules) {
            nlohmann::json e = {{"custom", r.custom}};
            if (r.cost_min >= 0) e["cost"] = {r.cost_min, r.cost_max};
            if (r.has_bolts) e["bolts"] = r.bolts;
            if (!r.attach.empty()) e["attach"] = r.attach;
            if (!r.remove.empty()) e["remove"] = r.remove;
            if (r.mutex) e["mutex"] = r.mutex;
            rules[name] = std::move(e);
        }
        j["rules"] = std::move(rules);
    }
    if (!doc.library.empty()) j["library"] = doc.library;
    if (!doc.pictures.empty()) {
        nlohmann::json pics = nlohmann::json::array();
        for (const auto& pic : doc.pictures) {
            nlohmann::json e = {{"name", pic.name}};
            if (!pic.png.empty()) e["png"] = base64_encode(pic.png);
            else e["file"] = pic.file;
            pics.push_back(std::move(e));
        }
        j["pictures"] = std::move(pics);
    }
    return j;
}

bool model_from_json(const nlohmann::json& j, ModelDoc& out, std::string& error) {
    if (!j.is_object() || !j.contains("pieces") || !j["pieces"].is_array()) { error = "not a model file"; return false; }
    ModelDoc d;
    d.name = j.value("name", std::string("My Car"));
    d.car_folder = j.value("car", std::string());
    if (j.contains("engine") && j["engine"].is_string()) d.engine = j["engine"].get<std::string>().substr(0, 32);
    d.blueprint_side = j.value("blueprint_side", std::string());
    d.blueprint_top = j.value("blueprint_top", std::string());
    d.link_sides = j.value("link_sides", true);
    d.kind = kind_profile(j.value("kind", std::string())).id;  // a type this game doesn't know: a car
    d.upright = d.kind != "car" && j.contains("upright") && j["upright"].is_boolean() && j["upright"].get<bool>();
    if (j.contains("prop") && j["prop"].is_object()) {
        const auto& pj = j["prop"];
        d.prop = true;
        d.place = pj.value("place", std::string("lot"));
        if (pj.contains("unlock") && pj["unlock"].is_string()) d.prop_unlock = pj["unlock"].get<std::string>().substr(0, 64);
        if (d.place != "lot" && d.place != "lot2" && d.place != "stage" && d.place != "hall" && d.place != "workshop") d.place.clear();
        d.spot = std::clamp(pj.value("spot", 0), 0, 99);
        d.turn = std::fmod(pj.value("turn", 0.0f), 360.0f);
        d.kind = "car";
    }
    if (auto sg = j.find("stripe_guide"); sg != j.end() && sg->is_object()) {
        d.stripe_set = true;
        d.stripe_z = std::clamp(sg->value("centre_z", 0.0f), -2000.0f, 2000.0f);
        d.stripe_y = std::clamp(sg->value("body_line_y", 0.0f), -2000.0f, 2000.0f);
    }
    d.source_car = j.value("remodel", std::string());
    if (j.contains("textures") && j["textures"].is_array())
        for (const auto& t : j["textures"]) d.texture_files.push_back(t.is_string() ? t.get<std::string>() : std::string());
    if (d.texture_files.size() > 64) d.texture_files.resize(64);
    auto plain = [](std::string& f) {  // plain names, never paths
        if (f.find('/') != std::string::npos || f.find('\\') != std::string::npos || f == "..") f.clear();
    };
    for (std::string* f : {&d.car_folder, &d.blueprint_side, &d.blueprint_top, &d.source_car}) plain(*f);
    for (auto& f : d.texture_files) plain(f);
    if (j.contains("trims") && j["trims"].is_array())
        for (const auto& t : j["trims"])
            if (t.is_string() && !t.get<std::string>().empty() && d.trims.size() < 16) d.trims.push_back(t.get<std::string>().substr(0, 24));
    if (j.contains("trim_cars") && j["trim_cars"].is_array())
        for (const auto& t : j["trim_cars"]) d.trim_cars.push_back(t.is_string() ? t.get<std::string>() : std::string());
    d.trim_cars.resize(d.trims.size());
    for (auto& f : d.trim_cars) plain(f);
    d.trim = std::clamp(j.value("trim", -1), -1, int(d.trims.size()) - 1);
    auto vec = [](const nlohmann::json& a, Vec3 def) {
        if (!a.is_array() || a.size() != 3 || !a[0].is_number() || !a[1].is_number() || !a[2].is_number()) return def;
        return Vec3{a[0].get<float>(), a[1].get<float>(), a[2].get<float>()};
    };
    std::set<std::string> taken;
    for (const auto& e : j["pieces"]) {
        if (!e.is_object()) continue;
        MPiece p;
        p.name = e.value("name", std::string("Piece"));
        if (p.name.empty()) p.name = "Piece";
        std::string base = p.name;
        for (int n = 2; taken.count(p.name); ++n) p.name = base + " " + std::to_string(n);
        taken.insert(p.name);
        const std::string s = e.value("shape", std::string("Box"));
        for (Shape sh : {Shape::box, Shape::round, Shape::wheel, Shape::wedge, Shape::ball, Shape::outline, Shape::shell, Shape::mesh,
                         Shape::tube, Shape::spin})
            if (s == shape_name(sh)) p.shape = sh;
        p.region = std::clamp(e.value("region", 2), 1, 3);
        p.pos = vec(e.value("pos", nlohmann::json()), p.pos);
        p.rot = vec(e.value("rot", nlohmann::json()), p.rot);
        p.size = vec(e.value("size", nlohmann::json()), p.size);
        const float least = p.shape == Shape::mesh ? 0.01f : kMinPieceSize;  // original pieces can be flat
        p.size = {std::clamp(p.size.x, least, 2000.0f), std::clamp(p.size.y, least, 2000.0f), std::clamp(p.size.z, least, 2000.0f)};
        if (e.contains("node") && e["node"].is_string()) p.node = e["node"].get<std::string>().substr(0, 40);
        if (e.contains("only") && e["only"].is_array())
            for (const auto& t : e["only"])
                if (t.is_string() && std::find(d.trims.begin(), d.trims.end(), t.get<std::string>()) != d.trims.end()) p.only.push_back(t.get<std::string>());
        if (p.shape == Shape::mesh) {
            const auto& m = e.value("mesh", nlohmann::json::object());
            auto floats = [&](const char* k) {
                std::vector<float> f;
                if (m.contains(k) && m[k].is_array())
                    for (const auto& x : m[k]) f.push_back(x.is_number() ? std::clamp(x.get<float>(), -4000.0f, 4000.0f) : 0.0f);
                return f;
            };
            const auto pos = floats("pos"), nrm = floats("normal"), uv = floats("uv");
            const size_t n = std::min({pos.size() / 3, nrm.size() / 3, uv.size() / 2, size_t(300000)}) / 3 * 3;
            for (size_t i = 0; i < n; ++i)
                p.mesh.push_back({{pos[i * 3], pos[i * 3 + 1], pos[i * 3 + 2]}, {nrm[i * 3], nrm[i * 3 + 1], nrm[i * 3 + 2]},
                                  {uv[i * 2], uv[i * 2 + 1]}});
            p.base = vec(e.value("base", nlohmann::json()), p.size);
            p.pivot = vec(e.value("pivot", nlohmann::json()), {0, 0, 0});
            p.axis = vec(e.value("axis", nlohmann::json()), {0, 0, 1});
            p.texture = e.value("texture", -1);
            if (p.texture >= int(d.texture_files.size())) p.texture = -1;
            p.hidden = e.value("hidden", false);
            p.spare = e.value("spare", false);
            p.detail = std::clamp(e.value("detail", 0), 0, 3);
            if (p.node.empty()) p.node = "$" + p.name;
        }
        Vec3 c = vec(e.value("color", nlohmann::json()), {0.7f, 0.7f, 0.7f});
        p.color[0] = std::clamp(c.x, 0.0f, 1.0f); p.color[1] = std::clamp(c.y, 0.0f, 1.0f); p.color[2] = std::clamp(c.z, 0.0f, 1.0f);
        p.paint = e.value("paint", false);
        p.finish = std::clamp(e.value("finish", 0), 0, kFinishes - 1);
        p.special = std::clamp(e.value("special", 0), 0, 4);
        p.smooth = e.value("smooth", false);
        p.decal = e.value("decal", false);
        p.interior = e.value("interior", false);
        p.roof = e.value("roof", false);
        p.with_wheel = e.value("with_wheel", false);
        p.zone.clear();
        if (e.contains("zone") && e["zone"].is_string())
            for (const char* z : kPaintZones)
                if (*z && e["zone"].get<std::string>() == z) p.zone = z;
        p.fastback = std::clamp(e.value("fastback", 0.0f), 0.0f, 1.0f);
        p.rake = std::clamp(e.value("rake", 0.0f), 0.0f, 1.0f);
        if (e.contains("material") && e["material"].is_string())
            for (const char* m : kMaterials)
                if (*m && e["material"].get<std::string>() == m) p.material = m;
        if (e.contains("lamp") && e["lamp"].is_string())
            for (const char* l : kLamps)
                if (*l && e["lamp"].get<std::string>() == l) p.lamp = l;
        p.hitch = e.value("hitch", false);
        p.steers = e.value("steers", false);
        p.moves = std::clamp(e.value("moves", 0), 0, kMoveKinds - 1);
        p.move_amount = std::clamp(e.value("move_amount", 0.0f), -400.0f, 400.0f);
        if (e.contains("part") && e["part"].is_string()) p.part = e["part"].get<std::string>().substr(0, 40);
        if (e.contains("points") && e["points"].is_array())
            for (const auto& q : e["points"]) {
                if (q.is_array() && q.size() == 2 && q[0].is_number() && q[1].is_number() && p.points.size() < 256)
                    p.points.push_back({std::clamp(q[0].get<float>(), -2000.0f, 2000.0f), std::clamp(q[1].get<float>(), -2000.0f, 2000.0f)});
            }
        if (e.contains("cuts") && e["cuts"].is_array())
            for (const auto& q : e["cuts"]) {
                if (q.is_array() && q.size() == 3 && q[0].is_number() && q[1].is_number() && q[2].is_number() && p.cuts.size() < 16)
                    p.cuts.push_back({std::clamp(q[0].get<float>(), -2000.0f, 2000.0f), std::clamp(q[1].get<float>(), -2000.0f, 2000.0f),
                                      std::clamp(q[2].get<float>(), 0.5f, 1000.0f)});
            }
        if (e.contains("sections") && e["sections"].is_array())
            for (const auto& q : e["sections"]) {
                if (!q.is_array() || q.size() != 6 || p.sections.size() >= 64) continue;
                std::array<float, 6> s{};
                bool ok = true;
                for (size_t k = 0; k < 6; ++k) {
                    if (!q[k].is_number()) { ok = false; break; }
                    s[k] = std::clamp(q[k].get<float>(), -2000.0f, 2000.0f);
                }
                if (!ok) continue;
                if (s[2] < s[1] + 0.5f) s[2] = s[1] + 0.5f;
                s[3] = std::max(s[3], 0.5f); s[4] = std::max(s[4], 0.5f); s[5] = std::clamp(s[5], 0.0f, 1.0f);
                p.sections.push_back(s);
            }
        if (p.shape == Shape::outline) {
            if (p.points.size() < 3) p.points = {{-30, -15}, {30, -15}, {30, 15}, {-30, 15}};
            fit_outline_size(p);
        }
        if (e.contains("taper") && e["taper"].is_array() && e["taper"].size() == 2 && e["taper"][0].is_number() && e["taper"][1].is_number())
            p.taper = {std::clamp(e["taper"][0].get<float>(), 0.05f, 3.0f), std::clamp(e["taper"][1].get<float>(), 0.05f, 3.0f)};
        if (e.contains("bend") && e["bend"].is_number()) p.bend = std::clamp(e["bend"].get<float>(), -180.0f, 180.0f);
        if (p.shape == Shape::spin) {
            p.sides = std::clamp(e.value("sides", 24), 3, 64);
            for (auto& q : p.points) q[0] = std::max(0.0f, q[0]);
            if (p.points.size() < 2) p.points = {{10, -5}, {10, 5}};
            fit_spin_size(p);
        }
        if (p.shape == Shape::shell) {
            if (p.sections.size() < 2) p.sections = {{-30, -15, 15, 20, 20, 0.3f}, {30, -15, 15, 20, 20, 0.3f}};
            fit_shell_size(p);
        }
        if (p.shape == Shape::tube) {
            if (e.contains("path") && e["path"].is_array())
                for (const auto& q : e["path"])
                    if (q.is_array() && q.size() == 3 && q[0].is_number() && q[1].is_number() && q[2].is_number() && p.path.size() < 128)
                        p.path.push_back({std::clamp(q[0].get<float>(), -2000.0f, 2000.0f), std::clamp(q[1].get<float>(), -2000.0f, 2000.0f),
                                          std::clamp(q[2].get<float>(), -2000.0f, 2000.0f)});
            if (p.path.size() < 2) p.path = {{-20, 0, 0}, {20, 0, 0}};
            p.thick = e.contains("thick") && e["thick"].is_number() ? std::clamp(e["thick"].get<float>(), kMinPieceSize, 200.0f) : 4.0f;
            fit_tube_size(p);
        }
        if (p.shape == Shape::wheel && e.contains("spokes") && e["spokes"].is_number_integer())
            p.spokes = std::clamp(e["spokes"].get<int>(), 0, 72);
        for (const char* key : {"tire", "tyre"})  // "tyre": models saved before the American spelling
            if (p.shape == Shape::wheel && e.contains(key) && e[key].is_number_integer()) { p.tire = std::clamp(e[key].get<int>(), 0, 2); break; }
        p.edge = e.contains("edge") && e["edge"].is_number() ? std::clamp(e["edge"].get<float>(), 0.0f, 1000.0f) : 0.0f;
        p.steps = std::clamp(e.value("steps", 0), 0, 8);
        p.crown = e.contains("crown") && e["crown"].is_number() ? std::clamp(e["crown"].get<float>(), 0.0f, 45.0f) : 0.0f;
        p.crease = e.contains("crease") && e["crease"].is_number() ? std::clamp(e["crease"].get<float>(), 0.0f, 89.0f) : 0.0f;
        p.shoulder = p.shoulder_y = p.shoulder_slope = 0;
        if (e.contains("shoulder") && e["shoulder"].is_array() && e["shoulder"].size() == 3 && e["shoulder"][0].is_number() &&
            e["shoulder"][1].is_number() && e["shoulder"][2].is_number()) {
            p.shoulder_y = std::clamp(e["shoulder"][0].get<float>(), -2000.0f, 2000.0f);
            p.shoulder_slope = std::clamp(e["shoulder"][1].get<float>(), -10.0f, 10.0f);
            p.shoulder = std::clamp(e["shoulder"][2].get<float>(), -45.0f, 45.0f);
        }
        auto range = [&](const char* k, std::array<float, 2>& r) {
            if (e.contains(k) && e[k].is_array() && e[k].size() == 2 && e[k][0].is_number() && e[k][1].is_number())
                r = {std::clamp(e[k][0].get<float>(), -2000.0f, 2000.0f), std::clamp(e[k][1].get<float>(), -2000.0f, 2000.0f)};
        };
        p.bulge = e.contains("bulge") && e["bulge"].is_number() ? std::clamp(e["bulge"].get<float>(), -50.0f, 50.0f) : 0.0f;
        p.bow = e.contains("bow") && e["bow"].is_number() ? std::clamp(e["bow"].get<float>(), -50.0f, 50.0f) : 0.0f;
        range("bulge_y", p.bulge_y);
        range("bow_x", p.bow_x);
        if (e.contains("picture") && e["picture"].is_string()) {
            p.picture = e["picture"].get<std::string>().substr(0, 64);
            p.uv = e.contains("uv") && e["uv"].is_number_integer() ? std::clamp(e["uv"].get<int>(), 0, kPictureUVs - 1) : 0;
        }
        d.pieces.push_back(std::move(p));
        if (d.pieces.size() >= kMaxPieces) break;
    }
    if (j.contains("pictures") && j["pictures"].is_array())
        for (const auto& e : j["pictures"]) {
            if (!e.is_object() || !e.contains("name") || !e["name"].is_string() || d.pictures.size() >= 64) continue;
            PiecePicture pic;
            pic.name = e["name"].get<std::string>().substr(0, 64);
            if (pic.name.empty()) continue;
            if (e.contains("png") && e["png"].is_string()) {
                pic.png = base64_decode(e["png"].get<std::string>());
                if (!decode_picture(pic.png, pic.image)) continue;  // not a picture: left out
            } else if (e.contains("file") && e["file"].is_string()) {
                pic.file = e["file"].get<std::string>();
                if (pic.file.find('/') != std::string::npos || pic.file.find('\\') != std::string::npos || pic.file.find("..") != std::string::npos)
                    continue;  // plain names next to the model only
            } else continue;
            d.pictures.push_back(std::move(pic));
        }
    if (j.contains("library") && j["library"].is_array())
        for (const auto& id : j["library"])
            if (id.is_string() && d.library.size() < 100) d.library.push_back(id.get<std::string>().substr(0, 60));
    if (j.contains("rules") && j["rules"].is_object())
        for (const auto& [name, e] : j["rules"].items()) {
            if (!e.is_object() || name.empty() || d.rules.size() >= kMaxPieces) continue;
            PartRule r;
            r.custom = e.value("custom", false);
            if (e.contains("cost") && e["cost"].is_array() && e["cost"].size() == 2 && e["cost"][0].is_number() && e["cost"][1].is_number()) {
                r.cost_min = std::clamp(e["cost"][0].get<float>(), 0.0f, 100000.0f);
                r.cost_max = std::clamp(e["cost"][1].get<float>(), r.cost_min, 100000.0f);
            }
            if (e.contains("bolts") && e["bolts"].is_array()) {
                r.has_bolts = true;
                for (const auto& b : e["bolts"])
                    if (b.is_array() && b.size() == 3 && b[0].is_number() && b[1].is_number() && b[2].is_number() && r.bolts.size() < 32)
                        r.bolts.push_back({std::clamp(b[0].get<float>(), -2000.0f, 2000.0f), std::clamp(b[1].get<float>(), -2000.0f, 2000.0f),
                                           std::clamp(b[2].get<float>(), -2000.0f, 2000.0f)});
            }
            for (const char* k : {"attach", "remove"})
                if (e.contains(k) && e[k].is_array())
                    for (const auto& n : e[k])
                        if (n.is_string()) (k[0] == 'a' ? r.attach : r.remove).push_back(n.get<std::string>().substr(0, 40));
            r.mutex = e.contains("mutex") && e["mutex"].is_number_unsigned() ? e["mutex"].get<uint64_t>() : uint64_t(0);
            d.rules[name.substr(0, 40)] = std::move(r);
        }
    out = std::move(d);
    return true;
}

namespace {
// One original (mesh) piece per draw part of a loaded model, each around its own middle.
void mesh_pieces(const Model& m, ModelDoc& d) {
    std::set<std::string> taken;
    for (const auto& dp : m.parts) {
        if (dp.count < 3) continue;
        MPiece p;
        p.shape = Shape::mesh;
        p.node = dp.node;
        const bool prefixed = !dp.node.empty() && (dp.node[0] == '#' || dp.node[0] == '$' || dp.node[0] == '^');
        p.region = !prefixed ? 2 : dp.node[0] == '#' ? 1 : dp.node[0] == '^' ? 3 : 2;
        p.part = prefixed ? dp.node.substr(1) : dp.node;
        p.name = p.part.empty() ? std::string("piece") : p.part;
        const std::string base = p.name;
        for (int n = 2; taken.count(p.name); ++n) p.name = base + " " + std::to_string(n);
        taken.insert(p.name);
        Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        for (uint32_t i = dp.first; i < dp.first + dp.count; ++i) {
            const auto& v = m.vertices[i];
            lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
            hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
        }
        const Vec3 c = (lo + hi) * 0.5f;
        p.pos = c;
        p.base = {std::max(hi.x - lo.x, 0.01f), std::max(hi.y - lo.y, 0.01f), std::max(hi.z - lo.z, 0.01f)};
        p.size = p.base;
        p.pivot = dp.pivot - c;
        p.axis = dp.axis;
        for (uint32_t i = dp.first; i < dp.first + dp.count / 3 * 3; ++i) {
            Vertex v = m.vertices[i];
            v.pos[0] -= c.x; v.pos[1] -= c.y; v.pos[2] -= c.z;
            p.mesh.push_back(v);
        }
        p.texture = dp.texture;  // the caller checks it against its picture list
        for (int k = 0; k < 3; ++k) p.color[k] = std::clamp(dp.color[k], 0.0f, 1.0f);
        p.paint = dp.paint;
        p.spare = dp.open_state || dp.photo_model;
        d.pieces.push_back(std::move(p));
        if (d.pieces.size() >= kMaxPieces) break;
    }
}
}  // namespace

bool model_from_car(const AssetPack& pack, const std::string& folder, ModelDoc& out, std::string& error, bool upscaled) {
    const std::string rel = "cars/" + folder + "/" + folder + ".gltf";
    Model m;
    if (!load_original_model(pack, rel, m, error, upscaled)) return false;
    ModelDoc d;
    d.name = folder;
    d.source_car = folder;
    d.link_sides = false;  // the original pieces aren't named Left / Right
    if (auto g = pack.load_json(rel); g && g->contains("images"))
        for (const auto& im : (*g)["images"]) d.texture_files.push_back(im.value("uri", std::string()));
    mesh_pieces(m, d);
    for (auto& p : d.pieces) p.texture = p.texture < int(d.texture_files.size()) ? p.texture : -1;
    if (d.pieces.empty()) { error = "no pieces in " + rel; return false; }
    auto images = std::make_shared<std::vector<Image>>(m.textures);
    d.images = images;
    out = std::move(d);
    return true;
}

ModelDoc doc_from_mesh(const Model& m, const std::string& name) {
    ModelDoc d;
    d.name = name;
    d.link_sides = false;
    mesh_pieces(m, d);
    for (auto& p : d.pieces) p.texture = p.texture < int(m.textures.size()) ? p.texture : -1;
    d.images = std::make_shared<std::vector<Image>>(m.textures);
    return d;
}

void load_model_images(const AssetPack& pack, ModelDoc& doc, bool upscaled) {
    auto images = std::make_shared<std::vector<Image>>();
    for (const auto& f : doc.texture_files) {
        const std::string rel = "cars/" + doc.source_car + "/" + f;
        std::optional<Image> img;
        if (!f.empty() && !doc.source_car.empty()) {
            if (upscaled && pack.exists("hd/" + rel)) img = pack.load_image("hd/" + rel);
            if (!img) img = pack.load_image(rel);
        }
        images->push_back(img ? std::move(*img) : Image{});
    }
    doc.images = images;
}

size_t model_triangles(const ModelDoc& doc) {
    size_t n = 0;
    for (const auto& p : doc.pieces) {
        if (p.shape == Shape::mesh && p.hidden) continue;
        if (p.shape == Shape::mesh) { n += p.mesh.size() / 3 * (size_t(1) << (2 * std::clamp(p.detail, 0, 3))); continue; }
        for (const auto& t : shape_triangles(p)) n += t.size() / 3;
    }
    return n;
}

bool write_remodel(const ModelDoc& doc, const AssetPack& pack, const std::string& custom_root, std::string& error,
                   size_t* triangles) {
    const std::string& car = doc.source_car;
    if (car.empty() || !pack.exists("cars/" + car + "/car.json")) { error = "not a remodel of an official car"; return false; }
    const ImportedModel im = to_imported(doc);
    const fs::path dir = u8path(custom_root) / "hd" / "cars" / u8path(car);
    Model original;
    std::string err;
    std::string scene = car;
    if (load_original_model(pack, "cars/" + car + "/" + car + ".gltf", original, err)) scene = original.name;
    if (!write_car_model(im, u8str(dir), car, scene, error)) return false;
    auto info = pack.read_bytes("cars/" + car + "/car.json");  // the same parts, rules and bolts
    if (!info) { error = "can't read the car's parts"; return false; }
    std::ofstream o(dir / "car.json", std::ios::binary | std::ios::trunc);
    o.write(reinterpret_cast<const char*>(info->data()), std::streamsize(info->size()));
    if (!o) { error = "can't write car.json"; return false; }
    if (triangles) {
        *triangles = 0;
        for (const auto& m : im.meshes) *triangles += m.verts.size() / 3;
    }
    return true;
}

std::vector<std::string> part_words(const std::string& name) {
    static const std::set<std::string> skip = {"left", "right", "front", "back", "rear", "l", "r", "f", "b", "lf", "rf", "lr", "rr",
                                               "fl", "fr", "bl", "br", "the", "of", "and", "performance", "custom", "stock", "new",
                                               "old", "big", "small", "s", "t"};
    std::vector<std::string> out;
    std::string w;
    auto flush = [&] {
        if (w.size() > 3 && w.back() == 's' && w[w.size() - 2] != 's') w.pop_back();  // wheels -> wheel
        if (w == "tyre") w = "tire";
        if (w == "bonnet") w = "hood";
        if (!w.empty() && !skip.count(w) && !std::isdigit(static_cast<unsigned char>(w[0])) &&
            std::find(out.begin(), out.end(), w) == out.end())
            out.push_back(w);
        w.clear();
    };
    for (char c : name) {
        const unsigned char u = static_cast<unsigned char>(c);
        if (std::isalnum(u)) w += char(std::tolower(u));
        else flush();
    }
    flush();
    return out;
}

// Bikes: typical prices and real bolt counts of motorcycle parts (1970s-2000s), by a word in the part's name. The
// first entry whose word the name holds wins, so more specific words come first.
PartSuggestion suggest_bike_part(const std::string& name, int region) {
    struct Row { const char* word; float lo, hi; int bolts; };
    static const Row rows[] = {
        {"crankcase", 80, 350, 0}, {"case", 80, 350, 0}, {"gearbox", 60, 400, 4}, {"transmission", 60, 400, 4},
        {"head", 30, 160, 4}, {"cylinder", 30, 150, 4}, {"fin", 30, 150, 4}, {"rocker", 10, 60, 6}, {"valve", 10, 60, 6},
        {"carburetor", 25, 180, 2}, {"carb", 25, 180, 2}, {"throttle", 25, 180, 2}, {"cleaner", 5, 40, 2}, {"filter", 2, 40, 1},
        {"header", 15, 120, 2}, {"exhaust", 15, 120, 2}, {"pipe", 15, 120, 2}, {"chamber", 20, 140, 2}, {"muffler", 15, 110, 2},
        {"primary", 15, 90, 12}, {"clutch", 10, 60, 10}, {"cam", 10, 60, 9}, {"stator", 10, 60, 8}, {"pan", 15, 80, 12},
        {"oil", 15, 90, 3}, {"starter", 10, 60, 2}, {"kick", 5, 30, 1}, {"plug", 1, 6, 1}, {"coil", 5, 40, 2},
        {"battery", 10, 50, 2}, {"radiator", 30, 150, 3}, {"tank", 25, 200, 2}, {"seat", 10, 90, 2}, {"fender", 10, 80, 4},
        {"cover", 5, 35, 1}, {"headlight", 10, 60, 2}, {"light", 5, 35, 2}, {"signal", 3, 15, 1}, {"mirror", 3, 20, 1},
        {"speedometer", 10, 60, 2}, {"gauge", 10, 60, 2}, {"plate", 2, 12, 2}, {"fairing", 40, 300, 12}, {"cowl", 20, 120, 4},
        {"windshield", 15, 90, 4}, {"screen", 15, 90, 4}, {"saddlebag", 30, 160, 4}, {"bag", 30, 160, 4}, {"trunk", 40, 200, 4},
        {"tire", 15, 90, 0}, {"tyre", 15, 90, 0}, {"wheel", 25, 180, 1}, {"fork", 30, 150, 2}, {"clamp", 15, 80, 1}, {"handlebar", 10, 80, 4},
        {"bar", 10, 80, 4}, {"grip", 2, 10, 0}, {"caliper", 15, 90, 2}, {"disc", 15, 80, 6}, {"master", 10, 60, 2},
        {"brake", 10, 60, 1}, {"swingarm", 30, 160, 1}, {"shock", 15, 110, 2}, {"chain", 10, 60, 1}, {"belt", 20, 90, 1},
        {"sprocket", 8, 45, 4}, {"footpeg", 3, 20, 1}, {"peg", 3, 20, 1}, {"floorboard", 10, 50, 2}, {"kickstand", 5, 25, 1},
        {"stand", 5, 40, 2}, {"frame", 50, 300, 0}, {"stay", 10, 60, 2}, {"guard", 5, 40, 2}, {"rack", 10, 60, 4},
        {"sidecar", 150, 900, 6}};
    const auto words = part_words(name);
    for (const auto& r : rows)
        if (std::find(words.begin(), words.end(), r.word) != words.end()) return {r.lo, r.hi, r.bolts, true};
    // a word that starts with one of ours ("headlights" -> headlight, "handlebars" -> handlebar)
    for (const auto& r : rows)
        for (const auto& w : words)
            if (w.rfind(r.word, 0) == 0) return {r.lo, r.hi, r.bolts, true};
    static const PartSuggestion by_tab[4] = {{10, 60, 2}, {15, 90, 3}, {10, 60, 2}, {10, 60, 2}};
    return by_tab[std::clamp(region, 1, 3)];
}

OfficialStats official_stats(const AssetPack& pack) {
    OfficialStats s;
    std::vector<int> part_counts, bolt_counts;
    for (const auto& info : list_cars(pack)) {
        if (info.kind != VehicleKind::car) continue;  // cars are guessed from cars only (bikes: suggest_bike_part)
        if (!info.kind_id.empty() && info.kind_id != "car") continue;  // semis, campers, RVs...: not cars to measure by
        if (!info.set.empty() || shipped_new_car_id(info.id) || shipped_rig_id(info.id)) continue;  // the 2002-2010 cars were measured by these
        if (info.enhanced || buggy_id(info.id) || (info.id >= kFirstBikeId && info.id < 1000)) continue;  // not the buggies, nor ATVs or karts read before their types load
        CarDef def;
        std::string err;
        if (!load_cardef(pack, info.folder, def, err, false)) continue;  // the official cars as shipped
        int stock = 0, bolts = 0;
        for (const auto& p : def.parts) {
            s.parts.push_back({part_words(p.name), int(p.region), p.cost_min, p.cost_max, int(p.bolts.size())});
            if (!p.custom) { ++stock; bolts += int(p.bolts.size()); }
        }
        if (bolts == 0) continue;  // Santa's sleigh: nothing bolted on, not a car to measure jobs by
        part_counts.push_back(stock);
        bolt_counts.push_back(bolts);
    }
    s.cars = int(part_counts.size());
    if (s.cars) {
        std::sort(part_counts.begin(), part_counts.end());
        std::sort(bolt_counts.begin(), bolt_counts.end());
        s.min_parts = part_counts.front(); s.max_parts = part_counts.back();
        s.min_bolts = bolt_counts.front(); s.max_bolts = bolt_counts.back();
        s.median_bolts = bolt_counts[bolt_counts.size() / 2];
    }
    return s;
}

PartSuggestion suggest_part(const OfficialStats& s, const std::string& name, int region) {
    PartSuggestion out;
    const auto words = part_words(name);
    int best = 0;
    std::vector<const OfficialStats::Part*> like;
    for (int pass = 0; pass < 2 && like.empty(); ++pass) {  // the same tab first, then any
        best = 0;
        for (const auto& p : s.parts) {
            if (pass == 0 && p.region != region) continue;
            int shared = 0;
            for (const auto& w : words) shared += std::find(p.words.begin(), p.words.end(), w) != p.words.end();
            if (shared == 0 || shared < best) continue;
            if (shared > best) { best = shared; like.clear(); }
            like.push_back(&p);
        }
    }
    out.matched = !like.empty();
    if (like.empty())  // nothing alike: the tab's usual part
        for (const auto& p : s.parts) if (p.region == region) like.push_back(&p);
    if (like.empty()) return out;
    auto median = [&](auto get) {
        std::vector<float> v;
        for (const auto* p : like) v.push_back(get(*p));
        std::sort(v.begin(), v.end());
        return v[v.size() / 2];
    };
    out.cost_min = median([](const OfficialStats::Part& p) { return p.cost_min; });
    out.cost_max = std::max(out.cost_min, median([](const OfficialStats::Part& p) { return p.cost_max; }));
    out.bolts = int(std::lround(median([](const OfficialStats::Part& p) { return float(p.bolts); })));
    return out;
}

std::vector<Vec3> suggest_bolts(int n, Vec3 lo, Vec3 hi, Vec3 carlo, Vec3 carhi, int region, bool wheel) {
    std::vector<Vec3> out;
    if (n <= 0) return out;
    const Vec3 c = (lo + hi) * 0.5f, size = hi - lo, cc = (carlo + carhi) * 0.5f, ch = (carhi - carlo) * 0.5f;
    if (wheel) {  // lug nuts in a ring on the outside of the wheel
        const float side = c.z >= cc.z ? hi.z + 0.5f : lo.z - 0.5f, r = std::min(size.x, size.y) * 0.18f;
        for (int k = 0; k < n; ++k) {
            const float a = 2 * kPi * float(k) / float(n);
            out.push_back({c.x + r * std::cos(a), c.y + r * std::sin(a), side});
        }
        return out;
    }
    // The face that looks out of the car (engine parts: their top, where the mechanic reaches them).
    int axis = 1;
    float sign = 1;
    if (region != 1) {
        float best = -1;
        for (int a = 0; a < 3; ++a) {
            const float d = (comp(c, a) - comp(cc, a)) / std::max(comp(ch, a), 1.0f);
            if (std::abs(d) > best) { best = std::abs(d); axis = a; sign = d >= 0 ? 1.0f : -1.0f; }
        }
    }
    const int ua = (axis + 1) % 3, va = (axis + 2) % 3;
    const float face = sign > 0 ? comp(hi, axis) + 0.5f : comp(lo, axis) - 0.5f;
    const float wu = comp(size, ua) * 0.76f, wv = comp(size, va) * 0.76f;
    auto at = [&](float u, float v) {
        float p[3];
        p[axis] = face;
        p[ua] = comp(c, ua) + u;
        p[va] = comp(c, va) + v;
        return Vec3{p[0], p[1], p[2]};
    };
    if (n == 1) { out.push_back(at(0, 0)); return out; }
    const float per = 2 * (wu + wv);  // spread evenly round the face, a little in from its edge
    for (int k = 0; k < n; ++k) {
        float t = per * (float(k) + 0.5f) / float(n);
        float u, v;
        if (t < wu) { u = -wu / 2 + t; v = -wv / 2; }
        else if ((t -= wu) < wv) { u = wu / 2; v = -wv / 2 + t; }
        else if ((t -= wv) < wu) { u = wu / 2 - t; v = wv / 2; }
        else { t -= wu; u = -wu / 2; v = wv / 2 - t; }
        out.push_back(at(u, v));
    }
    return out;
}

bool model_faces_plus_x(const ModelDoc& doc) {
    double front = 0, rear = 0;
    int nf = 0, nr = 0;
    for (const auto& p : doc.pieces) {
        if (p.shape != Shape::wheel || p.region != 3) continue;
        std::string n = p.name;
        for (auto& c : n) c = char(std::tolower(static_cast<unsigned char>(c)));
        auto has = [&](const char* w) { return (" " + n + " ").find(std::string(" ") + w + " ") != std::string::npos; };
        if (has("front")) { front += p.pos.x; ++nf; }
        else if (has("rear") || has("back")) { rear += p.pos.x; ++nr; }
    }
    return !(nf && nr) || front / nf > rear / nr;
}

std::vector<WheelPoint> wheel_points(const ModelDoc& doc) {
    std::vector<WheelPoint> out;
    for (const auto& p : doc.pieces) {
        if (p.shape != Shape::wheel || p.hidden || p.spare) continue;
        WheelPoint w;
        w.node = piece_node(p);
        w.at = {p.pos.x, p.pos.y, p.pos.z};
        w.radius = std::max(p.size.x, p.size.y) * 0.5f;
        if (w.radius < 2) continue;  // a knob or a pulley, not a road wheel
        if (w.at[1] - w.radius > kGroundY + 0.5f * w.radius) continue;  // off the ground: a steering wheel or a spare
        out.push_back(w);
    }
    return out;
}

nlohmann::json wheel_points_json(const ModelDoc& doc) {
    nlohmann::json a = nlohmann::json::array();
    for (const auto& w : wheel_points(doc))
        a.push_back({{"node", w.node}, {"at", {w.at[0], w.at[1], w.at[2]}}, {"radius", w.radius}});
    return a;
}

bool write_model_car(const ModelDoc& doc, const std::string& custom_root, const std::string& folder, int id,
                     std::string& error, const OfficialStats* stats, std::string* report, const AssetPack* library, bool fresh) {
    ImportedModel im = to_imported(doc);
    SpecFile spec = spec_from_model(im, doc.name);
    spec.engine = doc.engine;  // import.cpp writes "engine" and "kind" into car.json (once) before the custom index
    spec.kind = doc.kind;
    spec.upright = kind_profile(doc.kind).lean > 0 && doc.upright;
    // Suggestions for every part: price and bolts like the official parts most like it (kept parts overwrite them).
    if (stats && !stats->parts.empty()) {
        Vec3 carlo{1e9f, 1e9f, 1e9f}, carhi{-1e9f, -1e9f, -1e9f};
        std::map<std::string, std::pair<Vec3, Vec3>> box;
        for (const auto& m : im.meshes) {
            auto& b = box.try_emplace(m.name, Vec3{1e9f, 1e9f, 1e9f}, Vec3{-1e9f, -1e9f, -1e9f}).first->second;
            for (const auto& v : m.verts) {
                const Vec3 p{v.pos[0], v.pos[1], v.pos[2]};
                b.first = {std::min(b.first.x, p.x), std::min(b.first.y, p.y), std::min(b.first.z, p.z)};
                b.second = {std::max(b.second.x, p.x), std::max(b.second.y, p.y), std::max(b.second.z, p.z)};
                carlo = {std::min(carlo.x, p.x), std::min(carlo.y, p.y), std::min(carlo.z, p.z)};
                carhi = {std::max(carhi.x, p.x), std::max(carhi.y, p.y), std::max(carhi.z, p.z)};
            }
        }
        const bool bike = kind_profile(doc.kind).prices == "bike";
        for (auto& sp : spec.parts) {
            // bikes price and bolt their parts from motorcycle parts, never from the cars' (and the other way round)
            const PartSuggestion sug = bike ? suggest_bike_part(sp.name, sp.region) : suggest_part(*stats, sp.name, sp.region);
            sp.cost_min = sug.cost_min;
            sp.cost_max = sug.cost_max;
            const auto words = part_words(sp.name);
            const bool wheel = !bike && (std::find(words.begin(), words.end(), "wheel") != words.end() ||
                                         std::find(words.begin(), words.end(), "tire") != words.end());  // a car's lug nuts
            if (auto it = box.find(sp.mesh); it != box.end())
                for (const Vec3& b : suggest_bolts(std::min(sug.bolts, 32), it->second.first, it->second.second, carlo, carhi, sp.region, wheel))
                    im.bolts.push_back({sp.mesh, b});
        }
    }
    // The model's own rules: aftermarket flag, price, bolts and mutex now; the dependencies once ids are final.
    auto rule_of = [&](const SpecPart& sp) -> const PartRule* {
        if (sp.mesh.size() < 2) return nullptr;
        auto it = doc.rules.find(sp.mesh.substr(1));
        return it == doc.rules.end() ? nullptr : &it->second;
    };
    for (auto& sp : spec.parts) {
        const PartRule* r = rule_of(sp);
        if (!r) continue;
        sp.custom = r->custom;
        sp.mutex = r->mutex;
        if (r->cost_min >= 0) { sp.cost_min = r->cost_min; sp.cost_max = r->cost_max; }
        if (r->has_bolts) {
            im.bolts.erase(std::remove_if(im.bolts.begin(), im.bolts.end(), [&](const auto& b) { return b.first == sp.mesh; }), im.bolts.end());
            for (const auto& b : r->bolts) im.bolts.push_back({sp.mesh, Vec3{b[0], b[1], b[2]}});
        }
    }
    std::map<std::string, const MPiece*> by_node;
    for (const auto& p : doc.pieces) by_node[piece_node(p)] = &p;
    spec.extra["wheels"] = wheel_points_json(doc);
    for (const auto& p : doc.pieces)  // A4: where it tows from (a tow ball) or is towed by (a trailer's coupler)
        if (p.hitch && !p.hidden) { spec.extra["hitch"] = {{"at", {p.pos.x, p.pos.y, p.pos.z}}, {"node", piece_node(p)}}; break; }
    if (auto mv = node_moves(doc); !mv.empty()) {  // A5: parts that hinge or slide
        nlohmann::json arr = nlohmann::json::array();
        for (const auto& m : mv)
            arr.push_back({{"node", m.node}, {"pivot", {m.pivot.x, m.pivot.y, m.pivot.z}}, {"axis", {m.axis.x, m.axis.y, m.axis.z}},
                           {"angle", m.angle}, {"slide", {m.slide.x, m.slide.y, m.slide.z}}});
        spec.extra["moves"] = arr;
    }
    {  // C1: the wheels that steer, each turning about its own middle
        nlohmann::json arr = nlohmann::json::array();
        std::set<std::string> seen;
        for (const auto& p : doc.pieces)
            if (p.steers && p.shape == Shape::wheel && !p.hidden && seen.insert(piece_node(p)).second)
                arr.push_back({{"node", piece_node(p)}, {"pivot", {p.pos.x, p.pos.y, p.pos.z}}});
        if (!arr.empty()) spec.extra["steers"] = arr;
    }
    {  // A7: where decals may go (the marked pieces' meshes)
        std::vector<std::string> spots;
        for (const auto& p : doc.pieces)
            if (p.decal && !p.hidden) {
                const std::string n = piece_node(p);
                if (std::find(spots.begin(), spots.end(), n) == spots.end()) spots.push_back(n);
            }
        if (!spots.empty()) spec.extra["decal_spots"] = spots;
        std::vector<std::string> inside;  // the living area's pieces (the Workshop's INTERIOR tab)
        for (const auto& p : doc.pieces)
            if (p.interior && !p.hidden) {
                const std::string n = piece_node(p);
                if (std::find(inside.begin(), inside.end(), n) == inside.end()) inside.push_back(n);
            }
        if (!inside.empty()) spec.extra["interior"] = inside;
        std::vector<std::string> roof;  // the Roof two-tone's pieces
        for (const auto& p : doc.pieces)
            if (p.roof && p.paint && !p.hidden) {
                const std::string n = piece_node(p);
                if (std::find(roof.begin(), roof.end(), n) == roof.end()) roof.push_back(n);
            }
        if (!roof.empty()) spec.extra["roof"] = roof;
        nlohmann::json zones = nlohmann::json::object();  // M1/M4: Body Paint's zones, by mesh (first piece wins)
        for (const auto& p : doc.pieces)
            if (!p.zone.empty() && !p.hidden) {
                const std::string n = piece_node(p);
                if (!zones.contains(n)) zones[n] = p.zone;
            }
        if (!zones.empty()) spec.extra["paint_zones"] = zones;
        std::vector<std::string> low;  // M2 stance: the pieces that stay with the wheels when the body rises
        for (const auto& p : doc.pieces)
            if (p.with_wheel && !p.hidden) {
                const std::string n = piece_node(p);
                if (std::find(low.begin(), low.end(), n) == low.end()) low.push_back(n);
            }
        if (!low.empty()) spec.extra["with_wheel"] = low;
        if (doc.stripe_set && !doc.prop) spec.extra["stripe_guide"] = {{"centre_z", doc.stripe_z}, {"body_line_y", doc.stripe_y}};
    }
    for (auto& sp : spec.parts)
        if (auto it = by_node.find(sp.mesh); it != by_node.end()) sp.special = it->second->special;
    // The official cars face -x (their nose away from the workshop's start view); a car built facing +x, front
    // wheels at +x like the Model Creator's starter car, is turned half round about y so it stands like them.
    // Meshes, the model's bolts, pivots and spin axes turn together (bolts kept from the car editor below are in
    // the made car's space already); library parts fitted afterwards find its spots unturned.
    if (doc.kind != "bike" && model_faces_plus_x(doc)) {
        auto turn = [](float* v) { v[0] = -v[0]; v[2] = -v[2]; };
        for (auto& mesh : im.meshes)
            for (auto& v : mesh.verts) { turn(v.pos); turn(v.normal); }
        for (auto& b : im.bolts) b.second = {-b.second.x, b.second.y, -b.second.z};
        for (auto& [n, a] : im.axes) a = {-a.x, a.y, -a.z};
        for (auto& [n, p] : im.pivots) p = {-p.x, p.y, -p.z};
        // the car.json points taken from the model above (wheels, hitch, moves) turn with it
        auto turn_json = [](nlohmann::json& a) {
            if (a.is_array() && a.size() == 3 && a[0].is_number() && a[2].is_number()) { a[0] = -a[0].get<float>(); a[2] = -a[2].get<float>(); }
        };
        if (auto it = spec.extra.find("wheels"); it != spec.extra.end() && it->is_array())
            for (auto& w : *it) if (w.is_object() && w.contains("at")) turn_json(w["at"]);
        if (auto it = spec.extra.find("hitch"); it != spec.extra.end() && it->is_object() && it->contains("at")) turn_json((*it)["at"]);
        if (auto it = spec.extra.find("steers"); it != spec.extra.end() && it->is_array())
            for (auto& w : *it) if (w.is_object() && w.contains("pivot")) turn_json(w["pivot"]);
        if (auto it = spec.extra.find("stripe_guide"); it != spec.extra.end() && it->is_object())  // turned: across flips
            (*it)["centre_z"] = -(*it)["centre_z"].get<float>();
        if (auto it = spec.extra.find("moves"); it != spec.extra.end() && it->is_array())
            for (auto& m : *it)
                for (const char* k : {"pivot", "axis", "slide"})
                    if (m.is_object() && m.contains(k)) turn_json(m[k]);
    }
    // Made before: keep what the car editor set up for the pieces that are still there.
    int kept_bolts = 0;  // parts whose bolts came from the Car Editor (said in the report: Remake fresh drops them)
    AssetPack old_pack;
    old_pack.open(custom_root);
    CarDef old;
    std::string err;
    if (old_pack.exists("cars/" + folder + "/car.json") && load_cardef(old_pack, folder, old, err)) {
        if (auto oj = old_pack.load_json("cars/" + folder + "/car.json"); oj && oj->is_object())  // the editor's own fields
            for (const auto& [k, v] : oj->items())
                if (k != "name" && k != "id" && k != "min_skill" && k != "sounds" && k != "source" && k != "parts" &&
                    k != "engine" && k != "kind" && k != "upright" && k != "wheels" && k != "decal_spots" && k != "interior" && k != "moves" && k != "hitch" && k != "roof" && k != "steers" &&
                    k != "paint_zones" && k != "stripe_guide" && k != "with_wheel")
                    spec.extra[k] = v;
        id = old.id;
        spec.name = old.name;
        spec.min_skill = old.min_skill;
        std::set<int> used;
        std::map<std::string, const PartDef*> old_by_mesh;
        for (const auto& op : old.parts) old_by_mesh[op.mesh] = &op;
        for (auto& sp : spec.parts)
            if (auto it = old_by_mesh.find(sp.mesh); it != old_by_mesh.end()) used.insert(it->second->id);
        std::set<int> kept_ids = used;
        for (auto& sp : spec.parts) {
            auto it = old_by_mesh.find(sp.mesh);
            if (it == old_by_mesh.end()) {  // a new piece: a free number in its tab's range
                int n = sp.region == 1 ? 1 : sp.region == 3 ? 1001 : 101;
                while (used.count(n)) ++n;
                used.insert(n);
                sp.id = n;
                continue;
            }
            const PartDef& op = *it->second;
            sp.id = op.id;  // the same part number either way (saves still know it)
            if (fresh) continue;  // Remake fresh: the suggestions and the model's rules, nothing kept
            // set up in the car editor before: its own price and bolts replace the suggestions (untouched ones don't)
            if (!op.bolts.empty()) ++kept_bolts;
            if (!op.bolts.empty())
                im.bolts.erase(std::remove_if(im.bolts.begin(), im.bolts.end(), [&](const auto& b) { return b.first == sp.mesh; }), im.bolts.end());
            const bool priced = !((op.cost_min == 10 && op.cost_max == 100) || (op.cost_min == 0 && op.cost_max == 0)) || !stats;
            const float sug_min = sp.cost_min, sug_max = sp.cost_max;
            sp.id = op.id;
            sp.name = op.name;
            sp.custom = op.custom;
            sp.region = int(op.region);
            sp.cost_min = priced ? op.cost_min : sug_min;
            sp.cost_max = priced ? op.cost_max : sug_max;
            sp.mutex = op.mutex;
            sp.special = op.special;
            sp.vic = op.vic;
            for (int a : op.attach_dep) if (kept_ids.count(a)) sp.attach.push_back(a);  // rules on removed pieces go
            for (int r : op.remove_dep) if (kept_ids.count(r)) sp.remove.push_back(r);
            for (const auto& b : op.bolts) im.bolts.push_back({sp.mesh, Vec3{b[0], b[1], b[2]}});
        }
    }
    {  // the rules' dependencies, by part name, for parts the car editor hasn't set up (they have none yet)
        std::map<std::string, int> id_of;
        for (const auto& sp : spec.parts) if (sp.mesh.size() > 1) id_of[sp.mesh.substr(1)] = sp.id;
        for (auto& sp : spec.parts) {
            const PartRule* r = rule_of(sp);
            if (!r || !sp.attach.empty() || !sp.remove.empty()) continue;
            for (const auto& n : r->attach) if (auto it = id_of.find(n); it != id_of.end() && it->second != sp.id) sp.attach.push_back(it->second);
            for (const auto& n : r->remove) if (auto it = id_of.find(n); it != id_of.end() && it->second != sp.id) sp.remove.push_back(it->second);
        }
    }
    if (report && kind_profile(doc.kind).id != "car") {  // other types: against a typical one (bikes 35-55 parts, 100-190 bolts)
        const KindProfile& kp = kind_profile(doc.kind);
        int bolts = 0, parts = 0;
        for (const auto& sp : spec.parts) {
            if (sp.custom) continue;
            ++parts;
            for (const auto& b : im.bolts) bolts += b.first == sp.mesh;
        }
        char buf[200];
        SDL_snprintf(buf, sizeof buf, "%s: %d parts, %d bolts (a typical %s %d-%d parts, %d-%d bolts): %s.", kp.label.c_str(),
                     parts, bolts, kp.noun.c_str(), kp.parts[0], kp.parts[1], kp.bolts[0], kp.bolts[1],
                     bolts > kp.bolts[1] ? "jobs will run long" : bolts < kp.bolts[0] * 3 / 4 ? "jobs will be quick"
                                                                  : (std::string("jobs about as long as a real ") + kp.noun + "'s").c_str());
        *report = buf;
    } else if (report && stats && stats->cars > 0) {  // the job-length check: bolts are most of a job's work
        int bolts = 0, parts = 0;
        for (const auto& sp : spec.parts) {  // the stock car, as the official cars are counted
            if (sp.custom) continue;
            ++parts;
            for (const auto& b : im.bolts) bolts += b.first == sp.mesh;
        }
        char buf[200];
        SDL_snprintf(buf, sizeof buf, "%d parts, %d bolts (official cars %d-%d parts, %d-%d bolts): %s.", parts, bolts,
                     stats->min_parts, stats->max_parts, stats->min_bolts, stats->max_bolts,
                     bolts > stats->max_bolts * 5 / 4 ? "jobs will run long" : bolts < stats->min_bolts * 3 / 4 ? "jobs will be quick" : "jobs about as long as theirs");
        *report = buf;
    }
    if (report && kept_bolts > 0)
        *report += " Kept the Car Editor's bolts on " + std::to_string(kept_bolts) + (kept_bolts == 1 ? " part" : " parts") +
                   " (TOOLS: Remake fresh drops them).";
    if (!write_imported_car(im, spec, id, custom_root, folder, error)) return false;
    // car.json and the custom index are final here (write_imported_car wrote kind and engine); library parts go on last
    if (library && !doc.library.empty()) {  // library parts offered on this car (the player's overlay of it)
        AssetPack custom;
        custom.open(custom_root);  // the car just written is read from here (exists() looks at the files)
        const auto lib = list_library(*library, nullptr);
        int fitted = 0;
        std::string why;
        for (const auto& id : doc.library) {
            const auto it = std::find_if(lib.begin(), lib.end(), [&](const LibPart& p) { return p.id == id; });
            if (it == lib.end()) { if (why.empty()) why = "no library part " + id; continue; }
            for (const auto& r : fit_to_vehicles(*it, *library, *library, custom, custom_root, {folder})) {
                if (r.ok) ++fitted;
                else if (why.empty()) why = it->name + ": " + r.why;
            }
        }
        if (report) *report += " Library parts: " + std::to_string(fitted) + " of " + std::to_string(doc.library.size()) +
                               (why.empty() ? std::string(".") : " (" + why + ").");
    }
    return true;
}

StandardResult model_standard(const ModelDoc& doc) {
    StandardKit kit = kind_profile(doc.kind).standard;
    auto filled = [&](const StandardRow& r) {
        return !r.lib.empty() && std::find(doc.library.begin(), doc.library.end(), r.lib) != doc.library.end();
    };
    kit.stock.erase(std::remove_if(kit.stock.begin(), kit.stock.end(), filled), kit.stock.end());
    kit.upgrades.erase(std::remove_if(kit.upgrades.begin(), kit.upgrades.end(), filled), kit.upgrades.end());
    std::vector<std::pair<std::string, bool>> parts;
    std::set<std::string> seen;
    for (const auto& p : doc.pieces) {
        if (p.hidden || p.spare) continue;
        const std::string name = p.part.empty() ? p.name : p.part;
        if (!seen.insert(name).second) continue;
        auto it = doc.rules.find(name);
        parts.push_back({name, it != doc.rules.end() && it->second.custom});
    }
    // library parts MAKE CAR fits are aftermarket upgrades unless a stock row names them
    for (const auto& id : doc.library) parts.push_back({id, true});
    StandardResult r = check_standard(kit, parts);
    // the rows were copied: point the result at the type's own rows (they live as long as the profile)
    const StandardKit& own = kind_profile(doc.kind).standard;
    auto remap = [&](std::vector<const StandardRow*>& v, const std::vector<StandardRow>& from) {
        for (auto& p : v)
            for (const auto& o : from)
                if (o.label == p->label) { p = &o; break; }
    };
    remap(r.missing_stock, own.stock);
    remap(r.missing_upgrades, own.upgrades);
    return r;
}

// F5: what the new light shows up: faces turned inside out, two faces in the same place (they flicker under
// shadows), and paper-thin slivers.
std::vector<ModelIssue> light_issues(const ModelDoc& doc) {
    std::vector<ModelIssue> out;
    auto closed = [](Shape s) { return s == Shape::box || s == Shape::round || s == Shape::ball || s == Shape::wedge || s == Shape::spin; };
    for (size_t i = 0; i < doc.pieces.size(); ++i) {
        const MPiece& p = doc.pieces[i];
        if (p.hidden || p.spare || p.shape == Shape::mesh) continue;
        double vol = 0, absvol = 0;
        int tris = 0, thin = 0;
        for (const auto& list : piece_triangles(p))
            for (size_t k = 0; k + 2 < list.size(); k += 3) {
                const Vec3 a{list[k].pos[0], list[k].pos[1], list[k].pos[2]}, b{list[k + 1].pos[0], list[k + 1].pos[1], list[k + 1].pos[2]},
                    c{list[k + 2].pos[0], list[k + 2].pos[1], list[k + 2].pos[2]};
                const Vec3 ctr = p.pos;
                const double v = dot(a - ctr, cross(b - ctr, c - ctr)) / 6.0;
                vol += v;
                absvol += std::abs(v);
                const float area = length(cross(b - a, c - a)) * 0.5f;
                const float e = std::max({length(b - a), length(c - b), length(a - c)});
                ++tris;
                if (e > 3 && area > 1e-4f && area < 0.0002f * e * e) ++thin;  // zero-area ones draw nothing
            }
        if (closed(p.shape) && absvol > 1 && vol < -0.5 * absvol)
            out.push_back({int(i), p.name + " is inside out (its faces look in): flip its size back."});
        if (tris > 0 && thin * 50 > tris && thin >= 4)
            out.push_back({int(i), p.name + " has paper-thin slivers that flicker in the new light (fewer Steps or Slices)."});
    }
    // two square boxes with a face in the same place, looking the same way
    struct Face { int axis; float at; int dir; float lo[2], hi[2]; };
    auto faces = [](const MPiece& p) {
        std::vector<Face> f;
        const float h[3] = {p.size.x / 2, p.size.y / 2, p.size.z / 2}, c[3] = {p.pos.x, p.pos.y, p.pos.z};
        for (int a = 0; a < 3; ++a)
            for (int d : {-1, 1}) {
                Face q{a, c[a] + float(d) * h[a], d, {}, {}};
                int k = 0;
                for (int o = 0; o < 3; ++o)
                    if (o != a) { q.lo[k] = c[o] - h[o]; q.hi[k] = c[o] + h[o]; ++k; }
                f.push_back(q);
            }
        return f;
    };
    auto square = [](const MPiece& p) {
        return p.shape == Shape::box && !p.hidden && !p.spare && p.rot.x == 0 && p.rot.y == 0 && p.rot.z == 0 && p.edge <= 0 &&
               p.taper[0] == 1 && p.taper[1] == 1 && p.bend == 0 && p.rake == 0 && p.fastback == 0;
    };
    int found = 0;
    for (size_t i = 0; i < doc.pieces.size() && found < 6; ++i) {
        if (!square(doc.pieces[i])) continue;
        const auto fi = faces(doc.pieces[i]);
        for (size_t j = i + 1; j < doc.pieces.size() && found < 6; ++j) {
            if (!square(doc.pieces[j])) continue;
            bool hit = false;
            for (const auto& a : faces(doc.pieces[j]))
                for (const auto& b : fi)
                    if (!hit && a.axis == b.axis && a.dir == b.dir && std::abs(a.at - b.at) < 0.05f) {
                        const float w = std::min(a.hi[0], b.hi[0]) - std::max(a.lo[0], b.lo[0]);
                        const float h = std::min(a.hi[1], b.hi[1]) - std::max(a.lo[1], b.lo[1]);
                        if (w > 1 && h > 1 && w * h > 4) hit = true;
                    }
            if (hit) {
                out.push_back({int(j), doc.pieces[j].name + " and " + doc.pieces[i].name + " share a face: it flickers (move one a little)."});
                ++found;
            }
        }
    }
    return out;
}

std::vector<ModelIssue> check_model(const ModelDoc& doc) {
    std::vector<ModelIssue> out;
    if (!doc.prop && doc.source_car.empty()) {  // A3: within its type's triangle budget
        const size_t n = model_triangles(doc), most = size_t(kind_profile(doc.kind).tri_budget);
        if (n > most) out.push_back({-1, "Triangles: " + std::to_string(n) + " of " + std::to_string(most) + " (lower Detail or Steps on big pieces)"});
    }
    if (!doc.prop) {  // Fett's rule: every vehicle gets its standard stock parts and upgrades
        const StandardResult sr = model_standard(doc);
        for (const auto* r : sr.missing_stock)
            out.push_back({-1, "Missing standard part: " + r->label + (r->lib.empty() ? "" : " (TOOLS: Add the standard parts)")});
        for (const auto* r : sr.missing_upgrades)
            out.push_back({-1, "Missing upgrade: " + r->label + (r->lib.empty() ? "" : " (TOOLS: Add the standard parts)")});
        if (sr.upgrades < sr.min_upgrades)
            out.push_back({-1, "Upgrades: " + std::to_string(sr.upgrades) + " of the " + std::to_string(sr.min_upgrades) +
                                   " a " + kind_profile(doc.kind).noun + " should have"});
    }
    const KindProfile& kp = kind_profile(doc.kind);
    struct Box { Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; };
    std::vector<Box> box(doc.pieces.size());
    for (size_t i = 0; i < doc.pieces.size(); ++i) {
        if (doc.pieces[i].hidden || doc.pieces[i].spare) continue;
        for (const auto& t : piece_triangles(doc.pieces[i]))
            for (const auto& v : t) {
                box[i].lo = {std::min(box[i].lo.x, v.pos[0]), std::min(box[i].lo.y, v.pos[1]), std::min(box[i].lo.z, v.pos[2])};
                box[i].hi = {std::max(box[i].hi.x, v.pos[0]), std::max(box[i].hi.y, v.pos[1]), std::max(box[i].hi.z, v.pos[2])};
            }
    }
    auto valid = [&](size_t i) { return box[i].lo.x <= box[i].hi.x; };
    auto touch = [&](size_t a, size_t b, float pad) {
        return box[a].lo.x <= box[b].hi.x + pad && box[b].lo.x <= box[a].hi.x + pad && box[a].lo.y <= box[b].hi.y + pad &&
               box[b].lo.y <= box[a].hi.y + pad && box[a].lo.z <= box[b].hi.z + pad && box[b].lo.z <= box[a].hi.z + pad;
    };
    auto name = [&](size_t i) { return doc.pieces[i].name; };
    int road = 0;
    bool block = false, starter = false, hitch = false;
    for (size_t i = 0; i < doc.pieces.size(); ++i) {
        const MPiece& p = doc.pieces[i];
        if (p.special == 1) block = true;
        if (p.special == 2) starter = true;
        if (p.hitch && !p.hidden) hitch = true;
        if (!valid(i)) continue;
        if (box[i].lo.y < kGroundY - 1.0f) out.push_back({int(i), name(i) + " goes under the ground."});
        bool touches = box[i].lo.y <= kGroundY + 1.0f;
        for (size_t j = 0; j < doc.pieces.size() && !touches; ++j)
            if (j != i && valid(j) && touch(i, j, 1.0f)) touches = true;
        if (!touches) out.push_back({int(i), name(i) + " floats in the air (touches nothing)."});
        if (p.shape == Shape::wheel) {
            const float r = std::max(p.size.x, p.size.y) * 0.5f;
            const float bottom = p.pos.y - r;
            if (bottom <= kGroundY + 0.5f * r) {
                ++road;
                if (bottom > kGroundY + 1.5f) out.push_back({int(i), name(i) + " doesn't reach the ground."});
                // a wheel inside a body piece that has no arch cut for it
                for (size_t j = 0; j < doc.pieces.size(); ++j) {
                    const MPiece& q = doc.pieces[j];
                    if (j == i || !valid(j) || q.region != 2 || q.shape == Shape::wheel || q.finish == 4) continue;
                    if (!q.part.empty() && q.part == p.part) continue;
                    const float ox = std::min(box[i].hi.x, box[j].hi.x) - std::max(box[i].lo.x, box[j].lo.x);
                    const float oy = std::min(box[i].hi.y, box[j].hi.y) - std::max(box[i].lo.y, box[j].lo.y);
                    const float oz = std::min(box[i].hi.z, box[j].hi.z) - std::max(box[i].lo.z, box[j].lo.z);
                    if (ox <= 0 || oy <= 0 || oz <= 0) continue;
                    const float wheel_vol = std::max(1.0f, (box[i].hi.x - box[i].lo.x) * (box[i].hi.y - box[i].lo.y) * (box[i].hi.z - box[i].lo.z));
                    if (ox * oy * oz < 0.25f * wheel_vol) continue;
                    if (q.shape == Shape::outline && !q.cuts.empty()) continue;  // it has arches
                    out.push_back({int(i), name(i) + " cuts into " + name(j) + ": give it a wheel arch (Outline cuts)."});
                    break;
                }
            }
        }
        if (p.region == 1) {  // engine parts poking up through the hood
            float cover = -1e9f;
            bool covered = false;
            for (size_t j = 0; j < doc.pieces.size(); ++j) {
                const MPiece& q = doc.pieces[j];
                if (j == i || !valid(j) || q.region != 2 || q.finish == 4) continue;
                const bool over = box[j].lo.x < box[i].hi.x && box[i].lo.x < box[j].hi.x && box[j].lo.z < box[i].hi.z &&
                                  box[i].lo.z < box[j].hi.z && box[j].hi.y > (box[i].lo.y + box[i].hi.y) / 2;
                if (over) { covered = true; cover = std::max(cover, box[j].hi.y); }
            }
            if (covered && box[i].hi.y > cover + 0.5f && kp.base == VehicleKind::car && p.name.find("Scoop") == std::string::npos &&
                p.name.find("scoop") == std::string::npos)
                out.push_back({int(i), name(i) + " pokes up through the hood."});
        }
    }
    if (doc.prop) return out;  // a prop needs no engine, wheels or parts count
    if (kp.interior) {  // M3: the cabin
        bool windshield = false, dash = false, seats = false;
        std::vector<size_t> seat_i, shell_i;
        for (size_t i = 0; i < doc.pieces.size(); ++i) {
            const MPiece& p = doc.pieces[i];
            if (p.hidden || p.spare || !valid(i)) continue;
            const std::string k = p.part.empty() ? p.name : p.part;
            if (p.name.find("Windshield") != std::string::npos) windshield = true;
            if (k.find("Dash") != std::string::npos) dash = true;
            const bool seat = p.name.find("Seat") != std::string::npos && p.name.find("Cover") == std::string::npos &&
                              p.name.find("Belt") == std::string::npos;
            if (seat) { seats = true; seat_i.push_back(i); }
            const bool outer = !p.interior && p.finish != 4 && p.region == 2 && p.shape != Shape::wheel &&
                               ((k.find("Roof") != std::string::npos) ||
                                (k.find("Door") != std::string::npos && k.find("Handle") == std::string::npos && k.find("Panel") == std::string::npos));
            if (outer) shell_i.push_back(i);
        }
        if (kp.engine && windshield && !dash) out.push_back({-1, "No dash in the cabin (TOOLS, Parts: Standard interior)."});
        if (kp.engine && windshield && !seats) out.push_back({-1, "No seats in the cabin."});
        for (size_t i : seat_i)
            for (size_t j : shell_i) {
                const MPiece& q = doc.pieces[j];
                const bool roof = (q.part.empty() ? q.name : q.part).find("Roof") != std::string::npos;
                const bool ovx = box[i].lo.x < box[j].hi.x && box[j].lo.x < box[i].hi.x;
                if (!ovx) continue;
                if (roof) {
                    const bool ovz = box[i].lo.z < box[j].hi.z && box[j].lo.z < box[i].hi.z;
                    if (ovz && box[i].hi.y > box[j].hi.y + 0.5f) { out.push_back({int(i), name(i) + " pokes up through " + name(j) + "."}); break; }
                } else {
                    const bool ovy = box[i].lo.y < box[j].hi.y && box[j].lo.y < box[i].hi.y;
                    const bool left = box[j].lo.z + box[j].hi.z > 0;
                    const bool out_side = left ? box[i].hi.z > box[j].hi.z + 0.5f : box[i].lo.z < box[j].lo.z - 0.5f;
                    const bool reaches = left ? box[i].hi.z > box[j].lo.z : box[i].lo.z < box[j].hi.z;
                    if (ovy && reaches && out_side) { out.push_back({int(i), name(i) + " pokes out through " + name(j) + "."}); break; }
                }
            }
    }
    {  // F3: clear glass over a cabin with nothing in it
        bool clear = false, inside = false;
        for (const auto& p : doc.pieces) {
            if (p.hidden || p.spare) continue;
            if (is_glass_piece(p) && p.color[1] > 0.45f) clear = true;
            if (p.interior) inside = true;
        }
        if (kp.interior && clear && !inside)
            out.push_back({-1, "Clear glass shows an empty cabin (TOOLS, Parts: Standard interior, or darker glass)."});
    }
    for (const auto& is : light_issues(doc)) out.push_back(is);
    if (kp.hitch && !hitch) out.push_back({-1, "No hitch: mark the coupler (TOOLS: This is the hitch)."});
    if (kp.engine && !block) out.push_back({-1, "No engine block (set Special: Engine block on one piece)."});
    if (kp.engine && !starter) out.push_back({-1, "No starter (set Special: Starter on one piece): it can't start."});
    if (road == 0 && !doc.pieces.empty()) out.push_back({-1, "No wheels on the ground."});
    const size_t tris = model_triangles(doc);
    if (tris > 60000) out.push_back({-1, "Very many triangles (" + std::to_string(tris) + "): slower on older computers."});
    // job length, as MAKE CAR counts parts (pieces sharing a part name are one part)
    std::set<std::string> parts;
    for (const auto& p : doc.pieces) if (!p.hidden && !p.spare) parts.insert(piece_node(p));
    const int n = int(parts.size());
    if (n > kp.parts[1]) out.push_back({-1, std::to_string(n) + " parts: more than a typical " + kp.noun + " (" + std::to_string(kp.parts[1]) + "), jobs will run long."});
    if (n < kp.parts[0] / 2) out.push_back({-1, std::to_string(n) + " parts: far fewer than a typical " + kp.noun + " (" + std::to_string(kp.parts[0]) + "), jobs will be quick."});
    return out;
}

bool backup_model_file(const std::string& dir, const std::string& stem, int keep) {
    namespace fs = std::filesystem;
    std::error_code ec;
    const fs::path src = u8path(dir) / u8path(stem + ".json");
    if (!fs::exists(src, ec)) return false;
    const fs::path bdir = u8path(dir) / "backups" / u8path(stem);
    fs::create_directories(bdir, ec);
    const time_t now = time(nullptr);
    tm t{};
#ifdef _WIN32
    localtime_s(&t, &now);
#else
    localtime_r(&now, &t);
#endif
    char name[40];
    std::strftime(name, sizeof name, "%Y%m%d-%H%M%S", &t);
    // a second save in the same second: -02, -03... after the highest one there (older copies may be pruned)
    int last = 0;
    for (const auto& f : model_backups(dir, stem)) {
        if (f.compare(0, std::strlen(name), name) != 0) continue;
        const std::string rest = f.substr(std::strlen(name));
        if (rest == ".json") last = std::max(last, 1);
        else if (rest.size() == 8 && rest[0] == '-') last = std::max(last, std::atoi(rest.c_str() + 1));
    }
    fs::path dst = bdir / (std::string(name) + ".json");
    if (last >= 99) return false;
    if (last > 0) {
        char extra[8];
        std::snprintf(extra, sizeof extra, "-%02d", last + 1);
        dst = bdir / (std::string(name) + extra + ".json");
    }
    fs::copy_file(src, dst, fs::copy_options::overwrite_existing, ec);
    if (ec) return false;
    auto all = model_backups(dir, stem);
    for (size_t i = size_t(std::max(keep, 1)); i < all.size(); ++i) fs::remove(bdir / u8path(all[i]), ec);
    return true;
}

std::vector<std::string> model_backups(const std::string& dir, const std::string& stem) {
    namespace fs = std::filesystem;
    std::vector<std::string> out;
    std::error_code ec;
    const fs::path bdir = u8path(dir) / "backups" / u8path(stem);
    for (fs::directory_iterator it(bdir, ec), end; !ec && it != end; it.increment(ec))
        if (it->path().extension() == ".json") out.push_back(u8str(it->path().filename()));
    // newest first: by the time, then a same-second extra (-02...) after the plain one
    auto key = [](const std::string& f) {
        std::string k = f.substr(0, f.size() - 5);
        if (k.size() == 15) k += "-01";
        return k;
    };
    std::sort(out.begin(), out.end(), [&](const std::string& a, const std::string& b) { return key(a) > key(b); });
    return out;
}

std::string backup_label(const std::string& file) {
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, s = 0;
    if (std::sscanf(file.c_str(), "%4d%2d%2d-%2d%2d%2d", &y, &mo, &d, &h, &mi, &s) != 6 || mo < 1 || mo > 12) return file;
    static const char* months[] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
    const int h12 = h % 12 == 0 ? 12 : h % 12;
    char b[64];
    std::snprintf(b, sizeof b, "%d %s %d, %d:%02d %s", d, months[mo - 1], y, h12, mi, h < 12 ? "AM" : "PM");
    return b;
}

std::vector<std::string> saved_models(const std::string& dir) {
    std::vector<std::string> out;
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(u8path(dir), ec))
        if (e.is_regular_file(ec) && e.path().extension() == ".json") out.push_back(u8str(e.path().stem()));
    std::sort(out.begin(), out.end());
    return out;
}

// ---- ModelCreator ----

int ModelCreator::partner_of(int i) const {
    if (i < 0 || i >= int(doc.pieces.size())) return -1;
    const std::string other = swap_side(doc.pieces[size_t(i)].name);
    if (other == doc.pieces[size_t(i)].name) return -1;
    for (int k = 0; k < int(doc.pieces.size()); ++k)
        if (k != i && doc.pieces[size_t(k)].name == other) return k;
    return -1;
}

void ModelCreator::sync_partner(int i) {
    if (!doc.link_sides) return;
    const int j = partner_of(i);
    if (j < 0) return;
    if (doc.pieces[size_t(i)].shape == Shape::mesh || doc.pieces[size_t(j)].shape == Shape::mesh) return;
    MPiece m = doc.pieces[size_t(i)];
    m.name = doc.pieces[size_t(j)].name;
    m.node = doc.pieces[size_t(j)].node;
    m.part = swap_side(m.part);
    m.pos.z = -m.pos.z;
    m.rot.x = -m.rot.x;
    m.rot.y = -m.rot.y;
    for (auto& q : m.path) q[2] = -q[2];  // a tube's own depth flips too
    doc.pieces[size_t(j)] = m;
}

void ModelCreator::snap_piece(int i, int axis) {
    // Faces within a few units of another piece's face (where the two overlap on the other axes) line up exactly.
    constexpr float kReach = 3.0f;
    MPiece& p = doc.pieces[size_t(i)];
    const Box3 me = piece_bounds(p);
    const int partner = partner_of(i);
    float best = kReach + 1;
    for (int k = 0; k < int(doc.pieces.size()); ++k) {
        if (k == i || k == partner) continue;
        const Box3 o = piece_bounds(doc.pieces[size_t(k)]);
        bool overlap = true;
        for (int a = 0; a < 3; ++a)
            if (a != axis && (comp(me.hi, a) < comp(o.lo, a) - 0.5f || comp(me.lo, a) > comp(o.hi, a) + 0.5f)) overlap = false;
        if (!overlap) continue;
        for (float d : {comp(o.lo, axis) - comp(me.hi, axis), comp(o.hi, axis) - comp(me.lo, axis),
                        comp(o.lo, axis) - comp(me.lo, axis), comp(o.hi, axis) - comp(me.hi, axis)})
            if (std::abs(d) <= kReach && std::abs(d) < std::abs(best)) best = d;
    }
    if (std::abs(best) <= kReach && std::abs(best) > 1e-4f) {
        float& v = axis == 0 ? p.pos.x : axis == 1 ? p.pos.y : p.pos.z;
        v += best;
    }
}

void ModelCreator::set_value(int row, int axis, float val) {
    if (selected < 0 || selected >= int(doc.pieces.size()) || row < 0 || row > 2 || axis < 0 || axis > 2) return;
    if (!std::isfinite(val)) return;
    begin_edit();
    MPiece& p = doc.pieces[size_t(selected)];
    Vec3& v = row == 0 ? p.pos : row == 1 ? p.rot : p.size;
    float& f = axis == 0 ? v.x : axis == 1 ? v.y : v.z;
    if (row == 0) f = std::clamp(val, -1000.0f, 1000.0f);
    else if (row == 1) { f = std::fmod(val, 360.0f); if (f > 180) f -= 360; if (f <= -180) f += 360; }
    else if (p.shape == Shape::outline && axis < 2) stretch_outline(p, axis, std::clamp(val, 1.0f, 2000.0f));
    else if (p.shape == Shape::spin) stretch_spin(p, axis == 1 ? 1 : 0, std::clamp(val, kMinPieceSize, 2000.0f));
    else if (p.shape == Shape::shell) stretch_shell(p, axis, std::clamp(val, 1.0f, 2000.0f));
    else if (p.shape == Shape::tube) stretch_tube(p, axis, std::clamp(val, kMinPieceSize, 2000.0f));
    else f = std::clamp(val, kMinPieceSize, 2000.0f);
    sync_partner(selected);
    done();
}

std::vector<ModelCreator::Handle> ModelCreator::handles() const {
    std::vector<Handle> out;
    if (selected < 0 || selected >= int(doc.pieces.size())) return out;
    const MPiece& p = doc.pieces[size_t(selected)];
    const M3 r = piece_rot(p);
    const Vec3 X = r * Vec3{1, 0, 0}, Y = r * Vec3{0, 1, 0}, Z = r * Vec3{0, 0, 1};
    auto W = [&](float x, float y, float z) { return r * Vec3{x, y, z} + p.pos; };
    if (p.shape == Shape::outline) {
        for (size_t i = 0; i < p.points.size(); ++i) out.push_back({HandleKind::point, int(i), W(p.points[i][0], p.points[i][1], 0), X, Y});
        for (size_t i = 0; i < p.cuts.size(); ++i) {
            out.push_back({HandleKind::cut_centre, int(i), W(p.cuts[i][0], p.cuts[i][1], 0), X, Y});
            out.push_back({HandleKind::cut_radius, int(i), W(p.cuts[i][0] + p.cuts[i][2], p.cuts[i][1], 0), X, Y});
        }
    } else if (p.shape == Shape::shell) {
        for (size_t i = 0; i < p.sections.size(); ++i) {
            const auto& s = p.sections[i];
            out.push_back({HandleKind::top, int(i), W(s[0], s[2], 0), X, Y});
            out.push_back({HandleKind::bottom, int(i), W(s[0], s[1], 0), X, Y});
            out.push_back({HandleKind::side_top, int(i), W(s[0], s[2], s[4]), Z, Y});
            out.push_back({HandleKind::side_bottom, int(i), W(s[0], s[1], s[3]), Z, Y});
        }
    } else if (p.shape == Shape::spin) {  // the side profile: radius out along x, height up y
        for (size_t i = 0; i < p.points.size(); ++i) out.push_back({HandleKind::point, int(i), W(p.points[i][0], p.points[i][1], 0), X, Y});
    } else if (p.shape == Shape::tube) {  // drags move a point in the piece's x/y; with Ctrl, up/down is its depth (z)
        for (size_t i = 0; i < p.path.size(); ++i)
            out.push_back({HandleKind::tube_point, int(i), W(p.path[i][0], p.path[i][1], p.path[i][2]), X, Y});
    }
    // Drag handles (B3), after the point handles so those win where they meet: three move arrows out from the
    // center along the car's axes, and a size knob on each of the piece's + faces (not on originals).
    const Vec3 ax[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (int a = 0; a < 3; ++a) {  // just past the piece's own reach that way (turned pieces too)
        const float reach = std::abs(X.x * (a == 0) + X.y * (a == 1) + X.z * (a == 2)) * p.size.x * 0.5f +
                            std::abs(Y.x * (a == 0) + Y.y * (a == 1) + Y.z * (a == 2)) * p.size.y * 0.5f +
                            std::abs(Z.x * (a == 0) + Z.y * (a == 1) + Z.z * (a == 2)) * p.size.z * 0.5f + 22;
        out.push_back({HandleKind::move, a, p.pos + ax[a] * reach, ax[a], ax[(a + 1) % 3]});
    }
    if (p.shape != Shape::mesh && (p.shape != Shape::tube || p.path.empty())) {
        const Vec3 lx[3] = {X, Y, Z};
        const float half[3] = {p.size.x * 0.5f, p.size.y * 0.5f, p.size.z * 0.5f};
        for (int a = 0; a < 3; ++a) out.push_back({HandleKind::size, a, p.pos + lx[a] * half[a], lx[a], lx[(a + 1) % 3]});
    }
    return out;
}

void ModelCreator::begin_drag() {
    if (selected < 0) return;
    begin_edit();
}

void ModelCreator::drag_handle(int hi, float du, float dv, bool record) {
    const auto hs = handles();
    if (hi < 0 || hi >= int(hs.size())) return;
    if (record) begin_edit();
    const Handle& h = hs[size_t(hi)];
    if (h.kind == HandleKind::move) {  // the chosen piece and the rest of a multi-pick, along one axis
        for (int k : group()) {
            MPiece& q = doc.pieces[size_t(k)];
            float& v = h.index == 0 ? q.pos.x : h.index == 1 ? q.pos.y : q.pos.z;
            v = std::clamp(v + du, -1000.0f, 1000.0f);
            sync_partner(k);
        }
        done();
        return;
    }
    if (h.kind == HandleKind::size) {
        const bool keep = in_group_;
        in_group_ = true;  // grow() without an undo of its own (the drag's one is already there)
        auto keep_also = also;
        also.clear();
        grow(h.index, du, true);
        also = keep_also;
        in_group_ = keep;
        done();
        return;
    }
    MPiece& p = doc.pieces[size_t(selected)];
    const size_t i = size_t(h.index);
    switch (h.kind) {
        case HandleKind::move:
        case HandleKind::size: break;
        case HandleKind::point: p.points[i][0] += du; p.points[i][1] += dv; break;
        case HandleKind::cut_centre: p.cuts[i][0] += du; p.cuts[i][1] += dv; break;
        case HandleKind::cut_radius: p.cuts[i][2] = std::clamp(p.cuts[i][2] + du, 0.5f, 1000.0f); break;
        case HandleKind::top: p.sections[i][0] += du; p.sections[i][2] = std::max(p.sections[i][2] + dv, p.sections[i][1] + 0.5f); break;
        case HandleKind::bottom: p.sections[i][0] += du; p.sections[i][1] = std::min(p.sections[i][1] + dv, p.sections[i][2] - 0.5f); break;
        case HandleKind::side_top: p.sections[i][4] = std::max(0.5f, p.sections[i][4] + du); p.sections[i][2] = std::max(p.sections[i][2] + dv, p.sections[i][1] + 0.5f); break;
        case HandleKind::side_bottom: p.sections[i][3] = std::max(0.5f, p.sections[i][3] + du); p.sections[i][1] = std::min(p.sections[i][1] + dv, p.sections[i][2] - 0.5f); break;
        case HandleKind::tube_point:
            if (SDL_GetModState() & SDL_KMOD_CTRL) p.path[i][2] += dv;
            else { p.path[i][0] += du; p.path[i][1] += dv; }
            break;
    }
    if (p.shape == Shape::tube) {  // keep the piece's center in the middle of its points
        Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        for (const auto& q : p.path) {
            lo = {std::min(lo.x, q[0]), std::min(lo.y, q[1]), std::min(lo.z, q[2])};
            hi = {std::max(hi.x, q[0]), std::max(hi.y, q[1]), std::max(hi.z, q[2])};
        }
        const Vec3 c = (lo + hi) * 0.5f;
        for (auto& q : p.path) { q[0] -= c.x; q[1] -= c.y; q[2] -= c.z; }
        p.pos = p.pos + piece_rot(p) * c;
        fit_tube_size(p);
    }
    if (p.shape == Shape::outline) fit_outline_size(p);
    if (p.shape == Shape::shell) fit_shell_size(p);
    if (p.shape == Shape::spin) {
        for (auto& q : p.points) q[0] = std::max(0.0f, q[0]);
        fit_spin_size(p);
    }
    sync_partner(selected);
    done();
}

void ModelCreator::end_drag() {}

void ModelCreator::add_point() {
    const auto hs = handles();
    if (active_handle >= 0 && active_handle < int(hs.size()) && hs[size_t(active_handle)].kind == HandleKind::tube_point) {
        MPiece& p = doc.pieces[size_t(selected)];
        if (p.path.size() >= 128) return;
        begin_edit();
        const size_t i = size_t(hs[size_t(active_handle)].index);
        const size_t j = i + 1 < p.path.size() ? i + 1 : i;  // after the last point: a step on in the same direction
        std::array<float, 3> q;
        for (size_t k = 0; k < 3; ++k)
            q[k] = j != i ? (p.path[i][k] + p.path[j][k]) / 2 : p.path[i][k] * 2 - p.path[i ? i - 1 : 0][k];
        p.path.insert(p.path.begin() + std::ptrdiff_t(i + 1), q);
        active_handle += 1;
        fit_tube_size(p);
        sync_partner(selected);
        done();
        return;
    }
    if (active_handle < 0 || active_handle >= int(hs.size()) || hs[size_t(active_handle)].kind != HandleKind::point) return;
    MPiece& p = doc.pieces[size_t(selected)];
    if (p.points.size() >= 256) return;
    begin_edit();
    const size_t i = size_t(hs[size_t(active_handle)].index), j = (i + 1) % p.points.size();
    p.points.insert(p.points.begin() + std::ptrdiff_t(i + 1), {(p.points[i][0] + p.points[j][0]) / 2, (p.points[i][1] + p.points[j][1]) / 2});
    active_handle += 1;  // the new point (points come first in the handle list)
    sync_partner(selected);
    done();
}

void ModelCreator::remove_point() {
    const auto hs = handles();
    if (active_handle < 0 || active_handle >= int(hs.size())) return;
    MPiece& p = doc.pieces[size_t(selected)];
    const Handle& h = hs[size_t(active_handle)];
    if (h.kind == HandleKind::tube_point && p.path.size() > 2) {
        begin_edit();
        p.path.erase(p.path.begin() + h.index);
        fit_tube_size(p);
    } else if (h.kind == HandleKind::point && p.points.size() > 3) {
        begin_edit();
        p.points.erase(p.points.begin() + h.index);
        fit_outline_size(p);
    } else if (h.kind == HandleKind::cut_centre || h.kind == HandleKind::cut_radius) {
        begin_edit();
        p.cuts.erase(p.cuts.begin() + h.index);
    } else if ((h.kind == HandleKind::top || h.kind == HandleKind::bottom || h.kind == HandleKind::side_top ||
                h.kind == HandleKind::side_bottom) && p.sections.size() > 2) {
        begin_edit();
        p.sections.erase(p.sections.begin() + h.index);
        fit_shell_size(p);
    } else return;
    active_handle = -1;
    sync_partner(selected);
    done();
}

void ModelCreator::reset(ModelDoc d, std::string file_stem) {
    person_mode = false;
    doc = std::move(d);
    file = std::move(file_stem);
    selected = doc.pieces.empty() ? -1 : 0;
    also.clear();
    scroll = 0;
    undo_.clear();
    redo_.clear();
    cancel_tool();
    dirty_ = false;
    field_ = Field::none;
    ++version_;
}

void ModelCreator::begin_edit() {
    if (in_group_) return;  // a group change is one undo
    redo_.clear();
    undo_.push_back(doc);
    if (undo_.size() > 200) undo_.erase(undo_.begin());
}
void ModelCreator::done() {
    if (in_group_) return;
    dirty_ = true;
    ++version_;
}

void ModelCreator::toggle_also(int i) {
    if (i < 0 || i >= int(doc.pieces.size())) return;
    if (selected < 0) { select(i); return; }
    if (i == selected) {  // the main one leaves: the next in the group takes its place
        if (also.empty()) { select(-1); return; }
        const int next = also.front();
        also.erase(also.begin());
        auto keep = also;
        select(next);
        also = keep;
        return;
    }
    auto it = std::find(also.begin(), also.end(), i);
    if (it != also.end()) also.erase(it);
    else also.push_back(i);
    status = also.empty() ? "" : std::to_string(also.size() + 1) + " pieces chosen.";
}

std::vector<int> ModelCreator::group() const {
    std::vector<int> v;
    const int n = int(doc.pieces.size());
    auto add = [&](int k) {
        if (k < 0 || k >= n || std::find(v.begin(), v.end(), k) != v.end()) return;
        if (doc.link_sides) {  // its other side follows it anyway
            const int pt = partner_of(k);
            if (pt >= 0 && std::find(v.begin(), v.end(), pt) != v.end()) return;
        }
        v.push_back(k);
    };
    add(selected);
    for (int k : also) add(k);
    return v;
}

bool ModelCreator::group_make(const std::function<void()>& f) {
    if (also.empty() || in_group_ || selected < 0) return false;
    const auto list = group();
    if (list.size() < 2) return false;
    begin_edit();
    in_group_ = true;
    std::vector<int> made;
    for (int k : list) {
        const size_t before = doc.pieces.size();
        selected = k;
        f();
        if (doc.pieces.size() > before) made.push_back(int(doc.pieces.size()) - 1);
    }
    in_group_ = false;
    selected = made.empty() ? -1 : made.front();
    also.assign(made.begin() + (made.empty() ? 0 : 1), made.end());
    status = std::to_string(made.size()) + " pieces made.";
    done();
    return true;
}

bool ModelCreator::in_group(int i) const {
    return i >= 0 && (i == selected || std::find(also.begin(), also.end(), i) != also.end());
}

bool ModelCreator::group_run(const std::function<void()>& f) {
    if (also.empty() || in_group_ || selected < 0) return false;
    const auto list = group();
    if (list.size() < 2) return false;
    begin_edit();
    in_group_ = true;
    const int keep = selected;
    const auto keep_also = also;
    for (int k : list) { selected = k; f(); }
    selected = keep;
    also = keep_also;
    in_group_ = false;
    done();
    return true;
}

namespace {
std::string numbered_free(const std::set<std::string>& taken, const std::string& base, int& n) {
    for (; taken.count(base + " " + std::to_string(n)); ++n) {}
    return base + " " + std::to_string(n);
}
float axis_of(Vec3 v, int a) { return a == 0 ? v.x : a == 1 ? v.y : v.z; }
void set_axis(Vec3& v, int a, float x) { (a == 0 ? v.x : a == 1 ? v.y : v.z) = x; }
}  // namespace

bool ModelCreator::set_moves(int kind, float amount) {
    if (selected < 0 || selected >= int(doc.pieces.size()) || doc.pieces[size_t(selected)].shape == Shape::mesh) return false;
    begin_edit();
    MPiece& p = doc.pieces[size_t(selected)];
    p.moves = std::clamp(kind, 0, kMoveKinds - 1);
    p.move_amount = std::clamp(amount, -400.0f, 400.0f);
    sync_partner(selected);
    status = std::string(move_name(p.moves)) + (p.moves ? ". TOOLS: show moving parts open to see it." : ".");
    done();
    return true;
}

void ModelCreator::set_decal_spot(bool on) {
    if (group_run([&] { set_decal_spot(on); })) return;
    if (selected < 0 || selected >= int(doc.pieces.size())) return;
    MPiece& p = doc.pieces[size_t(selected)];
    begin_edit();
    p.decal = on;
    sync_partner(selected);
    status = on ? "Decals go here." : "No decals here.";
    done();
}

void ModelCreator::set_engine(const std::string& type) {
    if (type == doc.engine) return;
    begin_edit();
    doc.engine = type.substr(0, 32);
    status = "Engine sound: " + (doc.engine.empty() ? std::string("the original") : engine_type_name(doc.engine)) + ".";
    done();
}

const char* material_label(const std::string& m) {
    static const char* n[kMaterialCount] = {"Auto", "Plain", "Paint", "Chrome", "Bare Metal", "Glass", "Rubber", "Plastic", "Lamp Lens"};
    for (int i = 0; i < kMaterialCount; ++i) if (m == kMaterials[i]) return n[i];
    return n[0];
}

const char* lamp_label(const std::string& l) {
    static const char* n[kLampCount] = {"None", "Headlight", "Tail light", "Brake light", "Marker", "Reverse light"};
    for (int i = 0; i < kLampCount; ++i) if (l == kLamps[i]) return n[i];
    return n[0];
}

bool is_glass_piece(const MPiece& p) { return p.finish == 4 || p.zone == "glass" || p.material == "glass"; }

const char* paint_zone_name(const std::string& zone) {
    if (zone == "roof") return "roof";
    if (zone == "upper") return "upper body";
    if (zone == "lower") return "lower body";
    if (zone == "stripe") return "stripe";
    if (zone == "trim") return "trim";
    if (zone == "wood") return "wood panel";
    if (zone == "rim") return "rim";
    if (zone == "glass") return "glass";
    return "none";
}

void ModelCreator::set_zone(const std::string& zone) {
    if (group_run([&] { set_zone(zone); })) return;
    if (selected < 0 || selected >= int(doc.pieces.size())) return;
    begin_edit();
    doc.pieces[size_t(selected)].zone = zone;
    sync_partner(selected);
    status = zone.empty() ? std::string("No paint zone.") : std::string("Paint zone: ") + paint_zone_name(zone) + ".";
    done();
}

void ModelCreator::set_material(const std::string& m) {
    if (group_run([&] { set_material(m); })) return;
    if (selected < 0 || selected >= int(doc.pieces.size())) return;
    begin_edit();
    doc.pieces[size_t(selected)].material = m;
    sync_partner(selected);
    status = std::string("Material: ") + material_label(m) + (m.empty() ? " (the renderer goes by its finish and color)." : ".");
    done();
}

void ModelCreator::set_lamp(const std::string& l) {
    if (group_run([&] { set_lamp(l); })) return;
    if (selected < 0 || selected >= int(doc.pieces.size())) return;
    begin_edit();
    MPiece& p = doc.pieces[size_t(selected)];
    p.lamp = l;
    if (!l.empty() && (p.material.empty() || p.material == "plain")) p.material = "glow";
    if (l.empty() && p.material == "glow") p.material.clear();
    sync_partner(selected);
    status = l.empty() ? std::string("Not a lamp.") : std::string(lamp_label(l)) + ": lights up at night.";
    done();
}

bool ModelCreator::set_glass_clear(float clear) {
    if (selected < 0 || !is_glass_piece(doc.pieces[size_t(selected)])) { status = "Pick a glass piece first."; return false; }
    clear = std::clamp(clear, 0.1f, 1.0f);
    begin_edit();
    MPiece& p = doc.pieces[size_t(selected)];
    const float k = 0.12f + 0.88f * clear;  // darker = less see-through (the renderer's glass pass)
    p.color[0] = 0.55f * k; p.color[1] = 0.75f * k; p.color[2] = 0.85f * k;
    if (p.material.empty()) p.material = "glass";
    sync_partner(selected);
    status = "Glass: " + std::to_string(int(std::lround(clear * 100))) + "% see-through.";
    done();
    return true;
}

void ModelCreator::stripe_guide(int what) {
    if (what == 2) {
        if (!doc.stripe_set) return;
        begin_edit();
        doc.stripe_set = false;
        status = "Stripe guide: automatic.";
        done();
        return;
    }
    if (selected < 0 || selected >= int(doc.pieces.size())) { status = "Pick a piece first."; return; }
    Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    for (const auto& t : piece_triangles(doc.pieces[size_t(selected)]))
        for (const auto& v : t) {
            lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
            hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
        }
    if (lo.x > hi.x) { status = "That piece has no shape."; return; }
    begin_edit();
    if (!doc.stripe_set) {  // the other half starts at its automatic place: the middle line, half way up the model
        float ylo = 1e9f, yhi = -1e9f;
        for (const auto& q : doc.pieces)
            if (!q.hidden)
                for (const auto& t : piece_triangles(q))
                    for (const auto& v : t) { ylo = std::min(ylo, v.pos[1]); yhi = std::max(yhi, v.pos[1]); }
        doc.stripe_z = 0;
        doc.stripe_y = ylo <= yhi ? (ylo + yhi) * 0.5f : 0;
    }
    doc.stripe_set = true;
    if (what == 0) doc.stripe_y = (lo.y + hi.y) * 0.5f;
    else doc.stripe_z = (lo.z + hi.z) * 0.5f;
    status = what == 0 ? "Side stripes run at this height." : "Racing stripes run down this piece's middle.";
    done();
}

void ModelCreator::set_roof(bool on) {
    if (group_run([&] { set_roof(on); })) return;
    if (selected < 0 || selected >= int(doc.pieces.size())) return;
    begin_edit();
    doc.pieces[size_t(selected)].roof = on && doc.pieces[size_t(selected)].paint;
    sync_partner(selected);
    status = on ? "Roof color: Body Paint's Roof repaints this." : "Not part of the roof color.";
    done();
}

namespace {
// The nearest hit of a ray on a model's triangles (skipping one node and the ground grid): distance, or -1.
float ray_hit(const Model& m, const std::set<std::string>& skip, Vec3 o, Vec3 d, Vec3* normal) {
    float best = -1;
    for (const auto& dp : m.parts) {
        if (skip.count(dp.node) || dp.node == "model") continue;
        for (uint32_t i = dp.first; i + 2 < dp.first + dp.count && i + 2 < m.vertices.size(); i += 3) {
            const Vec3 a{m.vertices[i].pos[0], m.vertices[i].pos[1], m.vertices[i].pos[2]};
            const Vec3 b{m.vertices[i + 1].pos[0], m.vertices[i + 1].pos[1], m.vertices[i + 1].pos[2]};
            const Vec3 c{m.vertices[i + 2].pos[0], m.vertices[i + 2].pos[1], m.vertices[i + 2].pos[2]};
            const Vec3 e1 = b - a, e2 = c - a, pv = cross(d, e2);
            const float det = dot(e1, pv);
            if (std::fabs(det) < 1e-8f) continue;
            const float inv = 1 / det;
            const Vec3 tv = o - a;
            const float u = dot(tv, pv) * inv;
            if (u < 0 || u > 1) continue;
            const Vec3 qv = cross(tv, e1);
            const float v = dot(d, qv) * inv;
            if (v < 0 || u + v > 1) continue;
            const float t = dot(e2, qv) * inv;
            if (t > 0 && (best < 0 || t < best)) {
                best = t;
                if (normal) {
                    Vec3 n = normalize(cross(e1, e2));
                    if (dot(n, d) > 0) n = n * -1.0f;
                    *normal = n;
                }
            }
        }
    }
    return best;
}
}  // namespace

bool ModelCreator::sit_on_body() {
    if (group_run([&] { sit_on_body(); })) return true;
    if (selected < 0 || selected >= int(doc.pieces.size())) { status = "Pick the lamp (or badge) first."; return false; }
    const MPiece me = doc.pieces[size_t(selected)];
    const std::string my_part = me.part.empty() ? me.name : me.part;
    // the body without this piece's part (and without its other side's, which may sit in the way)
    ModelDoc rest = doc;
    std::set<std::string> skip;
    for (const auto& q : doc.pieces)
        if ((q.part.empty() ? q.name : q.part) == my_part || q.name == swap_side(me.name)) skip.insert(piece_node(q));
    const Model m = build_model(rest, false);
    const bool front = me.pos.x >= 0;
    const Box3 b = piece_bounds(me);
    const float half = (b.hi.x - b.lo.x) * 0.5f;
    const float far = front ? m.max.x + 100 : m.min.x - 100;
    Vec3 n{front ? 1.0f : -1.0f, 0, 0};
    const float t = ray_hit(m, skip, {far, me.pos.y, me.pos.z}, {front ? -1.0f : 1.0f, 0, 0}, &n);
    if (t < 0) { status = "Nothing of the body in front of it to sit on."; return false; }
    begin_edit();
    MPiece& p = doc.pieces[size_t(selected)];
    const float hit_x = far + (front ? -t : t);
    p.pos.x = hit_x + (front ? half * 0.6f : -half * 0.6f);  // a little into the surface so no gap shows
    // turn to follow the curve round the corner (about the upright axis only)
    const float yaw = front ? std::atan2(-n.z, n.x) : std::atan2(n.z, -n.x);
    if (std::fabs(yaw) < 1.2f) p.rot.y = yaw * 180 / kPi;
    sync_partner(selected);
    status = "On the body.";
    done();
    return true;
}

bool ModelCreator::chrome_shell() {
    if (selected < 0 || selected >= int(doc.pieces.size())) { status = "Pick the piece (a bumper) first."; return false; }
    const MPiece src = doc.pieces[size_t(selected)];
    const std::string base_part = src.part.empty() ? src.name : src.part;
    std::set<std::string> taken;
    for (const auto& q : doc.pieces) { taken.insert(q.name); taken.insert(q.part); }
    std::string name = base_part + " Chrome";
    for (int n = 2; taken.count(name); ++n) name = base_part + " Chrome " + std::to_string(n);
    // a swap bit no rule uses yet, shared by the original part and the chrome one
    uint64_t used = 0;
    for (const auto& [k, r] : doc.rules) used |= r.mutex;
    int bit = -1;
    for (int k = 0; k < 64 && bit < 0; ++k)
        if (!(used & (uint64_t(1) << k))) bit = k;
    if (bit < 0) { status = "No swap groups left (32 at most)."; return false; }
    begin_edit();
    MPiece c = src;
    c.name = name;
    c.part = name;
    c.node.clear();
    c.hidden = false;
    c.spare = false;
    c.paint = false;
    c.roof = false;
    c.finish = 0;
    c.color[0] = 0.85f; c.color[1] = 0.85f; c.color[2] = 0.88f;
    c.texture = -1;
    const float grow = 0.8f;  // a shell just over the original all round
    if (c.shape == Shape::mesh) {
        for (int a = 0; a < 3; ++a) {
            float& s = a == 0 ? c.size.x : a == 1 ? c.size.y : c.size.z;
            s += grow * 2;
        }
    } else {
        c.size = {c.size.x + grow * 2, c.size.y + grow * 2, c.size.z + grow * 2};
    }
    doc.pieces.push_back(c);
    PartRule& orig = doc.rules[base_part];
    orig.mutex |= uint64_t(1) << bit;
    PartRule& ch = doc.rules[name];
    ch.custom = true;
    ch.mutex = uint64_t(1) << bit;
    selected = int(doc.pieces.size()) - 1;
    also.clear();
    status = "Made " + name + ": an upgrade that swaps with " + base_part + ".";
    done();
    return true;
}

int ModelCreator::add_brakes() {
    const auto ax = axles();
    std::set<std::string> names;
    for (const auto& q : doc.pieces) names.insert(q.name);
    std::vector<MPiece> add;
    std::vector<std::pair<std::string, std::string>> rules;  // brake part, wheel part
    for (const auto& axle : ax)
        for (int wi : axle) {
            const MPiece& w = doc.pieces[size_t(wi)];
            std::string wname = w.part.empty() ? w.name : w.part;
            std::string bname = wname;
            if (const size_t at = bname.find(" Wheel"); at != std::string::npos) bname.erase(at, 6);
            bname += " Brake";
            if (names.count(bname)) continue;  // twin wheels share one; one already there
            names.insert(bname);
            const float d = std::min(w.size.x, w.size.y);
            const float side = w.pos.z >= 0 ? 1.0f : -1.0f;
            const float inner = w.pos.z - side * (w.size.z * 0.25f);
            MPiece disc;
            disc.name = bname;
            disc.part = bname;
            disc.shape = Shape::round;
            disc.region = 3;
            disc.pos = {w.pos.x, w.pos.y, inner};
            disc.rot = {90, 0, 0};
            disc.size = {d * 0.58f, 2.0f, d * 0.58f};
            disc.color[0] = 0.55f; disc.color[1] = 0.55f; disc.color[2] = 0.57f;
            disc.smooth = true;
            disc.with_wheel = true;  // brakes stay down with the wheels when the body is lifted
            MPiece cal;
            cal.name = bname + " Caliper";
            cal.part = bname;
            cal.shape = Shape::box;
            cal.region = 3;
            cal.pos = {w.pos.x - d * 0.18f, w.pos.y + d * 0.18f, inner};
            cal.rot = {0, 0, 45};
            cal.size = {d * 0.16f, d * 0.1f, 4.0f};
            cal.edge = 1;
            cal.color[0] = 0.70f; cal.color[1] = 0.12f; cal.color[2] = 0.10f;
            cal.with_wheel = true;
            add.push_back(disc);
            add.push_back(cal);
            rules.push_back({bname, wname});
        }
    if (add.empty()) { status = ax.empty() ? "No road wheels to put brakes behind." : "Every wheel has its brake."; return 0; }
    begin_edit();
    for (auto& p : add) doc.pieces.push_back(std::move(p));
    for (const auto& [b, w] : rules) {
        PartRule& r = doc.rules[b];
        if (std::find(r.remove.begin(), r.remove.end(), w) == r.remove.end()) r.remove.push_back(w);
    }
    status = std::to_string(rules.size()) + " brakes behind the wheels (each wheel comes off first).";
    done();
    return int(rules.size());
}

namespace {
bool has_word(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }
std::string part_key(const MPiece& p) { return p.part.empty() ? p.name : p.part; }
// The nearest hit along dir from o on the pieces in `which` (car space), or -1.
float ray_pieces(const ModelDoc& doc, const std::vector<size_t>& which, Vec3 o, Vec3 d) {
    float best = -1;
    for (size_t i : which)
        for (const auto& list : piece_triangles(doc.pieces[i]))
            for (size_t k = 0; k + 2 < list.size(); k += 3) {
                const Vec3 a{list[k].pos[0], list[k].pos[1], list[k].pos[2]}, b{list[k + 1].pos[0], list[k + 1].pos[1], list[k + 1].pos[2]},
                    c{list[k + 2].pos[0], list[k + 2].pos[1], list[k + 2].pos[2]};
                const Vec3 e1 = b - a, e2 = c - a, pv = cross(d, e2);
                const float det = dot(e1, pv);
                if (std::abs(det) < 1e-8f) continue;
                const float inv = 1 / det;
                const Vec3 tv = o - a;
                const float u = dot(tv, pv) * inv;
                if (u < 0 || u > 1) continue;
                const Vec3 qv = cross(tv, e1);
                const float v = dot(d, qv) * inv;
                if (v < 0 || u + v > 1) continue;
                const float t = dot(e2, qv) * inv;
                if (t > 0.01f && (best < 0 || t < best)) best = t;
            }
    return best;
}
}  // namespace

const std::vector<std::string>& standard_interior_parts() {
    static const std::vector<std::string> v = {"Dash", "Gauges", "Stereo", "Carpet", "Headliner", "Door Panels", "Sport Gauges",
                                               "Custom Stereo", "Plush Carpet", "Suede Headliner", "Custom Door Panels",
                                               "Sheepskin Seat Covers", "Tuck & Roll Seat Covers", "Saddle Blanket Seat Covers",
                                               "Floor Mats", "Custom Floor Mats", "Chain Steering Wheel", "Hula Girl", "Bobblehead",
                                               "Pine Tree Air Freshener", "Aluminum Dash Trim", "Subwoofer Box"};
    return v;
}

int ModelCreator::add_standard_interior() {
    // the same set and prices as the code-made cars (tools/carmodels/cabin.py), measured from the model's own pieces
    if (doc.prop || !kind_profile(doc.kind).interior) { status = "This type has no INTERIOR tab."; return 0; }
    std::set<std::string> have;
    for (const auto& q : doc.pieces) have.insert(part_key(q));
    int ws = -1;
    std::vector<size_t> seats, roofs, body;
    int wheel = -1;
    for (size_t i = 0; i < doc.pieces.size(); ++i) {
        const MPiece& q = doc.pieces[i];
        if (q.hidden || q.spare) continue;
        if (ws < 0 && has_word(q.name, "Windshield") && !has_word(q.name, "Wiper") && !has_word(q.name, "Band")) ws = int(i);
        if (has_word(q.name, "Seat") && !has_word(q.name, "Cover") && !has_word(q.name, "Belt") && !has_word(q.name, "Back") &&
            q.shape == Shape::box)
            seats.push_back(i);
        if (has_word(q.name, "Steering Wheel") && wheel < 0) wheel = int(i);
        if (!q.interior && q.region == 2 && q.shape != Shape::wheel && (has_word(q.name, "Roof") || has_word(part_key(q), "Roof")))
            roofs.push_back(i);
        if (!q.interior && q.shape != Shape::wheel) body.push_back(i);
    }
    if (ws < 0 || seats.empty()) { status = "Add a windshield and seats first: the interior is measured from them."; return 0; }
    const Box3 wb = piece_bounds(doc.pieces[size_t(ws)]);
    const float xa = wb.hi.x, yfoot = wb.lo.y + 2.0f;  // the windshield's foot, at the belt
    float floor = 1e9f, x_cab = 0, z_seat = 0;
    for (size_t i : seats) {
        const Box3 b = piece_bounds(doc.pieces[i]);
        if (b.lo.y < floor) { floor = b.lo.y; x_cab = (b.lo.x + b.hi.x) / 2; z_seat = (b.lo.z + b.hi.z) / 2; }
    }
    const float zd = wheel >= 0 ? doc.pieces[size_t(wheel)].pos.z : z_seat;
    const float hw = std::max(20.0f, std::min(wb.hi.z, -wb.lo.z) - 1.5f);
    float x_rear = x_cab - 50;
    for (const auto& q : doc.pieces)
        if (has_word(q.name, "Rear Window") && !q.hidden) x_rear = std::max(x_rear, piece_bounds(q).lo.x + 4);
    x_rear = std::min(x_rear, x_cab - 30);
    const std::array<float, 3> tone{0.20f, 0.19f, 0.19f}, black{0.06f, 0.06f, 0.07f}, chrome{0.86f, 0.87f, 0.90f}, white{1, 1, 1};
    std::vector<MPiece> add;
    std::set<std::string> names;
    for (const auto& q : doc.pieces) names.insert(q.name);
    auto piece = [&](const std::string& name, const std::string& part, Shape sh, Vec3 pos, Vec3 size, std::array<float, 3> col) -> MPiece& {
        MPiece p;
        p.name = name;
        for (int n = 2; names.count(p.name); ++n) p.name = name + " " + std::to_string(n);
        names.insert(p.name);
        p.part = part;
        p.shape = sh;
        p.region = 2;
        p.pos = pos;
        p.size = size;
        for (int k = 0; k < 3; ++k) p.color[k] = col[k];
        p.interior = true;
        add.push_back(p);
        return add.back();
    };
    auto span = [&](const std::string& name, const std::string& part, float x0, float x1, float y0, float y1, float z0, float z1,
                    std::array<float, 3> col) -> MPiece& {
        return piece(name, part, Shape::box, {(x0 + x1) / 2, (y0 + y1) / 2, (z0 + z1) / 2}, {x1 - x0, y1 - y0, z1 - z0}, col);
    };
    auto wear = [](MPiece& p, const char* pic, PictureUV uv) { p.picture = std::string(kBuiltInPicture) + pic; p.uv = int(uv); };
    auto want = [&](const char* part) { return !have.count(part); };
    std::map<std::string, std::vector<std::array<float, 3>>> bolts;
    std::vector<std::string> made;

    // Dash: a padded shelf across the cabin under the windshield's foot
    const float depth = 17, drop = 13, x_face = xa - depth, top = yfoot - 0.6f;
    if (want("Dash")) {
        MPiece& a = span("Dash Pad", "Dash", x_face, xa + 1, top - drop, top, -hw, hw, tone);
        a.edge = 2.5f; a.steps = 2; a.smooth = true;
        span("Dash Lower", "Dash", x_face + 5, xa + 1, top - drop - 3, top - drop + 0.5f, -hw, hw, tone).edge = 1.2f;
        bolts["Dash"] = {{x_face, top - drop + 2.5f, -hw + 4}, {x_face, top - drop + 2.5f, 0}, {x_face, top - drop + 2.5f, hw - 4}};
        made.push_back("Dash");
    }
    // Gauges: a hooded pair of dials before the driver; Sport Gauges: chrome rings, white faces, a tach pod
    const float gy = top - drop / 2 + 0.5f;
    for (bool sport : {false, true}) {
        const std::string part = sport ? "Sport Gauges" : "Gauges", pre = sport ? "Sport " : "";
        if (!want(part.c_str())) continue;
        MPiece& h = span(pre + "Gauge Hood", part, x_face - 1.2f, x_face + 5, top - drop + 3.5f, top + 1.2f, zd - 11, zd + 11, black);
        h.edge = 1.4f; h.steps = 2; h.smooth = true;
        for (int i = 0; i < 2; ++i) {
            const float dz = i ? 5.2f : -5.2f;
            if (sport) piece(pre + "Gauge Ring " + std::to_string(i + 1), part, Shape::round, {x_face - 1.2f, gy, zd + dz}, {10.2f, 1, 10.2f}, chrome).rot = {0, 0, 90};
            MPiece& g = piece(pre + "Gauge " + std::to_string(i + 1), part, Shape::round, {x_face - 1.4f - (sport ? 0.4f : 0), gy, zd + dz},
                              {8.6f, 1, 8.6f}, white);
            g.rot = {0, 0, 90};
            wear(g, sport ? "Interior White Gauge" : "Interior Gauge", PictureUV::front);
        }
        if (sport) {
            MPiece& pod = piece("Tach Pod", part, Shape::round, {x_face + 3, top + 2.6f, zd + 1.5f}, {7.2f, 5, 7.2f}, black);
            pod.rot = {0, 0, 34}; pod.edge = 0.8f; pod.smooth = true;
            MPiece& f = piece("Tach Face", part, Shape::round, {x_face + 1.6f, top + 4.7f, zd + 1.5f}, {6, 1, 6}, white);
            f.rot = {0, 0, 34};
            wear(f, "Interior White Gauge", PictureUV::front);
        }
        bolts[part] = {{x_face - 1.2f, top - 2, zd - 8}, {x_face - 1.2f, top - 2, zd + 8}};
        made.push_back(part);
    }
    // Stereo in the middle of the dash; Custom Stereo adds tweeters at the dash's ends
    const float sy = top - drop / 2;
    if (want("Stereo")) {
        wear(span("Radio", "Stereo", x_face - 0.6f, x_face + 2.4f, sy - 2.8f, sy + 2.8f, -7.5f, 7.5f, white), "Interior Radio", PictureUV::front);
        bolts["Stereo"] = {{x_face - 0.6f, sy, -6}, {x_face - 0.6f, sy, 6}};
        made.push_back("Stereo");
    }
    if (want("Custom Stereo")) {
        wear(span("Head Unit", "Custom Stereo", x_face - 0.9f, x_face + 2.4f, sy - 3, sy + 3, -8, 8, white), "Interior Head Unit", PictureUV::front);
        for (float z : {hw - 7, -(hw - 7)}) {
            const std::string side = z > 0 ? "Left" : "Right";
            MPiece& t = piece(side + " Tweeter", "Custom Stereo", Shape::round, {xa - 6, top + 0.7f, z}, {3.6f, 1.6f, 3.6f}, black);
            t.edge = 0.5f; t.smooth = true;
            piece(side + " Tweeter Grille", "Custom Stereo", Shape::round, {xa - 6, top + 1.6f, z}, {2.4f, 1, 2.4f}, chrome);
        }
        bolts["Custom Stereo"] = {{x_face - 0.9f, sy, -6.5f}, {x_face - 0.9f, sy, 6.5f}};
        made.push_back("Custom Stereo");
    }
    // Carpet: the cabin floor from the dash back, a hump over the tunnel; plush lies on top of it
    for (bool plush : {false, true}) {
        const std::string part = plush ? "Plush Carpet" : "Carpet", pre = plush ? "Plush " : "";
        if (!want(part.c_str())) continue;
        const float lift = plush ? 1.15f : 0, tw = plush ? 7.8f : 7;
        const char* pic = plush ? "Interior Plush Carpet" : "Interior Carpet";
        wear(span(pre + "Carpet Floor", part, x_rear, xa - 2, floor - 0.4f + lift, floor + 0.7f + lift, -hw, hw, white), pic, PictureUV::top);
        MPiece& t = span(pre + "Carpet Tunnel", part, x_rear + 8, xa - 4, floor + 0.5f + lift, floor + 5.1f + lift * 0.7f, -tw, tw, white);
        t.edge = 2.5f; t.steps = 2; t.smooth = true;
        wear(t, pic, PictureUV::top);
        made.push_back(part);
    }
    float roof_under = -1;  // the roof's underside over the cabin, once measured
    // Headliner: just under the roof's underside, found straight up from inside the cabin
    if (!roofs.empty() && (want("Headliner") || want("Suede Headliner"))) {
        Box3 rb;
        for (size_t i : roofs) {
            const Box3 b = piece_bounds(doc.pieces[i]);
            rb.lo = {std::min(rb.lo.x, b.lo.x), std::min(rb.lo.y, b.lo.y), std::min(rb.lo.z, b.lo.z)};
            rb.hi = {std::max(rb.hi.x, b.hi.x), std::max(rb.hi.y, b.hi.y), std::max(rb.hi.z, b.hi.z)};
        }
        const float x0 = std::max(rb.lo.x + 3, x_rear), x1 = std::min(rb.hi.x - 3, xa);
        float under = 1e9f;
        for (int k = 0; k <= 6 && x1 > x0; ++k)
            for (float z : {0.0f, hw * 0.6f, -hw * 0.6f}) {
                const float t = ray_pieces(doc, roofs, {x0 + (x1 - x0) * float(k) / 6, yfoot + 2, z}, {0, 1, 0});
                if (t > 0) under = std::min(under, yfoot + 2 + t);
            }
        if (x1 - x0 > 10 && under < 1e8f) roof_under = under;
        if (x1 - x0 > 10 && under < 1e8f) {
            for (bool suede : {false, true}) {
                const std::string part = suede ? "Suede Headliner" : "Headliner";
                if (!want(part.c_str())) continue;
                const float dn = suede ? 1.25f : 0;
                MPiece& h = span(std::string(suede ? "Suede " : "") + "Headliner Panel", part, x0, x1, under - 1.4f - dn, under - 0.2f - dn,
                                 -(hw - 1), hw - 1, white);
                h.edge = 0.4f;
                wear(h, suede ? "Interior Suede" : "Interior Headliner", PictureUV::top);
                made.push_back(part);
            }
        }
    }
    // Door panels: on the inside of each door below the belt, with an arm rest; custom ones sit over them
    std::vector<std::string> door_parts;
    std::vector<std::array<float, 3>> door_bolts;
    if (want("Door Panels") || want("Custom Door Panels")) {
        std::map<std::string, Box3> doors;
        for (size_t i : body) {
            const MPiece& q = doc.pieces[i];
            const std::string k = part_key(q);
            if (!has_word(k, "Door") || has_word(k, "Handle") || has_word(k, "Panel") || has_word(k, "Mirror") || has_word(k, "Lock") ||
                q.finish == 4)
                continue;
            const Box3 b = piece_bounds(q);
            Box3& d = doors[k];
            d.lo = {std::min(d.lo.x, b.lo.x), std::min(d.lo.y, b.lo.y), std::min(d.lo.z, b.lo.z)};
            d.hi = {std::max(d.hi.x, b.hi.x), std::max(d.hi.y, b.hi.y), std::max(d.hi.z, b.hi.z)};
        }
        for (const auto& [k, d] : doors) {
            const float sgn = d.lo.z + d.hi.z > 0 ? 1.0f : -1.0f;
            const float zin = sgn > 0 ? d.lo.z : -d.hi.z;  // the door's inner face, out from the middle
            const float x0 = std::max(d.lo.x, x_rear) + 3, x1 = std::min(d.hi.x, xa) - 3;
            const float y0 = floor + 3, y1 = yfoot - 3;
            if (x1 - x0 < 12 || y1 - y0 < 8 || zin < hw * 0.6f || d.lo.y > y0 + 6) continue;
            const float zm = sgn * (zin - 0.9f);
            const std::string side = sgn > 0 ? "Left" : "Right";
            std::string tag = k;
            for (const char* w : {"Left ", "Right "})
                if (const size_t at = tag.find(w); at != std::string::npos) tag.erase(at, std::strlen(w));
            for (bool custom : {false, true}) {
                const std::string part = custom ? "Custom Door Panels" : "Door Panels", pre = custom ? "Custom " : "";
                if (!want(part.c_str())) continue;
                const float inn = custom ? 1.15f : 0, grow = custom ? 0.6f : 0;
                MPiece& p = piece(side + " " + pre + tag + " Panel", part, Shape::box, {(x0 + x1) / 2, (y0 + y1) / 2, zm - sgn * inn},
                                  {x1 - x0, y1 - y0, 1.2f - inn * 0.17f}, white);
                p.edge = 0.5f;
                wear(p, custom ? "Interior Tuck and Roll" : "Interior Door Card", PictureUV::side);
                MPiece& arm = piece(side + " " + pre + tag + " Arm Rest", part, Shape::box,
                                    {x0 + (x1 - x0) * 0.6f, y0 + (y1 - y0) * 0.55f, zm - sgn * (1.9f + inn)},
                                    {(x1 - x0) * 0.55f + grow, 3 + grow, 3.2f + grow}, custom ? chrome : tone);
                arm.edge = 1.2f; arm.steps = 1; arm.smooth = true;
            }
            door_parts.push_back(k);
            door_bolts.push_back({x0 + 3, y0 + (y1 - y0) * 0.3f, zm - sgn * 0.6f});
            door_bolts.push_back({x1 - 3, y0 + (y1 - y0) * 0.3f, zm - sgn * 0.6f});
        }
        if (!door_parts.empty()) {
            if (want("Door Panels")) { bolts["Door Panels"] = door_bolts; made.push_back("Door Panels"); }
            if (want("Custom Door Panels")) {
                auto& b = bolts["Custom Door Panels"];
                for (auto v : door_bolts) { v[2] -= (v[2] > 0 ? 1 : -1) * 1.15f; b.push_back(v); }
                made.push_back("Custom Door Panels");
            }
        }
    }
    // Seat covers: over the seats' cushions and backs, a little bigger (they swap with each other)
    std::set<std::string> seat_parts;
    struct Cover { const char* part; const char* word; const char* pic; };
    const Cover covers[3] = {{"Sheepskin Seat Covers", "Sheepskin", "Interior Sheepskin"},
                             {"Tuck & Roll Seat Covers", "Tuck & Roll", "Interior Tuck and Roll"},
                             {"Saddle Blanket Seat Covers", "Saddle Blanket", "Interior Saddle Blanket"}};
    for (size_t i = 0; i < doc.pieces.size(); ++i) {
        const MPiece& q = doc.pieces[i];
        if (q.hidden || q.spare || q.shape != Shape::box || q.size.y < 6 || !has_word(q.name, "Seat") || has_word(q.name, "Cover") ||
            has_word(q.name, "Belt"))
            continue;
        seat_parts.insert(part_key(q));
        for (const auto& c : covers) {
            if (!want(c.part)) continue;
            MPiece cv = q;
            cv.name = q.name + " " + c.word + " Cover";
            for (int n = 2; names.count(cv.name); ++n) cv.name = q.name + " " + c.word + " Cover " + std::to_string(n);
            names.insert(cv.name);
            cv.part = c.part;
            cv.node.clear();
            cv.size = {q.size.x + 1, q.size.y + 1, q.size.z + 1};
            cv.edge = std::max(cv.edge, 2.0f);
            cv.steps = 2;
            cv.smooth = true;
            cv.paint = false;
            cv.roof = false;
            cv.zone.clear();
            cv.finish = 0;
            cv.interior = true;
            cv.color[0] = cv.color[1] = cv.color[2] = 1;
            wear(cv, c.pic, PictureUV::fit);
            add.push_back(cv);
        }
    }
    for (const auto& c : covers)
        if (want(c.part) && !seat_parts.empty()) made.push_back(c.part);
    // ---- the second round of inside parts (cabin.py _extras): floor mats, a chain wheel, dash toppers, dash trim, subwoofer
    const bool has_carpet = !want("Carpet") || std::find(made.begin(), made.end(), "Carpet") != made.end();
    const bool has_plush = !want("Plush Carpet") || std::find(made.begin(), made.end(), "Plush Carpet") != made.end();
    const bool has_dash = !want("Dash") || std::find(made.begin(), made.end(), "Dash") != made.end();
    float seat_front = -1e9f, seat_back = 1e9f;
    for (size_t i : seats) {
        const Box3 b = piece_bounds(doc.pieces[i]);
        seat_front = std::max(seat_front, b.hi.x);
        seat_back = std::min(seat_back, b.lo.x);
    }
    if (has_carpet) {  // Floor Mats in the two front foot wells, on the carpet; Custom Floor Mats (checkered) over them
        const float mx0 = seat_front + 1, mx1 = std::min(x_face + 4, seat_front + 23);
        const float y = floor + 0.7f + (has_plush ? 1.15f : 0);
        if (mx1 - mx0 > 6) {
            for (bool custom : {false, true}) {
                const std::string part = custom ? "Custom Floor Mats" : "Floor Mats";
                if (!want(part.c_str())) continue;
                auto& b = bolts[part];
                for (float zz : {zd, -zd}) {
                    const float sg = zz >= 0 ? 1.0f : -1.0f, zm = sg * std::max(std::abs(zz), 15.0f), w = std::min(7.0f, hw * 0.3f);
                    const float g = custom ? 0.3f : 0, y0 = custom ? y + 0.63f : y + 0.02f, y1 = custom ? y + 0.93f : y + 0.62f;
                    MPiece& m = span(std::string(sg > 0 ? "L " : "R ") + (custom ? "Custom Floor Mat" : "Floor Mat"), part, mx0 - g, mx1 + g, y0, y1,
                                     zm - w - g, zm + w + g, white);
                    m.edge = custom ? 0.3f : 0.4f;
                    wear(m, custom ? "Interior Checker Mat" : "Interior Rubber Mat", PictureUV::top);
                    b.push_back({(mx0 + mx1) / 2, custom ? y + 0.31f : y + 0.62f, zm});
                }
                made.push_back(part);
            }
        }
    }
    if (wheel >= 0 && want("Chain Steering Wheel")) {  // chrome chain links round the stock wheel's rim (it swaps with the stock wheel)
        const MPiece& sw = doc.pieces[size_t(wheel)];
        const M3 R = piece_rot(sw);
        const Vec3 u = R * Vec3{1, 0, 0}, v = R * Vec3{0, 1, 0}, c = sw.pos;
        const float rad = std::max(4.0f, std::min(sw.size.x, sw.size.y) / 2 - 1.6f);
        const int n = 20;
        for (int k = 0; k < n; ++k) {
            const float a = 2 * kPi * float(k) / float(n), d = k % 2 ? 1.5f : 2.2f;
            const Vec3 at = c + u * (rad * std::cos(a)) + v * (rad * std::sin(a));
            MPiece& l = piece("Chain Link " + std::to_string(k + 1), "Chain Steering Wheel", Shape::ball, at, {d, d, d}, chrome);
            l.material = "chrome";
        }
        MPiece& hub = piece("Chain Wheel Hub", "Chain Steering Wheel", Shape::wheel, c, {6, 6, 2.6f}, black);
        hub.rot = sw.rot;
        auto& b = bolts["Chain Steering Wheel"];
        for (float a : {0.0f, 2.1f, 4.2f}) b.push_back({c.x + 2 * (u.x * std::cos(a) + v.x * std::sin(a)), c.y + 2 * (u.y * std::cos(a) + v.y * std::sin(a)),
                                                        c.z + 2 * (u.z * std::cos(a) + v.z * std::sin(a))});
        made.push_back("Chain Steering Wheel");
    }
    if (has_dash) {  // Hula Girl and Bobblehead on the dash top (when there is room up to the windshield)
        const float xt = x_face + 4;
        const std::vector<size_t> glass{size_t(ws)};
        for (int which = 0; which < 2; ++which) {
            const char* part = which ? "Bobblehead" : "Hula Girl";
            if (!want(part)) continue;
            const float zz = which ? -zd * 1.05f : -zd * 0.35f;
            const float t = ray_pieces(doc, glass, {xt, top + 0.2f, zz}, {0, 1, 0});
            const float h = std::min(7.0f, (t > 0 ? t : 12.0f) - 1.0f), k = h / 6;
            if (h < 3.5f) continue;
            const std::array<float, 3> skin{0.85f, 0.64f, 0.48f};
            if (!which) {
                piece("Hula Girl Base", part, Shape::round, {xt, top + 0.3f * k, zz}, {3.4f * k, 0.9f * k, 3.4f * k}, black);
                piece("Hula Girl Skirt", part, Shape::round, {xt, top + 1.7f * k, zz}, {2.6f * k, 2 * k, 2.6f * k}, {0.45f, 0.62f, 0.20f});
                piece("Hula Girl Body", part, Shape::round, {xt, top + 3.3f * k, zz}, {1.1f * k, 1.5f * k, 1.1f * k}, skin);
                piece("Hula Girl Lei", part, Shape::round, {xt, top + 3.9f * k, zz}, {1.6f * k, 0.45f * k, 1.6f * k}, {0.95f, 0.45f, 0.65f});
                piece("Hula Girl Head", part, Shape::ball, {xt, top + 4.75f * k, zz}, {1.25f * k, 1.25f * k, 1.25f * k}, skin);
                piece("Hula Girl Hair", part, Shape::ball, {xt + 0.22f * k, top + 4.9f * k, zz}, {1.2f * k, 1.2f * k, 1.2f * k}, black);
            } else {
                const float yh = top + 4.4f * k;
                piece("Bobblehead Base", part, Shape::round, {xt, top + 0.3f * k, zz}, {2.8f * k, 0.8f * k, 2.8f * k}, black);
                piece("Bobblehead Body", part, Shape::round, {xt, top + 1.7f * k, zz}, {1.5f * k, 2.2f * k, 1.5f * k}, {0.75f, 0.10f, 0.09f});
                piece("Bobblehead Spring", part, Shape::round, {xt, top + 3.1f * k, zz}, {0.36f * k, 0.6f * k, 0.36f * k}, chrome);
                piece("Bobblehead Head", part, Shape::ball, {xt, yh, zz}, {2.6f * k, 2.6f * k, 2.6f * k}, skin);
                piece("Bobblehead Cap", part, Shape::round, {xt, yh + 0.9f * k, zz}, {2.5f * k, 0.75f * k, 2.5f * k}, {0.10f, 0.22f, 0.60f});
                for (float sz : {-1.0f, 1.0f})
                    piece(std::string("Bobblehead Eye ") + (sz < 0 ? "R" : "L"), part, Shape::ball, {xt - 1.2f * k, yh + 0.15f * k, zz + 0.42f * sz * k},
                          {0.32f * k, 0.32f * k, 0.32f * k}, black);
            }
            bolts[part] = {{xt - 1, top, zz}, {xt + 1, top, zz}};
            made.push_back(part);
        }
    }
    if (roof_under > 0 && want("Pine Tree Air Freshener")) {  // a cardboard pine tree on a string from the roof behind the windshield
        const std::array<float, 3> green{0.10f, 0.48f, 0.20f};
        const float x = std::min(xa - 8, x_face - 2), z = -zd * 0.15f + (zd > 0 ? -2.5f : 2.5f);
        const float yh = roof_under;
        if (yh - top > 16) {
            const std::string part = "Pine Tree Air Freshener";
            piece("Pine Tree String", part, Shape::box, {x, yh - 2.2f, z}, {0.3f, 4.4f, 0.3f}, {0.92f, 0.92f, 0.88f});
            float yt = yh - 4.4f;
            const float tiers[3][2] = {{1.6f, 1.4f}, {2.6f, 1.5f}, {3.4f, 1.6f}};
            for (int i = 0; i < 3; ++i) {
                yt -= tiers[i][1] * 0.85f;
                piece("Pine Tree Tier " + std::to_string(i + 1), part, Shape::box, {x, yt, z}, {0.3f, tiers[i][1], tiers[i][0]}, green);
            }
            piece("Pine Tree Trunk", part, Shape::box, {x, yt - 1.2f, z}, {0.3f, 0.9f, 0.5f}, green);
            bolts[part] = {{x, yh - 1, z}, {x, yt, z}};
            made.push_back(part);
        }
    }
    const std::string trim = kind_profile(doc.kind).id == "rig" ? "Woodgrain Dash Trim" : "Aluminum Dash Trim";
    if (has_dash && want("Aluminum Dash Trim") && want("Woodgrain Dash Trim")) {  // a band across the dash face round the gauges and radio
        const float ya = top - 4.6f, yb = top - 2.6f;
        std::vector<std::pair<float, float>> cuts{{zd - 11.6f, zd + 11.6f}, {-8.8f, 8.8f}};
        std::sort(cuts.begin(), cuts.end());
        cuts.push_back({hw - 2, hw - 2});
        std::vector<std::pair<float, float>> segs;
        float z = -hw + 2;
        for (const auto& [a, b] : cuts) {
            if (a - z > 2.5f) segs.push_back({z, std::min(a, hw - 2)});
            z = std::max(z, b);
        }
        auto& b = bolts[trim];
        for (size_t i = 0; i < segs.size(); ++i) {
            MPiece& p = span(trim + " " + std::to_string(i + 1), trim, x_face - 0.6f, x_face + 0.2f, ya, yb, segs[i].first, segs[i].second, white);
            p.edge = 0.3f;
            wear(p, trim[0] == 'W' ? "Interior Woodgrain" : "Interior Brushed Aluminum", PictureUV::front);
            if (b.size() < 4) b.push_back({x_face - 0.6f, (ya + yb) / 2, (segs[i].first + segs[i].second) / 2});
        }
        if (!segs.empty()) made.push_back(trim);
    }
    if (want("Subwoofer Box") && seat_back < 1e8f) {  // behind the seats on the cabin floor, when there is room before the back
        const float hx = 12, xm = seat_back - 1 - hx / 2, yf = floor + 0.7f + (has_plush ? 1.15f : 0);
        float room = 9;
        if (roof_under > 0) room = std::min(room, roof_under - yf - 4);
        const float zw = std::min(36.0f, hw * 1.2f);
        if (xm - hx / 2 > x_rear - 6 && room >= 5) {
            MPiece& p = span("Subwoofer Box", "Subwoofer Box", xm - hx / 2, xm + hx / 2, yf + 0.02f, yf + room, -zw / 2, zw / 2, white);
            p.edge = 0.8f;
            wear(p, "Interior Carpet", PictureUV::fit);
            const float rw = std::min(room * 0.76f, zw * 0.4f);
            for (int i = 0; i < 2; ++i) {
                const float zz = i ? zw / 4 : -zw / 4;
                piece("Subwoofer Cone " + std::to_string(i + 1), "Subwoofer Box", Shape::round, {xm - hx / 2 - 0.3f, yf + room / 2, zz}, {rw, 1, rw}, black).rot = {0, 0, 90};
                piece("Subwoofer Ring " + std::to_string(i + 1), "Subwoofer Box", Shape::round, {xm - hx / 2 - 0.1f, yf + room / 2, zz}, {rw + 1.2f, 0.6f, rw + 1.2f},
                      chrome).rot = {0, 0, 90};
            }
            bolts["Subwoofer Box"] = {{xm - hx / 2 + 1, yf, -zw / 2 + 1}, {xm + hx / 2 - 1, yf, zw / 2 - 1}};
            made.push_back("Subwoofer Box");
        }
    }
    if (add.empty()) { status = "The standard interior is all there."; return 0; }

    begin_edit();
    for (auto& p : add) doc.pieces.push_back(std::move(p));
    // the seats, steering wheel and fuzzy dice show on the INTERIOR tab too
    for (auto& q : doc.pieces)
        if (seat_parts.count(part_key(q)) || has_word(q.name, "Steering Wheel") || has_word(q.name, "Fuzzy Dice")) q.interior = true;
    static const std::map<std::string, std::array<float, 2>> prices = {
        {"Dash", {20, 140}}, {"Gauges", {10, 90}}, {"Stereo", {8, 70}}, {"Carpet", {10, 80}}, {"Headliner", {8, 60}},
        {"Door Panels", {12, 90}}, {"Sport Gauges", {40, 260}}, {"Custom Stereo", {35, 240}}, {"Plush Carpet", {25, 160}},
        {"Suede Headliner", {25, 150}}, {"Custom Door Panels", {40, 240}}, {"Sheepskin Seat Covers", {20, 120}},
        {"Tuck & Roll Seat Covers", {35, 200}}, {"Saddle Blanket Seat Covers", {15, 90}}, {"Floor Mats", {5, 40}},
        {"Custom Floor Mats", {15, 90}}, {"Chain Steering Wheel", {25, 160}}, {"Hula Girl", {5, 35}}, {"Bobblehead", {5, 35}},
        {"Pine Tree Air Freshener", {1, 6}}, {"Woodgrain Dash Trim", {30, 180}}, {"Aluminum Dash Trim", {30, 180}}, {"Subwoofer Box", {45, 280}}};
    std::set<std::string> present;
    for (const auto& q : doc.pieces) present.insert(part_key(q));
    for (const auto& m : made) {
        PartRule& r = doc.rules[m];
        if (const auto it = prices.find(m); it != prices.end()) { r.cost_min = it->second[0]; r.cost_max = it->second[1]; }
        r.custom = m == "Sport Gauges" || m == "Custom Stereo" || m == "Plush Carpet" || m == "Suede Headliner" ||
                   m == "Custom Door Panels" || has_word(m, "Seat Covers") ||
                   (m != "Floor Mats" && (m == "Custom Floor Mats" || m == "Chain Steering Wheel" || m == "Hula Girl" || m == "Bobblehead" ||
                                          m == "Pine Tree Air Freshener" || has_word(m, "Dash Trim") || m == "Subwoofer Box"));
        if (const auto it = bolts.find(m); it != bolts.end()) { r.has_bolts = true; r.bolts = it->second; }
    }
    auto dep = [&](const std::string& part, bool attach, std::vector<std::string> list) {
        if (!present.count(part)) return;
        PartRule& r = doc.rules[part];
        auto& v = attach ? r.attach : r.remove;
        for (const auto& n : list)
            if (n != part && present.count(n) && std::find(v.begin(), v.end(), n) == v.end()) v.push_back(n);
    };
    dep("Dash", false, {"Gauges", "Sport Gauges", "Stereo", "Custom Stereo"});
    for (const char* p : {"Gauges", "Sport Gauges", "Stereo", "Custom Stereo"}) dep(p, true, {"Dash"});
    std::vector<std::string> seats_v(seat_parts.begin(), seat_parts.end());
    std::vector<std::string> covers_v;
    for (const auto& c : covers) covers_v.push_back(c.part);
    {
        auto v = seats_v;
        v.push_back("Plush Carpet");
        dep("Carpet", false, v);
        dep("Plush Carpet", false, seats_v);
    }
    for (const auto& s : seats_v) dep(s, false, covers_v);
    for (const auto& c : covers_v) dep(c, true, seats_v);
    for (const auto& [stock, up] : std::vector<std::pair<std::string, std::string>>{
             {"Carpet", "Plush Carpet"}, {"Headliner", "Suede Headliner"}, {"Door Panels", "Custom Door Panels"}}) {
        dep(up, true, {stock});
        if (stock != "Carpet") dep(stock, false, {up});
    }
    for (const auto& d : door_parts) { dep(d, false, {"Door Panels"}); dep("Door Panels", true, {d}); }
    dep("Floor Mats", true, {"Carpet"});
    dep("Floor Mats", false, {"Custom Floor Mats"});
    dep("Custom Floor Mats", true, {"Floor Mats"});
    dep("Carpet", false, {"Floor Mats", "Custom Floor Mats"});
    dep("Plush Carpet", false, {"Floor Mats", "Custom Floor Mats"});
    for (const char* t : {"Hula Girl", "Bobblehead", "Aluminum Dash Trim", "Woodgrain Dash Trim"}) { dep(t, true, {"Dash"}); dep("Dash", false, {t}); }
    dep("Carpet", false, {"Subwoofer Box"});
    dep("Plush Carpet", false, {"Subwoofer Box"});
    // swaps: Gauges / Sport Gauges, Stereo / Custom Stereo, and the three seat covers with each other
    uint64_t used = 0;
    for (const auto& [k, r] : doc.rules) used |= r.mutex;
    auto swap = [&](std::vector<std::string> group) {
        int n = 0;
        for (const auto& g : group) n += present.count(g) ? 1 : 0;
        if (n < 2) return;
        uint64_t common = ~uint64_t(0);
        for (const auto& g : group) if (present.count(g)) common &= doc.rules[g].mutex;
        if (common) return;  // already sharing a bit
        int bit = -1;
        for (int k = 0; k < 64 && bit < 0; ++k)
            if (!(used & (uint64_t(1) << k))) bit = k;
        if (bit < 0) return;
        used |= uint64_t(1) << bit;
        for (const auto& g : group) if (present.count(g)) doc.rules[g].mutex |= uint64_t(1) << bit;
    };
    swap({"Gauges", "Sport Gauges"});
    swap({"Stereo", "Custom Stereo"});
    swap(covers_v);
    if (wheel >= 0) swap({part_key(doc.pieces[size_t(wheel)]), "Chain Steering Wheel"});
    std::string s = "Standard interior: ";
    for (size_t i = 0; i < made.size(); ++i) s += (i ? ", " : "") + made[i];
    if (roofs.empty()) s += " (no roof, so no headliner)";
    status = s + ".";
    done();
    return int(made.size());
}

bool ModelCreator::set_edges(float crease, float shoulder, float sy, float slope) {
    if (selected < 0) { status = "Pick a piece first."; return false; }
    if (doc.pieces[size_t(selected)].shape == Shape::mesh) { status = "Original pieces keep their shape."; return false; }
    begin_edit();
    MPiece& p = doc.pieces[size_t(selected)];
    p.crease = std::clamp(crease, 0.0f, 89.0f);
    p.shoulder = std::clamp(shoulder, 0.0f, 30.0f);
    p.shoulder_y = sy;
    p.shoulder_slope = std::clamp(slope, -1.0f, 1.0f);
    if (p.crease > 0 || p.shoulder > 0) p.smooth = true;  // the lines only show on smooth pieces
    sync_partner(selected);
    status = p.shoulder > 0 ? "Shoulder line set (the same height on every panel that has one)." : "Edges set.";
    done();
    return true;
}

bool ModelCreator::set_corners(float front, float middle, float back) {
    if (selected < 0 || doc.pieces[size_t(selected)].shape != Shape::shell) { status = "Pick a shell piece first."; return false; }
    begin_edit();
    MPiece& p = doc.pieces[size_t(selected)];
    float lo = 1e9f, hi = -1e9f;
    for (const auto& s : p.sections) { lo = std::min(lo, s[0]); hi = std::max(hi, s[0]); }
    const float mid = (lo + hi) * 0.5f, half = std::max(1e-3f, (hi - lo) * 0.5f);
    front = std::clamp(front, 0.0f, 1.0f); middle = std::clamp(middle, 0.0f, 1.0f); back = std::clamp(back, 0.0f, 1.0f);
    for (auto& s : p.sections) {  // the piece's +x end is its front (front wheels are at +x)
        const float t = (s[0] - mid) / half;
        s[5] = t > 0 ? middle + (front - middle) * t : middle + (back - middle) * -t;
    }
    sync_partner(selected);
    status = "Corners set: sharp ends read crisp, round ones soft.";
    done();
    return true;
}

bool ModelCreator::add_glass_band(float width) { return add_edge_band(width, false); }
bool ModelCreator::add_seam_line(float width) { return add_edge_band(width, true); }

bool ModelCreator::add_edge_band(float width, bool seam) {
    if (selected < 0) { status = seam ? "Pick a panel first." : "Pick a glass piece first."; return false; }
    const MPiece g = doc.pieces[size_t(selected)];
    const bool glass = g.finish == 4 || g.zone == "glass";
    if (!seam && !glass) { status = "Only glass pieces get a band."; return false; }
    if (seam && glass) { status = "Glass gets a band, not a seam."; return false; }
    if (g.shape != Shape::box && g.shape != Shape::outline) {
        status = seam ? "Seams go round box and outline panels." : "Bands go round box and outline glass.";
        return false;
    }
    if (doc.pieces.size() >= kMaxPieces) { status = "Too many pieces."; return false; }
    width = seam ? std::clamp(width, 0.2f, 2.0f) : std::clamp(width, 0.5f, 8.0f);
    MPiece b = new_piece(Shape::tube, doc);
    b.name = g.name + (seam ? " Seam" : " Band");
    b.part = g.part;
    b.node = g.node;
    b.region = g.region;
    b.pos = g.pos;
    b.rot = g.rot;
    b.color[0] = b.color[1] = b.color[2] = seam ? 0.02f : 0.04f;
    b.paint = false;
    b.finish = seam ? 0 : 9;  // a seam is a plain dark gap; a band is rubber
    b.zone.clear();
    b.smooth = true;
    b.path.clear();
    // a band's middle sits just inside the glass's edge; a seam sits on the panel's edge, on its outer face
    // (the side away from the middle of the vehicle), so it shows as a dark gap between this panel and the next
    const float in = seam ? width * 0.25f : width * 0.5f;
    auto outer = [&](int axis, float half) {
        const float c = axis == 0 ? g.pos.x : axis == 1 ? g.pos.y : g.pos.z;
        return seam ? (c < -1 ? -half : half) : 0.0f;
    };
    if (g.shape == Shape::outline && g.points.size() >= 3) {
        float lx = 1e9f, hx = -1e9f, ly = 1e9f, hy = -1e9f;
        for (const auto& q : g.points) { lx = std::min(lx, q[0]); hx = std::max(hx, q[0]); ly = std::min(ly, q[1]); hy = std::max(hy, q[1]); }
        const float kx = g.size.x / std::max(1e-3f, hx - lx), ky = g.size.y / std::max(1e-3f, hy - ly);
        const float cx = (lx + hx) * 0.5f, cy = (ly + hy) * 0.5f;
        for (const auto& q : g.points) {
            float x = (q[0] - cx) * kx, y = (q[1] - cy) * ky;
            const float len = std::sqrt(x * x + y * y);
            if (len > in) { x -= x / len * in; y -= y / len * in; }
            b.path.push_back({x, y, outer(2, g.size.z * 0.5f)});
        }
    } else {  // a box: round the edge of its two big sides (the thin axis is across the glass)
        const float s[3] = {g.size.x, g.size.y, g.size.z};
        int thin = 0;
        for (int k = 1; k < 3; ++k) if (s[k] < s[thin]) thin = k;
        const int a = thin == 0 ? 1 : 0, c = thin == 2 ? 1 : 2;
        const float ha = std::max(0.5f, s[a] * 0.5f - in), hc = std::max(0.5f, s[c] * 0.5f - in);
        const float corner[4][2] = {{-ha, -hc}, {ha, -hc}, {ha, hc}, {-ha, hc}};
        for (const auto& k : corner) {
            std::array<float, 3> q{0, 0, 0};
            q[size_t(a)] = k[0];
            q[size_t(c)] = k[1];
            q[size_t(thin)] = outer(thin, s[thin] * 0.5f);
            b.path.push_back(q);
        }
    }
    if (b.path.size() < 3) { status = seam ? "That panel has no edge to follow." : "That glass has no edge to follow."; return false; }
    b.path.push_back(b.path.front());  // round the whole edge
    b.thick = width;
    fit_tube_size(b);
    begin_edit();
    doc.pieces.push_back(std::move(b));
    selected = int(doc.pieces.size()) - 1;
    status = seam ? "Added a seam round the panel (it comes off with the panel)." : "Added a black band round the glass (it comes off with the glass).";
    done();
    return true;
}

bool ModelCreator::set_curve(float bulge, float bow) {
    if (selected < 0) { status = "Pick a piece first."; return false; }
    MPiece& p0 = doc.pieces[size_t(selected)];
    if (p0.shape != Shape::outline && p0.shape != Shape::shell) { status = "Only outline and shell pieces curve."; return false; }
    bulge = std::clamp(bulge, -50.0f, 50.0f);
    bow = std::clamp(bow, -50.0f, 50.0f);
    if (p0.bulge == bulge && p0.bow == bow) return true;
    begin_edit();
    MPiece& p = doc.pieces[size_t(selected)];
    p.bulge = bulge;
    p.bow = bow;
    sync_partner(selected);
    status = bulge != 0 || bow != 0 ? "Curved." : "Flat again.";
    done();
    return true;
}

bool ModelCreator::set_shape_bend(float ty, float tz, float bend, float fastback) {
    if (selected < 0) { status = "Pick a piece first."; return false; }
    MPiece& p0 = doc.pieces[size_t(selected)];
    if (p0.shape == Shape::mesh) { status = "Original pieces keep their shape."; return false; }
    begin_edit();
    MPiece& p = doc.pieces[size_t(selected)];
    p.taper = {std::clamp(ty, 0.05f, 3.0f), std::clamp(tz, 0.05f, 3.0f)};
    p.bend = std::clamp(bend, -180.0f, 180.0f);
    if (fastback >= 0) p.fastback = std::clamp(fastback, 0.0f, 1.0f);
    sync_partner(selected);
    status = deformed(p) ? "Shaped." : "Back to straight.";
    done();
    return true;
}

bool ModelCreator::set_rake(float rake) {
    if (selected < 0) { status = "Pick a body piece first."; return false; }
    if (doc.pieces[size_t(selected)].shape == Shape::mesh) { status = "Original pieces keep their shape."; return false; }
    rake = std::clamp(rake, 0.0f, 1.0f);
    const MPiece body = doc.pieces[size_t(selected)];
    if (std::fabs(body.rake - rake) < 1e-4f) return true;
    begin_edit();
    doc.pieces[size_t(selected)].rake = rake;
    // the lamps, grille and badges on the nose follow it down and tip with the slope
    int moved = 0;
    const bool square = std::fabs(body.rot.x) < 0.01f && std::fabs(body.rot.y) < 0.01f && std::fabs(body.rot.z) < 0.01f;
    for (size_t i = 0; i < doc.pieces.size() && square; ++i) {
        if (int(i) == selected) continue;
        MPiece& q = doc.pieces[i];
        std::string n = q.name + " " + q.part;
        for (char& c : n) c = char(std::tolower(static_cast<unsigned char>(c)));
        const bool nose = n.find("lamp") != std::string::npos || n.find("light") != std::string::npos ||
                          n.find("grille") != std::string::npos || n.find("badge") != std::string::npos ||
                          n.find("emblem") != std::string::npos || q.finish == 1 || q.finish == 2;
        if (!nose) continue;
        const float lx = q.pos.x - body.pos.x, ly = q.pos.y - body.pos.y, lz = q.pos.z - body.pos.z;
        if (std::fabs(lz) > body.size.z * 0.5f + 4 || lx < body.size.x * 0.15f || lx > body.size.x * 0.5f + 8) continue;
        // where it sat before any rake (the drop grows with height, so undo the old one first)
        const float xr = std::min(lx, body.size.x * 0.5f), h2 = body.size.y * 0.5f;
        const float k_old = rake_drop(body, xr, 1 - h2, body.rake);  // drop per unit of height there
        const float y0 = k_old < 0.99f ? (ly + k_old * h2) / (1 - k_old) : ly;
        const float before = rake_drop(body, xr, y0, body.rake);
        const float after = rake_drop(body, xr, y0, rake);
        if (std::fabs(after - before) < 1e-3f) continue;
        // the slope there (how much more it drops a little further forward) tips the piece
        auto slope = [&](float r) {
            const float x = std::min(lx, body.size.x * 0.5f - 1);
            return std::atan(rake_drop(body, x + 1, y0, r) - rake_drop(body, x, y0, r)) * 180 / kPi;
        };
        q.pos.y -= after - before;
        q.rot.z -= slope(rake) - slope(body.rake);
        ++moved;
    }
    sync_partner(selected);
    status = rake > 0 ? "Raked nose" + std::string(moved ? ": the lamps and grille follow." : ".") : "Nose level again.";
    done();
    return true;
}

std::string ModelCreator::measure(int a, int b) const {
    if (a < 0 || b < 0 || a >= int(doc.pieces.size()) || b >= int(doc.pieces.size())) return {};
    auto box = [&](int i) {
        Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        for (const auto& t : piece_triangles(doc.pieces[size_t(i)]))
            for (const auto& v : t) {
                lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
                hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
            }
        return std::pair{lo, hi};
    };
    const auto [la, ha] = box(a);
    const auto [lb, hb] = box(b);
    auto gap = [](float l1, float h1, float l2, float h2) { return std::max(0.0f, std::max(l1, l2) - std::min(h1, h2)); };
    const Vec3 ca = (la + ha) * 0.5f, cb = (lb + hb) * 0.5f;
    const float center = length(ca - cb);
    auto fi = [](float u) { return feet_inches(u); };
    return doc.pieces[size_t(a)].name + " to " + doc.pieces[size_t(b)].name + ": gap " + fi(gap(la.x, ha.x, lb.x, hb.x)) +
           " front-back, " + fi(gap(la.y, ha.y, lb.y, hb.y)) + " up, " + fi(gap(la.z, ha.z, lb.z, hb.z)) + " across; centers " +
           fi(center) + " apart (" + std::to_string(int(std::lround(center))) + " units).";
}

bool ModelCreator::repeat_row(int copies, float gap, int axis) {
    if (selected < 0) { status = "Pick a piece first."; return false; }
    copies = std::clamp(copies, 1, 60);
    axis = std::clamp(axis, 0, 2);
    std::vector<int> src{selected};
    if (doc.link_sides) if (int pt = partner_of(selected); pt >= 0) src.push_back(pt);
    if (doc.pieces.size() + src.size() * size_t(copies) > kMaxPieces) { status = "Too many pieces (" + std::to_string(kMaxPieces) + " at most)."; return false; }
    begin_edit();
    std::set<std::string> taken;
    for (const auto& q : doc.pieces) taken.insert(q.name);
    for (size_t k = 0; k < src.size(); ++k) {
        const MPiece base = doc.pieces[size_t(src[k])];
        // across: the other side's copies go outwards too (mirrored)
        const float sign = axis == 2 && k == 1 ? -1.0f : 1.0f;
        const float step = (axis_of(base.size, axis) + gap) * sign;
        if (doc.pieces[size_t(src[k])].part.empty()) doc.pieces[size_t(src[k])].part = base.name;  // one part with its copies
        int n = 2;
        for (int c = 1; c <= copies; ++c) {
            MPiece p = doc.pieces[size_t(src[k])];
            p.name = numbered_free(taken, base.name, n);
            taken.insert(p.name);
            p.node.clear();
            set_axis(p.pos, axis, axis_of(base.pos, axis) + step * float(c));
            doc.pieces.push_back(std::move(p));
        }
    }
    status = std::to_string(copies) + (copies == 1 ? " copy" : " copies") + " in a row.";
    done();
    return true;
}

bool ModelCreator::repeat_ring(int total, float radius, int axis) {
    if (selected < 0) { status = "Pick a piece first."; return false; }
    total = std::clamp(total, 2, 64);
    axis = std::clamp(axis, 0, 2);
    radius = std::max(radius, 0.0f);
    std::vector<int> src{selected};
    if (doc.link_sides) if (int pt = partner_of(selected); pt >= 0) src.push_back(pt);
    if (doc.pieces.size() + src.size() * size_t(total - 1) > kMaxPieces) { status = "Too many pieces (" + std::to_string(kMaxPieces) + " at most)."; return false; }
    begin_edit();
    std::set<std::string> taken;
    for (const auto& q : doc.pieces) taken.insert(q.name);
    // the circle lies across the axis; the chosen piece sits at its top (or front), the center is radius below it
    const int ua = axis == 1 ? 0 : 1, va = axis == 2 ? 0 : 2;  // the circle's two directions
    for (int s : src) {
        const MPiece base = doc.pieces[size_t(s)];
        if (doc.pieces[size_t(s)].part.empty()) doc.pieces[size_t(s)].part = base.name;
        Vec3 center = base.pos;
        set_axis(center, ua, axis_of(base.pos, ua) - radius);
        int n = 2;
        for (int c = 1; c < total; ++c) {
            const float ang = 2 * kPi * float(c) / float(total);
            MPiece p = doc.pieces[size_t(s)];
            p.name = numbered_free(taken, base.name, n);
            taken.insert(p.name);
            p.node.clear();
            set_axis(p.pos, ua, axis_of(center, ua) + radius * std::cos(ang));
            set_axis(p.pos, va, axis_of(center, va) + radius * std::sin(ang) * (axis == 1 ? -1.0f : 1.0f));
            Vec3 r = p.rot;
            set_axis(r, axis, axis_of(base.rot, axis) + (axis == 2 ? -1.0f : 1.0f) * ang * 180 / kPi);
            p.rot = r;
            doc.pieces.push_back(std::move(p));
        }
    }
    status = std::to_string(total) + " round the circle.";
    done();
    return true;
}

const char* ModelCreator::light_name(int l) {
    static const char* n[4] = {"workshop", "car lot at noon", "car lot in the evening", "car lot at night"};
    return n[std::clamp(l, 0, 3)];
}

namespace {
constexpr float kTireRubber[ModelCreator::kTireRubbers][3] = {
    {0.075f, 0.075f, 0.08f}, {0.17f, 0.17f, 0.18f}, {0.36f, 0.36f, 0.37f}, {0.44f, 0.33f, 0.21f}};

// A made tire (tyregen.h) as original-style (mesh) pieces, each around its own middle: the rubber, then each ring.
void tire_pieces(const TireSpec& spec, Vec3 size, float side, const std::string& node, ModelDoc& d) {
    int n = 0;
    for (auto& tp : make_tire(spec, {0, 0, 0}, size.y * 0.5f, size.z, side)) {
        if (tp.verts.size() < 3) continue;
        MPiece p;
        p.shape = Shape::mesh;
        p.node = node;
        p.region = 3;
        p.part = node.size() > 1 ? node.substr(1) : node;
        p.name = tp.rubber ? std::string("Rubber") : "Ring " + std::to_string(++n);
        Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        for (const auto& v : tp.verts) {
            lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
            hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
        }
        const Vec3 c = (lo + hi) * 0.5f;
        p.pos = c;
        p.base = {std::max(hi.x - lo.x, 0.01f), std::max(hi.y - lo.y, 0.01f), std::max(hi.z - lo.z, 0.01f)};
        p.size = p.base;
        for (auto v : tp.verts) {
            v.pos[0] -= c.x; v.pos[1] -= c.y; v.pos[2] -= c.z;
            p.mesh.push_back(v);
        }
        for (int k = 0; k < 3; ++k) p.color[k] = std::clamp(tp.color[k], 0.0f, 1.0f);
        d.pieces.push_back(std::move(p));
    }
}

constexpr const char* kWheelPos[4] = {"fl", "fr", "bl", "br"};
constexpr const char* kWheelPre[4] = {"Front Left ", "Front Right ", "Back Left ", "Back Right "};
std::string without_wheel_prefix(std::string n) {
    for (const char* pre : kWheelPre)
        if (n.rfind(pre, 0) == 0) return n.substr(std::strlen(pre));
    return n;
}
float wheel_side(const std::string& spot) { return spot.size() > 7 && spot[7] == 'r' ? 1.0f : -1.0f; }  // wheel_fr

std::string class_label(const std::string& c) {
    static const std::map<std::string, std::string> names = {
        {"classiccar", "classic car"}, {"oldtruck", "old truck"}, {"truck_md", "medium truck"}, {"hd", "heavy duty"},
        {"rv", "RV"}, {"suv", "SUV"}, {"hotrod", "hot rod"}};
    const auto it = names.find(c);
    return it != names.end() ? it->second : c;
}
}  // namespace

const char* prop_place_name(const std::string& place) {
    return place == "lot" ? "the car lot" : place == "lot2" ? "the car lot, second row" : place == "stage" ? "the auction stage"
         : place == "hall" ? "the auction hall" : place == "workshop" ? "the workshop bay" : "nowhere (put away)";
}

std::vector<ModelCreator::ToolRow> ModelCreator::all_tool_rows() const {
    std::vector<ToolRow> v;
    const bool sel = selected >= 0;
    const bool wheel = sel && axle_of(selected) >= 0;
    if (part_mode && tools_classes) {  // Fits classes: tick the vehicle classes the part is made for
        v.push_back({"classes_back", "< Back to the tools"});
        v.push_back({"cls:*", part.classes.empty() ? "[x] Any vehicle" : "[ ] Any vehicle (clears the ticks)"});
        for (const auto& c : class_names) {
            const bool on = std::find(part.classes.begin(), part.classes.end(), c) != part.classes.end();
            v.push_back({"cls:" + c, std::string(on ? "[x] " : "[ ] ") + class_label(c)});
        }
        return v;
    }
    if (can_redo()) v.push_back({"redo", "Redo (Ctrl+Y)"});
    if (part_mode) {  // the part's own setup that the SETUP panel has no room for, then the shape tools
        v.push_back({"part_tire", part.tire.is_object() ? "Tire maker: change the tread, rubber and sidewall..."
                                                        : "Tire maker: make this part a tire (tread, rubber, sidewall)..."});
        v.push_back({"part_sizes", std::string("Comes in tire sizes (Stock, Big, Huge, Wide): ") + (part.sizes ? "on" : "off")});
        if (part.sizes) v.push_back({"part_stripe", "Whitewall style: " + sidewall_name(part.stripe) + " (click for the next)"});
        v.push_back({"part_stance", std::string("Stance kit step: ") + (part.stance_step.empty() ? "none" : stance_step_label(part.stance_step)) +
                                        " (click for the next)"});
        std::string cls;
        for (size_t i = 0; i < part.classes.size() && i < 3; ++i) cls += (i ? ", " : "") + class_label(part.classes[i]);
        if (part.classes.size() > 3) cls += " +" + std::to_string(part.classes.size() - 3);
        v.push_back({"part_classes", "Fits classes: " + (cls.empty() ? std::string("any vehicle") : cls) + "..."});
        v.push_back({"view:front", "View: front"});
        v.push_back({"view:side", "View: side"});
        v.push_back({"view:top", "View: top"});
        v.push_back({"view:flat", "View: flat on/off"});
        v.push_back({"view:light", std::string("Light: ") + light_name(light_preview) + " (click for the next)"});
        if (sel) v.push_back({"repeat_row", "Repeat in a row..."});
        if (sel) v.push_back({"repeat_ring", "Repeat around a circle..."});
        if (sel) v.push_back({"shape", "Taper and bend..."});
        v.push_back({"add:spin", "New spin shape (rims, lamps, tanks)"});
        v.push_back({"measure", "Measure between two pieces"});
        v.push_back({"photo", "Photo of the part"});
        return v;
    }
    if (doc.prop) {  // where the prop stands (B17)
        v.push_back({"prop_place", std::string("Stands on: ") + prop_place_name(doc.place)});
        if (!doc.place.empty()) v.push_back({"prop_spot", "Spot " + std::to_string(doc.spot + 1) + " of " + std::to_string(prop_spots(doc.place)) + ": next spot"});
        v.push_back({"prop_turn", "Turn it a quarter round"});
        v.push_back({"prop_unlock", std::string("Shows: ") + (doc.prop_unlock.empty() ? "always" : doc.prop_unlock == "secret" ? "once the game hands it out" : "after a goal (" + doc.prop_unlock + ")") + " (click for the next)"});
    }
    v.push_back({"view:front", "View: front"});
    v.push_back({"view:side", "View: side"});
    v.push_back({"view:top", "View: top"});
    v.push_back({"view:back", "View: back"});
    v.push_back({"view:flat", "View: flat on/off (lines up with blueprints)"});
    if (sel) v.push_back({"view:solo", "View: only this part on/off"});
    v.push_back({"view:light", std::string("Light: ") + light_name(light_preview) + " (click for the next)"});
    if (sel && !doc.prop)
        v.push_back({"hitch", doc.pieces[size_t(selected)].hitch ? "This is the hitch (tow ball or coupler): on" : "This is the hitch (tow ball or coupler): off"});
    if (sel && !doc.prop)
        v.push_back({"decal", doc.pieces[size_t(selected)].decal ? "Decals go here: on (only marked pieces take them)" : "Decals go here: off"});
    if (sel && !doc.prop && kind_profile(doc.kind).interior)
        v.push_back({"interior", doc.pieces[size_t(selected)].interior ? "Inside (INTERIOR tab): on" : "Inside (INTERIOR tab): off"});
    if (sel && !doc.prop && doc.pieces[size_t(selected)].paint)
        v.push_back({"roof", doc.pieces[size_t(selected)].roof ? "Roof color: on (Body Paint's Roof repaints just these)" : "Roof color: off"});
    if (sel && !doc.prop)
        v.push_back({"material", std::string("Material: ") + material_label(doc.pieces[size_t(selected)].material) + " (click for the next)"});
    if (sel && !doc.prop && doc.pieces[size_t(selected)].shape != Shape::wheel)
        v.push_back({"lamp", std::string("Lamp: ") + lamp_label(doc.pieces[size_t(selected)].lamp) + " (click for the next)"});
    if (sel && is_glass_piece(doc.pieces[size_t(selected)])) v.push_back({"glass_clear", "Glass: how see-through..."});
    if (sel && !doc.prop)
        v.push_back({"zone", std::string("Paint zone: ") + paint_zone_name(doc.pieces[size_t(selected)].zone) + " (click for the next)"});
    if (sel && !doc.prop && doc.pieces[size_t(selected)].shape != Shape::wheel)
        v.push_back({"with_wheel", doc.pieces[size_t(selected)].with_wheel ? "Stays with the wheels when the body is lifted or lowered: on"
                                                                             : "Stays with the wheels when the body is lifted or lowered: off"});
    if (sel && !doc.prop) v.push_back({"stripe_line", "Stripe guide: side stripes at this piece's middle height"});
    if (sel && !doc.prop) v.push_back({"stripe_centre", "Stripe guide: racing stripes centered on this piece"});
    if (!doc.prop && doc.stripe_set) v.push_back({"stripe_auto", "Stripe guide: back to automatic"});
    if (sel && !doc.prop) v.push_back({"sit_on_body", "Sit it on the body (lamps, badges: onto the nose or tail, following its curve)"});
    if (sel && !doc.prop && doc.pieces[size_t(selected)].shape != Shape::wheel)
        v.push_back({"chrome_shell", "Chrome shell over it (an upgrade part that swaps with this one)"});
    if (!doc.prop && kind_profile(doc.kind).interior)
        v.push_back({"std_interior", "Standard interior (dash, gauges, stereo, carpet, headliner, door panels, seat covers)"});
    if (!doc.prop && kind_profile(doc.kind).base == VehicleKind::car && !axles().empty())
        v.push_back({"brakes", "Brakes behind every wheel (disc and caliper; the wheel comes off first)"});
    if (!doc.prop && doc.source_car.empty())
        v.push_back({"paint_preview", "Paint preview: styles and finishes (MAKE CAR, then shown in the Car Editor)..."});
    if (!doc.prop) {
        const StandardResult sr = model_standard(doc);
        int libs = 0;
        for (const auto* r : sr.missing_stock) libs += !r->lib.empty();
        for (const auto* r : sr.missing_upgrades) libs += !r->lib.empty();
        if (libs > 0) v.push_back({"standard_parts", "Add the standard parts (" + std::to_string(libs) + " from the parts library, fitted on MAKE CAR)"});
    }
    if (!doc.prop && !doc.car_folder.empty())
        v.push_back({"remake_fresh", "Remake fresh: MAKE CAR again without the Car Editor's bolts, prices and rules"});
    if (sel && !doc.prop && doc.pieces[size_t(selected)].shape != Shape::mesh)
        v.push_back({"moves", std::string("Moves: ") + move_name(doc.pieces[size_t(selected)].moves) + "..."});
    if (!doc.prop) {
        bool any = false;
        for (const auto& q : doc.pieces) any |= q.moves > 0;
        if (any) v.push_back({"show_open", doc.show_open ? "Show moving parts shut" : "Show moving parts open"});
    }
    if (sel) v.push_back({"repeat_row", "Repeat in a row..."});
    if (sel) v.push_back({"repeat_ring", "Repeat around a circle..."});
    if (sel) v.push_back({"shape", "Taper and bend..."});
    if (sel && doc.pieces[size_t(selected)].shape != Shape::mesh) v.push_back({"edges", "Crease and shoulder line..."});
    if (sel && !doc.prop && doc.pieces[size_t(selected)].shape != Shape::mesh) v.push_back({"rake", "Raked nose..."});
    if (sel && doc.pieces[size_t(selected)].shape == Shape::shell) v.push_back({"corners", "Corners: sharp or round at each end..."});
    if (sel && (doc.pieces[size_t(selected)].finish == 4 || doc.pieces[size_t(selected)].zone == "glass") &&
        (doc.pieces[size_t(selected)].shape == Shape::box || doc.pieces[size_t(selected)].shape == Shape::outline))
        v.push_back({"glass_band", "Black band round the glass..."});
    if (sel && !doc.prop && doc.pieces[size_t(selected)].finish != 4 && doc.pieces[size_t(selected)].zone != "glass" &&
        (doc.pieces[size_t(selected)].shape == Shape::box || doc.pieces[size_t(selected)].shape == Shape::outline))
        v.push_back({"seam", "Seam line round this panel..."});
    v.push_back({"add:spin", "New spin shape (rims, lamps, tanks)"});
    if (!axles().empty()) v.push_back({"axle_add", "Add an axle behind the last one"});
    if (wheel) v.push_back({"axle_remove", "Remove this wheel's axle"});
    if (wheel) v.push_back({"duals", "Twin wheels on this axle on/off"});
    if (wheel) v.push_back({"steering", doc.pieces[size_t(selected)].steers ? "This axle steers: on (turned on the auction stage)" : "This axle steers: off"});
    if (!doc.prop)
        v.push_back({"engine", "Engine sound: " + (doc.engine.empty() ? std::string("the original") : engine_type_name(doc.engine)) + "..."});
    v.push_back({"measure", "Measure between two pieces"});
    v.push_back({"ghost", "Size ghost: show an official vehicle"});
    v.push_back({"check", "Check the model"});
    v.push_back({"backups", "Go back to an earlier save..."});
    v.push_back({"photo", "Photo of the model"});
    return v;
}

const char* ModelCreator::tool_group_name(int g) {
    static const char* n[kToolGroups] = {"View", "Shape", "Paint", "Parts", "Vehicle", "Checks"};
    return n[std::clamp(g, 0, kToolGroups - 1)];
}

int ModelCreator::tool_group_of(const std::string& id) {
    auto is = [&](std::initializer_list<const char*> l) {
        for (const char* k : l) if (id == k || (k[std::strlen(k) - 1] == ':' && id.rfind(k, 0) == 0)) return true;
        return false;
    };
    if (is({"view:", "measure", "ghost", "photo", "show_open"})) return 0;
    if (is({"repeat_row", "repeat_ring", "shape", "edges", "rake", "corners", "add:spin", "axle_add", "axle_remove", "duals", "steering", "sit_on_body", "chrome_shell", "moves"})) return 1;
    if (is({"roof", "zone", "glass_band", "seam", "stripe_line", "stripe_centre", "stripe_auto", "paint_preview", "material", "lamp", "glass_clear"})) return 2;
    if (is({"decal", "interior", "with_wheel", "hitch", "brakes", "standard_parts", "std_interior"})) return 3;
    if (is({"engine", "prop_place", "prop_spot", "prop_turn", "prop_unlock", "remake_fresh"})) return 4;
    if (is({"check", "backups"})) return 5;
    return -1;  // stays on the first page (Redo)
}

std::vector<ModelCreator::ToolRow> ModelCreator::tool_rows() const {
    std::vector<ToolRow> all = all_tool_rows();
    if (part_mode) return all;
    std::vector<ToolRow> v;
    if (tools_group >= 0) {
        v.push_back({"group_back", std::string("< ") + tool_group_name(tools_group) + ": back to the groups"});
        for (const auto& r : all) if (tool_group_of(r.id) == tools_group) v.push_back(r);
        return v;
    }
    int count[kToolGroups] = {};
    for (const auto& r : all) {
        const int g = tool_group_of(r.id);
        if (g < 0) v.push_back(r);
        else ++count[g];
    }
    for (int g = 0; g < kToolGroups; ++g)
        if (count[g] > 0) v.push_back({"group:" + std::to_string(g), std::string(tool_group_name(g)) + " (" + std::to_string(count[g]) + ")..."});
    return v;
}

void ModelCreator::list_tools(bool again) {
    const int keep = picker_scroll;
    if (!again) { tools_classes = false; tools_group = -1; }
    pick = Pick::tools;
    picker_files.clear();
    tool_ids.clear();
    for (const auto& r : tool_rows()) { picker_files.push_back(r.label); tool_ids.push_back(r.id); }
    picker_scroll = again ? std::clamp(keep, 0, std::max(0, int(picker_files.size()) - 1)) : 0;
    picker_open = true;
    picker_hover = -1;
    picker_find.clear();
}

std::string ModelCreator::run_tool(const std::string& id) {
    cancel_tool();
    const MPiece* p = selected >= 0 ? &doc.pieces[size_t(selected)] : nullptr;
    if (id == "redo") { if (!redo()) status = "Nothing to redo."; return {}; }
    if (id.rfind("group:", 0) == 0) { tools_group = std::clamp(std::atoi(id.c_str() + 6), 0, kToolGroups - 1); return "relist_top"; }
    if (id == "group_back") { tools_group = -1; return "relist_top"; }
    if (part_mode) {  // the part's wheel, stance and class setup (library part fields; kit entries carry them)
        auto changed = [&](const std::string& s) { status = s; dirty_ = true; ++version_; };
        if (id == "part_classes") { tools_classes = true; return "relist_top"; }
        if (id == "classes_back") { tools_classes = false; return "relist_top"; }
        if (id.rfind("cls:", 0) == 0) {
            const std::string c = id.substr(4);
            if (c == "*") part.classes.clear();
            else if (auto it = std::find(part.classes.begin(), part.classes.end(), c); it != part.classes.end()) part.classes.erase(it);
            else part.classes.push_back(c);
            changed(part.classes.empty() ? "Fits any vehicle." : "Fits only the ticked classes.");
            return "relist";
        }
        if (id == "part_sizes") {
            part.sizes = !part.sizes;
            if (!part.sizes) part.stripe.clear();
            changed(part.sizes ? "Comes in Stock, Big and Huge, Normal and Wide, like the game's tires." : "One size only.");
            return "relist";
        }
        if (id == "part_stripe") {
            const auto& st = stripe_styles();
            auto it = std::find(st.begin(), st.end(), part.stripe);
            part.stripe = it == st.end() ? st.front() : it + 1 == st.end() ? std::string() : *(it + 1);
            changed("Whitewall style: " + sidewall_name(part.stripe) + ".");
            return "relist";
        }
        if (id == "part_stance") {
            std::vector<std::string> steps{""};
            for (const char* k : kStanceSteps) steps.push_back(k);
            auto it = std::find(steps.begin(), steps.end(), part.stance_step);
            part.stance_step = it == steps.end() || it + 1 == steps.end() ? std::string() : *(it + 1);
            changed(part.stance_step.empty() ? "Not a stance kit." : std::string("A stance kit: ") + stance_step_label(part.stance_step) + ".");
            return "relist";
        }
        if (id == "part_tire") {
            int tread = 1, rubber = 0, side = 0;
            TireSpec t;
            std::string err;
            if (part.tire.is_object() && tire_spec_from_json(part.tire, t, err)) {
                tread = int(t.tread);
                float best = 1e9f;  // the nearest of the rubbers
                for (int i = 0; i < kTireRubbers; ++i) {
                    float dd = 0;
                    for (int k = 0; k < 3; ++k) dd += (t.rubber[k] - kTireRubber[i][k]) * (t.rubber[k] - kTireRubber[i][k]);
                    if (dd < best) { best = dd; rubber = i; }
                }
            }
            const auto& st = stripe_styles();
            if (auto it = std::find(st.begin(), st.end(), part.stripe); it != st.end()) side = 1 + int(it - st.begin());
            std::vector<std::string> rubbers, sides{"Plain"};
            for (int i = 0; i < kTireRubbers; ++i) rubbers.push_back(tire_rubber_name(i));
            for (const auto& s : st) sides.push_back(sidewall_name(s));
            active_tool = "tire";
            tool_opts = {{"Tread", float(tread), 0, float(kTireTreads - 1), true,
                          {"Smooth", "Street", "Mud", "Bar Lug", "Ribbed", "Turf", "Pulling", "Steel Spade", "Winter"}},
                         {"Rubber", float(rubber), 0, float(kTireRubbers - 1), true, rubbers},
                         {"Sidewall", float(side), 0, float(sides.size() - 1), true, sides}};
            status = "Tire maker: pick the tread, rubber and sidewall, then APPLY. It replaces the part's shapes.";
            return {};
        }
    }
    if (doc.prop && id == "prop_unlock") {  // D1: always, secret, then each goal
        std::vector<std::string> keys{"", "secret"};
        for (const char* g : {"jobs25", "rival", "pickett", "trackday", "santa", "scrap150", "fit1000", "badges30", "chapters"}) keys.push_back(g);
        auto it = std::find(keys.begin(), keys.end(), doc.prop_unlock);
        begin_edit();
        doc.prop_unlock = it == keys.end() || it + 1 == keys.end() ? std::string() : *(it + 1);
        status = doc.prop_unlock.empty() ? "Shows always." : "Kept away until it opens.";
        done();
        return "relist";
    }
    if (doc.prop && (id == "prop_place" || id == "prop_spot" || id == "prop_turn")) {
        begin_edit();
        if (id == "prop_place") {
            doc.place = doc.place == "lot" ? "lot2" : doc.place == "lot2" ? "stage" : doc.place == "stage" ? "hall"
                      : doc.place == "hall" ? "workshop" : doc.place == "workshop" ? "" : "lot";
            doc.spot = 0;
        } else if (id == "prop_spot" && prop_spots(doc.place) > 0) {
            doc.spot = (doc.spot + 1) % prop_spots(doc.place);
        } else if (id == "prop_turn") {
            doc.turn = std::fmod(doc.turn + 90, 360.0f);
        }
        status = doc.place.empty() ? "Put away: it won't show anywhere."
                                   : std::string("On ") + prop_place_name(doc.place) + ", spot " +
                                         std::to_string(doc.spot + 1) + ", turned " + std::to_string(int(doc.turn)) + ". Save to see it there.";
        done();
        return {};
    }
    if (id == "axle_add") { add_axle(); return {}; }
    if (id == "roof" && p) { set_roof(!p->roof); return {}; }
    if (id == "material" && p) {
        int k = 0;
        for (int i = 0; i < kMaterialCount; ++i) if (p->material == kMaterials[i]) k = i;
        set_material(kMaterials[(k + 1) % kMaterialCount]);
        return {};
    }
    if (id == "lamp" && p) {
        int k = 0;
        for (int i = 0; i < kLampCount; ++i) if (p->lamp == kLamps[i]) k = i;
        set_lamp(kLamps[(k + 1) % kLampCount]);
        return {};
    }
    if (id == "zone" && p) {
        int k = 0;
        for (int i = 0; i < kPaintZoneCount; ++i) if (p->zone == kPaintZones[i]) k = i;
        set_zone(kPaintZones[(k + 1) % kPaintZoneCount]);
        return {};
    }
    if (id == "with_wheel" && p) {  // the whole part goes with it, like Inside
        begin_edit();
        const bool on = !p->with_wheel;
        const std::string part = p->part;
        for (auto& q : doc.pieces)
            if (&q == p || (!part.empty() && q.part == part)) q.with_wheel = on;
        sync_partner(selected);
        status = on ? "Stays with the wheels (axles, hubs, brakes)." : "Rises and drops with the body.";
        done();
        return {};
    }
    if (id == "stripe_line") { stripe_guide(0); return {}; }
    if (id == "stripe_centre") { stripe_guide(1); return {}; }
    if (id == "stripe_auto") { stripe_guide(2); return {}; }
    if (id == "sit_on_body") { sit_on_body(); return {}; }
    if (id == "chrome_shell") { chrome_shell(); return {}; }
    if (id == "brakes") { add_brakes(); return {}; }
    if (id == "std_interior") { add_standard_interior(); return {}; }
    if (id == "remake_fresh") { remake_fresh = true; return "make_car"; }
    if (id == "paint_preview") return "paint_preview";
    if (id == "standard_parts") {  // the library parts that fill missing rows go on at MAKE CAR (doc.library)
        const StandardResult sr = model_standard(doc);
        begin_edit();
        std::vector<std::string> added, none;
        for (const auto& v : {sr.missing_stock, sr.missing_upgrades})
            for (const auto* r : v) {
                if (r->lib.empty()) { none.push_back(r->label); continue; }
                if (std::find(doc.library.begin(), doc.library.end(), r->lib) == doc.library.end()) doc.library.push_back(r->lib);
                added.push_back(r->label);
            }
        std::string s = added.empty() ? std::string() : "Added at MAKE CAR: ";
        for (size_t i = 0; i < added.size(); ++i) s += (i ? ", " : "") + added[i];
        if (!none.empty()) {
            s += std::string(s.empty() ? "" : ". ") + "Make these yourself: ";
            for (size_t i = 0; i < none.size(); ++i) s += (i ? ", " : "") + none[i];
        }
        status = s + ".";
        done();
        return {};
    }  // the game makes it and opens the preview (main.cpp)  // the game makes it (main.cpp)
    if (id == "decal" && p) { set_decal_spot(!p->decal); return {}; }
    if (id == "interior" && p) {  // the whole part goes with it, like decals and moves
        begin_edit();
        const bool on = !p->interior;
        const std::string part = p->part;
        for (auto& q : doc.pieces)
            if (&q == p || (!part.empty() && q.part == part)) q.interior = on;
        status = on ? "Inside: shows on the Workshop's INTERIOR tab." : "Not inside.";
        done();
        return {};
    }
    if (id == "hitch" && p) {  // only one hitch: marking a piece unmarks the rest
        begin_edit();
        const bool on = !p->hitch;
        for (auto& q : doc.pieces) q.hitch = false;
        doc.pieces[size_t(selected)].hitch = on;
        status = on ? "The hitch: other vehicles hook on here." : "No hitch.";
        done();
        return {};
    }
    if (id == "axle_remove") { remove_axle(); return {}; }
    if (id == "duals") { toggle_duals(); return {}; }
    if (id == "steering") { toggle_steering(); return {}; }
    if (id == "add:spin") { add(Shape::spin); return {}; }
    if (id == "measure") { measure_from = selected; status = selected >= 0 ? "Now click the other piece." : "Click the first piece."; measuring = true; return {}; }
    if (id == "repeat_row" && p) {
        active_tool = id;
        tool_opts = {{"Copies", 3, 1, 60}, {"Gap", 2, -500, 500, false},
                     {"Direction", 0, 0, 2, true, {"Front-back", "Up", "Across"}}};
        status = "Repeat: set it up, then APPLY.";
        return {};
    }
    if (id == "repeat_ring" && p) {
        active_tool = id;
        tool_opts = {{"In all", 6, 2, 64}, {"Radius", std::max(4.0f, std::max(p->size.x, p->size.y) * 1.5f), 0, 500, false},
                     {"Round", 2, 0, 2, true, {"Front-back", "Up", "Across"}}};
        status = "Repeat: set it up, then APPLY.";
        return {};
    }
    if (id == "show_open") { doc.show_open = !doc.show_open; ++version_; return {}; }
    if (id == "moves" && p) {
        active_tool = id;
        std::vector<std::string> kinds;
        for (int k = 0; k < kMoveKinds; ++k) kinds.push_back(move_name(k));
        tool_opts = {{"Moves", float(p->moves), 0, float(kMoveKinds - 1), true, kinds},
                     {"Degrees (slide: units)", p->move_amount != 0 ? p->move_amount : 60.0f, 5, 180}};
        status = "How it opens. The whole part moves; the game opens it on the auction stage.";
        return {};
    }
    if (id == "edges" && p) {
        active_tool = id;
        tool_opts = {{"Crease degrees", p->crease, 0, 89}, {"Shoulder degrees", p->shoulder, 0, 30},
                     {"Shoulder height", p->shoulder > 0 ? p->shoulder_y : p->pos.y, -500, 500, false},
                     {"Shoulder slope %", p->shoulder_slope * 100, -100, 100}};
        status = "Crease: how sharp an angle stays a hard line (0 = usual). Shoulder: a lit character line along the side.";
        return {};
    }
    if (id == "corners" && p && p->shape == Shape::shell && !p->sections.empty()) {
        active_tool = id;
        const auto secs = p->sections;
        float lo = 1e9f, hi = -1e9f;
        for (const auto& s : secs) { lo = std::min(lo, s[0]); hi = std::max(hi, s[0]); }
        auto at = [&](float x) {  // the section nearest x
            float best = 1e9f, r = 0.5f;
            for (const auto& s : secs) if (std::fabs(s[0] - x) < best) { best = std::fabs(s[0] - x); r = s[5]; }
            return r * 100;
        };
        tool_opts = {{"Front end %", at(hi), 0, 100}, {"Middle %", at((lo + hi) * 0.5f), 0, 100}, {"Back end %", at(lo), 0, 100}};
        status = "Corner roundness along the shell: 0 sharp, 100 round. Slices between blend.";
        return {};
    }
    if (id == "rake" && p) {
        active_tool = id;
        tool_opts = {{"Rake %", p->rake * 100, 0, 100}};
        status = "Slopes the top of the front down; lamps, grille and badges on the nose follow it.";
        return {};
    }
    if (id == "seam" && p) {
        active_tool = id;
        tool_opts = {{"Seam width", 0.6f, 0.2f, 2, false}};
        status = "A thin dark gap round the panel, so doors, hood and trunk read as separate panels.";
        return {};
    }
    if (id == "glass_clear" && p) {  // F3: the glass's tint, as how much shows through
        active_tool = id;
        const float k = std::clamp(p->color[1] / 0.75f, 0.12f, 1.0f);
        tool_opts = {{"See-through %", std::round((k - 0.12f) / 0.88f * 100), 10, 100}};
        status = "Darker glass shows less of the inside.";
        return {};
    }
    if (id == "glass_band" && p) {
        active_tool = id;
        tool_opts = {{"Band width", 2, 1, 8}};
        status = "A black rubber band round the edge of the glass, as on real cars.";
        return {};
    }
    if (id == "shape" && p) {
        active_tool = id;
        tool_opts = {{"End height %", p->taper[0] * 100, 5, 300}, {"End width %", p->taper[1] * 100, 5, 300},
                     {"Bend", p->bend, -180, 180}, {"Fastback %", p->fastback * 100, 0, 100}};
        if (p->shape == Shape::outline || p->shape == Shape::shell) {  // curved panels (the cars thread's bulge / bow)
            tool_opts.push_back({"Bulge (out)", p->bulge, -50, 50});
            tool_opts.push_back({p->shape == Shape::shell ? "Bow (top up)" : "Bow (along)", p->bow, -50, 50});
        }
        status = "Taper the front end, bend it along its length, slope the top down to the back (fastback), curve the panel.";
        return {};
    }
    return id;  // the game's part (views, ghost, check, backups, photo)
}

bool ModelCreator::apply_tool() {
    if (active_tool.empty()) return false;
    auto val = [&](size_t i) { return i < tool_opts.size() ? tool_opts[i].value : 0.0f; };
    bool ok = false;
    if (active_tool == "repeat_row") ok = repeat_row(int(val(0)), val(1), int(val(2)));
    else if (active_tool == "repeat_ring") ok = repeat_ring(int(val(0)), val(1), int(val(2)));
    else if (active_tool == "shape") {
        ok = set_shape_bend(val(0) / 100, val(1) / 100, val(2), val(3) / 100);
        if (ok && tool_opts.size() >= 6) ok = set_curve(val(4), val(5));
    }
    else if (active_tool == "edges") ok = set_edges(val(0), val(1), val(2), val(3) / 100);
    else if (active_tool == "corners") ok = set_corners(val(0) / 100, val(1) / 100, val(2) / 100);
    else if (active_tool == "glass_band") ok = add_glass_band(val(0));
    else if (active_tool == "glass_clear") ok = set_glass_clear(val(0) / 100);
    else if (active_tool == "seam") ok = add_seam_line(val(0));
    else if (active_tool == "rake") ok = set_rake(val(0) / 100);
    else if (active_tool == "tire") ok = make_tire_part(int(val(0)), int(val(1)), int(val(2)));
    else if (active_tool == "moves") { ok = set_moves(int(val(0)), val(1)); if (ok && int(val(0)) > 0) { doc.show_open = true; ++version_; } }
    if (ok) cancel_tool();
    return ok;
}

bool ModelCreator::redo() {
    if (redo_.empty()) return false;
    also.clear();
    undo_.push_back(doc);
    doc = std::move(redo_.back());
    redo_.pop_back();
    if (selected >= int(doc.pieces.size())) selected = int(doc.pieces.size()) - 1;
    dirty_ = true;
    ++version_;
    return true;
}

bool ModelCreator::undo() {
    if (undo_.empty()) return false;
    also.clear();
    redo_.push_back(doc);
    if (redo_.size() > 200) redo_.erase(redo_.begin());
    doc = std::move(undo_.back());
    undo_.pop_back();
    if (selected >= int(doc.pieces.size())) selected = int(doc.pieces.size()) - 1;
    done();
    return true;
}

void ModelCreator::add(Shape s) {
    if (doc.pieces.size() >= kMaxPieces) { status = "A model can have " + std::to_string(kMaxPieces) + " pieces at most."; return; }
    begin_edit();
    doc.pieces.push_back(new_piece(s, doc));
    if (part_mode) {  // part mode: in the spot's box, around its middle
        MPiece& p = doc.pieces.back();
        const float k = std::min({1.0f, part.size.x * 0.6f / p.size.x, part.size.y * 0.6f / p.size.y, part.size.z * 0.6f / p.size.z});
        p.size = p.size * std::max(k, 0.02f);
        if (p.shape == Shape::outline) fit_outline_size(p), stretch_outline(p, 0, p.size.x), stretch_outline(p, 1, p.size.y);
        if (p.shape == Shape::shell) stretch_shell(p, 0, p.size.x), stretch_shell(p, 1, p.size.y), stretch_shell(p, 2, p.size.z);
        p.pos = {0, 0, 0};
        p.smooth = true;
    }
    select(int(doc.pieces.size()) - 1);
    done();
}

void ModelCreator::duplicate() {
    if (group_make([&] { duplicate(); })) return;
    if (selected < 0 || doc.pieces.size() >= kMaxPieces) return;
    begin_edit();
    MPiece p = doc.pieces[size_t(selected)];
    std::set<std::string> taken;
    for (const auto& q : doc.pieces) taken.insert(q.name);
    const std::string base = p.name;
    for (int n = 2; taken.count(p.name); ++n) p.name = base + " " + std::to_string(n);
    p.pos.x += 10;
    p.pos.z += 10;
    doc.pieces.push_back(p);
    select(int(doc.pieces.size()) - 1);
    done();
}

void ModelCreator::mirror() {
    if (group_make([&] { mirror(); })) return;
    if (selected < 0 || doc.pieces.size() >= kMaxPieces) return;
    begin_edit();
    MPiece p = doc.pieces[size_t(selected)];
    p.pos.z = -p.pos.z;
    p.rot.x = -p.rot.x;
    p.rot.y = -p.rot.y;
    for (auto& q : p.path) q[2] = -q[2];
    std::set<std::string> taken;
    for (const auto& q : doc.pieces) taken.insert(q.name);
    std::string nm = swap_side(p.name);
    if (nm == p.name) nm += " Mirror";
    const std::string base = nm;
    for (int n = 2; taken.count(nm); ++n) nm = base + " " + std::to_string(n);
    p.name = nm;
    doc.pieces.push_back(p);
    select(int(doc.pieces.size()) - 1);
    done();
}

namespace {
bool road_wheel(const MPiece& p) {
    if (p.shape != Shape::wheel || p.hidden || p.spare) return false;
    const float r = std::max(p.size.x, p.size.y) * 0.5f;
    return r >= 2 && p.pos.y - r <= kGroundY + 0.5f * r;
}
// "Left Rear Wheel" -> {"Left ", "Rear Wheel"}; no side word: {"", name}
std::pair<std::string, std::string> side_split(const std::string& n) {
    for (const char* s : {"Left ", "Right "})
        if (n.rfind(s, 0) == 0) return {s, n.substr(std::strlen(s))};
    return {"", n};
}
}  // namespace

std::vector<std::vector<int>> ModelCreator::axles() const {
    std::vector<std::pair<float, std::vector<int>>> rows;
    for (int i = 0; i < int(doc.pieces.size()); ++i) {
        const MPiece& p = doc.pieces[size_t(i)];
        if (!road_wheel(p)) continue;
        const float r = std::max(p.size.x, p.size.y) * 0.5f;
        bool put = false;
        for (auto& [x, v] : rows)
            if (std::fabs(x - p.pos.x) < r * 0.5f) { v.push_back(i); put = true; break; }
        if (!put) rows.push_back({p.pos.x, {i}});
    }
    std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.first > b.first; });  // +x is the front
    std::vector<std::vector<int>> out;
    for (auto& r : rows) out.push_back(std::move(r.second));
    return out;
}

int ModelCreator::axle_of(int piece) const {
    const auto ax = axles();
    for (int a = 0; a < int(ax.size()); ++a)
        if (std::find(ax[size_t(a)].begin(), ax[size_t(a)].end(), piece) != ax[size_t(a)].end()) return a;
    return -1;
}

bool ModelCreator::toggle_steering() {
    const int a = selected >= 0 ? axle_of(selected) : -1;
    if (a < 0) { status = "Pick a wheel first."; return false; }
    const auto ax = axles();
    const bool on = !doc.pieces[size_t(selected)].steers;
    begin_edit();
    for (int i : ax[size_t(a)]) doc.pieces[size_t(i)].steers = on;
    status = on ? "This axle steers." : "This axle doesn't steer.";
    done();
    return true;
}

bool ModelCreator::add_axle() {
    const auto ax = axles();
    if (ax.empty() || doc.pieces.size() + ax.back().size() > kMaxPieces) { status = "Add wheels first."; return false; }
    begin_edit();
    const auto& last = ax.back();
    float r = 0, x = 1e9f;
    for (int i : last) {
        r = std::max(r, std::max(doc.pieces[size_t(i)].size.x, doc.pieces[size_t(i)].size.y) * 0.5f);
        x = std::min(x, doc.pieces[size_t(i)].pos.x);
    }
    std::set<std::string> taken;
    for (const auto& q : doc.pieces) { taken.insert(q.name); if (!q.part.empty()) taken.insert(q.part); }
    int n = int(ax.size()) + 1;  // one number for the whole axle, so Left/Right pairs still match
    auto numbered = [&](const std::string& base, int k) {
        auto [side, rest] = side_split(base);
        // "Left Rear Wheel 2" -> "Left Rear Wheel 3": drop a number the copied name already has
        if (auto sp = rest.rfind(' '); sp != std::string::npos && rest.find_first_not_of("0123456789", sp + 1) == std::string::npos)
            rest = rest.substr(0, sp);
        return side + rest + " " + std::to_string(k);
    };
    for (bool clash = true; clash; ++n) {
        clash = false;
        for (int i : last) {
            const MPiece& p = doc.pieces[size_t(i)];
            if (taken.count(numbered(p.name, n)) || (!p.part.empty() && taken.count(numbered(p.part, n)))) clash = true;
        }
        if (!clash) break;
    }
    const float step = 2 * r * 1.08f;  // tires nearly touching, as on a tandem axle
    int first = int(doc.pieces.size());
    for (int i : last) {
        MPiece p = doc.pieces[size_t(i)];
        p.name = numbered(p.name, n);
        if (!p.part.empty()) p.part = numbered(p.part, n);
        p.node.clear();
        p.pos.x = p.pos.x - (x + r) + (x - step + r);
        doc.pieces.push_back(std::move(p));
    }
    select(first);
    status = "Axle " + std::to_string(ax.size() + 1) + " added.";
    done();
    return true;
}

bool ModelCreator::remove_axle() {
    const auto ax = axles();
    const int a = selected >= 0 ? axle_of(selected) : -1;
    if (a < 0) { status = "Pick a wheel first."; return false; }
    if (ax.size() <= 1) { status = "One axle always stays."; return false; }
    begin_edit();
    std::vector<int> gone = ax[size_t(a)];
    std::sort(gone.rbegin(), gone.rend());
    for (int i : gone) doc.pieces.erase(doc.pieces.begin() + i);
    selected = -1;
    status = "Axle removed.";
    done();
    return true;
}

bool ModelCreator::toggle_duals() {
    const auto ax = axles();
    const int a = selected >= 0 ? axle_of(selected) : -1;
    if (a < 0) { status = "Pick a wheel first."; return false; }
    std::vector<int> inner, outer;
    for (int i : ax[size_t(a)]) (side_split(doc.pieces[size_t(i)].name).second.rfind("Inner ", 0) == 0 ? inner : outer).push_back(i);
    begin_edit();
    if (!inner.empty()) {  // back to single wheels
        std::sort(inner.rbegin(), inner.rend());
        for (int i : inner) doc.pieces.erase(doc.pieces.begin() + i);
        selected = -1;
        status = "Single wheels.";
        done();
        return true;
    }
    int added = 0;
    for (int i : outer) {
        const MPiece& o = doc.pieces[size_t(i)];
        if (std::fabs(o.pos.z) < o.size.z) continue;  // a bike's or trike's middle wheel: no twin
        MPiece p = o;
        auto [side, rest] = side_split(o.name);
        p.name = side + "Inner " + rest;
        if (!p.part.empty()) { auto [ps, pr] = side_split(o.part); p.part = ps + "Inner " + pr; }
        p.node.clear();
        p.pos.z += (o.pos.z > 0 ? -1.0f : 1.0f) * (o.size.z + 1.5f);
        doc.pieces.push_back(std::move(p));
        ++added;
    }
    if (!added) { undo_.pop_back(); status = "No side wheels on this axle."; return false; }
    status = "Twin wheels on axle " + std::to_string(a + 1) + ".";
    done();
    return true;
}

void ModelCreator::remove() {
    if (!also.empty() && !in_group_ && selected >= 0) {  // every chosen piece (and linked other sides), one undo
        std::vector<int> gone;
        for (int k : group()) {
            gone.push_back(k);
            if (doc.link_sides && partner_of(k) >= 0) gone.push_back(partner_of(k));
        }
        std::sort(gone.rbegin(), gone.rend());
        gone.erase(std::unique(gone.begin(), gone.end()), gone.end());
        begin_edit();
        for (int k : gone) doc.pieces.erase(doc.pieces.begin() + k);
        also.clear();
        selected = -1;
        status = std::to_string(gone.size()) + " pieces deleted.";
        done();
        return;
    }
    if (selected < 0) return;
    begin_edit();
    const int partner = doc.link_sides ? partner_of(selected) : -1;
    if (partner > selected) doc.pieces.erase(doc.pieces.begin() + partner);
    doc.pieces.erase(doc.pieces.begin() + selected);
    if (partner >= 0 && partner < selected) { doc.pieces.erase(doc.pieces.begin() + partner); --selected; }
    if (selected >= int(doc.pieces.size())) selected = int(doc.pieces.size()) - 1;
    done();
}

#define GH_PIECE if (selected < 0 || selected >= int(doc.pieces.size())) return; MPiece& p = doc.pieces[size_t(selected)]
void ModelCreator::move(int axis, float by, bool snap_ok) {
    GH_PIECE;
    if (group_run([&] { move(axis, by, false); })) return;
    begin_edit();
    float& v = axis == 0 ? p.pos.x : axis == 1 ? p.pos.y : p.pos.z;
    v = std::clamp(v + by, -1000.0f, 1000.0f);
    if (snap && snap_ok) snap_piece(selected, axis);
    sync_partner(selected);
    done();
}
void ModelCreator::turn(int axis, float deg) {
    GH_PIECE;
    if (group_run([&] { turn(axis, deg); })) return;
    begin_edit();
    float& v = axis == 0 ? p.rot.x : axis == 1 ? p.rot.y : p.rot.z;
    v = std::fmod(v + deg, 360.0f);
    if (v > 180) v -= 360;
    if (v <= -180) v += 360;
    sync_partner(selected);
    done();
}
void ModelCreator::grow(int axis, float by, bool one_side) {
    GH_PIECE;
    if (group_run([&] { grow(axis, by, one_side); })) return;
    begin_edit();
    float& v = axis == 0 ? p.size.x : axis == 1 ? p.size.y : p.size.z;
    const float before = v;
    if (p.shape == Shape::outline && axis < 2) stretch_outline(p, axis, std::clamp(v + by, 1.0f, 2000.0f));
    else if (p.shape == Shape::spin) stretch_spin(p, axis == 1 ? 1 : 0, std::clamp(v + by, kMinPieceSize, 2000.0f));
    else if (p.shape == Shape::shell) stretch_shell(p, axis, std::clamp(v + by, 1.0f, 2000.0f));
    else if (p.shape == Shape::tube) stretch_tube(p, axis, std::clamp(v + by, kMinPieceSize, 2000.0f));
    else v = std::clamp(v + by, v + by < 1.0f ? kMinPieceSize : 1.0f, 2000.0f);
    if (one_side) {  // the - face stays where it was, the + face moves out (or in)
        const Vec3 dir = piece_rot(p) * Vec3{axis == 0 ? 1.0f : 0.0f, axis == 1 ? 1.0f : 0.0f, axis == 2 ? 1.0f : 0.0f};
        p.pos = p.pos + dir * ((v - before) / 2);
    }
    sync_partner(selected);
    done();
}
void ModelCreator::set_finish(int finish) {
    GH_PIECE;
    if (group_run([&] { set_finish(finish); })) return;
    begin_edit();
    p.finish = ((finish % kFinishes) + kFinishes) % kFinishes;
    sync_partner(selected);
    done();
}
void ModelCreator::set_special(int special) {
    GH_PIECE;
    begin_edit();
    p.special = ((special % 5) + 5) % 5;
    sync_partner(selected);
    done();
}
void ModelCreator::set_smooth(bool on) {
    GH_PIECE;
    if (group_run([&] { set_smooth(on); })) return;
    begin_edit();
    p.smooth = on;
    sync_partner(selected);
    done();
}
void ModelCreator::set_detail(int level) {
    if (selected < 0 || selected >= int(doc.pieces.size()) || doc.pieces[size_t(selected)].shape != Shape::mesh) return;
    begin_edit();
    doc.pieces[size_t(selected)].detail = std::clamp(level, 0, 3);
    done();
}
void ModelCreator::set_hidden(bool on) {
    if (selected < 0 || selected >= int(doc.pieces.size()) || doc.pieces[size_t(selected)].shape != Shape::mesh) return;
    begin_edit();
    doc.pieces[size_t(selected)].hidden = on;
    done();
}
void ModelCreator::add_trim() {
    if (doc.trims.size() >= 16) return;
    begin_edit();
    std::string name;
    for (int n = int(doc.trims.size()) + 1;; ++n) {
        name = "Trim " + std::to_string(n);
        if (std::find(doc.trims.begin(), doc.trims.end(), name) == doc.trims.end()) break;
    }
    const int from = doc.trim;
    for (auto& p : doc.pieces) {  // the new trim starts as a copy of the shown one
        if (from < 0) { if (!p.only.empty()) p.only.push_back(name); continue; }
        if (in_trim(p, doc, from)) { if (!p.only.empty()) p.only.push_back(name); }
        else if (p.only.empty()) {  // in every other trim, not the new one
            p.only = doc.trims;
        }
    }
    doc.trims.push_back(name);
    doc.trim_cars.resize(doc.trims.size());
    doc.trim = int(doc.trims.size()) - 1;
    field_ = Field::trim_name;
    buffer_ = name;
    fresh_ = true;
    done();
}
void ModelCreator::remove_trim() {
    if (doc.trim < 0 || doc.trim >= int(doc.trims.size())) return;
    begin_edit();
    const std::string name = doc.trims[size_t(doc.trim)];
    doc.trims.erase(doc.trims.begin() + doc.trim);
    doc.trim_cars.resize(doc.trims.size() + 1);
    doc.trim_cars.erase(doc.trim_cars.begin() + doc.trim);
    for (auto& p : doc.pieces) {
        if (p.only.empty()) continue;
        p.only.erase(std::remove(p.only.begin(), p.only.end(), name), p.only.end());
        if (p.only.empty() || p.only.size() == doc.trims.size()) p.only.clear();  // in none left, or in all: every trim
    }
    doc.trim = -1;
    done();
}
void ModelCreator::next_trim() {
    if (doc.trims.empty()) return;
    doc.trim = doc.trim + 1 >= int(doc.trims.size()) ? -1 : doc.trim + 1;
    ++version_;
}
void ModelCreator::rename_trim(const std::string& name) {
    if (doc.trim < 0 || doc.trim >= int(doc.trims.size()) || name.empty()) return;
    const std::string old = doc.trims[size_t(doc.trim)];
    if (name == old) return;
    if (std::find(doc.trims.begin(), doc.trims.end(), name) != doc.trims.end()) { status = "There is a trim called " + name + "."; return; }
    begin_edit();
    doc.trims[size_t(doc.trim)] = name.substr(0, 24);
    for (auto& p : doc.pieces)
        for (auto& t : p.only) if (t == old) t = doc.trims[size_t(doc.trim)];
    done();
}
void ModelCreator::set_in_trim(bool on) {
    if (selected < 0 || selected >= int(doc.pieces.size()) || doc.trim < 0 || doc.trim >= int(doc.trims.size())) return;
    MPiece& p = doc.pieces[size_t(selected)];
    if (in_trim(p, doc, doc.trim) == on) return;
    begin_edit();
    const std::string& t = doc.trims[size_t(doc.trim)];
    if (on) {
        p.only.push_back(t);
        if (p.only.size() == doc.trims.size()) p.only.clear();
    } else {
        if (p.only.empty()) p.only = doc.trims;
        p.only.erase(std::remove(p.only.begin(), p.only.end(), t), p.only.end());
    }
    const int partner = doc.link_sides ? partner_of(selected) : -1;  // the other side's piece goes along
    if (partner >= 0) doc.pieces[size_t(partner)].only = p.only;
    done();
}
void ModelCreator::set_thick(float t) {
    GH_PIECE;
    if (p.shape != Shape::tube) return;
    begin_edit();
    p.thick = std::clamp(t, kMinPieceSize, 200.0f);
    fit_tube_size(p);
    sync_partner(selected);
    done();
}
void ModelCreator::set_spokes(int n) {
    GH_PIECE;
    if (p.shape != Shape::wheel) return;
    begin_edit();
    p.spokes = std::clamp(n, 0, 72);
    sync_partner(selected);
    done();
}
void ModelCreator::set_edge(float radius) {
    GH_PIECE;
    begin_edit();
    p.edge = std::clamp(radius, 0.0f, std::min({p.size.x, p.size.y, p.size.z}) / 2);
    sync_partner(selected);
    done();
}
void ModelCreator::add_cut() {
    GH_PIECE;
    if (p.shape != Shape::outline || p.cuts.size() >= 16) return;
    begin_edit();
    // a wheel arch in the middle of the bottom edge, about as wide as two fifths of the drawing's height
    float lo = 1e9f;
    for (const auto& q : p.points) lo = std::min(lo, q[1]);
    const float r = std::max(2.0f, p.size.y * 0.4f);
    p.cuts.push_back({0.0f, lo, r});
    sync_partner(selected);
    done();
}
void ModelCreator::add_section() {
    GH_PIECE;
    if (p.shape != Shape::shell || p.sections.size() < 2 || p.sections.size() >= 64) return;
    begin_edit();
    std::sort(p.sections.begin(), p.sections.end(), [](const auto& a, const auto& b) { return a[0] < b[0]; });
    size_t gap = 0;
    for (size_t i = 0; i + 1 < p.sections.size(); ++i)
        if (p.sections[i + 1][0] - p.sections[i][0] > p.sections[gap + 1][0] - p.sections[gap][0]) gap = i;
    p.sections.insert(p.sections.begin() + std::ptrdiff_t(gap + 1), lerp_sec(p.sections[gap], p.sections[gap + 1], 0.5f));
    sync_partner(selected);
    done();
}
void ModelCreator::remove_section() {
    GH_PIECE;
    if (p.shape != Shape::shell || p.sections.size() <= 2) return;
    begin_edit();
    p.sections.pop_back();
    fit_shell_size(p);
    sync_partner(selected);
    done();
}
void ModelCreator::remove_cut() {
    GH_PIECE;
    if (p.cuts.empty()) return;
    begin_edit();
    p.cuts.pop_back();
    sync_partner(selected);
    done();
}
void ModelCreator::set_color(const float rgb[3]) {
    GH_PIECE;
    if (group_run([&] { set_color(rgb); })) return;
    begin_edit();
    std::copy(rgb, rgb + 3, p.color);
    p.paint = false;
    sync_partner(selected);
    done();
}
void ModelCreator::set_paint(bool on) {
    GH_PIECE;
    if (group_run([&] { set_paint(on); })) return;
    begin_edit();
    p.paint = on;
    sync_partner(selected);
    done();
}
void ModelCreator::set_region(int region) {
    GH_PIECE;
    if (group_run([&] { set_region(region); })) return;
    begin_edit();
    p.region = std::clamp(region, 1, 3);
    sync_partner(selected);
    done();
}
void ModelCreator::set_name(const std::string& name) {
    GH_PIECE;
    if (name.empty() || name == p.name) return;
    for (const auto& q : doc.pieces)
        if (&q != &p && q.name == name) { status = "Another piece is called " + name + "."; return; }
    const int partner = doc.link_sides ? partner_of(selected) : -1;
    begin_edit();
    doc.pieces[size_t(selected)].name = name;
    if (partner >= 0) {  // the other side follows when the new name still says which side
        const std::string other = swap_side(name);
        bool free = other != name;
        for (const auto& q : doc.pieces) if (q.name == other) free = false;
        if (free) doc.pieces[size_t(partner)].name = other;
    }
    done();
}
#undef GH_PIECE
std::vector<std::string> ModelCreator::own_parts() const { return parts_dir.empty() ? std::vector<std::string>{} : saved_models(parts_dir); }

bool ModelCreator::save_part() {
    if (selected < 0 || selected >= int(doc.pieces.size()) || parts_dir.empty()) return false;
    const MPiece& sel = doc.pieces[size_t(selected)];
    if (sel.shape == Shape::mesh) { status = "Original pieces stay with their car."; return false; }
    const std::string node = piece_node(sel);
    ModelDoc out;
    out.name = sel.part.empty() ? sel.name : sel.part;
    std::set<int> take;
    for (int i = 0; i < int(doc.pieces.size()); ++i)
        if (piece_node(doc.pieces[size_t(i)]) == node && doc.pieces[size_t(i)].shape != Shape::mesh) take.insert(i);
    if (doc.link_sides)
        for (int i : std::set<int>(take))
            if (int j = partner_of(i); j >= 0) take.insert(j);
    for (int i : take) {
        out.pieces.push_back(doc.pieces[size_t(i)]);
        out.pieces.back().node.clear();  // an original car's part means nothing in another model
    }
    std::error_code ec;
    fs::create_directories(u8path(parts_dir), ec);
    std::string stem;
    for (char ch : out.name) {
        unsigned char u = static_cast<unsigned char>(ch);
        stem += (std::isalnum(u) && u < 128) ? char(std::tolower(u)) : '_';
    }
    if (stem.empty()) stem = "part";
    const fs::path path = u8path(parts_dir) / u8path(stem + ".json");
    std::ofstream o(path, std::ios::trunc);
    o << model_to_json(out).dump(1);
    if (!o) { status = "Couldn't save the part."; return false; }
    status = "Saved " + out.name + " as a ready part (" + std::to_string(out.pieces.size()) + " pieces).";
    return true;
}

void ModelCreator::add_pieces(const std::vector<MPiece>& pieces) {
    if (pieces.empty()) return;
    if (doc.pieces.size() + pieces.size() > kMaxPieces) { status = "A model can have " + std::to_string(kMaxPieces) + " pieces at most."; return; }
    begin_edit();
    std::set<std::string> taken;
    for (const auto& q : doc.pieces) taken.insert(q.name);
    for (MPiece p : pieces) {
        const std::string base = p.name;
        for (int n = 2; taken.count(p.name); ++n) p.name = base + " " + std::to_string(n);
        taken.insert(p.name);
        doc.pieces.push_back(p);
    }
    select(int(doc.pieces.size()) - 1);
    done();
}

void ModelCreator::set_part(const std::string& part) {
    if (group_run([&] { set_part(part); })) return;
    if (selected < 0 || selected >= int(doc.pieces.size())) return;
    MPiece& p = doc.pieces[size_t(selected)];
    if (part == p.part || part == "(own)") return;
    if (p.shape == Shape::mesh) return;  // original pieces keep their part (the car's parts and bolts use it)
    begin_edit();
    p.part = part;
    p.node.clear();
    // The name of an original piece's part (with or without its tab sign): this piece joins it, wears its look,
    // and the original pieces of that part are left out of the car.
    auto low = [](std::string x) { for (auto& c : x) c = char(std::tolower(static_cast<unsigned char>(c))); return x; };
    for (const auto& q : doc.pieces)
        if (q.shape == Shape::mesh && !part.empty() &&
            (low(q.node) == low(part) || (q.node.size() > 1 && low(q.node.substr(1)) == low(part)))) {
            p.node = q.node;
            p.part = q.part;
            p.region = q.region;
            break;
        }
    if (!p.node.empty())
        for (auto& q : doc.pieces)
            if (q.shape == Shape::mesh && q.node == p.node) q.hidden = true;
    sync_partner(selected);
    done();
}
void ModelCreator::list_pictures() {
    commit_typing();
    pick = Pick::pictures;
    picker_files.clear();
    for (int k = 0; k < kPictureUVs; ++k) picker_files.push_back(std::string("Lay: ") + picture_uv_name(k));
    picker_files.push_back("No picture");
    for (const auto& pic : doc.pictures) picker_files.push_back("Model: " + pic.name);
    for (const auto& n : builtin_picture_names()) picker_files.push_back(kBuiltInPicture + n);
    if (!pictures_dir.empty()) {
        std::error_code ec;
        std::vector<std::string> files;
        for (const auto& e : fs::directory_iterator(u8path(pictures_dir), ec)) {
            std::string ext = u8str(e.path().extension());
            for (auto& c : ext) c = char(std::tolower(static_cast<unsigned char>(c)));
            if (e.is_regular_file(ec) && (ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp"))
                files.push_back(u8str(e.path().filename()));
        }
        std::sort(files.begin(), files.end());
        for (const auto& f : files) picker_files.push_back("File: " + f);
    }
    picker_scroll = 0;
    picker_open = true;
}

bool ModelCreator::pick_picture(int row) {
    if (row < 0 || row >= int(picker_files.size())) return false;
    const std::string it = picker_files[size_t(row)];
    auto starts = [&](const char* pre) { return it.rfind(pre, 0) == 0; };
    if (starts("Lay: ")) {
        for (int k = 0; k < kPictureUVs; ++k)
            if (it.substr(5) == picture_uv_name(k)) set_uv(k);
        return true;  // the list stays open to pick the picture too
    }
    picker_open = false;
    if (it == "No picture") set_picture("");
    else if (starts("Model: ")) set_picture(it.substr(7));
    else if (starts(kBuiltInPicture)) set_picture(it);
    else if (starts("File: ")) {
        const std::string name = add_picture_file(doc, u8str(u8path(pictures_dir) / u8path(it.substr(6))));
        if (name.empty()) status = "Can't read that picture.";
        else set_picture(name);
    }
    return true;
}

bool ModelCreator::pick_row(int row) {
    if (pick == Pick::pictures) return pick_picture(row);
    return false;
}

void ModelCreator::set_picture(const std::string& name) {
    if (selected < 0 || selected >= int(doc.pieces.size())) return;
    MPiece& p = doc.pieces[size_t(selected)];
    begin_edit();
    p.picture = name;
    if (!name.empty()) {  // shown as drawn: white, and not painted
        p.paint = false;
        p.color[0] = p.color[1] = p.color[2] = 1.0f;
    }
    sync_partner(selected);
    done();
    status = name.empty() ? "Picture taken off." : "Picture: " + name + " (" + picture_uv_name(p.uv) + ").";
}

void ModelCreator::set_uv(int uv) {
    if (selected < 0 || selected >= int(doc.pieces.size())) return;
    MPiece& p = doc.pieces[size_t(selected)];
    begin_edit();
    p.uv = std::clamp(uv, 0, kPictureUVs - 1);
    sync_partner(selected);
    done();
}

std::vector<int> ready_parts_for(const std::string& kind) {
    const KindProfile& k = kind_profile(kind);
    const bool bike = k.base == VehicleKind::bike;
    std::vector<int> out;
    for (size_t i = 0; i < ready_parts().size(); ++i)  // the type's own parts first
        if (!ready_parts()[i].kinds.empty() && std::find(ready_parts()[i].kinds.begin(), ready_parts()[i].kinds.end(), k.id) != ready_parts()[i].kinds.end())
            out.push_back(int(i));
    for (size_t i = 0; i < ready_parts().size(); ++i)
        if (ready_parts()[i].kinds.empty() && ready_parts()[i].bike == bike) out.push_back(int(i));
    return out;
}

void ModelCreator::list_ready() {
    pick = Pick::parts;
    picker_files.clear();
    ready_shown.clear();
    for (int i : ready_parts_for(doc.kind)) {
        picker_files.push_back(ready_parts()[size_t(i)].name);
        ready_shown.push_back(i);
    }
    for (const auto& own : own_parts()) picker_files.push_back("Yours: " + own);
}

void ModelCreator::add_ready(int index) {
    if (index < 0 || index >= int(ready_parts().size())) return;
    const auto& rp = ready_parts()[size_t(index)];
    if (doc.pieces.size() + rp.pieces.size() > kMaxPieces) { status = "A model can have " + std::to_string(kMaxPieces) + " pieces at most."; return; }
    begin_edit();
    std::set<std::string> taken;
    for (const auto& q : doc.pieces) taken.insert(q.name);
    // fit: shares of this model's size (the vehicle's own pieces, props and the ground left out)
    Vec3 lo{-150, kGroundY, -60}, hi{150, kGroundY + 100, 60};
    if (rp.fit) {
        // the body only: pieces of other fitted ready parts (stacks, awnings, horns) would make it look taller or wider
        static const std::set<std::string> fitted = [] {
            std::set<std::string> f;
            for (const auto& r : ready_parts())
                if (r.fit)
                    for (const auto& q : r.pieces) f.insert(q.part.empty() ? q.name : q.part);
            return f;
        }();
        Vec3 l{1e9f, 1e9f, 1e9f}, h{-1e9f, -1e9f, -1e9f};
        for (const auto& q : doc.pieces) {
            if (q.shape == Shape::mesh || fitted.count(q.part.empty() ? q.name : q.part)) continue;
            const float r = 0.5f * std::max({q.size.x, q.size.y, q.size.z}) * (std::fabs(q.rot.x) + std::fabs(q.rot.y) + std::fabs(q.rot.z) > 1 ? 1.0f : 0.0f);
            const Vec3 e = r > 0 ? Vec3{r, r, r} : Vec3{q.size.x * 0.5f, q.size.y * 0.5f, q.size.z * 0.5f};
            l = {std::min(l.x, q.pos.x - e.x), std::min(l.y, q.pos.y - e.y), std::min(l.z, q.pos.z - e.z)};
            h = {std::max(h.x, q.pos.x + e.x), std::max(h.y, q.pos.y + e.y), std::max(h.z, q.pos.z + e.z)};
        }
        if (h.x > l.x + 10 && h.y > l.y + 10) { lo = l; hi = h; lo.y = std::min(lo.y, kGroundY); }
    }
    for (MPiece p : rp.pieces) {
        if (rp.fit) {
            // ground (wheels): the hub and hand holes carry their offsets out to the face (edge) and along x (bend)
            const float out = rp.ground && p.shape != Shape::wheel ? p.edge : 0, along = rp.ground && p.shape != Shape::wheel ? p.bend : 0;
            if (rp.ground && p.shape != Shape::wheel) { p.edge = 0; p.bend = 0; }
            p.pos = {(lo.x + hi.x) * 0.5f + p.pos.x * (hi.x - lo.x) * 0.5f + along, rp.ground ? lo.y + p.pos.y : lo.y + p.pos.y * (hi.y - lo.y),
                     (lo.z + hi.z) * 0.5f + p.pos.z * (hi.z - lo.z) * 0.5f + out};
        }
        const std::string base = p.name;
        for (int n = 2; taken.count(p.name); ++n) p.name = base + " " + std::to_string(n);
        taken.insert(p.name);
        doc.pieces.push_back(p);
    }
    // a sidecar or a trike rear: the bike stands on its own wheels from now on (the switch can turn it back)
    if (kind_profile(doc.kind).base == VehicleKind::bike && (rp.name.rfind("Sidecar", 0) == 0 || rp.name.rfind("Trike Rear", 0) == 0)) doc.upright = true;
    select(int(doc.pieces.size()) - 1);
    done();
}

void ModelCreator::set_blueprint(const std::string& f) {
    std::string low = f;
    for (auto& c : low) c = char(std::tolower(static_cast<unsigned char>(c)));
    begin_edit();
    if (f.empty()) { doc.blueprint_side.clear(); doc.blueprint_top.clear(); }
    else if (low.find("top") != std::string::npos) doc.blueprint_top = f;
    else doc.blueprint_side = f;
    done();
}

void ModelCreator::set_model_name(const std::string& name) {
    if (name.empty() || name == doc.name) return;
    begin_edit();
    doc.name = name;
    done();
}

int ModelCreator::row_at(float x, float y) const {
    const float top = float(kList.y + kHeaderH + 2);
    if (x < kList.x || x >= kList.x + kList.w || y < top || y >= kList.y + kList.h) return -1;
    int r = int((y - top) / kRowH);
    if (r >= rows_shown()) return -1;
    int i = scroll + r;
    return i < int(doc.pieces.size()) ? i : -1;
}
void ModelCreator::scroll_by(int rows) {
    scroll = std::clamp(scroll + rows, 0, std::max(0, int(doc.pieces.size()) - rows_shown()));
}
void ModelCreator::select(int i) {
    if (!in_group_) also.clear();  // a plain pick starts over (Ctrl+click: toggle_also)
    const int was = selected;
    selected = (i >= 0 && i < int(doc.pieces.size())) ? i : -1;
    if (selected != was) active_handle = -1;
    if (measuring && selected >= 0) {  // Measure: the first click picks one end, the next one the other
        if (measure_from < 0 || measure_from >= int(doc.pieces.size())) { measure_from = selected; status = "Now click the other piece."; }
        else if (selected != measure_from) { status = measure(measure_from, selected); measuring = false; measure_from = -1; }
    }
    if (selected != was && !active_tool.empty()) cancel_tool();
    if (part_mode && selected >= 0 && selected != was) part_setup = false;
    auto shown_when_chosen = [&](int k) {
        return k >= 0 && k < int(doc.pieces.size()) && doc.pieces[size_t(k)].shape == Shape::mesh &&
               (doc.pieces[size_t(k)].spare || doc.pieces[size_t(k)].hidden);
    };
    if (selected != was && (shown_when_chosen(was) || shown_when_chosen(selected))) ++version_;  // drawn only while chosen
    if (selected >= 0) {
        if (selected < scroll) scroll = selected;
        if (selected >= scroll + rows_shown()) scroll = selected - rows_shown() + 1;
    }
}

std::vector<ModelCreator::Hot> ModelCreator::hots() const {
    std::vector<Hot> h;
    const int x = kInfo.x + 6, y = kInfo.y + 5;
    auto row = [&](int r) { return y + r * kRowStep; };
    h.push_back({{x + 40, row(0), 150, 16}, "model_name"});
    if (part_mode) {  // the part's name, SETUP / PIECE, bolts
        h.push_back({{x + 200, row(0), 90, 16}, "p_setup"});
        h.push_back({{x + 296, row(0), 92, 16}, "p_bolts"});
    } else {
        h.push_back({{x + 228, row(0), 82, 16}, "trim"});
        h.push_back({{x + 314, row(0), 14, 16}, "trim+"});
        h.push_back({{x + 330, row(0), 14, 16}, "trim-"});
        if (selected >= 0) h.push_back({{x + 370, row(0), 16, 16}, "intrim"});
    }
    // Shape buttons in rows of three, then the piece's own actions under a label, then the tools.
    for (const auto& b : kShapeButtons) {
        const int r = b.slot / 3;
        const int y0 = kShapes.y + shape_row_y(r);
        h.push_back({{kShapes.x + 6 + (b.slot % 3) * 67, y0, 63, 18}, b.id});
    }
    if (!active_tool.empty()) {  // a tool's settings, then APPLY / CANCEL
        const bool two = tool_opts.size() > 4;  // more than four: two columns of three (Taper and bend's curve sliders)
        for (int k = 0; k < int(tool_opts.size()) && k < (two ? 6 : 4); ++k) {
            const int r = two ? 1 + k % 3 : 1 + k, cx = two ? x + (k / 3) * 196 + 82 : x + 140, bw = two ? 60 : 90;
            h.push_back({{cx, row(r), 14, 16}, "topt-:" + std::to_string(k)});
            h.push_back({{cx + 18, row(r), bw, 16}, "toptv:" + std::to_string(k)});
            h.push_back({{cx + 22 + bw, row(r), 14, 16}, "topt+:" + std::to_string(k)});
        }
        h.push_back({{x + 140, row(6), 70, 16}, "tapply"});
        h.push_back({{x + 218, row(6), 70, 16}, "tcancel"});
        return h;
    }
    if (part_mode && part_setup) {
        h.push_back({{x + 40, row(1), 70, 16}, "p_tab"});
        h.push_back({{x + 150, row(1), 50, 16}, "p_fits"});
        h.push_back({{x + 280, row(1), 16, 16}, "p_after"});
        h.push_back({{x + 334, row(1), 56, 16}, "p_scale"});
        h.push_back({{x + 40, row(2), 44, 16}, "p_min"});
        h.push_back({{x + 104, row(2), 44, 16}, "p_max"});
        h.push_back({{x + 186, row(2), 14, 16}, "p_spot-"});
        h.push_back({{x + 202, row(2), 104, 16}, "p_spot"});
        h.push_back({{x + 308, row(2), 14, 16}, "p_spot+"});
        h.push_back({{x + 330, row(2), 58, 16}, "p_clear"});
        h.push_back({{x + 70, row(3), 318, 16}, "p_swaps"});
        h.push_back({{x + 70, row(4), 318, 16}, "p_needs"});
        h.push_back({{x + 70, row(5), 318, 16}, "p_blocked"});
        h.push_back({{x + 70, row(6), 140, 16}, "p_off"});
        h.push_back({{x + 258, row(6), 130, 16}, "p_covers"});
        return h;
    }
    if (selected < 0) {
        if (!part_mode && kind_profile(doc.kind).lean > 0) h.push_back({{x + 120, row(1), 16, 16}, "upright"});
        return h;
    }
    h.push_back({{x + 40, row(1), 120, 16}, "piece_name"});
    h.push_back({{x + 192, row(1), 100, 16}, "part_name"});
    h.push_back({{x + 316, row(1), 72, 16}, "region"});
    const char* rows[3] = {"move", "turn", "size"};
    for (int r = 0; r < 3; ++r)
        for (int a = 0; a < 3; ++a) {
            const int bx = x + 54 + a * 112;
            h.push_back({{bx + 12, row(2 + r), 14, 16}, std::string(rows[r]) + "-" + char('x' + a)});
            h.push_back({{bx + 30, row(2 + r), 44, 16}, std::string("num") + char('0' + r) + char('x' + a)});
            h.push_back({{bx + 78, row(2 + r), 14, 16}, std::string(rows[r]) + "+" + char('x' + a)});
        }
    for (int k = 0; k < int(palette().size()); ++k) h.push_back({{x + 54 + k * 18, row(5), 14, 16}, "color:" + std::to_string(k)});
    h.push_back({{x + 330, row(5), 16, 16}, "paint"});
    if (doc.pieces[size_t(selected)].shape != Shape::mesh) h.push_back({{x + 352, row(5), 36, 16}, "picture"});
    h.push_back({{x + 40, row(6), 70, 16}, "finish"});
    h.push_back({{x + 170, row(6), 100, 16}, "special"});
    const Shape sel_shape = doc.pieces[size_t(selected)].shape;
    if (sel_shape == Shape::box || sel_shape == Shape::outline || sel_shape == Shape::shell || sel_shape == Shape::mesh ||
        sel_shape == Shape::tube || sel_shape == Shape::wheel) {
        h.push_back({{x + 304, row(6), 14, 16}, "edge-"});
        h.push_back({{x + 370, row(6), 14, 16}, "edge+"});
    }
    return h;
}

bool ModelCreator::click(float px, float py) {
    for (const auto& hot : hots()) {
        const SDL_Rect& r = hot.r;
        if (px < r.x || py < r.y || px >= r.x + r.w || py >= r.y + r.h) continue;
        commit_typing();
        const std::string& id = hot.id;
        const bool fine = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
        auto join = [](const std::vector<std::string>& v) {
            std::string o;
            for (const auto& e : v) o += (o.empty() ? "" : ", ") + e;
            return o;
        };
        auto spot_step = [&](int dir) {
            const auto& names = known_spots();
            auto it = std::find(names.begin(), names.end(), part.spot);
            int i = it == names.end() ? 0 : int(it - names.begin()) + dir;
            i = (i + int(names.size())) % int(names.size());
            set_spot(names[size_t(i)]);
        };
        if (id == "model_name") { field_ = Field::model_name; buffer_ = doc.name; fresh_ = true; }
        else if (id == "p_setup") part_setup = !part_setup || selected < 0;
        else if (id == "p_bolts") bolt_mode = !bolt_mode;
        else if (id == "p_tab") { part.region = part.region % 3 + 1; dirty_ = true; }
        else if (id == "p_fits") { part.fits = part.fits == Fits::car ? Fits::bike : part.fits == Fits::bike ? Fits::both : Fits::car; dirty_ = true; }
        else if (id == "p_after") { part.aftermarket = !part.aftermarket; dirty_ = true; }
        else if (id == "p_scale") { part.uniform = !part.uniform; dirty_ = true; }
        else if (id == "p_spot-" || id == "p_spot") spot_step(-1 + 2 * (id == "p_spot"));
        else if (id == "p_spot+") spot_step(1);
        else if (id == "p_clear") { part.bolts.clear(); dirty_ = true; ++version_; }
        else if (id == "p_min") { field_ = Field::cost_min; buffer_ = std::to_string(int(std::lround(part.cost_min))); fresh_ = true; }
        else if (id == "p_max") { field_ = Field::cost_max; buffer_ = std::to_string(int(std::lround(part.cost_max))); fresh_ = true; }
        else if (id == "p_swaps") { field_ = Field::swaps; buffer_ = join(part.swaps); fresh_ = false; }
        else if (id == "p_needs") { field_ = Field::needs; buffer_ = join(part.needs); fresh_ = false; }
        else if (id == "p_blocked") { field_ = Field::blocked; buffer_ = join(part.blocked_by); fresh_ = false; }
        else if (id == "p_off") { field_ = Field::off_first; buffer_ = join(part.off_first); fresh_ = false; }
        else if (id == "p_covers") { field_ = Field::covers; buffer_ = join(part.covers); fresh_ = false; }
        else if (id == "trim" && fine && doc.trim >= 0) { field_ = Field::trim_name; buffer_ = doc.trims[size_t(doc.trim)]; fresh_ = true; }
        else if (id == "trim") next_trim();
        else if (id == "trim+") add_trim();
        else if (id == "upright") { begin_edit(); doc.upright = !doc.upright; done(); }
        else if (id == "trim-") remove_trim();
        else if (id == "intrim" && selected >= 0) set_in_trim(!in_trim(doc.pieces[size_t(selected)], doc, doc.trim));
        else if (id == "piece_name" && selected >= 0) { field_ = Field::piece_name; buffer_ = doc.pieces[size_t(selected)].name; fresh_ = true; }
        else if (id == "part_name" && selected >= 0) { field_ = Field::part_name; buffer_ = doc.pieces[size_t(selected)].part; fresh_ = true; }
        else if (id == "add:box") add(Shape::box);
        else if (id == "add:round") add(Shape::round);
        else if (id == "add:wheel") add(Shape::wheel);
        else if (id == "add:wedge") add(Shape::wedge);
        else if (id == "add:ball") add(Shape::ball);
        else if (id == "add:outline") add(Shape::outline);
        else if (id == "add:shell") add(Shape::shell);
        else if (id == "add:tube") add(Shape::tube);
        else if (id == "link") { begin_edit(); doc.link_sides = !doc.link_sides; done(); }
        else if (id == "snap") snap = !snap;
        else if (id == "savepart" && selected >= 0) save_part();
        else if (id == "smooth" && selected >= 0) set_smooth(!doc.pieces[size_t(selected)].smooth);
        else if ((id == "edge-" || id == "edge+") && selected >= 0 && doc.pieces[size_t(selected)].shape == Shape::mesh)
            set_detail(doc.pieces[size_t(selected)].detail + (id == "edge+" ? 1 : -1));
        else if (id == "finish" && selected >= 0 && doc.pieces[size_t(selected)].shape == Shape::mesh)
            set_hidden(!doc.pieces[size_t(selected)].hidden);
        else if (id == "region" && selected >= 0 && !doc.pieces[size_t(selected)].node.empty()) {}  // the car's part decides
        else if ((id == "edge-" || id == "edge+") && selected >= 0 && doc.pieces[size_t(selected)].shape == Shape::shell) {
            if (id == "edge+") add_section();
            else remove_section();
        }
        else if ((id == "edge-" || id == "edge+") && selected >= 0 && doc.pieces[size_t(selected)].shape == Shape::outline) {
            if (id == "edge+") add_cut();
            else remove_cut();
        }
        else if ((id == "edge-" || id == "edge+") && selected >= 0 && doc.pieces[size_t(selected)].shape == Shape::tube) {
            const float t = doc.pieces[size_t(selected)].thick;
            const float step = t <= 2 ? 0.25f : fine ? 0.5f : 1.0f;
            set_thick(t + (id == "edge+" ? step : -step));
        }
        else if ((id == "edge-" || id == "edge+") && selected >= 0 && doc.pieces[size_t(selected)].shape == Shape::wheel) {
            const int n = doc.pieces[size_t(selected)].spokes;  // 0, then 12, 16 ... 48 wire spokes
            set_spokes(id == "edge+" ? (n == 0 ? 12 : n + 4) : (n <= 12 ? 0 : n - 4));
        }
        else if ((id == "edge-" || id == "edge+") && selected >= 0)
            set_edge(doc.pieces[size_t(selected)].edge + (id == "edge+" ? 1.0f : -1.0f) * (fine ? 0.5f : 2.0f));
        else if (id.size() == 5 && id.rfind("num", 0) == 0 && selected >= 0) {
            num_row_ = id[3] - '0';
            num_axis_ = id[4] - 'x';
            const MPiece& p = doc.pieces[size_t(selected)];
            const Vec3 v = num_row_ == 0 ? p.pos : num_row_ == 1 ? p.rot : p.size;
            const float f = num_axis_ == 0 ? v.x : num_axis_ == 1 ? v.y : v.z;
            field_ = Field::number;
            buffer_ = std::to_string(int(std::lround(f)));
            fresh_ = true;
        }
        else if (id == "copy") duplicate();
        else if (id == "mirror") mirror();
        else if (id == "delete") remove();
        else if (id == "region" && selected >= 0) set_region(doc.pieces[size_t(selected)].region % 3 + 1);
        else if (id == "paint" && selected >= 0) set_paint(!doc.pieces[size_t(selected)].paint);
        else if (id == "finish" && selected >= 0) set_finish(doc.pieces[size_t(selected)].finish + 1);
        else if (id == "special" && selected >= 0) set_special(doc.pieces[size_t(selected)].special + 1);
        else if (id == "picture" && selected >= 0) list_pictures();
        else if (id == "tools") list_tools();
        else if (id == "tapply") apply_tool();
        else if (id == "tcancel") { cancel_tool(); status.clear(); }
        else if (id.rfind("topt", 0) == 0 && id.size() > 6) {
            const size_t k = size_t(std::atoi(id.c_str() + 6));
            if (k < tool_opts.size()) {
                ToolOpt& o = tool_opts[k];
                if (id[4] == 'v') {
                    if (!o.choices.empty()) o.value = float((int(o.value) + 1) % int(o.choices.size()));
                    else { field_ = Field::tool_opt; tool_opt_ = int(k); char b[32]; std::snprintf(b, sizeof b, o.whole ? "%.0f" : "%.1f", double(o.value)); buffer_ = b; fresh_ = true; }
                } else {
                    const float step = o.whole ? 1.0f : (fine ? 0.5f : 5.0f);
                    o.value = std::clamp(o.value + (id[4] == '+' ? step : -step), o.lo, o.hi);
                    if (!o.choices.empty()) o.value = float((int(std::lround(o.value)) % int(o.choices.size()) + int(o.choices.size())) % int(o.choices.size()));
                }
            }
        }
        else if (id == "ready") {
            list_ready();
            picker_scroll = 0;
            picker_open = true;
            picker_hover = -1;
        }
        else if (id.rfind("color:", 0) == 0) {
            size_t k = size_t(std::atoi(id.c_str() + 6));
            if (k < palette().size()) set_color(palette()[k].data());
        } else if (id.size() == 6) {  // move-x, turn+y, size-z ...
            const int axis = id[5] - 'x';
            const float sign = id[4] == '+' ? 1.0f : -1.0f;
            if (id.rfind("move", 0) == 0) move(axis, sign * (fine ? 1.0f : 5.0f), !fine);
            else if (id.rfind("turn", 0) == 0) turn(axis, sign * (fine ? 5.0f : 15.0f));
            else grow(axis, sign * (fine ? 1.0f : 5.0f), (SDL_GetModState() & SDL_KMOD_CTRL) != 0);
        }
        return true;
    }
    for (const SDL_Rect& r : {kInfo, kShapes})
        if (px >= r.x && py >= r.y && px < r.x + r.w && py < r.y + r.h) { commit_typing(); return true; }
    return false;
}

void ModelCreator::type(const char* utf8) {
    if (field_ == Field::none) return;
    if (fresh_ && *utf8) buffer_.clear();
    fresh_ = false;
    for (const char* c = utf8; *c; ++c) {
        unsigned char u = static_cast<unsigned char>(*c);
        const size_t most = field_ >= Field::swaps ? 120 : 40;  // role lists are longer
        if (u >= 32 && u < 127 && buffer_.size() < most) buffer_ += char(u);
    }
}

void ModelCreator::key(SDL_Keycode k, bool shift) {
    if (field_ != Field::none) {
        if (k == SDLK_BACKSPACE && fresh_) buffer_.clear();
        else if (k == SDLK_BACKSPACE && !buffer_.empty()) buffer_.pop_back();
        else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_TAB) commit_typing();
        else if (k == SDLK_ESCAPE) field_ = Field::none;
        fresh_ = false;
        return;
    }
    const float step = shift ? 1.0f : 5.0f;
    if (active_handle >= 0 && active_handle < int(handles().size()) && !gizmo(handles()[size_t(active_handle)].kind)) {
        switch (k) {
            case SDLK_LEFT: drag_handle(active_handle, -step, 0, true); return;
            case SDLK_RIGHT: drag_handle(active_handle, step, 0, true); return;
            case SDLK_UP: drag_handle(active_handle, 0, step, true); return;
            case SDLK_DOWN: drag_handle(active_handle, 0, -step, true); return;
            case SDLK_DELETE: remove_point(); return;
            case SDLK_INSERT: add_point(); return;
            case SDLK_ESCAPE: active_handle = -1; return;
            default: break;
        }
    }
    switch (k) {
        case SDLK_LEFT: move(0, -step, !shift); break;
        case SDLK_RIGHT: move(0, step, !shift); break;
        case SDLK_UP: move(2, -step, !shift); break;
        case SDLK_DOWN: move(2, step, !shift); break;
        case SDLK_PAGEUP: move(1, step, !shift); break;
        case SDLK_PAGEDOWN: move(1, -step, !shift); break;
        case SDLK_DELETE: remove(); break;
        default: break;
    }
}

void ModelCreator::commit_typing() {
    const Field f = field_;
    field_ = Field::none;
    if (f == Field::none) return;
    std::string text = buffer_;
    while (!text.empty() && text.back() == ' ') text.pop_back();
    while (!text.empty() && text.front() == ' ') text.erase(text.begin());
    if (f == Field::model_name) set_model_name(text);
    else if (f == Field::tool_opt) {
        char* end = nullptr;
        const float v = std::strtof(text.c_str(), &end);
        if (!text.empty() && end && *end == 0 && std::isfinite(v) && size_t(tool_opt_) < tool_opts.size()) {
            ToolOpt& o = tool_opts[size_t(tool_opt_)];
            o.value = std::clamp(o.whole ? std::round(v) : v, o.lo, o.hi);
        }
    }
    else if (f == Field::number) {
        char* end = nullptr;
        const float v = std::strtof(text.c_str(), &end);
        if (!text.empty() && end && *end == 0) set_value(num_row_, num_axis_, v);
    } else if (f == Field::cost_min || f == Field::cost_max) {
        char* end = nullptr;
        const float v = std::strtof(text.c_str(), &end);
        if (!text.empty() && end && *end == 0 && v >= 0) {
            if (f == Field::cost_min) { part.cost_min = v; part.cost_max = std::max(part.cost_max, v); }
            else { part.cost_max = v; part.cost_min = std::min(part.cost_min, v); }
            dirty_ = true;
        }
    } else if (f >= Field::swaps) {  // a list of roles: part names, comma separated ("Trunk|Flatbed" = either)
        std::vector<std::string> roles;
        std::string cur;
        auto flush = [&]() {
            while (!cur.empty() && cur.back() == ' ') cur.pop_back();
            while (!cur.empty() && cur.front() == ' ') cur.erase(cur.begin());
            if (!cur.empty()) roles.push_back(cur);
            cur.clear();
        };
        for (char c : text) { if (c == ',') flush(); else cur += c; }
        flush();
        (f == Field::swaps ? part.swaps : f == Field::needs ? part.needs : f == Field::blocked ? part.blocked_by
                           : f == Field::off_first ? part.off_first : part.covers) = roles;
        dirty_ = true;
    } else if (f == Field::part_name) set_part(text);
    else if (f == Field::trim_name) rename_trim(text);
    else set_name(text);
}

void ModelCreator::find_type(const std::string& text) {
    if (text == "\\b") { if (!picker_find.empty()) picker_find.pop_back(); }
    else if (picker_find.size() < 24) picker_find += text;
    if (picker_find.empty()) return;
    auto low = [](std::string s) { for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c))); return s; };
    const std::string want = low(picker_find);
    for (int i = 0; i < int(picker_files.size()); ++i)
        if (low(picker_files[size_t(i)]).find(want) != std::string::npos) {
            picker_scroll = std::clamp(i, 0, std::max(0, int(picker_files.size()) - picker_rows()));
            return;
        }
}

int ModelCreator::picker_at(float x, float y) const {
    const SDL_Rect p = picker_rect();
    if (x >= p.x + p.w - 80 && x < p.x + p.w - 10 && y >= p.y + p.h - 24 && y < p.y + p.h - 6) return -2;
    if (pick == Pick::vehicles && x >= p.x + p.w - 160 && x < p.x + p.w - 90 && y >= p.y + p.h - 24 && y < p.y + p.h - 6) return -3;
    const float top = float(p.y + kHeaderH + 4);
    if (x < p.x || x >= p.x + p.w || y < top) return -1;
    int row = int((y - top) / kRowH);
    if (row >= picker_rows()) return -1;
    const int i = picker_scroll + row;
    return i < int(picker_files.size()) ? i : -1;
}

void ModelCreator::picker_scroll_by(int rows) {
    picker_scroll = std::clamp(picker_scroll + rows, 0, std::max(0, int(picker_files.size()) - picker_rows()));
}

void ModelCreator::draw(Draw2D& d, const Fonts& f) const {
    const SDL_Rect v = kView;
    d.fill_rect({0, 0, 640, float(v.y)}, kPage);
    d.fill_rect({0, float(v.y), float(v.x), float(v.h)}, kPage);
    d.fill_rect({float(v.x + v.w), float(v.y), float(640 - v.x - v.w), float(v.h)}, kPage);
    d.fill_rect({0, float(v.y + v.h), 640, float(480 - v.y - v.h)}, kPage);
    // the title is the MODEL CREATOR / MAKE A PART mode tab (G7, drawn by the game)
    f.dialog.draw(d, f.dialog.fit(doc.name, 228), 406, 18);
    d.frame_rect({float(v.x - 1), float(v.y - 1), float(v.w + 2), float(v.h + 2)}, kBlue);
    const BitmapFont& lt = f.tiny_black;

    // Pieces list.
    const SDL_Rect l = kList;
    d.fill_rect(fr(l), kWhite);
    d.fill_rect({float(l.x), float(l.y), float(l.w), float(kHeaderH)}, kHeader);
    d.frame_rect(fr(l), kBlue);
    d.fill_rect({float(l.x), float(l.y + kHeaderH), float(l.w), 1}, kBlue);
    lt.draw(d, "PIECES (" + std::to_string(doc.pieces.size()) + ")", float(l.x + 6), float(l.y + (kHeaderH - lt.height()) / 2));
    if (measured_ != version_) {  // the whole model's length x width x height in feet and inches
        measured_ = version_;
        Box3 all;
        for (const auto& p : doc.pieces) {
            if (p.shape == Shape::mesh && (p.spare || p.hidden)) continue;
            const Box3 b = piece_bounds(p);
            all.lo = {std::min(all.lo.x, b.lo.x), std::min(all.lo.y, b.lo.y), std::min(all.lo.z, b.lo.z)};
            all.hi = {std::max(all.hi.x, b.hi.x), std::max(all.hi.y, b.hi.y), std::max(all.hi.z, b.hi.z)};
        }
        size_text_ = doc.pieces.empty() ? std::string() : feet_inches(all.hi.x - all.lo.x) + " x " + feet_inches(all.hi.z - all.lo.z) +
                                                            " x " + feet_inches(all.hi.y - all.lo.y);
        tris_text_.clear();
        meter_text_.clear();
        if (doc.source_car.empty() && !doc.pieces.empty()) {  // A3: the triangle meter against the type's budget
            auto thousands = [](size_t n) {
                std::string t = std::to_string(n);
                for (int i = int(t.size()) - 3; i > 0; i -= 3) t.insert(size_t(i), ",");
                return t;
            };
            const size_t n = model_triangles(doc), most = size_t(kind_profile(doc.kind).tri_budget);
            meter_text_ = thousands(n) + " / " + thousands(most) + " tris";
            meter_over_ = n > most;
        }
        if (!doc.source_car.empty()) {  // remodels: the triangle count to stay within
            const size_t n = model_triangles(doc);
            tris_text_ = std::to_string(n) + " triangles";
            if (n >= 1000) tris_text_ = std::to_string(n / 1000) + "," + std::string(3 - std::to_string(n % 1000).size(), '0') + std::to_string(n % 1000) + " triangles";
        }
    }
    const std::string& head = tris_text_.empty() ? size_text_ : tris_text_;  // remodels: the triangle count to stay within
    lt.draw(d, head, float(l.x + l.w - 6 - lt.width(head)), float(l.y + (kHeaderH - lt.height()) / 2));
    const float top = float(l.y + kHeaderH + 2);
    for (int r = 0; r < rows_shown() && scroll + r < int(doc.pieces.size()); ++r) {
        const int i = scroll + r;
        const MPiece& p = doc.pieces[size_t(i)];
        const float y = top + float(r * kRowH);
        if (i == selected) d.fill_rect({float(l.x + 1), y, float(l.w - 2), float(kRowH)}, kPick);
        else if (in_group(i)) d.fill_rect({float(l.x + 1), y, float(l.w - 2), float(kRowH)}, kPickAlso);
        lt.draw(d, std::string(1, p.region == 1 ? 'E' : p.region == 3 ? 'R' : 'B'), float(l.x + 5), y + 2);
        lt.draw(d, lt.fit(p.name, l.w - 70), float(l.x + 18), y + 2);
        lt.draw(d, shape_name(p.shape), float(l.x + l.w - 46), y + 2);
        if (!in_trim(p, doc, doc.trim))  // not in the shown trim: crossed out
            d.fill_rect({float(l.x + 16), y + float(kRowH) / 2, float(std::min(lt.width(lt.fit(p.name, l.w - 70)), l.w - 70) + 4), 1}, kInk);
    }
    if (int(doc.pieces.size()) > rows_shown()) {
        float track = float(l.h - kHeaderH - 4);
        float h = std::max(10.0f, track * float(rows_shown()) / float(doc.pieces.size()));
        float y = top + (track - h) * float(scroll) / float(std::max(1, int(doc.pieces.size()) - rows_shown()));
        d.fill_rect({float(l.x + l.w - 5), y, 3, h}, kBlue);
    }

    // Shapes and actions.
    const SDL_Rect s = kShapes;
    d.fill_rect(fr(s), kWhite);
    d.fill_rect({float(s.x), float(s.y), float(s.w), float(kHeaderH)}, kHeader);
    d.frame_rect(fr(s), kBlue);
    d.fill_rect({float(s.x), float(s.y + kHeaderH), float(s.w), 1}, kBlue);
    lt.draw(d, "ADD A SHAPE", float(s.x + 6), float(s.y + (kHeaderH - lt.height()) / 2));
    if (!meter_text_.empty()) {  // A3: triangles against the budget, red past it
        const float mx = float(s.x + s.w - 6 - lt.width(meter_text_));
        if (meter_over_) d.fill_rect({mx - 3, float(s.y + 2), float(lt.width(meter_text_) + 6), float(kHeaderH - 4)}, {236, 120, 110, 255});
        lt.draw(d, meter_text_, mx, float(s.y + (kHeaderH - lt.height()) / 2));
    }
    const std::vector<Hot> hs = hots();
    auto button = [&](const std::string& id, const std::string& label, bool on = false, bool gray = false) {
        for (const auto& hot : hs)
            if (hot.id == id) {
                SDL_FRect b = fr(hot.r);
                d.fill_rect(b, on ? kPick : kWhite);
                d.frame_rect(b, gray ? kHeader : on ? kInk : kBlue);
                lt.draw(d, label, b.x + (b.w - float(lt.width(label))) / 2, b.y + (b.h - float(lt.height())) / 2);
            }
    };
    for (const auto& b : kShapeButtons) {
        const std::string id = b.id;
        const bool piece_action = id == "copy" || id == "mirror" || id == "delete" || id == "smooth" || id == "savepart";
        const bool on = (id == "link" && doc.link_sides) || (id == "snap" && snap) ||
                        (id == "smooth" && selected >= 0 && doc.pieces[size_t(selected)].smooth);
        button(id, b.label, on, piece_action && selected < 0);
    }
    lt.draw(d, "THIS PIECE", float(s.x + 6), float(s.y + shape_row_y(3) - 11));

    // Fields.
    const SDL_Rect in = kInfo;
    d.fill_rect(fr(in), kWhite);
    d.frame_rect(fr(in), kBlue);
    const BitmapFont& t = f.dialog;
    const int x = in.x + 6, y = in.y + 5;
    auto row = [&](int r) { return float(y + r * kRowStep); };
    auto label = [&](const std::string& str, int dx, int r) { lt.draw(d, str, float(x + dx), row(r) + 5); };
    auto box = [&](const std::string& id, const std::string& value, bool active = false) {
        for (const auto& hot : hs)
            if (hot.id == id) {
                SDL_FRect b = fr(hot.r);
                d.fill_rect(b, active ? kPick : kWhite);
                d.frame_rect(b, active ? kInk : kBlue);
                std::string val = value + (active && (SDL_GetTicks() / 400) % 2 ? "_" : "");
                t.draw(d, t.fit(val, hot.r.w - 6), b.x + 3, b.y + 2);
            }
    };
    if (part_mode) {
        label("Part", 0, 0);
        box("model_name", field_ == Field::model_name ? buffer_ : doc.name, field_ == Field::model_name);
        button("p_setup", part_setup || selected < 0 ? "SETUP" : "PIECE", part_setup);
        button("p_bolts", "BOLTS " + std::to_string(part.bolts.size()), bolt_mode);
    }
    if (part_mode && part_setup) {
        auto join = [](const std::vector<std::string>& v) {
            std::string o;
            for (const auto& e : v) o += (o.empty() ? "" : ", ") + e;
            return o;
        };
        auto list_box = [&](const char* id, Field fld, const std::vector<std::string>& v) {
            box(id, field_ == fld ? buffer_ : join(v), field_ == fld);
        };
        label("Tab", 0, 1);
        box("p_tab", part.region == 1 ? "Engine" : part.region == 3 ? "Gear" : "Body");
        label("Fits", 120, 1);
        box("p_fits", part.fits == Fits::bike ? "Bike" : part.fits == Fits::both ? "Both" : "Car");
        label("Aftermarket", 212, 1);
        button("p_after", part.aftermarket ? "X" : "");
        label("Size", 300, 1);
        box("p_scale", part.uniform ? "Same" : "Stretch");
        label("Price", 0, 2);
        box("p_min", field_ == Field::cost_min ? buffer_ : std::to_string(int(std::lround(part.cost_min))), field_ == Field::cost_min);
        label("to", 88, 2);
        box("p_max", field_ == Field::cost_max ? buffer_ : std::to_string(int(std::lround(part.cost_max))), field_ == Field::cost_max);
        label("Spot", 156, 2);
        button("p_spot-", "<");
        box("p_spot", part.spot);
        button("p_spot+", ">");
        button("p_clear", "NO BOLTS", false, part.bolts.empty());
        label("Swaps with", 0, 3);
        list_box("p_swaps", Field::swaps, part.swaps);
        label("Needs", 0, 4);
        list_box("p_needs", Field::needs, part.needs);
        label("Blocked by", 0, 5);
        list_box("p_blocked", Field::blocked, part.blocked_by);
        label("Off first", 0, 6);
        list_box("p_off", Field::off_first, part.off_first);
        label("Covers", 214, 6);
        list_box("p_covers", Field::covers, part.covers);
    }
    if (!part_mode) {
    label("Model", 0, 0);
    box("model_name", field_ == Field::model_name ? buffer_ : doc.name, field_ == Field::model_name);
    label("Trim", 196, 0);
    box("trim", field_ == Field::trim_name ? buffer_ : doc.trim >= 0 ? doc.trims[size_t(doc.trim)] : std::string(doc.trims.empty() ? "One" : "All"),
        field_ == Field::trim_name);
    button("trim+", "+");
    button("trim-", "-", false, doc.trim < 0);
    if (selected >= 0) {
        label("In", 352, 0);
        button("intrim", in_trim(doc.pieces[size_t(selected)], doc, doc.trim) ? "X" : "", false, doc.trim < 0);
    }
    if (selected < 0 && kind_profile(doc.kind).lean > 0) {  // a sidecar rig or a trike stands on its own wheels: no kickstand lean
        label("Stands on its own", 0, 1);
        button("upright", doc.upright ? "X" : "");
        label("(sidecar rig, trike)", 142, 1);
    }
    }
    if (selected >= 0 && !(part_mode && part_setup)) {
        const MPiece& p = doc.pieces[size_t(selected)];
        label("Piece", 0, 1);
        box("piece_name", field_ == Field::piece_name ? buffer_ : p.name, field_ == Field::piece_name);
        label("Part", 166, 1);
        box("part_name", field_ == Field::part_name ? buffer_ : (p.part.empty() ? std::string("(own)") : p.part), field_ == Field::part_name);
        label("Tab", 296, 1);
        box("region", p.region == 1 ? "Engine" : p.region == 3 ? "Gear" : "Body");
        const char* names[3] = {"Move", "Turn", "Size"};
        const Vec3 vals[3] = {p.pos, p.rot, p.size};
        for (int r = 0; r < 3; ++r) {
            label(names[r], 0, 2 + r);
            const float vv[3] = {vals[r].x, vals[r].y, vals[r].z};
            for (int a = 0; a < 3; ++a) {
                const int bx = 54 + a * 112;
                label(std::string(1, char('X' + a)), bx, 2 + r);
                const std::string base = std::string(r == 0 ? "move" : r == 1 ? "turn" : "size");
                button(base + "-" + char('x' + a), "-");
                button(base + "+" + char('x' + a), "+");
                const bool typing_here = field_ == Field::number && num_row_ == r && num_axis_ == a;
                std::string num = typing_here ? buffer_ + ((SDL_GetTicks() / 400) % 2 ? "_" : "") : std::to_string(int(std::lround(vv[a])));
                if (typing_here) d.fill_rect({float(x + bx + 30), row(2 + r), 44, 16}, kPick);
                lt.draw(d, num, float(x + bx + 52) - float(lt.width(num)) / 2, row(2 + r) + 5);
            }
        }
        label("Color", 0, 5);
        for (int k = 0; k < int(palette().size()); ++k)
            for (const auto& hot : hs)
                if (hot.id == "color:" + std::to_string(k)) {
                    const auto& c = palette()[size_t(k)];
                    SDL_FRect b = fr(hot.r);
                    d.fill_rect(b, {Uint8(c[0] * 255), Uint8(c[1] * 255), Uint8(c[2] * 255), 255});
                    const bool on = !p.paint && std::abs(p.color[0] - c[0]) < 0.01f && std::abs(p.color[1] - c[1]) < 0.01f &&
                                    std::abs(p.color[2] - c[2]) < 0.01f;
                    d.frame_rect(b, on ? kInk : kBlue);
                    if (on) d.frame_rect({b.x - 2, b.y - 2, b.w + 4, b.h + 4}, kInk);
                }
        label("Paint", 296, 5);
        button("paint", p.paint ? "X" : "");
        button("picture", "PIC", !p.picture.empty());
        if (p.shape == Shape::mesh) {
            label("Keep", 0, 6);
            box("finish", p.hidden ? "No" : "Yes");
        } else {
            label("Finish", 0, 6);
            box("finish", finish_name(p.finish));
        }
        label("Special", 124, 6);
        static const char* specials[5] = {"Nothing", "Engine Block", "Starter", "Spins Running", "Accessory"};
        box("special", specials[std::clamp(p.special, 0, 4)]);
        if (p.shape == Shape::mesh) {  // splits each triangle in 4 per step, bent to the smooth surface
            label("Detail", 276, 6);
            button("edge-", "-");
            button("edge+", "+");
            const std::string e = std::to_string(p.detail);
            lt.draw(d, e, float(x + 344) - float(lt.width(e)) / 2, row(6) + 5);
        } else if (p.shape == Shape::shell) {  // cross-sections along the body
            label("Slices", 270, 6);
            button("edge-", "-");
            button("edge+", "+");
            const std::string e = std::to_string(p.sections.size());
            lt.draw(d, e, float(x + 344) - float(lt.width(e)) / 2, row(6) + 5);
        } else if (p.shape == Shape::outline) {  // round cut-outs (wheel arches) from the drawing's edge
            label("Cuts", 276, 6);
            button("edge-", "-");
            button("edge+", "+");
            const std::string e = std::to_string(p.cuts.size());
            lt.draw(d, e, float(x + 344) - float(lt.width(e)) / 2, row(6) + 5);
        } else if (p.shape == Shape::tube) {  // how thick the pipe is
            label("Thick", 270, 6);
            button("edge-", "-");
            button("edge+", "+");
            char e[16];
            std::snprintf(e, sizeof e, p.thick < 2 ? "%.2f" : "%.0f", double(p.thick));
            lt.draw(d, e, float(x + 344) - float(lt.width(e)) / 2, row(6) + 5);
        } else if (p.shape == Shape::wheel) {  // 0 = solid car wheel, more = wire spokes
            label("Spokes", 264, 6);
            button("edge-", "-");
            button("edge+", "+");
            const std::string e = std::to_string(p.spokes);
            lt.draw(d, e, float(x + 344) - float(lt.width(e)) / 2, row(6) + 5);
        } else if (p.shape == Shape::box) {
            label("Edge", 276, 6);
            button("edge-", "-");
            button("edge+", "+");
            const std::string e = std::to_string(int(std::lround(p.edge)));
            lt.draw(d, e, float(x + 344) - float(lt.width(e)) / 2, row(6) + 5);
        } else label(shape_name(p.shape), 320, 6);
    }
    if (!active_tool.empty()) {  // the tool's settings over the piece's fields (or the part's setup)
        d.fill_rect({float(in.x + 2), row(1) - 2, float(in.w - 4), float(in.h - (row(1) - 2 - float(in.y)) - 2)}, kWhite);
        const std::string title = active_tool == "repeat_row" ? "REPEAT IN A ROW" : active_tool == "repeat_ring" ? "REPEAT AROUND"
                                  : active_tool == "shape" ? "TAPER AND BEND" : active_tool == "tire" ? "TIRE MAKER"
                                  : active_tool == "edges" ? "CREASE AND SHOULDER" : active_tool == "corners" ? "CORNERS"
                                  : active_tool == "glass_band" ? "GLASS BAND" : active_tool == "glass_clear" ? "GLASS" : active_tool == "seam" ? "SEAM LINE" : active_tool == "rake" ? "RAKED NOSE" : active_tool;
        lt.draw(d, title, float(x), row(6) + 5);
        const bool two = tool_opts.size() > 4;
        for (int k = 0; k < int(tool_opts.size()) && k < (two ? 6 : 4); ++k) {
            const ToolOpt& o = tool_opts[size_t(k)];
            if (two) label(lt.fit(o.name, 78), (k / 3) * 196, 1 + k % 3);
            else label(o.name, 70, 1 + k);
            button("topt-:" + std::to_string(k), "-");
            button("topt+:" + std::to_string(k), "+");
            const bool typing_here = field_ == Field::tool_opt && tool_opt_ == k;
            char b[32];
            std::snprintf(b, sizeof b, o.whole ? "%.0f" : "%.1f", double(o.value));
            const std::string shown = typing_here ? buffer_ : !o.choices.empty() ? o.choices[size_t(std::clamp(int(o.value), 0, int(o.choices.size()) - 1))] : std::string(b);
            box("toptv:" + std::to_string(k), shown, typing_here);
        }
        button("tapply", "APPLY");
        button("tcancel", "CANCEL");
    }
    if (person_mode) {  // G6: the person's rows in the list, a summary where the shapes and fields were
        const SDL_Rect pl = person_panel();
        d.fill_rect(fr(pl), kWhite);
        d.fill_rect({float(pl.x), float(pl.y), float(pl.w), float(kHeaderH)}, kHeader);
        d.frame_rect(fr(pl), kBlue);
        d.fill_rect({float(pl.x), float(pl.y + kHeaderH), float(pl.w), 1}, kBlue);
        lt.draw(d, "PERSON", float(pl.x + 6), float(pl.y + (kHeaderH - lt.height()) / 2));
        const auto rows = person_rows(person);
        const float top = float(pl.y + kHeaderH + 2);
        for (size_t r = 0; r < rows.size(); ++r) {
            const float ry = top + float(r) * kPersonRowH;
            if (r % 2) d.fill_rect({float(pl.x + 1), ry, float(pl.w - 2), float(kPersonRowH)}, {244, 246, 252, 255});
            lt.draw(d, rows[r].label, float(pl.x + 6), ry + (kPersonRowH - lt.height()) / 2.0f);
            const std::string v = lt.fit(rows[r].value, pl.w - 110);
            lt.draw(d, v, float(pl.x + pl.w - 8 - lt.width(v)), ry + (kPersonRowH - lt.height()) / 2.0f);
        }
        d.fill_rect(fr(kInfo), kWhite);
        d.frame_rect(fr(kInfo), kBlue);
        const SDL_Rect pi = kInfo;
        const std::string nm = person_name(person).empty() ? std::string("Person") : person_name(person);
        f.dialog.draw(d, f.dialog.fit(nm, pi.w - 16), float(pi.x + 8), float(pi.y + 8));
        static const char* ages[] = {"young", "grown-up", "senior"};
        static const char* builds[] = {"slim", "average", "heavy"};
        const std::string who = std::string(person.teen ? "teen" : ages[std::clamp(person.age, 0, 2)]) + " " +
                                (person.woman ? "woman" : "man") + ", " + builds[std::clamp(person.build, 0, 2)] + " build";
        lt.draw(d, who, float(pi.x + 8), float(pi.y + 40));
        const std::string use = person_in_crowd(person) && person_in_crew(person) ? "In the auction crowd and the crew ads"
                                : person_in_crew(person) ? "In the crew ads" : person_in_crowd(person) ? "In the auction crowd" : "Kept, not shown in the game";
        lt.draw(d, use, float(pi.x + 8), float(pi.y + 56));
    }
    if (!status.empty()) lt.draw(d, lt.fit(status, 170), 12, 452);
}

void ModelCreator::draw_picker(Draw2D& d, const Fonts& f) const {
    if (!picker_open) return;
    const SDL_Rect p = picker_rect();
    const BitmapFont& lt = f.tiny_black;
    if (!picker_beside()) { Draw2D::RawScope raw(d); d.fill_rect({0, 0, float(d.layout.width()), 480}, {0, 0, 0, 90}); }  // the whole (wide) screen
    d.fill_rect(fr(p), kWhite);
    d.fill_rect({float(p.x), float(p.y), float(p.w), float(kHeaderH)}, kHeader);
    d.frame_rect(fr(p), kBlue);
    const char* title = pick == Pick::models ? "OPEN MODEL" : pick == Pick::parts ? "READY PARTS" : pick == Pick::library ? "PARTS LIBRARY"
                      : pick == Pick::vehicles ? "FIT TO VEHICLES" : pick == Pick::kinds ? "NEW MODEL" : pick == Pick::tools ? "TOOLS" : pick == Pick::ghosts ? "SIZE GHOST" : pick == Pick::backups ? "EARLIER SAVES" : pick == Pick::check ? "MODEL CHECK" : pick == Pick::engines ? "ENGINE SOUND"
                      : pick == Pick::pictures ? "PICTURE" : "BLUEPRINT";
    lt.draw(d, title, float(p.x + 6), float(p.y + (kHeaderH - lt.height()) / 2));
    const float top = float(p.y + kHeaderH + 4);
    if (!picker_find.empty() || int(picker_files.size()) > picker_rows()) {  // C9: type to find
        const std::string t = picker_find.empty() ? std::string("Type to find") : "Find: " + picker_find;
        lt.draw(d, t, float(p.x + p.w - 10 - lt.width(t)), float(p.y + (kHeaderH - lt.height()) / 2));
    }
    if (!picker_find.empty()) {
        std::string want = picker_find;
        for (auto& c : want) c = char(std::tolower(static_cast<unsigned char>(c)));
        for (int r = 0; r < picker_rows() && picker_scroll + r < int(picker_files.size()); ++r) {
            std::string row = picker_files[size_t(picker_scroll + r)];
            for (auto& c : row) c = char(std::tolower(static_cast<unsigned char>(c)));
            if (row.find(want) != std::string::npos) d.fill_rect({float(p.x + 1), top + float(r * kRowH), 4, float(kRowH)}, kBlue);
        }
    }
    if (pick == Pick::models && picker_files.empty()) lt.draw(d, "No saved models yet.", float(p.x + 8), top + 2);
    if (pick == Pick::blueprints && picker_files.size() <= 1)
        lt.draw(d, lt.fit("Pictures (.png, .jpg) go in " + blueprint_dir, p.w - 16), float(p.x + 8), top + 2 + 2 * kRowH);
    for (int r = 0; r < picker_rows() && picker_scroll + r < int(picker_files.size()); ++r) {
        const float y = top + float(r * kRowH);
        const std::string& it = picker_files[size_t(picker_scroll + r)];
        bool on = pick == Pick::models ? it == file
                : pick == Pick::engines ? size_t(picker_scroll + r) < engine_rows.size() && engine_rows[size_t(picker_scroll + r)] == doc.engine
                : pick == Pick::blueprints && (it == doc.blueprint_side || it == doc.blueprint_top);
        if (pick == Pick::pictures && selected >= 0 && selected < int(doc.pieces.size())) {
            const MPiece& sp = doc.pieces[size_t(selected)];
            on = it == std::string("Lay: ") + picture_uv_name(sp.uv) || (sp.picture.empty() ? it == "No picture"
                     : it == sp.picture || it == "Model: " + sp.picture);
        }
        if (pick == Pick::vehicles) {  // a tick box, the vehicle, and why it can't take the part
            const size_t i = size_t(picker_scroll + r);
            const bool ticked = i < picker_ticked.size() && picker_ticked[i];
            if (ticked) d.fill_rect({float(p.x + 1), y, float(p.w - 2), float(kRowH)}, kPick);
            d.frame_rect({float(p.x + 6), y + 2, 9, 9}, kInk);
            if (ticked) d.fill_rect({float(p.x + 8), y + 4, 5, 5}, kInk);
            lt.draw(d, lt.fit(it, 200), float(p.x + 20), y + 2);
            if (i < picker_notes.size()) lt.draw(d, lt.fit(picker_notes[i], p.w - 240), float(p.x + 228), y + 2);
            continue;
        }
        const bool pics = pick == Pick::models && !thumb_dir.empty();
        const int row_w = pics ? p.w - 186 : p.w - 2;
        if (on) d.fill_rect({float(p.x + 1), y, float(row_w), float(kRowH)}, kPick);
        else if (pics && picker_scroll + r == picker_hover) d.fill_rect({float(p.x + 1), y, float(row_w), float(kRowH)}, kPickAlso);
        lt.draw(d, lt.fit(it.empty() ? "(none)" : it, row_w - 18), float(p.x + 8), y + 2);
    }
    if (pick == Pick::models && !thumb_dir.empty() && !picker_files.empty()) {  // the model's picture
        int show = picker_hover >= 0 && picker_hover < int(picker_files.size()) ? picker_hover : -1;
        for (int i = 0; show < 0 && i < int(picker_files.size()); ++i)
            if (picker_files[size_t(i)] == file) show = i;
        if (show < 0) show = 0;
        const SDL_FRect box{float(p.x + p.w - 180), top + 2, 170, 128};
        d.fill_rect(box, {77, 74, 77, 255});
        d.frame_rect(box, kInk);
        const std::string& row = picker_files[size_t(show)];
        const std::string pic = row.rfind("Prop: ", 0) == 0 ? u8str(u8path(prop_thumb_dir) / u8path(row.substr(6) + ".png"))
                                                            : u8str(u8path(thumb_dir) / u8path(row + ".png"));
        const bool official = picker_files[size_t(show)].rfind("Official: ", 0) == 0;
        if (!d.draw_file(pic, {box.x + 1, box.y + 1, box.w - 2, box.h - 2}))
            lt.draw(d, lt.fit(official ? "Open it to see it." : "Save it to add a picture.", int(box.w) - 12), box.x + 6, box.y + box.h / 2 - 3);
        lt.draw(d, lt.fit(picker_files[size_t(show)], int(box.w)), box.x, box.y + box.h + 4);
    }
    if (int(picker_files.size()) > picker_rows()) {  // a scroll bar when the list is longer than the box
        const float track = float(picker_rows() * kRowH);
        const float h = std::max(10.0f, track * float(picker_rows()) / float(picker_files.size()));
        const float y = top + (track - h) * float(picker_scroll) / float(std::max(1, int(picker_files.size()) - picker_rows()));
        d.fill_rect({float(p.x + p.w - 6), y, 3, h}, kBlue);
    }
    if (pick == Pick::vehicles) {
        SDL_FRect fit{float(p.x + p.w - 160), float(p.y + p.h - 24), 70, 18};
        d.fill_rect(fit, kWhite);
        d.frame_rect(fit, kInk);
        const int fw = lt.width("FIT");
        lt.draw(d, "FIT", fit.x + (fit.w - float(fw)) / 2, fit.y + (fit.h - float(lt.height())) / 2);
        int n = 0;
        for (bool b : picker_ticked) n += b;
        lt.draw(d, std::to_string(n) + " checked", float(p.x + 8), float(p.y + p.h - 19));
    }
    SDL_FRect close{float(p.x + p.w - 80), float(p.y + p.h - 24), 70, 18};
    d.fill_rect(close, kWhite);
    d.frame_rect(close, kInk);
    int w = lt.width("CLOSE");
    lt.draw(d, "CLOSE", close.x + (close.w - float(w)) / 2, close.y + (close.h - float(lt.height())) / 2);
}

// ---- part mode

void ModelCreator::start_part(const LibPart& p, ModelDoc d) {
    if (d.name.empty() || d.name == "My Car") d.name = p.name;
    d.trims.clear();
    d.trim_cars.clear();
    d.trim = -1;
    d.source_car.clear();
    d.car_folder.clear();
    if (p.tire.is_object()) {  // a made tire opens as the tire maker made it (one wheel shown)
        TireSpec t;
        std::string err;
        if (tire_spec_from_json(p.tire, t, err)) {
            d.pieces.clear();
            tire_pieces(t, p.size, 1, "^tire", d);
            d.name = without_wheel_prefix(d.name);
        }
    }
    reset(std::move(d), {});
    part_mode = true;
    part_setup = true;
    bolt_mode = false;
    part = p;
    part.name = doc.name;
    if (part.spot.empty()) part.spot = "hood_top";
    selected = -1;
    ++version_;
}

void ModelCreator::new_part() {
    LibPart p;
    p.name = "My Part";
    p.spot = "hood_top";
    if (auto it = spot_sizes.find(p.spot); it != spot_sizes.end()) p.size = it->second;
    ModelDoc d;
    d.name = p.name;
    d.link_sides = false;
    MPiece b = new_piece(Shape::box, d);
    b.name = "Body";
    b.pos = {0, 0, 0};
    b.size = {std::max(p.size.x * 0.8f, 2.0f), std::max(p.size.y * 0.8f, 2.0f), std::max(p.size.z * 0.8f, 2.0f)};
    b.smooth = true;
    b.edge = std::min({b.size.x, b.size.y, b.size.z}) * 0.15f;
    d.pieces.push_back(b);
    start_part(p, std::move(d));
}

void ModelCreator::leave_part_mode() {
    part_mode = false;
    bolt_mode = false;
    reset(starter_model());
}

void ModelCreator::new_person(uint32_t seed) {
    if (part_mode) { part_mode = false; bolt_mode = false; }
    ModelDoc d;
    d.name = "Person";
    reset(std::move(d));
    person_mode = true;
    person = new_own_person(seed);
    person_file.clear();
    doc.name = person_name(person);
    status.clear();
}

void ModelCreator::open_person(const PersonLook& p, const std::string& stem) {
    new_person(1);
    person = p;
    person_file = stem;
    doc.name = person_name(person).empty() ? stem : person_name(person);
    dirty_ = false;
    ++version_;
}

SDL_Rect ModelCreator::person_panel() {  // the pieces list and the shapes box together
    return {kList.x, kList.y, kList.w, kShapes.y + kShapes.h - kList.y};
}

int ModelCreator::person_row_at(float x, float y) const {
    if (!person_mode) return -1;
    const SDL_Rect l = person_panel();
    const float top = float(l.y + kHeaderH + 2);
    if (x < float(l.x) || x >= float(l.x + l.w) || y < top) return -1;
    const int r = int((y - top) / float(kPersonRowH));
    return r < int(person_rows(person).size()) ? r : -1;
}

bool ModelCreator::person_click(float x, float y) {
    const int r = person_row_at(x, y);
    if (r < 0) return false;
    const auto rows = person_rows(person);
    person_step(person, rows[size_t(r)].id, 1, uint32_t(SDL_GetTicks()) * 2654435761u + uint32_t(version_));
    doc.name = person_name(person);
    dirty_ = true;
    ++version_;
    return true;
}

void ModelCreator::set_spot(const std::string& spot) {
    part.spot = spot;
    if (auto it = spot_sizes.find(spot); it != spot_sizes.end()) part.size = it->second;
    dirty_ = true;
    ++version_;
}

Vec3 ModelCreator::spot_size() const { return part.size; }

bool ModelCreator::add_part_bolt(Vec3 at) {
    if (part.bolts.size() >= 32) return false;
    part.bolts.push_back({at.x, at.y, at.z});
    dirty_ = true;
    ++version_;
    return true;
}

void ModelCreator::remove_part_bolt(int i) {
    if (i < 0 || i >= int(part.bolts.size())) return;
    part.bolts.erase(part.bolts.begin() + i);
    dirty_ = true;
    ++version_;
}

const char* ModelCreator::tire_rubber_name(int i) {
    static const char* n[kTireRubbers] = {"Black", "Charcoal", "Gray", "Tan"};
    return n[std::clamp(i, 0, kTireRubbers - 1)];
}

std::string ModelCreator::sidewall_name(const std::string& stripe) {
    if (stripe == "wide") return "Wide whitewall";
    if (stripe == "thin") return "Thin whitewall";
    if (stripe == "double") return "Double whitewall";
    if (stripe == "redline") return "Red-line";
    if (stripe == "goldline") return "Gold-line";
    if (stripe == "portawall") return "Port-a-wall";
    return "Plain";
}

bool ModelCreator::make_tire_part(int tread, int rubber, int sidewall) {
    if (!part_mode) return false;
    TireSpec spec;
    spec.tread = TireTread(std::clamp(tread, 0, kTireTreads - 1));
    rubber = std::clamp(rubber, 0, kTireRubbers - 1);
    for (int k = 0; k < 3; ++k) spec.rubber[k] = kTireRubber[rubber][k];
    std::string stripe;
    const auto& st = stripe_styles();
    if (sidewall > 0 && sidewall <= int(st.size())) {
        stripe = st[size_t(sidewall - 1)];
        spec = stripe_spec(stripe, spec);
    }
    begin_edit();
    if (part.spot.rfind("wheel_", 0) != 0) part.spot = "wheel_fl";
    part.size = {48, 48, 18};  // the official tires' size, scaled to each vehicle's wheels when fitted
    if (auto it = spot_sizes.find(part.spot); it != spot_sizes.end()) part.size = it->second;
    for (const auto& t : tire_templates)
        if (t.spot == part.spot) {  // set up like the official whitewall at this wheel (SAVE PART does each wheel)
            part.size = t.size;
            part.needs = t.needs;
            part.covers = t.covers;
            part.off_first = t.off_first;
            part.blocked_by = {t.name};
        }
    const bool named = !(doc.name.empty() || doc.name == "My Part" || part.tire.is_object());
    doc.pieces.clear();
    tire_pieces(spec, part.size, 1, "^tire", doc);  // its outer face toward the view (each wheel is made on SAVE PART)
    part.region = 3;
    part.uniform = false;
    part.anchor.clear();
    part.sizes = true;
    part.stripe = stripe;
    part.tire = tire_spec_to_json(spec);
    part.bolts.clear();
    part.model = nlohmann::json();
    if (!named) {
        doc.name = stripe.empty() ? std::string(tire_tread_name(spec.tread)) + " Tire"
                                  : sidewall_name(stripe) + " Tire";
        if (rubber > 0) doc.name = std::string(tire_rubber_name(rubber)) + " " + doc.name;
    }
    part.name = doc.name;
    selected = -1;
    also.clear();
    part_setup = true;
    status = "A made tire. SAVE PART keeps it for all four wheels, in every tire size.";
    done();
    return true;
}

bool ModelCreator::save_to_library(const std::string& custom_root, std::string& error) {
    commit_typing();
    if (doc.pieces.empty()) { error = "Add some shapes first."; return false; }
    bool made_tire = part.tire.is_object();
    for (const auto& p : doc.pieces) made_tire &= p.shape == Shape::mesh;  // shapes added: a part of its own now
    if (part.tire.is_object() && !made_tire) { part.tire = nlohmann::json(); part.tire_set.clear(); }
    if (made_tire) {  // one part per wheel, each set up like the official whitewall there
        TireSpec spec;
        if (!tire_spec_from_json(part.tire, spec, error)) return false;
        const std::string name = without_wheel_prefix(doc.name);
        if (part.official || part.tire_set.empty()) {
            if (part.official) part.from = "Official library: " + part.id;
            const std::string b = free_lib_id(custom_root, name);
            std::error_code ec;
            std::string id = b;
            for (int n = 2; fs::exists(u8path(custom_root) / "partlib" / u8path(id + "_fl"), ec); ++n) id = b + "_" + std::to_string(n);
            part.tire_set = id;
        }
        LibPart shown;
        for (int i = 0; i < 4; ++i) {
            LibPart q = part;
            q.official = false;
            q.id = part.tire_set + "_" + kWheelPos[i];
            q.name = kWheelPre[i] + name;
            q.spot = std::string("wheel_") + kWheelPos[i];
            q.mesh = std::string("^") + kWheelPos[i] + "tyre_" + part.tire_set;  // a tire to the game (sizes, stance)
            q.model = nlohmann::json();
            q.region = 3;
            q.uniform = false;
            q.sizes = true;
            q.id_hint = -1;
            for (const auto& t : tire_templates)
                if (t.spot == q.spot) {
                    q.size = t.size;
                    q.needs = t.needs;
                    q.covers = t.covers;
                    q.off_first = t.off_first;
                    q.blocked_by = {t.name};  // one tire at a wheel: shares the whitewall's place
                }
            ModelDoc one;
            tire_pieces(spec, q.size, wheel_side(q.spot), q.mesh, one);
            if (!save_lib_part(custom_root, q, to_imported(one), error)) return false;
            if (q.spot == part.spot || i == 0) shown = q;
        }
        part = shown;
        doc.name = name;
        part.name = name;
        dirty_ = false;
        status = "Saved " + name + " to your parts library, for all four wheels.";
        return true;
    }
    part.name = doc.name;
    if (part.official || part.id.empty()) {  // official parts stay as they are: yours is a copy
        if (part.official) part.from = "Official library: " + part.id;
        part.id = free_lib_id(custom_root, part.name);
        part.official = false;
        part.mesh.clear();
    }
    bool shapes_only = true;
    for (const auto& p : doc.pieces) shapes_only &= p.shape != Shape::mesh;
    part.model = shapes_only ? model_to_json(doc) : nlohmann::json();  // shapes can be opened again as shapes
    ModelDoc out = doc;
    for (auto& p : out.pieces) { p.only.clear(); p.hidden = false; p.spare = false; }
    if (!save_lib_part(custom_root, part, to_imported(out), error)) return false;
    dirty_ = false;
    status = "Saved " + part.name + " to your parts library.";
    return true;
}

}  // namespace gh
