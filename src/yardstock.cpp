#include "yardstock.h"

#include <cmath>

#include <algorithm>

namespace gh::yardstock {

YardDay roll_day(float roll, float theme) {
    if (roll >= kDayOdds) return YardDay::none;
    return YardDay(1 + std::clamp(int(theme * 4.0f), 0, 3));
}

const char* day_name(YardDay d) {
    switch (d) {
        case YardDay::half_price: return "Half-Price Day";
        case YardDay::body: return "Body Parts Day";
        case YardDay::engine: return "Engine Day";
        case YardDay::barn: return "Barn Find Day";
        default: return "";
    }
}

float day_rate(YardDay d, int region) {
    switch (d) {
        case YardDay::half_price: return 0.5f;
        case YardDay::body: return region == 2 ? 0.7f : 1.0f;
        case YardDay::engine: return region == 1 ? 0.7f : 1.0f;
        default: return 1.0f;
    }
}

bool add_rare_part(YardWreck& w, const CarDef& def, const Rnd& rnd) {
    std::vector<const PartDef*> pricey;
    for (const auto& p : def.parts)
        if (p.custom && p.cost_max >= kRareMinCost &&
            std::none_of(w.parts.begin(), w.parts.end(), [&](const OwnedPart& o) { return o.id == p.id; }))
            pricey.push_back(&p);
    if (pricey.empty()) return false;
    const PartDef* p = pricey[std::min(pricey.size() - 1, size_t(rnd() * float(pricey.size())))];
    OwnedPart o;
    o.id = p->id;
    o.car_id = def.id;
    o.condition = 1 + std::clamp(int(rnd() * 2.0f), 0, 1);
    o.wiggle = rnd() * 0.2f - 0.1f;
    w.parts.push_back(o);
    w.rare = true;
    return true;
}

YardWreck make_wreck(const CarDef& def, const Rnd& rnd, bool barn) {
    YardWreck w;
    w.car_id = def.id;
    for (const auto& p : def.parts) {
        if (p.custom || rnd() >= kPartOdds) continue;
        OwnedPart o;
        o.id = p.id;
        o.car_id = def.id;
        o.condition = std::clamp(int(rnd() * (barn ? 2.0f : 3.0f)), 0, 2);
        o.wiggle = rnd() * 0.2f - 0.1f;
        w.parts.push_back(o);
    }
    return w;
}

int free_slot(const Mechanic& m) {
    for (int s = 0; s < kSlots; ++s)
        if (std::none_of(m.wrecks.begin(), m.wrecks.end(), [&](const YardWreck& w) { return w.slot == s; })) return s;
    return -1;
}

int bring_in(Mechanic& m, const std::vector<const CarInfo*>& pool, const DefFor& def, int count, const Rnd& rnd,
             const std::vector<int>& wanted) {
    int n = 0;
    for (int i = 0; i < count; ++i) {
        const int slot = free_slot(m);
        if (slot < 0) break;
        const float kr = rnd(), r = rnd();
        const CarDef* d = nullptr;
        if (!wanted.empty() && rnd() < kWantedOdds) d = def(wanted[std::min(wanted.size() - 1, size_t(rnd() * float(wanted.size())))]);
        if (!d) {
            const CarInfo* c = pick_vehicle(pool, kr, r);
            d = c ? def(c->id) : nullptr;
        }
        if (!d) continue;
        // L3: an old tractor is always a barn find, and it parks in the back row with the others when there's room
        const bool tractor = tractor_id(d->id);
        const bool barn = YardDay(m.yard_day) == YardDay::barn || tractor;
        YardWreck w = make_wreck(*d, rnd, barn);
        if (rnd() < (barn ? kBarnRareOdds : kRareOdds)) add_rare_part(w, *d, rnd);
        w.slot = slot;
        if (tractor)
            for (int s = kSlots - 1; s >= kSlots - kPerRow; --s)
                if (std::none_of(m.wrecks.begin(), m.wrecks.end(), [&](const YardWreck& o) { return o.slot == s; })) { w.slot = s; break; }
        w.arrived = m.yard_stamp;
        m.wrecks.push_back(std::move(w));
        ++n;
    }
    return n;
}

int restock(Mechanic& m, const std::vector<const CarInfo*>& pool, const DefFor& def, const Rnd& rnd,
            const std::vector<int>& wanted) {
    if (m.wrecks.empty()) {
        m.yard_jobs = 0;
        return bring_in(m, pool, def, kStartWrecks, rnd, wanted);
    }
    if (m.yard_jobs < kRestockJobs) return 0;
    m.yard_jobs = 0;
    ++m.yard_stamp;
    { const float a = rnd(), b = rnd(); m.yard_day = int(roll_day(a, b)); }
    // The most picked-over go first (fewest parts left; older first on a tie).
    const int out = 2 + int(rnd() * 2.0f);
    for (int i = 0; i < out && !m.wrecks.empty(); ++i) {
        auto it = std::min_element(m.wrecks.begin(), m.wrecks.end(), [](const YardWreck& a, const YardWreck& b) {
            return a.parts.size() != b.parts.size() ? a.parts.size() < b.parts.size() : a.arrived < b.arrived;
        });
        m.wrecks.erase(it);
    }
    return bring_in(m, pool, def, 2 + int(rnd() * 3.0f), rnd, wanted);
}

bool restock_day(int day) {
    const int wd = (day - 1) % 7 + 1;  // as cal::weekday
    return day > 1 && (wd == 1 || wd == 4);
}

float pull_price(float yard_price) { return std::max(1.0f, std::round(yard_price * kPullRate)); }

Pull start_pull(const YardWreck& w, size_t part, int bolts, float price, const Rnd& rnd) {
    Pull p;
    if (part >= w.parts.size() || bolts <= 0) return p;
    p.wreck = 0;
    p.part = part;
    p.id = w.parts[part].id;
    p.bolts = std::min(bolts, 32);
    p.price = price;
    const float odds = w.rare ? kSeizeRustyOdds : kSeizeOdds;
    for (int b = 0; b < p.bolts; ++b)
        if (rnd() < odds) p.seized |= 1u << b;
    return p;
}

Turn turn_bolt(Pull& p, int b, const Rnd& rnd) {
    if (!p.on() || b < 0 || b >= p.bolts || ((p.out >> b) & 1u)) return Turn::none;
    const uint32_t bit = 1u << b;
    if (p.seized & bit) {
        p.tried |= bit;
        if (!p.snapped && rnd() < kSnapOdds) {
            p.snapped = true;
            p.out |= bit;
            return Turn::snapped;
        }
        if (++p.turns[b] < kSeizedTurns) return Turn::stuck;
    }
    p.out |= bit;
    return Turn::out;
}

bool is_new(const Mechanic& m, const YardWreck& w) { return m.yard_stamp > 0 && w.arrived == m.yard_stamp && m.yard_seen < m.yard_stamp; }

int new_count(const Mechanic& m) {
    return int(std::count_if(m.wrecks.begin(), m.wrecks.end(), [&](const YardWreck& w) { return is_new(m, w); }));
}

std::vector<size_t> by_slot(const Mechanic& m) {
    std::vector<size_t> out(m.wrecks.size());
    for (size_t i = 0; i < out.size(); ++i) out[i] = i;
    std::sort(out.begin(), out.end(), [&](size_t a, size_t b) { return m.wrecks[a].slot < m.wrecks[b].slot; });
    return out;
}

std::vector<size_t> wrecks_of(const Mechanic& m, int car_id) {
    std::vector<size_t> out;
    for (size_t i : by_slot(m)) if (m.wrecks[i].car_id == car_id) out.push_back(i);
    return out;
}

OwnedPart take(Mechanic& m, size_t wreck, size_t part) {
    if (wreck >= m.wrecks.size() || part >= m.wrecks[wreck].parts.size()) return {};
    auto& v = m.wrecks[wreck].parts;
    OwnedPart p = v[part];
    v.erase(v.begin() + long(part));
    return p;
}

}  // namespace gh::yardstock
