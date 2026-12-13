// Finding which part of a car is under the mouse in the 3D view.
#pragma once

#include <functional>
#include <map>
#include <string>

#include "camera.h"
#include "model.h"

namespace gh {

// ndc_x, ndc_y: the mouse in the 3D view, -1..1 (left to right, bottom to top). aspect: view width / height.
// usable(part): parts to consider (fitted, in the current workshop tab...). Returns an index into
// model.parts of the nearest part hit, or -1. hit_uv (2 floats), when given: the texture coordinates there.
int pick_part(const Model& model, const Mat4& place, const Camera& cam, float aspect, float ndc_x, float ndc_y,
              const std::function<bool(const DrawPart&)>& usable, float* hit_uv = nullptr, Vec3* hit_pos = nullptr);
// hit_pos, when given: the point hit, in the model's own coordinates (where PD_BOLT positions live).

// Enhanced stance (src/stance.h): nodes drawn moved (a lifted body, bigger wheels). While set, pick_part tests each
// part where it is drawn (place * pose[node]); hit_pos stays in the model's own coordinates. nullptr = none.
void set_pick_pose(const std::map<std::string, Mat4>* pose);

// The painted spot nearest to point p (model space) among usable parts: its part index (or -1) and texture
// coordinates. For the mirror brush: the same spot on the car's other side.
int nearest_uv(const Model& model, Vec3 p, const std::function<bool(const DrawPart&)>& usable, float* uv);

// Where a point (car space) shows in the 3D view: ndc -1..1 like pick_part. False when behind the camera.
bool project_point(const Mat4& place, const Camera& cam, float aspect, Vec3 p, float& ndc_x, float& ndc_y);

}  // namespace gh
