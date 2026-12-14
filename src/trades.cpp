#include "trades.h"

#include <algorithm>
#include <cmath>
#include <map>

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

int Offer::bin_parts() const {
    if (kind == Kind::set) return int(part_ids.size());
    return kind == Kind::part ? 1 : 0;
}

bool bin_has_room(const Mechanic& m, int car_id, int parts) {
    for (const auto& b : m.banks)
        if (b.car_id == car_id) return int(b.bin.size()) + parts <= kBinRoom;
    return parts <= kBinRoom;
}

bool aftermarket_ok(const PartDef& d, int skill) {
    if (!d.unlock.empty() || d.cost_max <= 0) return false;  // unlock-key parts stay rewards
    if (!d.custom) return true;
    return d.cost_max <= 300.0f + 600.0f * float(std::clamp(skill, 0, 4));  // K3: pricier aftermarket as you rank up
}

std::string set_name(const std::string& n) {
    static const char* corners[] = {"Front Left ", "Front Right ", "Back Left ", "Back Right ", "Rear Left ", "Rear Right "};
    std::string rest;
    for (const char* c : corners)
        if (n.rfind(c, 0) == 0) rest = n.substr(std::string(c).size());
    if (rest.empty()) return "";
    for (const char* w : {"Tire", "Rim", "Wheel", "Hubcap"})
        if (rest.find(w) != std::string::npos) return rest;
    return "";
}

