#include "sellpile.h"

#include <algorithm>

#include "autocar.h"

namespace gh::sellpile {

namespace {
const PartDef* part_def(const DefFor& def, const OwnedPart& p) {
    const CarDef* c = def ? def(p.car_id) : nullptr;
    return c ? c->part(p.id) : nullptr;
}
}  // namespace

bool keep_flag(const PartDef& d) { return (d.custom && d.cost_max >= kRareCustom) || d.cost_max >= kRarePart; }

bool keep_flag(const DefFor& def, const OwnedPart& p) {
    const PartDef* d = part_def(def, p);
    return d && keep_flag(*d);
}

bool goes(const DefFor& def, const SellItem& it, bool include_keep) {
    if (it.job >= 0) return false;  // off a job still open: it sells once the job is done (RESTART takes it back)
    return include_keep || it.keep_ok || !keep_flag(def, it.part);
}

float part_worth(const DefFor& def, const OwnedPart& p) {
    const PartDef* d = part_def(def, p);
    return d ? part_value(*d, p.condition, p.wiggle) : 0.0f;
}

float pile_bonus(int count) {
    if (count <= 1) return 0;
    return 0.15f * float(std::min(count, kCap) - 1) / float(kCap - 1);
}

float offer(const DefFor& def, const Mechanic& m, float rate, bool include_keep) {
    float sum = 0;
    int n = 0;
    for (const auto& it : m.sell_pile) {
        if (!goes(def, it, include_keep)) continue;
        sum += part_worth(def, it.part) * rate;
        ++n;
    }
    return sum * (1.0f + pile_bonus(n));
}

bool add(Mechanic& m, int car_id, size_t bin_index) {
    if (int(m.sell_pile.size()) >= kCap) return false;
    PartsBank& b = m.bank(car_id);
    if (bin_index >= b.bin.size()) return false;
    SellItem it;
    it.part = b.bin[bin_index];
    it.part.car_id = car_id;
    it.part.bolted = true;
    it.part.bolts_out = 0;
    b.bin.erase(b.bin.begin() + long(bin_index));
    m.sell_pile.push_back(it);
    return true;
}

int ok_keep_parts(Mechanic& m) {
    int n = 0;
    for (auto& it : m.sell_pile)
        if (it.job < 0 && !it.keep_ok) { it.keep_ok = true; ++n; }
    return n;
}

void take_back(Mechanic& m, size_t i) {
    if (i >= m.sell_pile.size()) return;
    const OwnedPart p = m.sell_pile[i].part;
    m.sell_pile.erase(m.sell_pile.begin() + long(i));
    m.bank(p.car_id).bin.push_back(p);
}

int sell_all(Mechanic& m, const DefFor& def, float price, bool include_keep) {
    int n = 0;
    std::vector<SellItem> left;
    for (const auto& it : m.sell_pile) {
        if (goes(def, it, include_keep)) ++n;
        else left.push_back(it);
    }
    if (n == 0) return 0;
    m.sell_pile = std::move(left);
    m.cash += std::max(0.0f, price);
    return n;
}

bool sell_one(Mechanic& m, size_t i, float price) {
    if (i >= m.sell_pile.size()) return false;
    m.sell_pile.erase(m.sell_pile.begin() + long(i));
    m.cash += std::max(0.0f, price);
    return true;
}

}  // namespace gh::sellpile
