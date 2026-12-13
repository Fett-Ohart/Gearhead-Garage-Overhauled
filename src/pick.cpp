#include "pick.h"

#include <cmath>

namespace gh {

namespace {
const std::map<std::string, Mat4>* g_pose = nullptr;
}

void set_pick_pose(const std::map<std::string, Mat4>* pose) { g_pose = pose; }

int pick_part(const Model& model, const Mat4& place, const Camera& cam, float aspect, float ndc_x, float ndc_y,
              const std::function<bool(const DrawPart&)>& usable, float* hit_uv, Vec3* hit_pos) {
    Vec3 eye = cam.eye();
    Vec3 f = normalize(cam.target - eye), s = normalize(cross(f, {0, 1, 0})), u = cross(s, f);
    float t = std::tan(cam.fov_y * 0.5f);
    Vec3 dir = normalize(f + s * (ndc_x * t * aspect) + u * (ndc_y * t));
    int best = -1;
    float best_t = 1e30f;
    for (size_t pi = 0; pi < model.parts.size(); ++pi) {
        const DrawPart& p = model.parts[pi];
        if (usable && !usable(p)) continue;
        Mat4 posed;
        const Mat4* pm = &place;
        if (g_pose)
            if (auto it = g_pose->find(p.node); it != g_pose->end()) { posed = place * it->second; pm = &posed; }
        for (uint32_t i = p.first; i + 2 < p.first + p.count && i + 2 < model.vertices.size(); i += 3) {
            Vec3 a = pm->point({model.vertices[i].pos[0], model.vertices[i].pos[1], model.vertices[i].pos[2]});
            Vec3 b = pm->point({model.vertices[i + 1].pos[0], model.vertices[i + 1].pos[1], model.vertices[i + 1].pos[2]});
            Vec3 c = pm->point({model.vertices[i + 2].pos[0], model.vertices[i + 2].pos[1], model.vertices[i + 2].pos[2]});
            // Möller-Trumbore, both faces (the original's meshes are drawn double-sided).
            Vec3 e1 = b - a, e2 = c - a, h = cross(dir, e2);
            float det = dot(e1, h);
            if (std::fabs(det) < 1e-9f) continue;
            float inv = 1.0f / det;
            Vec3 so = eye - a;
            float uu = dot(so, h) * inv;
            if (uu < 0 || uu > 1) continue;
            Vec3 q = cross(so, e1);
            float vv = dot(dir, q) * inv;
            if (vv < 0 || uu + vv > 1) continue;
            float tt = dot(e2, q) * inv;
            if (tt > 0 && tt < best_t) {
                best_t = tt;
                best = int(pi);
                if (hit_pos) {
                    float w = 1 - uu - vv;
                    const auto& A = model.vertices[i].pos;
                    const auto& B = model.vertices[i + 1].pos;
                    const auto& C = model.vertices[i + 2].pos;
                    *hit_pos = {w * A[0] + uu * B[0] + vv * C[0], w * A[1] + uu * B[1] + vv * C[1], w * A[2] + uu * B[2] + vv * C[2]};
                }
                if (hit_uv) {  // texture coordinates at the hit point
                    float w = 1 - uu - vv;
                    for (int k = 0; k < 2; ++k)
                        hit_uv[k] = w * model.vertices[i].uv[k] + uu * model.vertices[i + 1].uv[k] + vv * model.vertices[i + 2].uv[k];
                }
            }
        }
    }
    return best;
}

bool project_point(const Mat4& place, const Camera& cam, float aspect, Vec3 p, float& ndc_x, float& ndc_y) {
    Vec3 eye = cam.eye();
    Vec3 f = normalize(cam.target - eye), s = normalize(cross(f, {0, 1, 0})), u = cross(s, f);
    float t = std::tan(cam.fov_y * 0.5f);
    Vec3 rel = place.point(p) - eye;
    float z = dot(rel, f);
    if (z <= 1e-4f) return false;
    ndc_x = dot(rel, s) / (z * t * aspect);
    ndc_y = dot(rel, u) / (z * t);
    return true;
}

int nearest_uv(const Model& model, Vec3 p, const std::function<bool(const DrawPart&)>& usable, float* uv) {
    int best = -1;
    float best_d = 1e30f;
    for (size_t pi = 0; pi < model.parts.size(); ++pi) {
        const DrawPart& part = model.parts[pi];
        if (usable && !usable(part)) continue;
        for (uint32_t i = part.first; i + 2 < part.first + part.count && i + 2 < model.vertices.size(); i += 3) {
            const auto& A = model.vertices[i], &B = model.vertices[i + 1], &C = model.vertices[i + 2];
            const Vec3 a{A.pos[0], A.pos[1], A.pos[2]}, b{B.pos[0], B.pos[1], B.pos[2]}, c{C.pos[0], C.pos[1], C.pos[2]};
            // closest point on triangle abc to p (Ericson, Real-Time Collision Detection 5.1.5), as weights
            const Vec3 ab = b - a, ac = c - a, ap = p - a;
            float wa = 1, wb = 0, wc = 0;
            const float d1 = dot(ab, ap), d2 = dot(ac, ap);
            if (d1 > 0 || d2 > 0) {
                const Vec3 bp = p - b, cp = p - c;
                const float d3 = dot(ab, bp), d4 = dot(ac, bp), d5 = dot(ab, cp), d6 = dot(ac, cp);
                const float vc = d1 * d4 - d3 * d2, vb = d5 * d2 - d1 * d6, va = d3 * d6 - d5 * d4;
                if (d3 >= 0 && d4 <= d3) { wa = 0; wb = 1; }
                else if (d6 >= 0 && d5 <= d6) { wa = 0; wc = 1; }
                else if (vc <= 0 && d1 >= 0 && d3 <= 0) { const float v = d1 / (d1 - d3); wa = 1 - v; wb = v; }
                else if (vb <= 0 && d2 >= 0 && d6 <= 0) { const float w = d2 / (d2 - d6); wa = 1 - w; wc = w; }
                else if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) { const float w = (d4 - d3) / ((d4 - d3) + (d5 - d6)); wa = 0; wb = 1 - w; wc = w; }
                else { const float den = 1.0f / (va + vb + vc); wb = vb * den; wc = vc * den; wa = 1 - wb - wc; }
            }
            const Vec3 q = a * wa + b * wb + c * wc;
            const float d = dot(q - p, q - p);
            if (d < best_d) {
                best_d = d;
                best = int(pi);
                if (uv) {
                    uv[0] = A.uv[0] * wa + B.uv[0] * wb + C.uv[0] * wc;
                    uv[1] = A.uv[1] * wa + B.uv[1] * wb + C.uv[1] * wc;
                }
            }
        }
    }
    return best;
}

}  // namespace gh