namespace {
const Candidate& pick_car(const std::vector<const Candidate*>& weighted, const Rng& rnd) {
    return *weighted[std::min(weighted.size() - 1, size_t(rnd() * float(weighted.size())))];
}

int roll_cond(const Rng& rnd) {
    const float r = rnd();
    return r < 0.35f ? 1 : r < 0.8f ? 2 : 3;
}

// Fills in the money: the fee, the cash that comes with it and whether it fits this job. false: it doesn't.
bool price(Offer& o, float fee, float rate) {
    const float counted = o.worth * rate;
    if (counted > fee || counted < fee * 0.25f) return false;  // a big part only comes as the pay for a big job
    o.fee = fee;
    o.cash = std::max(0.0f, round5(fee - counted));
    if (o.cash < fee * 0.15f) o.cash = 0;  // all trade
    return true;
}

std::optional<Offer> one_part(const std::vector<const Candidate*>& weighted, int skill, float fee, float rate, bool shifty,
                              const Rng& rnd) {
    for (int tries = 0; tries < 40; ++tries) {
        const Candidate& c = pick_car(weighted, rnd);
        const auto& parts = c.def->parts;
        const PartDef& d = parts[std::min(parts.size() - 1, size_t(rnd() * float(parts.size())))];
        if (!aftermarket_ok(d, skill)) continue;
        const int cond = roll_cond(rnd);
        const float wiggle = (rnd() - 0.5f) * 0.2f;
        Offer o;
        o.kind = Kind::part;
        o.car_id = c.car_id;
        o.part_id = d.id;
        o.part_ids = {d.id};
        o.cond = o.told_cond = cond;
        o.wiggle = wiggle;
        o.worth = part_value(d, cond, wiggle);
        o.new_price = d.cost_max;
        o.scrap = junk_value(d, cond, wiggle);
        o.owned = c.owned;
        o.part = d.name;
        o.car = c.def->name;
        if (!price(o, fee, rate)) continue;
        if (shifty && cond > 1 && rnd() < 0.35f) o.cond = cond - 1;  // X4: worse than they said, never by much
        return o;
    }
    return std::nullopt;
}

std::optional<Offer> tire_set(const std::vector<const Candidate*>& weighted, int skill, float fee, float rate, bool shifty,
                              const Rng& rnd) {
    for (int tries = 0; tries < 12; ++tries) {
        const Candidate& c = pick_car(weighted, rnd);
        std::map<std::string, std::vector<const PartDef*>> sets;
        for (const auto& d : c.def->parts) {
            const std::string n = set_name(d.name);
            if (!n.empty() && aftermarket_ok(d, skill)) sets[n].push_back(&d);
        }
        std::vector<const std::vector<const PartDef*>*> fours;
        std::vector<std::string> names;
        for (const auto& [n, v] : sets)
            if (v.size() == 4) { fours.push_back(&v); names.push_back(n); }
        if (fours.empty()) continue;
        const size_t at = std::min(fours.size() - 1, size_t(rnd() * float(fours.size())));
        const int cond = roll_cond(rnd);
        const float wiggle = (rnd() - 0.5f) * 0.2f;
        Offer o;
        o.kind = Kind::set;
        o.car_id = c.car_id;
        for (const PartDef* d : *fours[at]) {
            o.part_ids.push_back(d->id);
            o.worth += part_value(*d, cond, wiggle);
            o.new_price += d->cost_max;
            o.scrap += junk_value(*d, cond, wiggle);
        }
        o.part_id = o.part_ids.front();
        o.cond = o.told_cond = cond;
        o.wiggle = wiggle;
        o.owned = c.owned;
        o.part = "set of four " + names[at] + "s";
        o.car = c.def->name;
        if (!price(o, fee, rate)) continue;
        if (shifty && cond > 1 && rnd() < 0.35f) o.cond = cond - 1;
        return o;
    }
    return std::nullopt;
}

std::optional<Offer> decal_pack(const std::vector<DecalGood>& decals, float fee, float rate, const Rng& rnd) {
    for (int tries = 0; tries < 8 && !decals.empty(); ++tries) {
        const DecalGood& g = decals[std::min(decals.size() - 1, size_t(rnd() * float(decals.size())))];
        if (g.price <= 0) continue;
        Offer o;
        o.kind = Kind::decal;
        o.decal_id = g.id;
        o.copies = std::max(1, g.copies);
        o.worth = g.price;
        o.new_price = g.price;
        o.part = "pack of " + g.name + " decals";
        o.cond = o.told_cond = 3;
        if (price(o, fee, rate)) return o;
    }
    return std::nullopt;
}

std::optional<Offer> paint_can(const std::vector<PaintGood>& paints, float fee, float rate, const Rng& rnd) {
    if (paints.empty()) return std::nullopt;
    const PaintGood& g = paints[std::min(paints.size() - 1, size_t(rnd() * float(paints.size())))];
    Offer o;
    o.kind = Kind::paint;
    o.paint_key = g.key;
    o.worth = kPaintWorth;
    o.part = "can of " + g.name;
    o.cond = o.told_cond = 3;
    if (price(o, fee, rate)) return o;
    return std::nullopt;
}
}  // namespace

std::optional<Offer> make(const Goods& goods, float fee, Regard regard, bool shifty, const Rng& rnd) {
    if (fee < 40) return std::nullopt;
    std::vector<const Candidate*> weighted;  // vehicles the player has come up three times as often
    for (const auto& c : goods.cars)
        if (c.def && !c.def->parts.empty())
            for (int k = 0; k < (c.owned ? 3 : 1); ++k) weighted.push_back(&c);
    // what the customer counts the trade as, against its worth: a regular who likes you counts it low
    const float rate = regard == Regard::better ? 0.7f : regard == Regard::worse ? 1.0f : 0.85f;
    float r = rnd();
    if (goods.only == "paint") r = 0.0f;
    else if (goods.only == "decal") r = 0.1f;
    else if (goods.only == "set") r = 0.3f;
    else if (goods.only == "part") r = 0.9f;
    std::optional<Offer> o;
    if (r < 0.06f) o = paint_can(goods.paints, fee, rate, rnd);  // K5: rare
    else if (r < 0.2f) o = decal_pack(goods.decals, fee, rate, rnd);  // K4
    else if (r < 0.4f && !weighted.empty()) o = tire_set(weighted, goods.skill, fee, rate, shifty, rnd);  // K2
    if (!o && !weighted.empty()) o = one_part(weighted, goods.skill, fee, rate, shifty, rnd);  // K1, K3
    return o;
}

