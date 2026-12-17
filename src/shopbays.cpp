#include "shopbays.h"

#include "economy.h"

#include <algorithm>

namespace gh::bays {

namespace {
void ensure(Mechanic& m) {
    if (int(m.bay_jobs.size()) < m.bays) m.bay_jobs.resize(size_t(m.bays));
}
// The bay a car sits in, -1 when it is out in the lot.
int bay_of(const Mechanic& m, const OwnedCar& c) {
    if (c.in_workshop) return m.bay;
    return c.parked_bay;
}
}  // namespace

int count(const Mechanic& m, bool enhanced) {
    if (!enhanced || m.sandbox) return 1;
    return std::clamp(m.bays, 1, kMaxBays + (has_bike_bay(m) ? 1 : 0));
}

bool has_bike_bay(const Mechanic& m) { return m.bike_bay >= 1 && m.bike_bay < m.bays; }
bool is_bike_bay(const Mechanic& m, int bay) { return has_bike_bay(m) && bay == m.bike_bay; }
int full(const Mechanic& m) { return std::max(1, m.bays - (has_bike_bay(m) ? 1 : 0)); }

bool build_bike_bay(Mechanic& m) {
    if (has_bike_bay(m) || m.cash < float(kBikeBayPrice) || m.skill < kBikeBayRank) return false;
    m.cash -= float(kBikeBayPrice);
    m.bike_bay = m.bays;
    ++m.bays;
    ensure(m);
    return true;
}

bool fits_bike_bay(const std::string& k) { return k == "bike" || k == "atv" || k == "kart"; }
bool fits(const Mechanic& m, int bay, const std::string& k) { return !is_bike_bay(m, bay) || fits_bike_bay(k); }

float sell_value(const Mechanic& m, int bay) {
    if (is_bike_bay(m, bay)) return float(kBikeBayPrice) / 2;
    int full_before = 0;  // full bays ahead of this one: its build price was build_price(full_before)
    for (int b = 0; b < bay; ++b) if (!is_bike_bay(m, b)) ++full_before;
    return float(build_price(full_before)) / 2;
}

int current(const Mechanic& m) { return std::max(0, m.bay); }

Info info(const Mechanic& m, int bay, bool late) {
    Info out;
    out.label = is_bike_bay(m, bay) ? std::string("Bike Bay") : "Bay " + std::to_string(bay + 1);
    for (const auto& c : m.cars) {
        if (bay_of(m, c) != bay) continue;
        out.car_id = c.car_id;
        out.job = c.job_car;
        if (c.job_car && c.complete_shown) out.state = State::done;
        else out.state = State::working;
        break;
    }
    if (bay == m.bay) out.job_id = m.job;
    else if (bay >= 0 && bay < int(m.bay_jobs.size())) out.job_id = m.bay_jobs[size_t(bay)].job;
    if (out.job_id >= 0 && out.state == State::empty) out.state = State::working;
    if (late && out.state == State::working && out.job) out.state = State::late;
    return out;
}

bool select(Mechanic& m, int bay, bool enhanced) {
    if (bay < 0 || bay >= count(m, enhanced) || bay == m.bay) return false;
    ensure(m);
    BayJob& park = m.bay_jobs[size_t(m.bay)];
    park = {};
    park.job = m.job;
    park.random_job = m.random_job;
    park.spent = m.job >= 0 ? m.job_spent : 0.0f;
    park.start_bin = std::move(m.job_start_bin);
    park.start_time = m.job_start_time;
    park.paint = m.job_paint;
    park.worn = m.job_worn;
    park.finish = m.job_finish;
    park.style = m.job_style;
    park.decals = std::move(m.job_decals);
    for (auto& c : m.cars)
        if (c.in_workshop) { c.in_workshop = false; c.parked_bay = m.bay; }

    BayJob& take = m.bay_jobs[size_t(bay)];
    m.job = take.job;
    m.random_job = take.random_job;
    m.job_start_cash = m.cash + take.spent;
    m.job_spent = take.job >= 0 ? take.spent : 0.0f;
    m.job_start_bin = std::move(take.start_bin);
    m.job_start_time = take.job >= 0 ? take.start_time : m.work_time;
    m.job_paint = take.paint;
    m.job_worn = take.worn;
    m.job_finish = take.finish;
    m.job_style = take.style;
    m.job_decals = std::move(take.decals);
    take = {};
    for (auto& c : m.cars)
        if (c.parked_bay == bay) { c.parked_bay = -1; c.in_workshop = true; }
    m.bay = bay;
    return true;
}

std::vector<int> held_jobs(const Mechanic& m) {
    std::vector<int> out;
    for (size_t k = 0; k < m.bay_jobs.size(); ++k)
        if (int(k) != m.bay && m.bay_jobs[k].job >= 0) out.push_back(m.bay_jobs[k].job);
    return out;
}

int free_bay(const Mechanic& m, bool enhanced) {
    for (int b = 0; b < count(m, enhanced); ++b)
        if (info(m, b).state == State::empty) return b;
    return -1;
}

bool other_bay_free(const Mechanic& m, bool enhanced) {
    for (int b = 0; b < count(m, enhanced); ++b)
        if (b != m.bay && info(m, b).state == State::empty) return true;
    return false;
}

int build_price(int bays_now) {
    if (bays_now < 1 || bays_now > 3) return 0;
    return econ::tuning().bay_price[bays_now - 1];  // economy W3: the price list follows the money curve
}

int build_rank(int bays_now) {
    switch (bays_now) {
        case 1: return 2;  // Handy
        case 2: return 3;  // Expert
        case 3: return 4;  // Mekada
        default: return 99;
    }
}

bool build(Mechanic& m) {
    const int price = build_price(full(m));
    if (price <= 0 || m.cash < float(price) || m.skill < build_rank(full(m))) return false;
    m.cash -= float(price);
    ++m.bays;
    ensure(m);
    return true;
}

std::string job_paint_name(const Mechanic& m, const OwnedCar& c) {
    const int b = bay_of(m, c);
    return b <= 0 ? std::string("job") : "job" + std::to_string(b + 1);
}

}  // namespace gh::bays
