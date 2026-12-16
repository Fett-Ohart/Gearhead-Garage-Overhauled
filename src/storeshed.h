// The StoreRoom's lean-to shed on the Car Lot (StoreRoom round 2 L2/L4): a corrugated metal lean-to against the
// garage's fence-side wall, at the back. It grows with each shelving step (1..5: longer, a second window), gets a
// roll-up door at the last step, and its window lights up at night. Enhanced only; nothing when the StoreRoom is
// not bought (level 0).
#pragma once

#include "model.h"

namespace gh {

// Nodes "shed:<thing>". level = storeroom::level (0 = no shed, empty model); lit = the lot's lamps are on.
Model make_storeroom_shed(int level, bool lit);
// The shed's ground box on the lot (x0, z0, x1, z1) for a level, for tests and camera checks.
void storeroom_shed_box(int level, float& x0, float& z0, float& x1, float& z1);

}  // namespace gh
