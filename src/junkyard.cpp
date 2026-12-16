#include "junkyard.h"

#include <algorithm>
#include <cmath>

namespace gh {

int stock_yard(const CarDef& car, PartsBank& bank, const std::function<float()>& rnd) {
    const bool kit = has_kit(car);
    const bool top_up = !bank.yard.empty() && kit && !bank.kit;  // an older yard: the kit's stock parts only
    if (!bank.yard.empty() && !top_up) return 0;
    int n = 0;
    for (const auto& p : car.parts) {
        if (p.custom || (top_up && !p.kit) || rnd() >= 0.5f) continue;
        OwnedPart o;
        o.id = p.id;
        o.car_id = car.id;
        o.condition = std::clamp(int(rnd() * 3.0f), 0, 2);
        o.wiggle = rnd() * 0.2f - 0.1f;
        bank.yard.push_back(o);
        ++n;
    }
    if (kit) bank.kit = true;
    return n;
}

std::vector<size_t> yard_parts(const CarDef& car, const PartsBank& bank, int region) {
    std::vector<size_t> out;
    for (const auto& p : car.parts)
        if (int(p.region) == region)
            for (size_t i = 0; i < bank.yard.size(); ++i)
                if (bank.yard[i].id == p.id) out.push_back(i);
    return out;
}

float yard_price(const PartDef& d, const OwnedPart& p) {
    // Never below what the Scrap square pays, so buying junk to scrap it earns nothing.
    // and never above 85% of the Catalog's price: the yard is always the cheaper, if uncertain, route (economy check)
    const float v = std::max({1.0f, part_value(d, p.condition, p.wiggle), junk_value(d, p.condition, p.wiggle) * 1.25f});
    return d.cost_max > 0 ? std::max(1.0f, std::min(v, std::round(d.cost_max * 0.85f))) : v;
}

}  // namespace gh
