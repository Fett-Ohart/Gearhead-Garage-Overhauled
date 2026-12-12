// Enhanced car lot and auction (the "Car Lot" and "Auction" settings rows, Updated): what the outdoor
// scenes add around the original's — soft shadows under the cars, light that follows the game clock,
// lamp light at night. Classic and Original draw the scenes exactly as before.
#pragma once
#include "math3d.h"
#include "render3d.h"

namespace gh {

// A soft shadow on the ground under a car whose model spans mn..mx (model space), placed by `place`.
// turn: the car's turn about the up axis (radians), for a car on the auction turntable.
void add_car_shadow(Renderer3D::Env& env, Vec3 mn, Vec3 mx, const Mat4& place, float turn = 0);

}  // namespace gh
