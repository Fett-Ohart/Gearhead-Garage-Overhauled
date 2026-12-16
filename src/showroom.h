// Enhanced Showroom (gap check N1, a Shop Plans step): a glass room off the Car Lot where your best vehicles stand
// on slowly turning platforms, a stand with a card beside each, and now and then a visitor walking round one. A
// vehicle For Sale on show draws better offers. Built in code like the Truck Yard (outdoor_build.h); main.cpp
// draws it with the Truck Yard's draw list (ty_draws) on its own screen "showroom".
#pragma once

#include <vector>

#include "camera.h"
#include "math3d.h"
#include "model.h"

namespace gh {
struct Mechanic;
struct OwnedCar;
}  // namespace gh

namespace gh::showroom {

inline constexpr int kPlatforms = 5;
inline constexpr float kTop = 14;           // platform top above the floor (y = 0)
inline constexpr float kRadius = 250;       // platform radius
inline constexpr float kTurnSecs = 48;      // one full turn
inline constexpr float kOfferBonus = 1.15f; // buyers pay this much more for a vehicle For Sale on show

// Who can go on show: your own car, bike, ATV, kart, camper or RV in the lot (not a semi or trailer: they live in
// the Truck Yard), not hitched to anything.
bool can_show(const OwnedCar& c);
// The vehicles on show in platform order (index = platform), skipping empty platforms' gaps: a pair of
// (platform, car). Entries whose vehicle is gone, in the Workshop, parked in a bay or out hauling are dropped
// first (tidy).
void tidy(Mechanic& m);
std::vector<std::pair<int, OwnedCar*>> on_show(Mechanic& m);
bool is_on_show(const Mechanic& m, int career_num);
int free_platform(const Mechanic& m);  // -1 when all five are taken
// Puts the car on the first free platform (false when full or it can't go); take_off puts it back in the lot.
bool put_on(Mechanic& m, OwnedCar& c);
void take_off(Mechanic& m, int career_num);

Vec3 platform_at(int k);
// A vehicle on platform k turned angle radians round the platform's center (its box mn..mx, resting at y = rest).
Mat4 platform_place(int k, Vec3 mn, Vec3 mx, float rest, float angle);
// The platform's turn at time secs (each platform starts at its own angle).
float turn_at(int k, float secs);

// The room: checker floor, platforms with chrome rims, cream back wall with the SHOWROOM sign, tall windows,
// ceiling lights, rope posts, plants and a stand (with a card) beside each filled platform. filled[k] = a vehicle
// stands on platform k.
Model make_dressing(const std::vector<bool>& filled);

Camera overview();
Camera platform_view(int k, float len);

}  // namespace gh::showroom
