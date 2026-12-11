// Finding which part of a car is under the mouse in the 3D view.
#pragma once

#include <functional>
#include <string>

#include "camera.h"
#include "model.h"

namespace gh {

// ndc_x, ndc_y: the mouse in the 3D view, -1..1 (left to right, bottom to top). aspect: view width / height.
// usable(part): parts to consider (fitted, in the current workshop tab...). Returns an index into
// model.parts of the nearest part hit, or -1. hit_uv (2 floats), when given: the texture coordinates there.
int pick_part(const Model& model, const Mat4& place, const Camera& cam, float aspect, float ndc_x, float ndc_y,
              const std::function<bool(const DrawPart&)>& usable, float* hit_uv = nullptr);

// Where a point (car space) shows in the 3D view: ndc -1..1 like pick_part. False when behind the camera.
bool project_point(const Mat4& place, const Camera& cam, float aspect, Vec3 p, float& ndc_x, float& ndc_y);

}  // namespace gh
