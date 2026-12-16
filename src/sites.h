// Extra locations (shop growth X1/L1-L15) and their store yards (semis thread, hauling H2). Shop growth owns this
// file and builds the stores in its Phase 6; the semis thread started it with the store yard step. State lives in
// Mechanic::crew["sites"] (a json array of {id, name, kind, opened_day, of}), so mechanic.h doesn't change.
#pragma once

#include <string>
#include <vector>

#include "mechanic.h"

namespace gh::sites {

struct Site {
    std::string id;       // "shop_1", "yard_shop_1"
    std::string name;     // "Cedar Falls Garage", "Cedar Falls Garage Yard"
    std::string kind;     // "shop" an extra location, "yard" a store's own small truck yard (H2)
    int opened_day = 0;
    std::string of;       // a yard: the id of the shop it belongs to
};

std::vector<Site> list(const Mechanic& m);
bool has_kind(const Mechanic& m, const std::string& kind);
int count_kind(const Mechanic& m, const std::string& kind);
void add(Mechanic& m, const Site& s);

// H2: stores with no yard yet (each can buy one); a yard lets one more of your semis out hauling.
std::vector<Site> stores_without_yard(const Mechanic& m);
constexpr int kStoreYardPrice = 25000, kStoreYardRank = 3;
bool build_store_yard(Mechanic& m, int day);  // the first store without one; false when none (or no cash)

}  // namespace gh::sites
