// Enhanced: hitching (H1). A pickup, SUV or RV can tow a camper and a semi tractor can pull a semi trailer; the pair
// parks in one lot space (and later the Truck Yard) and sells as a pair. The towed vehicle keeps its own OwnedCar,
// linked by OwnedCar::towed_by (the tow vehicle's career number).
#pragma once

#include <string>
#include <vector>

#include "cardef.h"

namespace gh {

class AssetPack;
struct OwnedCar;
struct Mechanic;

// Where a trailer couples, along the tow vehicle (models face -x): a ball hitch leaves this gap behind the bumper; a
// semi trailer's front sits over the fifth wheel, this share of the tractor's length in from its back.
constexpr float kHitchGap = 4.0f;
constexpr float kFifthWheelBack = 0.30f;

struct HitchCheck {
    bool ok = false;
    std::string why;   // the "Fits" line or why not ("Needs a pickup", "Too big for an RV")
};

// Can `tow` pull `trailer`? Rules: semi tractors pull semi trailers; pickups (Truck class) and SUVs / off-roaders
// pull travel trailers, teardrops and toy haulers; fifth wheels need a pickup; RVs pull small campers only; a truck
// camper rides in a pickup bed, never on a hitch.
HitchCheck can_tow(const CarDef& tow, const CarDef& trailer, const AssetPack* pack = nullptr);  // pack: class lists
// What a trailer fits, for its card: "Fits: any semi tractor", "Fits: pickups, SUVs and RVs" ("" = tows nothing).
std::string fits_line(const CarDef& trailer);
// True for vehicles that can pull something at all (shows the Hitch button on them).
bool can_pull(const CarDef& tow, const AssetPack* pack = nullptr);
bool is_towable(const CarDef& trailer);
// Lives in the Truck Yard, not the car lot: semi tractors and semi trailers (campers and RVs stay on the lot).
bool is_yard_vehicle(const std::string& kind_id);
inline bool is_yard_vehicle(const CarInfo& c) { return is_yard_vehicle(c.kind_id); }
inline bool is_yard_vehicle(const CarDef& d) { return is_yard_vehicle(d.kind_id); }
// The car ids of every yard vehicle, set once the car list is read (main.cpp), so code that only has an OwnedCar
// (Mechanic::lot_cars, the yard's bays) can tell them apart.
void set_yard_car_ids(const std::vector<int>& ids);
bool is_yard_car_id(int car_id);

// The car hitched behind `tow` (both in the lot), or nullptr.
OwnedCar* towed_behind(Mechanic& m, const OwnedCar& tow);
// The car pulling `trailer`, or nullptr.
OwnedCar* towing(Mechanic& m, const OwnedCar& trailer);
// Links them (unhitching anything either had). False when either is a customer's car or in the workshop.
bool hitch(Mechanic& m, OwnedCar& tow, OwnedCar& trailer);
void unhitch(Mechanic& m, OwnedCar& either);

}  // namespace gh