std::optional<Offer> make(const std::vector<Candidate>& pool, float fee, Regard regard, bool shifty, const Rng& rnd) {
    Goods g;
    g.cars = pool;
    return make(g, fee, regard, shifty, rnd);
}

std::string value_text(const Offer& o) {
    std::string s = o.cash > 0 ? "Trade: $" + money0(o.cash) + " and the " + o.part : "Trade: the " + o.part;
    if (o.kind == Kind::paint) {
        s += ", a color no catalog sells.";
    } else if (o.kind == Kind::decal) {
        s += " (" + std::to_string(o.copies) + (o.copies == 1 ? " sticker" : " stickers") + "). Catalog: $" + money0(o.new_price) + ".";
    } else {
        s += " (" + std::string(cond_word(o.told_cond)) + ", fits the " + o.car + ").";
        s += std::string(o.kind == Kind::set ? " New, all four: $" : " New: $") + money0(o.new_price) + ". Scrap: $" + money0(o.scrap) + ".";
    }
    s += "\nCash: $" + money0(o.fee) + ".";
    return s;
}

bool take(Mechanic& m, const Offer& o) {
    if (o.bin_parts() > 0 && !bin_has_room(m, o.car_id, o.bin_parts())) return false;
    if (o.kind == Kind::paint) {
        if (std::find(m.paints.begin(), m.paints.end(), o.paint_key) == m.paints.end()) m.paints.push_back(o.paint_key);
    } else if (o.kind == Kind::decal) {
        add_decals(m.decals, o.decal_id, o.copies);
    } else {
        auto& bin = m.bank(o.car_id).bin;
        for (int id : o.part_ids) {
            OwnedPart p = o.owned_part();
            p.id = id;
            bin.push_back(p);
        }
    }
    m.cash += o.cash;
    return true;
}

bool chassis_earned(int skill, int regular_jobs, int jobs_now, int last_chassis) {
    return skill >= 1 && regular_jobs >= kChassisRegular && jobs_now - last_chassis >= kChassisGap;
}

bool chassis_keeps(const PartDef& d) {
    const std::string& n = d.name;
    auto has = [&](const char* w) { return n.find(w) != std::string::npos; };
    if (d.region == Region::running_gear) return has("Wheel") || has("Tire") || has("Rim");
    if (d.region != Region::body) return false;
    for (const char* w : {"Windshield", "Window", "Glass", "Seat", "Light", "Lamp", "Mirror", "Lens", "Stereo", "Gauge"})
        if (has(w)) return false;
    return true;
}

Chassis chassis_estimate(const CarDef& def, const std::vector<int>& stock, float fee) {
    Chassis c;
    c.car_id = def.id;
    c.car = def.name;
    c.fee = fee;
    for (int id : stock) {
        const PartDef* d = def.part(id);
        if (!d) continue;
        c.worth_done += part_value(*d, 3, 0);
        if (!chassis_keeps(*d)) c.parts_new += d->cost_max;
    }
    return c;
}

std::optional<Chassis> pick_chassis(const std::vector<Chassis>& options, const Rng& rnd) {
    std::vector<const Chassis*> v;
    for (const auto& c : options) if (c.worth_done > 0) v.push_back(&c);
    if (v.empty()) return std::nullopt;
    std::sort(v.begin(), v.end(), [](const Chassis* a, const Chassis* b) { return a->worth_done > b->worth_done; });
    const size_t top = std::max<size_t>(1, (v.size() + 2) / 3);
    return *v[std::min(top - 1, size_t(rnd() * float(top)))];
}

std::string chassis_text(const Chassis& c) {
    auto round100 = [](float v) { return money0(std::round(v / 100.0f) * 100.0f); };
    return "Trade: a junked " + c.car + " (shell and wheels, rough). Done: about $" + round100(c.worth_done) + ". Parts: about $" +
           round100(c.parts_new) + ".\nCash: $" + money0(c.fee) + ".";
}

}  // namespace gh::trades
