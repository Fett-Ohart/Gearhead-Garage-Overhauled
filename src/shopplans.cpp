#include "shopplans.h"

#include <algorithm>

#include "shopbays.h"

namespace gh::plans {

namespace {
bool unlocked(const Mechanic& m, const std::string& key) { return std::find(m.unlocks.begin(), m.unlocks.end(), key) != m.unlocks.end(); }
}  // namespace

std::vector<Step> steps(const Mechanic& m) {
    std::vector<Step> v;
    if (const int price = bays::build_price(m.bays); price > 0)
        v.push_back({"bay", "Bay " + std::to_string(m.bays + 1), "Another bay with its own car and job; a hire can work it.", price, bays::build_rank(m.bays)});
    else
        v.push_back({"bay", "Bays", "The shop has all four bays.", 0, 0});
    v.push_back({"air_tools", "Air Tools", "A compressor and air ratchets: every bolt click turns two bolts.", 2500, 1});
    v.push_back({"paint_booth", "Paint Booth", "Opens the Brushed finish early; special finishes cost a quarter less.", 8000, 2});
    v.push_back({"heavy_bay", "Heavy Bay", "A tall bay with a heavy lift. Semis, campers and RVs come in once it's built.", 40000, 3});
    return v;
}

const Step* find(const std::vector<Step>& all, const std::string& id) {
    for (const auto& s : all) if (s.id == id) return &s;
    return nullptr;
}

bool has(const Mechanic& m, const std::string& id) {
    if (id == "bay") return bays::build_price(m.bays) <= 0;
    return unlocked(m, "equip:" + id);
}

Can can_buy(const Mechanic& m, const std::string& id) {
    const auto all = steps(m);
    const Step* s = find(all, id);
    if (!s) return Can::none;
    if (has(m, id)) return Can::owned;
    if (m.skill < s->rank) return Can::rank;
    if (m.cash < float(s->cost)) return Can::cash;
    return Can::yes;
}

bool buy(Mechanic& m, const std::string& id) {
    if (can_buy(m, id) != Can::yes) return false;
    if (id == "bay") return bays::build(m);
    const auto all = steps(m);
    m.cash -= float(find(all, id)->cost);
    m.unlocks.push_back("equip:" + id);
    return true;
}

bool heavy_bay(const Mechanic& m) { return unlocked(m, "equip:heavy_bay"); }
bool air_tools(const Mechanic& m) { return unlocked(m, "equip:air_tools"); }

}  // namespace gh::plans
