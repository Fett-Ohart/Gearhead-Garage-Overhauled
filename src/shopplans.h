// Enhanced shop growth: the Shop Plans list (G3). Every step the shop can take, in one list: its price, the rank it
// needs and what it opens. Bays come from shopbays.h; the rest are kept as unlock keys "equip:<id>" (the paint
// booth's key is shared with paintunlock.h). Other threads add their steps here (StoreRoom racks, the office PC).
#pragma once

#include <string>
#include <vector>

#include "mechanic.h"

namespace gh::plans {

struct Step {
    std::string id;     // "bay", "heavy_bay", "air_tools" ...
    std::string name;   // "Heavy Bay"
    std::string what;   // one line: what it does
    int cost = 0;       // dollars (the next bay's price for "bay")
    int rank = 0;       // Mechanic::skill needed
    std::string group = "shop";  // "shop" (bays and equipment) or "looks" (the bay's looks, E7/W4)
};

// Every step, in the order the board shows them. "bay" is the next bay while the shop can grow.
std::vector<Step> steps(const Mechanic& m);
const Step* find(const std::vector<Step>& all, const std::string& id);
// Already built or bought ("bay": false while another bay can be built).
bool has(const Mechanic& m, const std::string& id);
enum class Can { yes, owned, rank, cash, none, wait };  // wait: held back by something else (the step's text says what)
Can can_buy(const Mechanic& m, const std::string& id);
// Pays and builds it; false when it can't be bought now.
bool buy(Mechanic& m, const std::string& id);

// What the steps do, for the rest of the game.
bool heavy_bay(const Mechanic& m);   // semis, campers and RVs come in (G4; Chapter 5 waits for it)
int heavy_bays(const Mechanic& m);   // 0-3 heavy bays built
// Semis out hauling at once (hauling F1 + H2): one per heavy bay plus one per store yard (gh::haul::max_out keeps 1+).
int haul_slots(const Mechanic& m);
bool air_tools(const Mechanic& m);   // each bolt click turns two bolts (E2)
// The Workshop car lift (E1): LIFT over the view raises the car; the camera can go under it.
bool lift(const Mechanic& m);
// The Showroom (gap check N1): a glass room off the Car Lot with turntables for your best vehicles.
bool showroom(const Mechanic& m);
// The bay's looks bought (make_bay's BayLooks fields by id: radio, coffee, fridge, posters, floor_paint, lights, trophies).
bool look(const Mechanic& m, const std::string& id);

}  // namespace gh::plans
