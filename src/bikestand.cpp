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

}  // namespace gh
