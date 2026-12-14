#include "trades.h"

#include <algorithm>
#include <cmath>

#include "autocar.h"

namespace gh::trades {

namespace {
float round5(float v) { return std::round(v / 5.0f) * 5.0f; }
std::string money0(float v) { return std::to_string(int(std::lround(v))); }
}  // namespace

bool due(float roll) { return roll < kChance; }

const char* cond_word(int cond) {
    static const char* words[4] = {"Worn Out", "Poor", "Good", "Excellent"};
    return words[std::clamp(cond, 0, 3)];
}

OwnedPart Offer::owned_part() const {
    OwnedPart p;
    p.id = part_id;
    p.car_id = car_id;
    p.condition = cond;
    p.wiggle = wiggle;
    p.bolted = false;
    return p;
}

bool bin_has_room(const Mechanic& m, int car_id) {
    for (const auto& b : m.banks)
        if (b.car_id == car_id) return int(b.bin.size()) < kBinRoom;
    return true;
}

std::optional<Offer> make(const std::vector<Candidate>& pool, float fee, Regard regard, bool shifty, const Rng& rnd) {
    if (pool.empty() || fee < 40) return std::nullopt;
    std::vector<const Candidate*> weighted;  // vehicles the player has come up three times as often
    for (const auto& c : pool)
        if (c.def && !c.def->parts.empty())
            for (int k = 0; k < (c.owned ? 3 : 1); ++k) weighted.push_back(&c);
    if (weighted.empty()) return std::nullopt;
    // what the customer counts the trade as, against the part's worth: a regular who likes you counts it low
    const float rate = regard == Regard::better ? 0.7f : regard == Regard::worse ? 1.0f : 0.85f;
    for (int tries = 0; tries < 40; ++tries) {
        const Candidate& c = *weighted[std::min(weighted.size() - 1, size_t(rnd() * float(weighted.size())))];
        const auto& parts = c.def->parts;
        const PartDef& d = parts[std::min(parts.size() - 1, size_t(rnd() * float(parts.size())))];
        if (d.custom || !d.unlock.empty() || d.cost_max <= 0) continue;  // stock parts (K1); aftermarket comes with K3
        const float r = rnd();
        const int cond = r < 0.35f ? 1 : r < 0.8f ? 2 : 3;
        const float wiggle = (rnd() - 0.5f) * 0.2f;
        const float worth = part_value(d, cond, wiggle);
        const float counted = worth * rate;
        if (counted > fee || counted < fee * 0.25f) continue;  // a big part only comes as the pay for a big job
        Offer o;
        o.car_id = c.car_id;
        o.part_id = d.id;
        o.cond = o.told_cond = cond;
        o.wiggle = wiggle;
        o.worth = worth;
        o.new_price = d.cost_max;
        o.scrap = junk_value(d, cond, wiggle);
        o.fee = fee;
        o.cash = std::max(0.0f, round5(fee - counted));
        if (o.cash < fee * 0.15f) o.cash = 0;  // all trade
        o.owned = c.owned;
        o.part = d.name;
        o.car = c.def->name;
        if (shifty && cond > 1 && rnd() < 0.35f) o.cond = cond - 1;  // X4: worse than they said, never by much
        return o;
    }
    return std::nullopt;
}

std::string value_text(const Offer& o) {
    std::string s = o.cash > 0 ? "Trade: $" + money0(o.cash) + " and the " + o.part : "Trade: the " + o.part;
    s += " (" + std::string(cond_word(o.told_cond)) + ", fits the " + o.car + ").";
    s += " New: $" + money0(o.new_price) + ". Scrap: $" + money0(o.scrap) + ".";
    s += "\nCash: $" + money0(o.fee) + ".";
    return s;
}

bool take(Mechanic& m, const Offer& o) {
    if (!bin_has_room(m, o.car_id)) return false;
    m.bank(o.car_id).bin.push_back(o.owned_part());
    m.cash += o.cash;
    return true;
}

}  // namespace gh::trades
