// Buyers with taste (Enhanced paint round 2, E2): a private buyer now and then loves the car's look and pays a
// little more for it: a hot-rodder for flames, scallops or pinstripes, a collector for a clean factory colour,
// a kid for a candy, colour-shift, prism or glow finish, an off-roader for camo or matte, a lowrider fan for
// chrome rims, underglow or chrome paint.
#pragma once

#include <vector>

namespace gh {

struct OwnedCar;

// Wheels and stance (G3, src/stance.h) bring three more: a truck fan for a lift or mud and Huge tires, a lowrider
// fan for a slammed or lowered stance, a classic fan for whitewalls.
enum class PaintTaste { none, hot_rodder, collector, kid, off_roader, lowrider, lift_fan, low_fan, whitewall_fan };

// The tastes this car's look would please (factory: the model's factory colours).
std::vector<PaintTaste> paint_tastes(const OwnedCar& c, const std::vector<int>& factory);
// A buyer with taste for this car, or none: roll in [0, 1); about half the time when the look pleases someone.
PaintTaste roll_paint_taste(const OwnedCar& c, const std::vector<int>& factory, float roll);
float paint_taste_factor(PaintTaste t);       // times the offer (1 for none)
const char* paint_taste_line(PaintTaste t);   // what they say about the look ("" for none)

}  // namespace gh
