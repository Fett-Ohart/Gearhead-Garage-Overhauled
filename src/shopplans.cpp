#include "shopplans.h"

#include <algorithm>

#include "shopbays.h"
#include "sites.h"
#include "achievements.h"
#include "locations.h"
#include "office.h"
#include "calendar.h"
#include "storeroom.h"

namespace gh::plans {

namespace {
bool unlocked(const Mechanic& m, const std::string& key) { return std::find(m.unlocks.begin(), m.unlocks.end(), key) != m.unlocks.end(); }
}  // namespace

std::vector<Step> steps(const Mechanic& m) {
    std::vector<Step> v;
    if (const int price = bays::build_price(bays::full(m)); price > 0)
        v.push_back({"bay", "Bay " + std::to_string(m.bays + 1), "Another bay with its own car and job; a hire can work it.", price, bays::build_rank(bays::full(m))});
    else
        v.push_back({"bay", "Bays", "The shop has all four bays.", 0, 0});
    v.push_back({"bike_bay", "Bike Bay", "A small side bay for bikes, ATVs and karts only; a hire can work it.", bays::kBikeBayPrice, bays::kBikeBayRank});
    v.push_back({"office_pc", "Office Computer", "A PC for the office: Help Wanted, Ledger, auction listings and mail.", 1500, 0});
    v.push_back({"lift", "Car Lift", "A two-post lift: LIFT over the view raises the car to see under it.", 3500, 1});
    v.push_back({"air_tools", "Air Tools", "A compressor and air ratchets: every bolt click turns two bolts.", 2500, 1});
    v.push_back({"paint_booth", "Paint Booth", "Opens the Brushed finish early; special finishes cost a quarter less.", 8000, 2});
    // The StoreRoom's shelving steps (storeroom.h, round 2 S1): one row, the next step; listed once it is for sale
    if (const storeroom::Step* st = storeroom::next_step(m); st && storeroom::for_sale(m))
        v.push_back({"storeroom", storeroom::open(m) ? std::string("StoreRoom: ") + st->name : "StoreRoom",
                     storeroom::open(m) ? "More shelving: " + std::to_string(st->spots) + " spots for spare parts of any car."
                                        : "A corner rack for 8 spare parts of any car, to grow later.",
                     st->cost, 0});
    else if (storeroom::open(m))
        v.push_back({"storeroom", "StoreRoom", "The full shed: 160 spots.", 0, 0});
    v.push_back({"heavy_bay", "Heavy Bay", "A tall bay with a heavy lift. RVs come in, and Chapter 5's semis.", 40000, 3});
    // hauling F1: one rig on the road per heavy bay; more show up one at a time once the first is built
    if (unlocked(m, "equip:heavy_bay"))
        v.push_back({"heavy_bay_2", "Heavy Bay 2", "Another tall bay: one more of your semis can be out hauling at a time.", 30000, 3});
    if (unlocked(m, "equip:heavy_bay_2"))
        v.push_back({"heavy_bay_3", "Heavy Bay 3", "A third tall bay: three semis out hauling at once.", 30000, 4});
    if (m.truck_bays < 10)  // the Truck Yard (truckyard.h): 4 bays to start, 2 more at a time up to 10
        v.push_back({"yard_bays", "Truck Yard Bays " + std::to_string(m.truck_bays + 1) + "-" + std::to_string(m.truck_bays + 2),
                     "Two more gold bays in the Truck Yard for your semis and trailers.", 6000 + 2000 * ((m.truck_bays - 4) / 2), 3});
    else
        v.push_back({"yard_bays", "Truck Yard Bays", "The Truck Yard has all ten bays.", 0, 0});
    // hauling H2: each extra store (shop growth's sites) can have its own small truck yard
    if (const auto free = sites::stores_without_yard(m); !free.empty())
        v.push_back({"store_yard", free[0].name + " Yard", "A small truck yard at that store: one more of your semis can be out hauling.",
                     sites::kStoreYardPrice, sites::kStoreYardRank});
    // Phase 6 X1: extra locations across town, one at a time, each run by a manager you hire (locations.h)
    if (const locs::Next n = locs::next(m, office::has_pc(m), badge_earned(m, "every_last_job")); n.index >= 0)
        v.push_back({"location", locs::ordinal_name(n.index),
                     n.waiting.empty() ? "A shop across town, run by a manager you hire. Reports come to the office PC."
                                       : "A shop across town, run by a manager. " + n.waiting,
                     n.price, m.sandbox ? 0 : n.rank});
    else
        v.push_back({"location", "Extra Shops", "All three extra shops are open.", 0, 0});
    v.push_back({"showroom", "Showroom", "A glass showroom off the lot: your best vehicles on turntables, for visitors and offers.", 30000, 3});
    // Shop looks (E7, money page W4): looks only, shown in the bay
    v.push_back({"posters", "Posters", "A hot rod sunset and a tire ad for the wall over the chest.", 300, 0, "looks"});
    v.push_back({"radio", "Shop Radio", "An old radio on the bench, antenna up.", 400, 0, "looks"});
    v.push_back({"coffee", "Coffee Maker", "A coffee maker and a couple of mugs on the bench.", 500, 0, "looks"});
    v.push_back({"fridge", "Shop Fridge", "A round-shouldered fridge by the door.", 900, 0, "looks"});
    v.push_back({"floor_paint", "Epoxy Floor", "The concrete floor painted a clean shop gray.", 1500, 0, "looks"});
    v.push_back({"lights", "More Lights", "Two more fluorescent fixtures along the walls.", 2500, 0, "looks"});
    v.push_back({"trophies", "Trophy Cabinet", "A glass-front cabinet of gold cups on the back wall.", 4000, 0, "looks"});
    return v;
}

const Step* find(const std::vector<Step>& all, const std::string& id) {
    for (const auto& s : all) if (s.id == id) return &s;
    return nullptr;
}

bool has(const Mechanic& m, const std::string& id) {
    if (id == "bay") return bays::build_price(bays::full(m)) <= 0;
    if (id == "bike_bay") return bays::has_bike_bay(m);
    if (id == "storeroom") return storeroom::open(m) && !storeroom::next_step(m);
    if (id == "yard_bays") return m.truck_bays >= 10;
    if (id == "store_yard") return sites::stores_without_yard(m).empty();
    if (id == "location") return locs::count(m) >= locs::kMaxShops;
    return unlocked(m, "equip:" + id);
}

Can can_buy(const Mechanic& m, const std::string& id) {
    const auto all = steps(m);
    const Step* s = find(all, id);
    if (!s) return Can::none;
    if (has(m, id)) return Can::owned;
    if (m.skill < s->rank) return Can::rank;
    if (id == "location" && !locs::next(m, office::has_pc(m), badge_earned(m, "every_last_job")).waiting.empty()) return Can::wait;
    if (m.cash < float(s->cost)) return Can::cash;
    return Can::yes;
}

bool buy(Mechanic& m, const std::string& id) {
    if (can_buy(m, id) != Can::yes) return false;
    if (id == "bay") return bays::build(m);
    if (id == "bike_bay") return bays::build_bike_bay(m);
    if (id == "store_yard") return sites::build_store_yard(m, cal::day(m));
    if (id == "location") return locs::open_next(m, cal::day(m), office::has_pc(m), badge_earned(m, "every_last_job"));
    if (id == "storeroom") {  // the caller counts the money spent (buy_next would count it twice)
        const storeroom::Step* st = storeroom::next_step(m);
        if (!st) return false;
        m.cash -= float(st->cost);
        m.store_level = storeroom::level(m) + 1;
        return true;
    }
    if (id == "yard_bays") {
        const auto all = steps(m);
        m.cash -= float(find(all, id)->cost);
        m.truck_bays = std::min(10, m.truck_bays + 2);
        return true;
    }
    const auto all = steps(m);
    m.cash -= float(find(all, id)->cost);
    m.unlocks.push_back("equip:" + id);
    return true;
}

bool heavy_bay(const Mechanic& m) { return unlocked(m, "equip:heavy_bay"); }
int heavy_bays(const Mechanic& m) {
    return int(unlocked(m, "equip:heavy_bay")) + int(unlocked(m, "equip:heavy_bay_2")) + int(unlocked(m, "equip:heavy_bay_3"));
}
int haul_slots(const Mechanic& m) { return heavy_bays(m) + sites::count_kind(m, "yard"); }
bool air_tools(const Mechanic& m) { return unlocked(m, "equip:air_tools"); }
bool lift(const Mechanic& m) { return unlocked(m, "equip:lift"); }
bool showroom(const Mechanic& m) { return unlocked(m, "equip:showroom") || m.sandbox; }
bool look(const Mechanic& m, const std::string& id) { return unlocked(m, "equip:" + id); }

}  // namespace gh::plans
