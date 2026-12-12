#include "outdoor.h"

#include <algorithm>
#include <cmath>

namespace gh {

void add_car_shadow(Renderer3D::Env& env, Vec3 mn, Vec3 mx, const Mat4& place, float turn) {
    if (mx.x < mn.x || mx.z < mn.z) return;
    Vec3 c = place.point({(mn.x + mx.x) * 0.5f, mn.y, (mn.z + mx.z) * 0.5f});
    Renderer3D::Env::Shadow s;
    // nudged away from the sun (render3d's light comes from +x, +z) by a little of the car's height
    const float lift = (mx.y - mn.y) * 0.12f;
    s.x = c.x - 0.4f * lift;
    s.z = c.z - 0.5f * lift;
    s.ground = c.y;
    // a little inside the body: the shadow is darkest under the car and fades out just past its sides
    s.half_x = (mx.x - mn.x) * 0.5f * 0.92f;
    s.half_z = (mx.z - mn.z) * 0.5f * 0.9f;
    s.turn = turn;
    s.strength = 0.7f;
    s.soft = std::clamp(std::min(s.half_x, s.half_z) * 0.9f, 30.0f, 80.0f);
    env.shadows.push_back(s);
}

}  // namespace gh
