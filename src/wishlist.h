// Enhanced parts wishlist (gap check C5): the player stars a part of any car model in the Catalog or on the
// stock sheet, and the places that can turn one up (the JunkYard wrecks, a car on the Auction block, the
// StoreRoom shelves, a buyer asking for a sell pile part) say so with a paper tag. One list for the whole game:
// the JunkYard and anything else that wants to know what the player is hunting reads Mechanic::wishlist.
#pragma once

#include <string>
#include <utility>
#include <vector>

#include "mechanic.h"

namespace gh::wishlist {

constexpr int kMax = 24;  // stars at most

int find(const Mechanic& m, int car_id, int part_id);  // index in m.wishlist, -1 none
inline bool has(const Mechanic& m, int car_id, int part_id) { return find(m, car_id, part_id) >= 0; }
// Stars or unstars a part: 1 now starred, 0 now off the list, -1 the list is full (nothing changed).
int toggle(Mechanic& m, int car_id, int part_id);
// Car models with a starred part (the JunkYard leans its new wrecks toward them, like owned models).
std::vector<int> models(const Mechanic& m);

// A starred part found somewhere. place: "yard", "auction", "store" or "pile"; where: the wreck's slot, the
// StoreRoom or sell pile index, or -1; key: names this find, so the same one is told once (WishPart::told).
struct Find {
    size_t wish = 0;
    std::string place;
    int where = -1;
    int condition = 0;
    std::string key;
};
// Only parts good enough to use count (condition 1 and up).
std::vector<Find> in_yard(const Mechanic& m);
std::vector<Find> in_store(const Mechanic& m);
// A car's fitted parts as (part id, condition); tag names the car (the Auction lot number).
std::vector<Find> on_car(const Mechanic& m, int car_id, const std::vector<std::pair<int, int>>& parts, const std::string& tag);
// The finds not told yet; mark_told stops a find from being told again.
std::vector<Find> fresh(const Mechanic& m, const std::vector<Find>& all);
void mark_told(Mechanic& m, const Find& f);

// "In the JunkYard, row 2" / "On the Auction block" / "On your StoreRoom shelf".
std::string place_text(const Find& f);

}  // namespace gh::wishlist
