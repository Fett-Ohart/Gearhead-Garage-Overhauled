#include "economy.h"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "calendar.h"
#include "jobgen.h"

namespace gh::econ {

Tuning& tuning() {
    static Tuning t;
    return t;
}

float labor(int parts, int bolts, int skill) {
    const Tuning& t = tuning();
    const float secs = float(parts) * t.part_secs + float(bolts) * t.bolt_secs;
    return std::max(t.min_labor, secs / 3600.0f * t.rate[std::clamp(skill, 0, 4)]);
}

float owner_pay(bool owner, float fee) { return owner ? std::round(fee * tuning().owner_pay) : fee; }

std::string dollars(float v) {
    const long n = std::lround(std::fabs(v));
    std::string d = std::to_string(n), out;
    for (size_t i = 0; i < d.size(); ++i) {
        if (i && (d.size() - i) % 3 == 0) out += ',';
        out += d[i];
    }
    return (v < -0.5f ? "-$" : "$") + out;
}

float supplies(float fee) {
    if (fee <= 0) return 0;
    return std::max(1.0f, std::round(fee * tuning().supplies));
}

namespace {
struct Equip { const char* id; const char* name; int cost; };
// Monthly service by equipment id (shop growth E1-E4, the paint booth, the dyno); anything else costs kDefault.
const Equip kEquip[] = {
    {"lift", "Car Lift", 40},          {"lift_2", "Second Lift", 150},  {"air_tools", "Air Tools", 60},
    {"paint_booth", "Paint Booth", 200}, {"parts_washer", "Parts Washer", 40}, {"tire_machine", "Tire Machine", 70},
    {"scan_tool", "Scan Tool", 50}, {"dyno", "Dyno", 250},           {"heavy_bay", "Heavy Bay Lift", 300},
    // shop looks (Shop Plans LOOKS tab): no service, except what runs on power
    {"posters", "Posters", 0},      {"radio", "Radio", 0},           {"floor_paint", "Epoxy Floor", 0},
    {"trophies", "Trophy Cabinet", 0}, {"coffee", "Coffee Maker", 10}, {"fridge", "Fridge", 15},
    {"lights", "More Lights", 20},
};
constexpr int kDefault = 100;
}  // namespace

std::vector<Upkeep> upkeep(const Mechanic& m) {
    std::vector<Upkeep> out;
    for (const auto& u : m.unlocks) {
        if (u.rfind("equip:", 0) != 0) continue;
        const std::string id = u.substr(6);
        Upkeep k{id, id, kDefault};
        for (const auto& e : kEquip)
            if (id == e.id) { k.name = e.name; k.cost = e.cost; }
        if (k.name == id && !k.name.empty()) {  // unknown id: "air_compressor" -> "Air Compressor"
            bool up = true;
            for (char& ch : k.name) {
                if (ch == '_') { ch = ' '; up = true; continue; }
                if (up && ch >= 'a' && ch <= 'z') ch = char(ch - 'a' + 'A');
                up = false;
            }
        }
        if (k.cost > 0) out.push_back(k);  // free looks stay off the bill
    }
    return out;
}

int upkeep_total(const Mechanic& m) {
    int n = 0;
    for (const auto& u : upkeep(m)) n += u.cost;
    return m.owner ? int(std::lround(float(n) * tuning().owner_bills)) : n;
}

int equipment_count(const Mechanic& m) { return int(upkeep(m).size()); }

bool mekada_fee_paid(const Mechanic& m) { return m.stats.count("mekada_fee") > 0; }

float mekada_due_now(const Mechanic& m) { return m.owner ? std::round(tuning().mekada_fee / 4.0f) : tuning().mekada_fee; }

std::string mekada_fee_text(const Mechanic& m) {
    const float fee = tuning().mekada_fee;
    if (!m.owner) return dollars(fee);
    return dollars(fee) + ": " + dollars(mekada_due_now(m)) + " now and three weekly payments of " + dollars(mekada_due_now(m));
}

bool pay_mekada_fee(Mechanic& m) {
    if (mekada_fee_paid(m)) return true;
    const float fee = tuning().mekada_fee, now = mekada_due_now(m);
    if (m.cash < now) return false;
    m.cash -= now;
    m.stats["mekada_fee"] = fee;
    if (fee > now) m.stats["mekada_owed"] = fee - now;  // F5: Owner pays the rest weekly with the rent
    m.stats["spent"] += now;
    book(m, "Mekada Certification", -now);
    return true;
}

void note_repair(Mechanic& m, int part) {
    if (m.sandbox) return;
    if (!m.money.is_object()) m.money = nlohmann::json::object();
    auto& r = m.money["repaired"];
    if (!r.is_array()) r = nlohmann::json::array();
    for (const auto& x : r)
        if (x.get<int>() == part) return;
    r.push_back(part);
}

float comeback_chance(const Mechanic& m, int rebuilt_parts) {
    if (rebuilt_parts <= 0) return 0;
    const float each = 0.03f - 0.005f * float(std::clamp(m.skill, 0, 4));  // 3% a rebuilt part for a Rookie, 1% for Mekada
    return std::min(0.3f, each * float(rebuilt_parts));
}

bool after_job(Mechanic& m, const Job& j, const CarDef& def, float roll, float roll2) {
    std::vector<int> rebuilt;
    if (m.money.is_object() && m.money.contains("repaired") && m.money["repaired"].is_array())
        for (const auto& x : m.money["repaired"])
            for (const auto& q : j.start)
                if (q.type == 0 && q.subject == x.get<int>() && def.part(q.subject)) rebuilt.push_back(q.subject);
    if (m.money.is_object()) m.money.erase("repaired");
    if (m.sandbox || rebuilt.empty() || roll >= comeback_chance(m, int(rebuilt.size()))) return false;
    const int part = rebuilt[std::min(rebuilt.size() - 1, size_t(roll2 * float(rebuilt.size())))];
    auto& list = m.money["comebacks"];
    if (!list.is_array()) list = nlohmann::json::array();
    if (list.size() >= 3) return false;  // never a pile of them
    nlohmann::json c{{"car", j.car_id}, {"part", part}, {"name", def.part(part)->name},
                     {"due", cal::day(m) + 7 + int(roll2 * 14.0f)}, {"images", j.images}, {"fee", j.fee}};
    list.push_back(c);
    m.stats["comebacks_set"] += 1;
    return true;
}

std::optional<Comeback> take_due(Mechanic& m) {
    if (!m.money.is_object() || !m.money.contains("comebacks") || !m.money["comebacks"].is_array()) return std::nullopt;
    auto& list = m.money["comebacks"];
    const int today = cal::day(m);
    for (size_t i = 0; i < list.size(); ++i) {
        const auto& c = list[i];
        if (c.value("due", 0) > today) continue;
        Comeback out;
        out.car_id = c.value("car", -1);
        out.part = c.value("part", -1);
        out.part_name = c.value("name", "");
        out.due_day = c.value("due", 0);
        out.fee = c.value("fee", 0.0f);
        if (c.contains("images") && c["images"].is_array())
            for (const auto& im : c["images"]) out.images.push_back(im.get<std::string>());
        list.erase(list.begin() + long(i));
        return out;
    }
    return std::nullopt;
}

Job comeback_job(const Comeback& c, const CarDef& def, float roll) {
    Job job;
    job.id = kRandomJobId;
    job.car_id = c.car_id;
    job.fee = 0;
    job.start.push_back({0, c.part, 0});
    job.complete.push_back({1, 0, 3});
    job.images = c.images;
    std::string part = c.part_name;
    for (char& ch : part) ch = char(std::tolower(static_cast<unsigned char>(ch)));
    static const char* asks[] = {
        "You worked on my %v a few weeks back, and the %p you rebuilt has given out already. That's on you, right?",
        "Remember my %v? The %p you fixed up didn't last. I'd like it done right this time, no charge.",
        "The %p on my %v is gone again. You did it not long ago, so I figure it's under warranty.",
    };
    std::string ask = asks[std::min(2, int(roll * 3.0f))];
    auto put = [&](const std::string& key, const std::string& v) {
        for (size_t at; (at = ask.find(key)) != std::string::npos;) ask.replace(at, key.size(), v);
    };
    std::string v = def.name.empty() ? std::string("car") : def.name;
    put("%v", def.kind == VehicleKind::bike ? std::string("bike") : v);
    put("%p", part);
    job.phases.push_back({0, ask, 0});
    const float refund = std::round(c.fee * tuning().comeback_refund);
    job.phases.push_back({1, "A comeback: your " + part + " gave out. Fit a good one. There's no fee this time" +
                                 (refund > 0 ? ", and $" + std::to_string(int(refund)) + " back off the first bill for the trouble." : std::string(".")), 0});
    job.phases.push_back({2, "That's more like it. Thanks for standing behind your work.", 1});
    job.talk = nlohmann::json::object();
    job.talk["comeback"] = c.part_name;
    if (refund > 0) job.talk["refund"] = refund;
    return job;
}

bool is_comeback(const Job& j) { return j.talk.is_object() && j.talk.contains("comeback"); }

namespace {
constexpr int kKeepWeeks = 8;
int week_of(const Mechanic& m) { return (std::max(1, cal::day(m)) - 1) / cal::kWeekDays + 1; }
// `before`: the cash before the entry being booked (the cash has already moved when book() runs).
nlohmann::json& this_week(Mechanic& m, float before) {
    if (!m.money.is_object()) m.money = nlohmann::json::object();
    auto& weeks = m.money["weeks"];
    if (!weeks.is_array()) weeks = nlohmann::json::array();
    const int w = week_of(m);
    if (weeks.empty() || weeks.back().value("week", 0) != w) {
        if (!weeks.empty()) weeks.back()["end"] = before;  // the roll is lazy: last week closes at the first entry of this one
        weeks.push_back({{"week", w}, {"start", before}, {"lines", nlohmann::json::object()}});
        while (weeks.size() > size_t(kKeepWeeks)) weeks.erase(weeks.begin());
    }
    return weeks.back();
}
}  // namespace

void book(Mechanic& m, const char* what, float amount) {
    if (m.sandbox) return;
    nlohmann::json& w = this_week(m, m.cash - amount);
    if (amount == 0) return;
    auto& l = w["lines"];
    l[what] = l.value(what, 0.0f) + amount;
}

std::vector<WeekSheet> sheets(const Mechanic& m) {
    std::vector<WeekSheet> out;
    if (!m.money.is_object() || !m.money.contains("weeks") || !m.money["weeks"].is_array()) return out;
    const auto& weeks = m.money["weeks"];
    for (size_t i = weeks.size(); i-- > 0;) {
        const auto& w = weeks[i];
        WeekSheet s;
        s.week = w.value("week", 0);
        const float start = w.value("start", 0.0f);
        const float end = i + 1 == weeks.size() ? m.cash : w.value("end", start);
        float booked = 0;
        if (w.contains("lines") && w["lines"].is_object())
            for (const auto& [k, v] : w["lines"].items()) {
                const float a = v.get<float>();
                if (std::fabs(a) < 0.5f) continue;
                booked += a;
                (a > 0 ? s.in : s.out).push_back({k, a});
            }
        const float other = end - start - booked;
        if (std::fabs(other) >= 1) (other > 0 ? s.in : s.out).push_back({line::other, other});
        auto big = [](const auto& a, const auto& b) { return std::fabs(a.second) > std::fabs(b.second); };
        std::sort(s.in.begin(), s.in.end(), big);
        std::sort(s.out.begin(), s.out.end(), big);
        s.net = end - start;
        out.push_back(std::move(s));
    }
    return out;
}

}  // namespace gh::econ
