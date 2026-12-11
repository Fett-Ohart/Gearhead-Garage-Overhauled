#include "pick.h"

#include <cmath>

namespace gh {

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
        for (uint32_t i = p.first; i + 2 < p.first + p.count && i + 2 < model.vertices.size(); i += 3) {
            Vec3 a = place.point({model.vertices[i].pos[0], model.vertices[i].pos[1], model.vertices[i].pos[2]});
            Vec3 b = place.point({model.vertices[i + 1].pos[0], model.vertices[i + 1].pos[1], model.vertices[i + 1].pos[2]});
            Vec3 c = place.point({model.vertices[i + 2].pos[0], model.vertices[i + 2].pos[1], model.vertices[i + 2].pos[2]});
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

}  // namespace gh
