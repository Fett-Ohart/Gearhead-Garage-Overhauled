#include "bikestand.h"

#include <algorithm>
#include <cmath>

namespace gh {
namespace {

struct Parts {
    Model m;
    void begin(const std::string& node, float r, float g, float b) {
        DrawPart p;
        p.node = node;
        p.color[0] = r; p.color[1] = g; p.color[2] = b; p.color[3] = 1;
        p.texture = -1;
        p.rubber = true;  // flat, no shiny highlight
        p.first = uint32_t(m.vertices.size());
        m.parts.push_back(p);
    }
    void quad(Vec3 a, Vec3 b, Vec3 c, Vec3 d) {
        Vec3 n = normalize(cross(b - a, d - a));
        for (Vec3 q : {a, b, c, a, c, d}) {
            Vertex v{};
            v.pos[0] = q.x; v.pos[1] = q.y; v.pos[2] = q.z;
            v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
            m.vertices.push_back(v);
        }
        m.parts.back().count = uint32_t(m.vertices.size()) - m.parts.back().first;
    }
    void box(Vec3 lo, Vec3 hi) {
        Vec3 p[8] = {{lo.x, lo.y, lo.z}, {hi.x, lo.y, lo.z}, {hi.x, hi.y, lo.z}, {lo.x, hi.y, lo.z},
                     {lo.x, lo.y, hi.z}, {hi.x, lo.y, hi.z}, {hi.x, hi.y, hi.z}, {lo.x, hi.y, hi.z}};
        quad(p[0], p[1], p[2], p[3]); quad(p[5], p[4], p[7], p[6]);
        quad(p[4], p[0], p[3], p[7]); quad(p[1], p[5], p[6], p[2]);
        quad(p[3], p[2], p[6], p[7]); quad(p[4], p[5], p[1], p[0]);
    }
    // A flat beam in the floor plane from a to b (y is a.y, from y0 to y1), w wide.
    void beam(Vec3 a, Vec3 b, float w, float y0, float y1) {
        Vec3 d = b - a;
        d.y = 0;
        const float len = length(d);
        if (len < 0.01f) return;
        d = d * (1 / len);
        const Vec3 pv{-d.z * w * 0.5f, 0, d.x * w * 0.5f};
        auto at = [&](float u, int v, float y) { return Vec3{a.x + d.x * u + pv.x * float(v), y, a.z + d.z * u + pv.z * float(v)}; };
        Vec3 p[8] = {at(0, -1, y0), at(len, -1, y0), at(len, -1, y1), at(0, -1, y1),
                     at(0, 1, y0),  at(len, 1, y0),  at(len, 1, y1),  at(0, 1, y1)};
        quad(p[0], p[1], p[2], p[3]); quad(p[5], p[4], p[7], p[6]);
        quad(p[4], p[0], p[3], p[7]); quad(p[1], p[5], p[6], p[2]);
        quad(p[3], p[2], p[6], p[7]); quad(p[4], p[5], p[1], p[0]);
    }
};

}  // namespace

Model make_bike_stand(Vec3 lo, Vec3 hi, float floor_y, bool paddock) {
    Parts s;
    const float cx = (lo.x + hi.x) * 0.5f, cz = (lo.z + hi.z) * 0.5f, len = hi.x - lo.x;
    const float top = floor_y + 6.5f;  // just under a bike's crankcase (about 10 cm off the ground)
    const float r = paddock ? 0.72f : 0.30f, g = paddock ? 0.09f : 0.31f, b = paddock ? 0.07f : 0.33f;
    s.begin("stand:base", r * 0.8f, g * 0.8f, b * 0.8f);
    s.box({cx - 16, floor_y, cz - 11}, {cx + 16, floor_y + 1.2f, cz + 11});
    s.begin("stand:posts", r, g, b);
    for (float x : {cx - 9.0f, cx + 9.0f}) s.box({x - 1.5f, floor_y + 1.2f, cz - 1.5f}, {x + 1.5f, top - 1.0f, cz + 1.5f});
    s.begin("stand:cradle", 0.12f, 0.12f, 0.13f);  // rubber pad on top
    s.box({cx - 13, top - 1.0f, cz - 5}, {cx + 13, top, cz + 5});
    if (paddock) {  // a wheel chock in front of the front tire
        const float fx = hi.x - len * 0.08f;
        s.begin("stand:chock", r, g, b);
        s.box({fx - 2, floor_y, cz - 9}, {fx + 12, floor_y + 1.2f, cz + 9});
        s.box({fx + 6, floor_y + 1.2f, cz - 7}, {fx + 8, floor_y + 16, cz - 5});
        s.box({fx + 6, floor_y + 1.2f, cz + 5}, {fx + 8, floor_y + 16, cz + 7});
    }
    for (const auto& v : s.m.vertices) {
        s.m.min.x = std::min(s.m.min.x, v.pos[0]); s.m.min.y = std::min(s.m.min.y, v.pos[1]); s.m.min.z = std::min(s.m.min.z, v.pos[2]);
        s.m.max.x = std::max(s.m.max.x, v.pos[0]); s.m.max.y = std::max(s.m.max.y, v.pos[1]); s.m.max.z = std::max(s.m.max.z, v.pos[2]);
    }
    s.m.name = "bike stand";
    return s.m;
}

Model make_kart_stand(Vec3 lo, Vec3 hi, float floor_y) {
    Parts s;
    const float cx = (lo.x + hi.x) * 0.5f, cz = (lo.z + hi.z) * 0.5f;
    const float hl = std::max(18.0f, (hi.x - lo.x) * 0.30f);  // half length of the stand top
    const float hw = std::max(8.0f, (hi.z - lo.z) * 0.18f);   // half width (under the kart's frame rails)
    const float top = floor_y + kKartStandLift;
    const float r = 0.72f, g = 0.09f, b = 0.07f;
    s.begin("stand:wheels", 0.12f, 0.12f, 0.13f);  // four casters
    for (float x : {cx - hl, cx + hl})
        for (float z : {cz - hw - 3, cz + hw + 3}) s.box({x - 2.2f, floor_y, z - 1.2f}, {x + 2.2f, floor_y + 4.4f, z + 1.2f});
    s.begin("stand:base", r * 0.8f, g * 0.8f, b * 0.8f);  // base frame
    for (float z : {cz - hw - 3, cz + hw + 3}) s.box({cx - hl - 2, floor_y + 4.4f, z - 1.4f}, {cx + hl + 2, floor_y + 7.0f, z + 1.4f});
    for (float x : {cx - hl, cx + hl}) s.box({x - 1.4f, floor_y + 4.4f, cz - hw - 3}, {x + 1.4f, floor_y + 7.0f, cz + hw + 3});
    s.begin("stand:posts", r, g, b);  // scissor-style legs up to the top
    for (float x : {cx - hl * 0.55f, cx + hl * 0.55f})
        for (float z : {cz - hw, cz + hw}) s.box({x - 1.3f, floor_y + 7.0f, z - 1.3f}, {x + 1.3f, top - 2.2f, z + 1.3f});
    s.box({cx - hl * 0.55f, floor_y + 18.0f, cz - hw - 1.0f}, {cx + hl * 0.55f, floor_y + 20.0f, cz - hw + 1.0f});
    s.box({cx - hl * 0.55f, floor_y + 18.0f, cz + hw - 1.0f}, {cx + hl * 0.55f, floor_y + 20.0f, cz + hw + 1.0f});
    s.begin("stand:top", r, g, b);  // top rails
    for (float z : {cz - hw, cz + hw}) s.box({cx - hl, top - 2.2f, z - 1.6f}, {cx + hl, top - 0.6f, z + 1.6f});
    for (float x : {cx - hl, cx + hl}) s.box({x - 1.6f, top - 2.2f, cz - hw}, {x + 1.6f, top - 0.6f, cz + hw});
    s.begin("stand:pads", 0.12f, 0.12f, 0.13f);  // rubber pads the frame sits on
    for (float x : {cx - hl * 0.8f, cx + hl * 0.8f})
        for (float z : {cz - hw, cz + hw}) s.box({x - 3, top - 0.6f, z - 2}, {x + 3, top, z + 2});
    for (const auto& v : s.m.vertices) {
        s.m.min.x = std::min(s.m.min.x, v.pos[0]); s.m.min.y = std::min(s.m.min.y, v.pos[1]); s.m.min.z = std::min(s.m.min.z, v.pos[2]);
        s.m.max.x = std::max(s.m.max.x, v.pos[0]); s.m.max.y = std::max(s.m.max.y, v.pos[1]); s.m.max.z = std::max(s.m.max.z, v.pos[2]);
    }
    s.m.name = "kart stand";
    return s.m;
}

Model make_car_lift(Vec3 lo, Vec3 hi, float floor_y, bool racing) {
    Parts s;
    const float cx = (lo.x + hi.x) * 0.5f, cz = (lo.z + hi.z) * 0.5f;
    const float len = hi.x - lo.x, wid = hi.z - lo.z, tall = std::max(40.0f, hi.y - floor_y);
    const float post = 9.0f, gap = 10.0f;                         // posts about 14 cm square, a hand's width off the car
    const float pz[2] = {lo.z - gap - post * 0.5f, hi.z + gap + post * 0.5f};
    const float top = floor_y + tall + kLiftRaise + 18;          // tall enough to clear the roof with the car up
    const float sill = floor_y + std::clamp(tall * 0.14f, 7.0f, 30.0f);  // the pads meet the body just over the floor line
    const float r = racing ? 0.86f : 0.16f, g = racing ? 0.36f : 0.30f, b = racing ? 0.08f : 0.56f;  // shop-lift blue, or the race team's orange
    s.begin("lift:base", 0.22f, 0.22f, 0.24f);                    // steel base plates bolted to the floor
    for (float z : pz) s.box({cx - post * 1.4f, floor_y, z - post * 1.1f}, {cx + post * 1.4f, floor_y + 1.0f, z + post * 1.1f});
    s.begin("lift:posts", r, g, b);
    for (float z : pz) s.box({cx - post * 0.5f, floor_y + 1.0f, z - post * 0.5f}, {cx + post * 0.5f, top, z + post * 0.5f});
    s.begin("lift:beam", r * 0.85f, g * 0.85f, b * 0.85f);         // the overhead bar between the posts
    s.box({cx - post * 0.4f, top - 6, pz[0]}, {cx + post * 0.4f, top, pz[1]});
    s.begin("lift:arms", 0.78f, 0.62f, 0.12f);                     // carriages and arms in safety yellow
    for (float z : pz) {
        const float in = z < cz ? z + post * 0.5f : z - post * 0.5f;  // the post's face toward the car
        const float dir = z < cz ? 1.0f : -1.0f;
        s.box({cx - post * 0.6f, sill - 14, std::min(in, in + dir * 4)}, {cx + post * 0.6f, sill + 2, std::max(in, in + dir * 4)});
        for (float sx : {-1.0f, 1.0f}) {  // two arms swing in from each carriage to the jacking points
            const Vec3 from{cx, sill - 4, in + dir * 3};
            const Vec3 to{cx + sx * len * 0.27f, sill - 4, cz - dir * wid * 0.30f};
            s.beam(from, to, 4.0f, sill - 5, sill - 2);
        }
    }
    s.begin("lift:pads", 0.12f, 0.12f, 0.13f);                     // rubber pads under the body
    for (float sx : {-1.0f, 1.0f})
        for (float sz : {-1.0f, 1.0f}) {
            const float x = cx + sx * len * 0.27f, z = cz + sz * wid * 0.30f;
            s.box({x - 3, sill - 2, z - 3}, {x + 3, sill, z + 3});
        }
    for (const auto& v : s.m.vertices) {
        s.m.min.x = std::min(s.m.min.x, v.pos[0]); s.m.min.y = std::min(s.m.min.y, v.pos[1]); s.m.min.z = std::min(s.m.min.z, v.pos[2]);
        s.m.max.x = std::max(s.m.max.x, v.pos[0]); s.m.max.y = std::max(s.m.max.y, v.pos[1]); s.m.max.z = std::max(s.m.max.z, v.pos[2]);
    }
    s.m.name = "car lift";
    return s.m;
}

}  // namespace gh
