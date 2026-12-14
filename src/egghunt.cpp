#include "egghunt.h"

#include <algorithm>
#include <cmath>
#include <random>

#include "autocar.h"
#include "cardef.h"
#include "mechanic.h"

namespace gh::egghunt {

namespace {
const float kShell[kColors][3] = {{0.98f, 0.70f, 0.78f}, {0.62f, 0.84f, 0.95f}, {0.99f, 0.90f, 0.45f}, {0.74f, 0.62f, 0.90f}, {0.62f, 0.90f, 0.70f}};
std::string key(int job) { return "eggs:" + std::to_string(job); }

void ellipsoid(Model& m, float rx, float ry, float y0, float y1, int segs, int rings) {
    // the band of an egg between heights y0..y1 (of -ry..ry), a little fuller at the bottom
    auto at = [&](float t, float a, float grow) {
        const float y = -ry + t * 2 * ry;
        const float k = std::sqrt(std::max(0.0f, 1 - (y / ry) * (y / ry))) * (1 + (y < 0 ? 0.08f : -0.04f)) * grow;
        return Vec3{rx * k * std::cos(a), y + ry, rx * k * std::sin(a)};
    };
    const float t0 = (y0 + ry) / (2 * ry), t1 = (y1 + ry) / (2 * ry);
    const float grow = (t0 > 0.01f || t1 < 0.99f) ? 1.04f : 1.0f;
    for (int r = 0; r < rings; ++r)
        for (int s = 0; s < segs; ++s) {
            const float ta = t0 + (t1 - t0) * float(r) / float(rings), tb = t0 + (t1 - t0) * float(r + 1) / float(rings);
            const float a0 = 6.2831853f * float(s) / float(segs), a1 = 6.2831853f * float(s + 1) / float(segs);
            const Vec3 q[4] = {at(ta, a0, grow), at(ta, a1, grow), at(tb, a1, grow), at(tb, a0, grow)};
            const int tri[6] = {0, 2, 1, 0, 3, 2};
            for (int i : tri) {
                Vertex v{};
                v.pos[0] = q[i].x; v.pos[1] = q[i].y; v.pos[2] = q[i].z;
                Vec3 n = normalize(Vec3{q[i].x / (rx * rx), (q[i].y - ry) / (ry * ry), q[i].z / (rx * rx)});
                v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
                m.vertices.push_back(v);
            }
        }
}
}  // namespace

Model egg_model(int color) {
    color = ((color % kColors) + kColors) % kColors;
    const int band = (color + 2) % kColors;
    Model m;
    m.name = "easter_egg";
    const float rx = 2.4f, ry = kHalfHeight;
    DrawPart shell;
    shell.node = "egg";
    shell.first = 0;
    ellipsoid(m, rx, ry, -ry, ry, 14, 10);
    shell.count = uint32_t(m.vertices.size());
    for (int i = 0; i < 3; ++i) shell.color[i] = kShell[color][i];
    shell.material = "Plastic";
    m.parts.push_back(shell);
    DrawPart stripe;
    stripe.node = "egg band";
    stripe.first = uint32_t(m.vertices.size());
    ellipsoid(m, rx, ry, -0.5f, 0.6f, 14, 1);
    stripe.count = uint32_t(m.vertices.size()) - stripe.first;
    for (int i = 0; i < 3; ++i) stripe.color[i] = kShell[band][i];
    stripe.material = "Plastic";
    m.parts.push_back(stripe);
    m.min = {-rx * 1.1f, 0, -rx * 1.1f};
    m.max = {rx * 1.1f, 2 * ry, rx * 1.1f};
    return m;
}

std::vector<Egg> spots(const Model& car, const CarDef& def, const Auto& state, int n, int seed) {
    struct Spot { Vec3 top; std::string node; int region; };
    std::vector<Spot> cand;
    for (const auto& dp : car.parts) {
        if (dp.count < 12 || dp.open_state || dp.photo_model) continue;
        const PartDef* pd = nullptr;
        for (const auto& p : def.parts)
            if (p.mesh == dp.node && !p.custom && state.is_fitted(p.id)) { pd = &p; break; }
        if (!pd) continue;
        Vec3 top{0, -1e30f, 0}, mn{1e30f, 1e30f, 1e30f}, mx{-1e30f, -1e30f, -1e30f};
        for (uint32_t i = dp.first; i < dp.first + dp.count && i < car.vertices.size(); ++i) {
            const float* p = car.vertices[i].pos;
            if (p[1] > top.y) top = {p[0], p[1], p[2]};
            mn = {std::min(mn.x, p[0]), std::min(mn.y, p[1]), std::min(mn.z, p[2])};
            mx = {std::max(mx.x, p[0]), std::max(mx.y, p[1]), std::max(mx.z, p[2])};
        }
        if (top.y < -1e29f || (mx.x - mn.x) < 4 || (mx.z - mn.z) < 4) continue;  // too small to sit an egg on
        cand.push_back({top, dp.node, int(pd->region)});
    }
    std::mt19937 rng(uint32_t(seed) * 2654435761u + 7u);
    std::shuffle(cand.begin(), cand.end(), rng);
    std::stable_sort(cand.begin(), cand.end(), [](const Spot& a, const Spot& b) { return a.region < b.region; });
    // round robin over the tabs (engine, body, running gear), so every tab hides some
    std::vector<std::vector<Spot>> by(4);
    for (const auto& c : cand) by[size_t(std::clamp(c.region, 0, 3))].push_back(c);
    std::vector<Egg> out;
    for (float gap : {28.0f, 16.0f, 0.0f}) {
        bool any = true;
        for (size_t k = 0; any && int(out.size()) < n; ++k) {
            any = false;
            for (auto& list : by) {
                if (k >= list.size() || int(out.size()) >= n) continue;
                any = true;
                const Spot& s = list[k];
                bool near = false;
                for (const auto& e : out) near = near || e.node == s.node || length(e.pos - s.top) < gap;
                if (near) continue;
                out.push_back({s.top + Vec3{0, kHalfHeight - 0.4f, 0}, s.node, int(out.size()) % kColors});
            }
        }
        if (int(out.size()) >= n) break;
    }
    return out;
}

unsigned found(const Mechanic& m, int job) {
    auto it = m.stats.find(key(job));
    return it == m.stats.end() ? 0u : unsigned(std::lround(it->second));
}

void set_found(Mechanic& m, int job, int egg) {
    if (egg < 0 || egg > 30) return;
    m.stats[key(job)] = double(found(m, job) | (1u << egg));
}

int count(unsigned mask) {
    int c = 0;
    for (; mask; mask &= mask - 1) ++c;
    return c;
}

}  // namespace gh::egghunt
