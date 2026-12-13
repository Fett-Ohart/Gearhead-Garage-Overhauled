// A parked 53 ft dry-van semi trailer, scenery for the Updated car lot: it stands on the neighbour's grass just
// outside the chain-link fence, rear doors towards the garage end. Built from code in the same calm, low-poly
// style as the rest of the lot dressing (src/outdoor_build.h), a little weathered so it reads as long parked.
#pragma once
#include <vector>

#include "model.h"
#include "outdoor_build.h"

namespace gh {

// Adds the trailer to a lot dressing builder: node group "lot:trailer:*", textures appended to tex.
// centre: the middle of its footprint on the ground (scene units, about 1 cm); it lies along z, rear doors at +z.
void add_lot_trailer(outdoor::Builder& b, std::vector<Image>& tex, Vec3 centre);

// Where it stands on the car lot (outside the fence at x -868, between the fence posts at z -2000 and 0).
inline constexpr Vec3 kLotTrailerCentre{-1100, -12, -1095};

}  // namespace gh
