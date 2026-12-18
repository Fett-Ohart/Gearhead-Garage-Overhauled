#include "bills.h"

#include "locations.h"
#include "haul.h"

#include <algorithm>
#include <cmath>
#include <string>

#include "calendar.h"
#include "economy.h"
#include "shopbays.h"
#include "storeroom.h"

namespace gh::bills {

namespace {
std::string dollars(float v) {
    const long n = std::lround(v);
    std::string s = std::to_string(n), out;
    for (size_t i = 0; i < s.size(); ++i) {
        if (i && (s.size() - i) % 3 == 0) out += ',';
        out += s[i];
    }
    return "$" + out;
}
void reset_late(ShopBills& b) {
    b.owed = 0;
    b.late_since = 0;
    b.fee_charged = b.power_cut = b.seized = b.meeting = false;
}
}  // namespace

Costs costs(const Mechanic& m) {
    // Economy X1: both weekly, growing with your rank (a better street), your bays and the equipment on the power.
    const econ::Tuning& t = econ::tuning();
    const int extra = std::max(0, bays::full(m) - 1), rank = std::clamp(m.skill, 0, 4);
    const bool bike = bays::has_bike_bay(m);  // shop growth G9: the bike side bay runs at half a full bay's bills
    Costs c{t.power[rank] + t.power_bay * extra + (bike ? t.power_bay / 2 : 0) + t.power_equip * econ::equipment_count(m),
            t.rent[rank] + t.rent_bay * extra + (bike ? t.rent_bay / 2 : 0)};
    for (const auto& s : m.staff)  // F4: insurance and tools for each hire in your bays
        if (s.role == StaffRole::crew) c.rent += t.crew_week;
    if (m.owner) {
        c.power = int(std::lround(float(c.power) * t.owner_bills));
        c.rent = int(std::lround(float(c.rent) * t.owner_bills));
    }
    return c;
}

bool power_on(const Mechanic& m) { return !m.bills.power_cut; }
float owed(const Mechanic& m) { return m.bills.owed; }

std::vector<Event> settle(Mechanic& m) {
    std::vector<Event> out;
    ShopBills& b = m.bills;
    if (b.owed <= 0 || m.cash < b.owed) return out;
    m.cash -= b.owed;
    m.stats["bills_paid"] += b.owed;
    econ::book(m, econ::line::bills, -b.owed);
    const bool was_cut = b.power_cut;
    out.push_back({Kind::paid_up, "Bills Paid", "You're all paid up. " + dollars(b.owed) + " went to the power company and the landlord.", b.owed});
    reset_late(b);
    if (was_cut) out.push_back({Kind::power_back, "Power's Back", "The lights are back on in the shop."});
    return out;
}

std::vector<Event> day(Mechanic& m, int d, bool chapter1_done, bool mid_job) {
    std::vector<Event> out;
    if (m.sandbox || m.bills.over) return out;
    ShopBills& b = m.bills;
    auto ev = settle(m);
    out.insert(out.end(), ev.begin(), ev.end());
    const Costs c = costs(m);
    auto due = [&](int amount, const char* what) {
        if (m.cash >= float(amount) && b.owed <= 0) {
            m.cash -= float(amount);
            m.stats["bills_paid"] += float(amount);
            econ::book(m, std::string(what) == "Equipment Service" ? econ::line::upkeep : std::string(what) == "Mekada Fee" ? "Mekada Certification" : econ::line::bills, -float(amount));
            out.push_back({Kind::paid, what, std::string(what) + ": " + dollars(float(amount)) + " paid.", float(amount)});
            return;
        }
        b.owed += float(amount);
        if (b.late_since == 0) {
            b.late_since = d;
            out.push_back({Kind::late_notice, "Late Notice",
                           std::string("The ") + (std::string(what) == "Rent" ? "rent" : std::string(what) == "Power" ? "power bill" : std::string(what) == "Mekada Fee" ? "Mekada payment" : "equipment service") + " is due and you're short. You owe " +
                               dollars(b.owed) + ". It gets paid by itself once the cash is there. After a week there's a late fee.",
                           b.owed});
        }
    };
    if (d > 1 && cal::weekday(d) == 1) due(c.power, "Power");
    if (d > 1 && cal::weekday(d) == 4) due(c.rent, "Rent");
    if (auto it = m.stats.find("mekada_owed"); it != m.stats.end() && it->second > 0.5 && d > 1 && cal::weekday(d) == 4) {  // F5
        const float part = std::min(float(it->second), econ::mekada_due_now(m));
        it->second -= part;
        due(int(std::lround(part)), "Mekada Fee");
    }
    if (const int up = econ::upkeep_total(m); up > 0 && d > 1 && (d - 1) % cal::kMonthDays == 0) due(up, "Equipment Service");
    if (b.owed <= 0) return out;
    const int late = d - b.late_since;
    if (late >= kGraceDays && !b.fee_charged) {
        b.fee_charged = true;
        const float fee = std::round(b.owed * kLateFee);
        b.owed += fee;
        out.push_back({Kind::late_fee, "Late Fee", "A week late: " + dollars(fee) + " added. You owe " + dollars(b.owed) + ".", fee});
        b.power_cut = true;
        out.push_back({Kind::power_cut, "Power Cut",
                       "The power company has cut you off. Powered tools are dead until the bill is paid. Hand tools still work."});
    }
    if (!chapter1_done) return out;  // nothing worse while you're still learning the trade
    if (late >= kSeizeDays && !b.seized) {
        b.seized = true;
        out.push_back({Kind::seize_car, "The Bank", "", 0});
    }
    if (late >= kMeetingDays && !b.meeting) {
        b.meeting = true;
        out.push_back({Kind::bank_meeting, "The Bank",
                       "The bank manager wants a word. You owe " + dollars(b.owed) +
                           ". Pay it within the week, or the shop goes under. Selling a car or two would do it."});
    }
    if (late >= kBrokeDays && !mid_job) {
        if (!m.owner) out.push_back({Kind::fresh_start, "Closed Down", ""});
        else if (!b.last_chance_used) out.push_back({Kind::last_chance, "One Last Chance", ""});
        else out.push_back({Kind::sell_off, "The Bank", ""});
    }
    return out;
}

std::vector<Event> charge(Mechanic& m, int d, float amount, const std::string& what) {
    std::vector<Event> out;
    amount = std::round(amount);
    if (m.sandbox || m.bills.over || amount <= 0) return out;
    ShopBills& b = m.bills;
    if (m.cash >= amount && b.owed <= 0) {
        m.cash -= amount;
        m.stats["bills_paid"] += amount;
        out.push_back({Kind::paid, what, what + ": " + dollars(amount) + " paid.", amount});
        return out;
    }
    b.owed += amount;
    if (b.late_since == 0) {
        b.late_since = d;
        out.push_back({Kind::late_notice, "Late Notice",
                       what + " is due and you're short. You owe " + dollars(b.owed) + ". It gets paid by itself once the cash is there. After a week there's a late fee.",
                       b.owed});
    }
    return out;
}

float on_fee(Mechanic& m, float& fee) {
    ShopBills& b = m.bills;
    if (b.loan <= 0 || fee <= 0) return 0;
    const float take = std::min(b.loan, std::round(fee * kLoanShare));
    fee -= take;
    b.loan -= take;
    if (b.loan < 1) b.loan = 0;
    return take;
}

void seized(Mechanic& m, float value) {
    ShopBills& b = m.bills;
    const float to_debt = std::min(value, b.owed);
    b.owed -= to_debt;
    m.cash += value - to_debt;
    if (b.owed < 1) reset_late(b);
}

void fresh_start(Mechanic& m) {
    m.cars.clear();  // the lot, the bays, the customers' cars: gone with the shop
    m.bays = 1;
    m.bay = 0;
    m.bike_bay = -1;
    m.bay_jobs.clear();
    m.job = -1;
    m.random_job = nullptr;
    m.job_start_bin.clear();
    storeroom::clear_job_tags(m);  // no job is open anywhere now: the parts held for them are free to sell
    m.cash = 1000;
    m.lot_spaces = 0;
    locs::lose_all(m);  // the extra shops go with the rest
    haul::set_trips(m, {});  // and the loads on the road with the rigs the bank took
    reset_late(m.bills);
    m.bills.loan = 0;
    ++m.bills.fresh_starts;
    m.stats["fresh_starts"] += 1;
}

float sell_newest_bay(Mechanic& m) {
    if (m.bays <= 1 || m.bay == m.bays - 1) return 0;
    const int gone = m.bays - 1;
    const float money = bays::sell_value(m, gone);
    m.cash += money;
    for (auto it = m.cars.begin(); it != m.cars.end();) {
        if (it->parked_bay == gone) {
            if (it->job_car) { it = m.cars.erase(it); continue; }
            it->parked_bay = -1;  // out to the lot
        }
        ++it;
    }
    if (m.bike_bay == gone) m.bike_bay = -1;
    --m.bays;
    m.bay_jobs.resize(size_t(m.bays));
    return money;
}

bool cover_debt(Mechanic& m) {
    ShopBills& b = m.bills;
    if (m.cash < b.owed) return false;
    m.cash -= b.owed;
    m.stats["bills_paid"] += b.owed;
    reset_late(b);
    return true;
}

void last_chance(Mechanic& m) {
    ShopBills& b = m.bills;
    const Costs c = costs(m);
    if (locs::count(m) > 0) locs::sell_newest(m, m.cal_day);  // L14: the newest extra shop goes first, before your bays
    else sell_newest_bay(m);
    const float loan = float(2 * 4 * (c.power + c.rent) + 1000)  /* about two months of bills */;
    m.cash += loan;
    b.loan += loan;
    b.last_chance_used = true;
    const float pay = std::min(m.cash, b.owed);
    m.cash -= pay;
    reset_late(b);
    m.stats["last_chance"] = 1;
}

}  // namespace gh::bills
