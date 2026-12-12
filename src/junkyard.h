// The junkyard (JunkYard/*.cpp in the original): used parts for the model of car in the workshop, one
// area per region. What's on its shelves is kept with the mechanic (PBANK_INYARDPART), so it stays the
// same between visits; a model's yard is stocked the first time it is empty.
#pragma once

#include <functional>
#include <vector>

#include "autocar.h"
#include "mechanic.h"

namespace gh {

// Fills an empty yard: each stock part has a 1 in 2 chance of being there, worn (grade 0..2). Enhanced parts kit: the
// kit's stock parts (radiator, brakes ...) are stock parts like any other; a yard stocked before the model had its kit
// (or while it was off) gets them put out once, the same way (PartsBank.kit). Returns how many parts were put out.
int stock_yard(const CarDef& car, PartsBank& bank, const std::function<float()>& rnd);
// Indexes into bank.yard of the parts in a region, in the car's part order.
std::vector<size_t> yard_parts(const CarDef& car, const PartsBank& bank, int region);
// A used part sells for what it is worth in its condition (never less than a dollar).
float yard_price(const PartDef& d, const OwnedPart& p);

}  // namespace gh
