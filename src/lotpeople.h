// People on the Updated car lot (Enhanced), made with the crowd kit (people.h): the buyer of a waiting deal stands by
// their car (L4), dressed like their picture in the offer box (the customer recipes in people/customers.json), and
// now and then someone with no offer wanders round one of the cars, stopping at the corners to look it over.
#pragma once
#include <string>
#include <vector>

#include "math3d.h"
#include "people.h"

namespace gh {

// A car's ground footprint on the lot (world, axis lined: lot cars stand straight in their spaces).
struct LotFootprint { Vec3 centre; float half_x = 0, half_z = 0; };
LotFootprint lot_footprint(Vec3 mn, Vec3 mx, const Mat4& place);
// Where the waiting buyer stands: beside the car, on the long side nearer the eye, facing it. yaw: person_place's.
Vec3 lot_buyer_spot(const LotFootprint& car, Vec3 eye, float& yaw);
// The customer recipe for an offer box picture ("jobs/random/biker-h.jpg" -> customer_biker, or a painted
// person "faces/people/<id>/<mood>.jpg" -> people.json id); nullptr if none.
const PersonLook* customer_for_face(const std::vector<PersonLook>& people, const std::string& face);
// Does a browser come by on this visit to the lot (about one visit in four)?
inline bool lot_browser_comes(float roll) { return roll < 0.25f; }
// A browser walking slowly round a car, stopping at each corner to look at it: where, which way, and the pose at
// t seconds into the visit.
struct LotWalk { Vec3 at; float yaw = 0; PersonPose pose; bool walking = false; };
LotWalk lot_browser_walk(const LotFootprint& car, const PersonLook& look, float t, uint32_t seed);
constexpr float kLotWalkMargin = 55;  // how far from the car's sides the browser walks (lot units)

}  // namespace gh
