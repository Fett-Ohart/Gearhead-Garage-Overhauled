#include "junkyard.h"

#include <algorithm>

namespace gh {

void stock_yard(const CarDef& car, PartsBank& bank, const std::function<float()>& rnd) {
    if (!bank.yard.empty()) return;
    for (const auto& p : car.parts) {
        if (p.custom || rnd() >= 0.5f) continue;
        OwnedPart o;
        o.id = p.id;
        o.car_id = car.id;
        o.condition = std::clamp(int(rnd() * 3.0f), 0, 2);
        o.wiggle = rnd() * 0.2f - 0.1f;
        bank.yard.push_back(o);
    }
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
    return std::max({1.0f, part_value(d, p.condition, p.wiggle), junk_value(d, p.condition, p.wiggle) * 1.25f});
}

}  // namespace gh
