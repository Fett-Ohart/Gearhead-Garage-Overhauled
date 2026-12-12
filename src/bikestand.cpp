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
    if (paddock) {  // a wheel chock in front of the front tyre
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

}  // namespace gh
