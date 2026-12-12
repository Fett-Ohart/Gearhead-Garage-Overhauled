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

#include <string>
#include <vector>

#include "scene.h"

namespace gh {

// Car lot dressing (Enhanced, Updated): chain-link fence along the open side, lamp heads on the lot's poles
// and three more lamp posts by the fence, painted slot numbers, an attendant booth and the garage building
// at the end of the row (its sign painted with the mechanic's name). Built for the original's carlot scene.
// Nodes: "lot:<group>:<thing>", groups garage, fence, booth, lamps, numbers.
Model make_lot_dressing(const Scene& lot, const std::string& mechanic);
// Where the lamps' light comes from (lamp heads), for the night light.
std::vector<Renderer3D::Env::Lamp> lot_lamps(const Scene& lot);
// Groups to leave out for a camera at eye (it is inside or right behind them).
void lot_dressing_hidden(const Model& dressing, Vec3 eye, std::vector<std::string>& out);

}  // namespace gh
