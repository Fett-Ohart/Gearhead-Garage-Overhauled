#include "bay.h"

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
            // saw-cut joints on a 3 m grid, centred on the car
            float jx = std::fabs(std::remainder(x - cx, joint)), jz = std::fabs(std::remainder(z - cz, joint));
            if (jx < 0.9f || jz < 0.9f) g *= 0.82f;
            // old oil stains, mostly under the engine end
            float s = stain.at(u * 1.3f, v * 1.3f);
            if (s > 0.78f) g *= 1.0f - (s - 0.78f) * 0.5f;
            // soft shadow: distance outside the car's footprint, rounded
            float dx = std::max(std::fabs(x - cx) - hx * 0.92f, 0.0f), dz = std::max(std::fabs(z - cz) - hz * 0.85f, 0.0f);
            float d = std::sqrt(dx * dx + dz * dz);
            float shade = 0.55f + 0.45f * std::clamp(d / 55.0f, 0.0f, 1.0f);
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
    // Upright cylinder; ring = true leaves a hole of radius inner (a tyre seen from above).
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
    // centre square of the face, box-sampled down into the photo's square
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

Model make_bay(Vec3 car_min, Vec3 car_max, float floor_y, const std::vector<Image>& photos) {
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
    textures.push_back(block_image());                                  // 1
    textures.push_back(door_image());                                   // 2
    textures.push_back(peg_image());                                    // 3

    Builder b;
    const float tile = 104;  // block texture tile: 4 blocks x 8 courses
    const float band = y0 + 1.2f * M;  // darker paint below

    // Floor
    b.begin("bay:floor:slab", 0.66f, 0.65f, 0.63f, 0);
    b.quad({x0 - apron, y0, z0 - apron}, {x1 + apron, y0, z0 - apron}, {x1 + apron, y0, z1 + apron}, {x0 - apron, y0, z1 + apron}, 0, 0, 1, 1);

    // Walls: lower band darker, upper lighter. Each wall's quads face into the room.
    auto wall = [&](const std::string& id, Vec3 a, Vec3 c) {  // a = bottom-left corner, c = far end at the floor
        const float run = length(c - a);
        b.begin("bay:" + id + ":lower", 0.46f, 0.47f, 0.49f, 1);
        b.quad(a, c, c + Vec3{0, band - y0, 0}, a + Vec3{0, band - y0, 0}, 0, (band - y0) / tile, run / tile, 0);
        b.begin("bay:" + id + ":upper", 0.66f, 0.66f, 0.64f, 1);
        b.quad(a + Vec3{0, band - y0, 0}, c + Vec3{0, band - y0, 0}, c + Vec3{0, hy, 0}, a + Vec3{0, hy, 0},
               0, (hy - (band - y0)) / tile, run / tile, 0);
        // a thin trim line where the colours meet
        b.begin("bay:" + id + ":trim", 0.30f, 0.31f, 0.33f);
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
    b.begin("bay:front:lower", 0.46f, 0.47f, 0.49f, 1);
    b.quad({x0, y0, z1}, {x0, y0, dz1}, {x0, band, dz1}, {x0, band, z1}, 0, (band - y0) / tile, (z1 - dz1) / tile, 0);
    b.quad({x0, y0, dz0}, {x0, y0, z0}, {x0, band, z0}, {x0, band, dz0}, 0, (band - y0) / tile, (dz0 - z0) / tile, 0);
    b.begin("bay:front:upper", 0.66f, 0.66f, 0.64f, 1);
    b.quad({x0, band, z1}, {x0, band, dz1}, {x0, y1, dz1}, {x0, y1, z1}, 0, (y1 - band) / tile, (z1 - dz1) / tile, 0);
    b.quad({x0, band, dz0}, {x0, band, z0}, {x0, y1, z0}, {x0, y1, dz0}, 0, (y1 - band) / tile, (dz0 - z0) / tile, 0);
    b.quad({x0, y0 + dh, dz1}, {x0, y0 + dh, dz0}, {x0, y1, dz0}, {x0, y1, dz1}, 0, (y1 - y0 - dh) / tile, dw / tile, 0);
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

    // Workbench along the right wall (+z), towards the back, with a pegboard and a few tools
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
    }

    // Rolling tool chest on the left wall (-z), muted red with drawer lines and chrome handles
    {
        const float tx0 = cx + hx * 0.30f, tx1 = tx0 + 0.75f * M, tz0 = z0 + 0.5f, tz1 = z0 + 0.48f * M;
        const float th = 1.05f * M;
        b.begin("bay:left:chest", 0.50f, 0.17f, 0.15f);
        b.box({tx0, y0 + 6, tz0}, {tx1, y0 + th, tz1});
        b.begin("bay:left:chestlines", 0.22f, 0.08f, 0.07f);
        for (int d = 1; d < 7; ++d) {
            const float y = y0 + 6 + (th - 6) * d / 7.0f;
            b.box({tx0 + 2, y - 0.5f, tz1}, {tx1 - 2, y + 0.5f, tz1 + 0.4f});
        }
        b.begin("bay:left:chesthandles", 0.80f, 0.80f, 0.82f);
        for (int d = 0; d < 7; ++d) {
            const float y = y0 + 6 + (th - 6) * (d + 0.75f) / 7.0f;
            b.box({tx0 + 8, y - 0.8f, tz1 + 0.4f}, {tx1 - 8, y + 0.8f, tz1 + 1.6f});
        }
        b.begin("bay:left:casters", 0.12f, 0.12f, 0.12f);
        for (float x : {tx0 + 3, tx1 - 7})
            for (float z : {tz0 + 3, tz1 - 7}) b.box({x, y0, z}, {x + 4, y0 + 6, z + 4});
    }

    // Stack of old tyres in the back left corner, an oil drum in the back right
    {
        b.begin("bay:back:tyres", 0.11f, 0.11f, 0.11f);
        const Vec3 base{x1 - 0.55f * M, y0, z0 + 0.55f * M};
        for (int t = 0; t < 4; ++t) b.cylinder(base + Vec3{float(t % 2) * 1.5f, t * 0.21f * M, 0}, 0.34f * M, 0.2f * M, 20, 0.2f * M);
        b.begin("bay:back:drum", 0.24f, 0.33f, 0.42f);
        b.cylinder({x1 - 0.5f * M, y0, z1 - 0.5f * M}, 0.29f * M, 0.88f * M, 20);
        b.begin("bay:back:drumrings", 0.17f, 0.24f, 0.31f);
        for (float h : {0.29f, 0.58f}) b.cylinder({x1 - 0.5f * M, y0 + h * M, z1 - 0.5f * M}, 0.295f * M, 2.5f, 20);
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
        if (p.node.rfind("bay:floor:", 0) == 0) continue;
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
