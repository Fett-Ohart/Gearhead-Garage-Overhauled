#include "career.h"
#include "catalog.h"
#include "rarehires.h"

#include "autoparts.h"
#include "ranks.h"

#include "economy.h"
#include "carlook.h"
#include "styleunlock.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>

#include "kinds.h"
#include "jobgen.h"
#include "paintunlock.h"
#include "painttex.h"
#include "upgrades.h"

namespace gh {

namespace {

bool range_done(const Mechanic& m, const std::vector<Job>& jobs, int first, int last) {
    for (const auto& j : jobs)
        if (story_slot(j) >= first && story_slot(j) <= last && !j.special && !m.job_done(j.id)) return false;
    return true;
}

}  // namespace

int story_slot(const Job& j) { return j.after >= 0 ? j.after : j.id; }

bool story_range_done(const Mechanic& m, const std::vector<Job>& jobs, int first, int last) { return range_done(m, jobs, first, last); }

bool chapter1_done(const Mechanic& m, const std::vector<Job>& jobs) { return range_done(m, jobs, 0, kChapter2First - 1); }

bool act_done(const Mechanic& m, const std::vector<Job>& jobs, int act) {
    if (act < 0 || act >= int(kActs.size())) return false;
    return range_done(m, jobs, kActs[size_t(act)].first, kActs[size_t(act)].last);
}

std::array<bool, 5> enhanced_levels(const Mechanic& m, const std::vector<Job>& jobs) {
    auto r = base_levels(m, jobs);
    for (int n = 2; n <= 4; ++n) r[size_t(n)] = r[size_t(n)] && (m.sandbox || ranks::test_passed(m, n));
    return r;
}

int rank_test_due(const Mechanic& m, const std::vector<Job>& jobs) {
    if (m.sandbox) return -1;
    const int n = m.skill + 1;
    if (n < 2 || n > 4 || ranks::test_passed(m, n) || !ranks::test_ready(m)) return -1;
    return base_levels(m, jobs)[size_t(n)] ? n : -1;
}

std::array<bool, 5> base_levels(const Mechanic& m, const std::vector<Job>& jobs) {
    const int story = m.completed_job_count();
    std::array<bool, 5> r{};
    r[1] = story >= 9;
    r[2] = story >= 20 && m.cash >= econ::tuning().hold_handy && m.random_done >= 5;
    r[3] = chapter1_done(m, jobs) && act_done(m, jobs, 0) && act_done(m, jobs, 1) && m.cash >= econ::tuning().hold_expert && m.random_done >= 15;
    r[4] = mekada_test_ready(m, jobs) && econ::mekada_fee_paid(m);  // economy W2: a fee paid, not $100,000 held
    return r;
}

bool mekada_test_ready(const Mechanic& m, const std::vector<Job>& jobs) {
    return m.skill == 3 && act_done(m, jobs, 2) && act_done(m, jobs, 3) && m.random_done >= 30;
}

std::optional<std::string> check_skill_enhanced(Mechanic& m, const std::vector<Job>& jobs) {
    return m.advance_skill(enhanced_levels(m, jobs));
}

float work_time_scale(const CarDef& def) {
    int bolts = 0;
    for (const auto& p : def.parts)
        if (!p.custom) bolts += int(p.bolts.size());
    return std::clamp(float(bolts) / 73.0f, 1.0f, 4.0f);
}

namespace {
JobTimers g_job_timers = JobTimers::normal;
int relaxed_minutes(int minutes) { return std::max(5, int(std::lround(float(minutes) * 1.5f / 5.0f)) * 5); }
}  // namespace

JobTimers job_timers_from(const std::string& setting) {
    return setting == "relaxed" ? JobTimers::relaxed : setting == "off" ? JobTimers::off : JobTimers::normal;
}
void set_job_timers(JobTimers t) { g_job_timers = t; }
JobTimers job_timers() { return g_job_timers; }
float auction_pace() { return g_job_timers == JobTimers::normal ? 1.0f : 1.5f; }

int job_minutes(int minutes, const CarDef* def) {
    int out = def ? std::max(5, int(std::lround(float(minutes) * work_time_scale(*def) / 5.0f)) * 5) : minutes;
    if (g_job_timers == JobTimers::relaxed) out = relaxed_minutes(out);
    return out;
}

int deadline_minutes(const Job& j, const Job::Extra& e) {
    if (e.kind != Job::Extra::deadline) return 0;
    if (j.id == kRandomJobId) return e.minutes;  // set when the job was made
    if (g_job_timers == JobTimers::off) return 0;
    return g_job_timers == JobTimers::relaxed ? relaxed_minutes(e.minutes) : e.minutes;
}

float story_fee(const Job& j, bool enhanced, bool owner) {
    if (enhanced && j.id == 80 && j.fee > 4000.0f) return econ::owner_pay(owner, 4000.0f);  // the Fairmont: $12,555 in the original
    return enhanced ? econ::owner_pay(owner, j.fee) : j.fee;
}

int story_gap(const Mechanic& m, const Job& next) {
    if (m.completed_job_count() < 3) return 0;
    if (next.after >= 0 || holiday_job(next.id)) return 1;  // a customer sent over by the last one, or a holiday arc (short
                                                          // seasons): comes after one random job
    const float r = std::clamp(m.story_roll, 0.0f, 0.999f);
    return next.id < kChapter2First ? 1 + int(r * 2.0f) : 2 + int(r * 3.0f);
}

bool story_ready(const Mechanic& m, const Job& next) { return m.random_since_story >= story_gap(m, next); }

void count_job(Mechanic& m, bool random_job, float roll, bool special) {
    ++m.jobs_since_car;
    if (special) {  // takes a random customer's place: counts like one for the story gaps and skill goals
        m.jobs_since_special = 0;
        ++m.random_done;
        ++m.random_since_story;
    } else if (random_job) {
        ++m.jobs_since_special;
        ++m.random_done;
        ++m.random_since_story;
    } else {
        m.random_since_story = 0;
        m.story_roll = roll;
    }
}

const char* paint_name(int index) {
    static const char* names[27] = {"Black", "Midnight Blue", "Royal Blue", "Rust Brown", "Plum", "Violet", "Brick Red",
        "Raspberry", "Orchid", "Orange", "Dusty Rose", "Lilac", "Olive", "Gray", "Periwinkle", "Forest Green", "Teal",
        "Sky Blue", "Green", "Sea Green", "Aqua", "Lime", "Mint", "Ice Blue", "Yellow", "Cream", "White"};
    if (index >= 27 && size_t(index - 27) < extra_paints().size()) return extra_paints()[size_t(index - 27)].name;
    return index >= 0 && index < 27 ? names[index] : "";
}

std::string job_rules(const Job& j) {
    std::string out;
    auto add = [&](const std::string& s) { out += (out.empty() ? "" : " ") + s; };
    if (*paint_name(j.paint)) add(std::string("Paint: the whole car ") + paint_name(j.paint) + ".");
    if (j.budget > 0) {
        char b[64];
        std::snprintf(b, sizeof b, "Budget: $%.0f.", double(j.budget));
        add(b);
    }
    static const char* tabs[4] = {"", "Engine", "Body", "Running Gear"};
    std::vector<std::string> open;
    for (int t = 1; t <= 3; ++t) if (j.legal[size_t(t)]) open.push_back(tabs[t]);
    if (!open.empty() && open.size() < 3) add(open.size() == 1 ? open[0] + " only." : open[0] + " and " + open[1] + " only.");
    return out;
}

bool over_budget(const Job& j, float spent) { return j.budget > 0 && spent > j.budget + 0.5f; }

bool story_car_due(const Mechanic& m, const Job& j, float roll) {
    if (!j.reward_car) return false;
    if (j.id == kFinaleJob && m.reward_cars == 0) return true;  // everyone gets at least one
    return m.jobs_since_car >= kCarCooldown && m.story_cars < kStoryCarMax && roll < 0.25f;
}

bool special_due(const Mechanic& m, float roll) {
    if (rarehires::truck_open(m) && m.jobs_since_special >= 2) return true;  // N3: Roy's truck comes in soon
    const int odds = m.chapter5_opened ? kSpecialOddsLate : kSpecialOdds;  // C2: more often late in the career
    return m.skill >= 2 && m.jobs_since_special >= kSpecialGap && roll < 1.0f / float(odds);
}

const std::vector<SecretCustomer>& secret_customers() {
    static const std::vector<SecretCustomer> v = {
        {320, "Swap Meet Sal", "Trade with 10 customers"},
        {321, "Night Shift Dusty", "Work 15 big rig jobs"},
        {322, "Lucky Lou", "A crew flip makes a big score"},
        {323, "Ash", "Bring a traded junk chassis back to 100%"},
        {324, "Mrs. Delgado", "Finish 250 random jobs"},
    };
    return v;
}
bool secret_customer(int id) {
    for (const auto& s : secret_customers()) if (s.id == id) return true;
    return false;
}
bool secret_customer_open(int id, const Mechanic& m) {
    if (m.sandbox) return true;
    auto st = [&](const char* k) { auto it = m.stats.find(k); return it == m.stats.end() ? 0.0 : double(it->second); };
    switch (id) {
        case 320: return st("trades") >= 10;
        case 321: return st("rig_jobs") >= 15;
        case 322: return st("flip_big_score") >= 1;
        case 323: return st("phoenix") >= 1;
        case 324: return m.random_done >= 250;
        case rarehires::kTruckJob: return rarehires::truck_open(m);  // N3: only once Roy turns up
        default: return true;  // not a secret customer
    }
}
std::string secret_customer_line(const Mechanic& m) {
    int met = 0;
    for (const auto& s : secret_customers()) met += m.job_done(s.id) ? 1 : 0;
    const int n = int(secret_customers().size());
    return "Secret customer " + std::to_string(met) + " of " + std::to_string(n) + " met, " + std::to_string(n - met) + " left.";
}

const Job* pick_special(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars, float roll) {
    std::vector<const Job*> left;
    for (const auto& j : jobs)
        if (j.special && !m.job_done(j.id) && secret_customer_open(j.id, m) && find_car(cars, j.car_id) && (!chapter5_special(j.id) || m.chapter5_opened) &&
            (j.needs < 0 || m.job_done(j.needs)) && m.skill >= j.min_skill &&
            (j.months.empty() || pick_month() <= 0 || std::find(j.months.begin(), j.months.end(), pick_month()) != j.months.end()))
            left.push_back(&j);  // month 0 = no clock set (tests, Original): any month
    if (left.empty()) return nullptr;
    for (const Job* j : left) if (j->id == rarehires::kTruckJob) return j;  // Roy doesn't wait behind the others
    // C2 (economy audit): a story already started (Farmer Earl's tractors...) goes on first, so chains get finished
    std::vector<const Job*> next_step;
    for (const Job* j : left) if (j->needs >= 0) next_step.push_back(j);
    if (!next_step.empty() && roll < 0.6f) {  // usually, not always: seasonal and other customers still get a turn
        const float r = roll / 0.6f;
        return next_step[std::min(next_step.size() - 1, size_t(r * float(next_step.size())))];
    }
    const float r = next_step.empty() ? roll : (roll - 0.6f) / 0.4f;
    return left[std::min(left.size() - 1, size_t(r * float(left.size())))];
}

bool random_car_due(const Mechanic& m, float roll) { return m.skill >= 2 && m.jobs_since_car >= kCarCooldown && roll < 1.0f / 150.0f; }

std::string car_offer_text(const std::string& car_name, float fee, float roll) {
    static const char* why[5] = {
        "Money's tight this month. My old %s has been sitting behind the barn for years.",
        "We're moving across the country and can't take both cars. There's my old %s.",
        "I'm clearing out my late uncle's garage. His %s would get a better home with you than at the scrapyard.",
        "My wife says it's the car or me. The %s has to go.",
        "You fixed this one so well I'm keeping it. That leaves my old %s with nowhere to go.",
    };
    char b[512];
    std::snprintf(b, sizeof b, why[std::clamp(int(roll * 5.0f), 0, 4)], car_name.c_str());
    char q[160];
    std::snprintf(q, sizeof q, " Would you take it instead of the $%.0f? Yes for the car, No for the cash.", double(fee));
    return std::string(b) + q;
}

std::vector<const CarInfo*> random_job_pool(const std::vector<CarInfo>& cars, int skill, bool enhanced, bool december) {
    std::vector<const CarInfo*> pool;
    for (const auto& ci : cars) {
        if (ci.min_skill > skill) continue;
        if (!enhanced && !original_vehicle(ci)) continue;  // own cars, bikes, the 2000s cars: Enhanced only
        if (enhanced && ci.id == kSantaCarId && !december) continue;  // Santa's Sleigh: December only
        pool.push_back(&ci);
    }
    return pool;
}

std::vector<const CarInfo*> auction_pool(const std::vector<CarInfo>& cars, int skill, bool enhanced) {
    std::vector<const CarInfo*> pool;
    for (const auto& ci : cars)
        if (ci.min_skill <= skill && (enhanced || original_vehicle(ci))) pool.push_back(&ci);
    return pool;
}

int pick_reward_car(const std::vector<CarInfo>& cars, const Mechanic& m, float roll, float kind_roll) {
    std::vector<const CarInfo*> fresh, all;
    for (const auto& c : cars) {
        all.push_back(&c);
        bool owned = false;
        for (const auto& o : m.cars) owned |= !o.job_car && o.car_id == c.id;
        if (!owned) fresh.push_back(&c);
    }
    const auto& pool = fresh.empty() ? all : fresh;
    if (pool.empty()) return -1;
    if (kind_roll >= 0) return pick_vehicle(pool, kind_roll, roll)->id;
    return pool[std::min(pool.size() - 1, size_t(std::clamp(roll, 0.0f, 0.999f) * float(pool.size())))]->id;
}

int worn_for_condition(const Auto& car) {
    const auto parts = car.fitted();
    if (parts.empty()) return 0;
    float sum = 0;
    for (const auto& f : parts) sum += float(std::max(0, f.condition));
    const float avg = sum / float(parts.size());
    return avg >= 2.95f ? 0 : avg >= 2.2f ? 1 : avg >= 1.6f ? 2 : 3;
}

float paint_value_factor(int worn) {
    static const float f[4] = {1.0f, 0.96f, 0.92f, 0.88f};
    return f[std::clamp(worn, 0, 3)];
}

int random_arrival_worn(float roll, float winter) {
    const float k = 1.0f + 1.5f * std::clamp(winter, 0.0f, 1.0f);  // B4: salted winter roads rust more of them
    return roll < 0.02f * k ? 3 : roll < 0.07f * k ? 2 : roll < 0.15f * k ? 1 : 0;
}

int give_kit_parts(Mechanic& m, const std::function<const CarDef*(int car_id)>& def_of) {
    int changed = 0;
    for (auto& c : m.cars) {
        if (c.kit) continue;
        const CarDef* def = def_of(c.car_id);
        if (!def || !has_kit(*def)) continue;
        Auto a(*def);
        std::vector<FittedPart> fitted;
        for (const auto& p : c.parts) fitted.push_back({p.id, p.condition, p.bolted, p.wiggle, p.bolts_out, p.size, p.wide, p.lib});
        a.set_fitted(fitted);
        if (a.fit_missing_kit(3) > 0) ++changed;
        for (const auto& f : a.fitted())
            if (std::none_of(c.parts.begin(), c.parts.end(), [&](const OwnedPart& p) { return p.id == f.id; }))
                c.parts.push_back({f.id, c.car_id, f.condition, f.wiggle, true, 0});
        c.kit = true;
    }
    return changed;
}

void reward_condition(Auto& car, const std::function<float()>& rnd) {
    car.fill_stock(3);
    if (rnd() < 1.0f / 200.0f) return;  // a lucky one: fully repaired
    std::vector<FittedPart> parts = car.fitted();
    int sum = 0;
    for (auto& f : parts) {
        const float r = rnd();
        f.condition = r < 0.1f ? 0 : r < 0.5f ? 1 : r < 0.9f ? 2 : 3;
        sum += f.condition;
    }
    // Never a total wreck: lift the worst parts until the car averages at least "worn".
    for (size_t i = 0; !parts.empty() && sum < int(parts.size()) && i < parts.size() * 3; ++i) {
        auto& f = parts[i % parts.size()];
        if (f.condition < 2) { ++f.condition; ++sum; }
    }
    car.set_fitted(parts);
}

namespace {

std::string part_name(const CarDef& def, int id) {
    const PartDef* d = def.part(id);
    if (!d) return "part";
    std::string n;  // single spaces in what the customer says (the Econoline's "Tailgate  Right Door")
    for (char c : d->name)
        if (c != ' ' || (!n.empty() && n.back() != ' ')) n += c;
    while (!n.empty() && n.back() == ' ') n.pop_back();
    return n;
}

std::string decal_name(const std::vector<DecalDef>& decals, int id) {
    const DecalDef* d = find_decal(decals, id);
    return d ? d->name : std::string("sticker");
}

// "Chrome 5-Spoke" -> "Chrome 5-Spoke rims", "Wire Rim" -> "Wire rims", "Whitewall Tire" -> "Whitewall tires".
std::string plural(std::string name, const char* noun) {
    for (const char* end : {" Rim", " Tyre", " Tire"})
        if (name.size() > std::strlen(end) && name.compare(name.size() - std::strlen(end), std::strlen(end), end) == 0) {
            name.resize(name.size() - std::strlen(end));
            break;
        }
    return name + " " + noun;
}

// The rim and tire styles of a wheels extra (the first wheel's), "" when there are none.
std::pair<std::string, std::string> wheel_styles(const Job::Extra& e, const CarDef& def) {
    std::string rim, tire;
    for (int id : e.parts) {
        const PartDef* d = def.part(id);
        if (!d) continue;
        const bool is_tyre = !d->attach_dep.empty() && def.part(d->attach_dep[0]) && def.part(d->attach_dep[0])->custom;
        (is_tyre ? tire : rim) = without_position(d->name);
        if (!rim.empty() && !tire.empty()) break;
    }
    return {rim, tire};
}

std::string wheels_label(const Job::Extra& e, const CarDef& def) {
    if (!e.parts.empty() && def.part(e.parts[0]) && def.part(e.parts[0])->name.find(" Winter Wheel") != std::string::npos)
        return "Winter wheels all around";  // a semi's or RV's set
    const auto [rim, tire] = wheel_styles(e, def);
    if (rim.empty() || tire.empty()) return "New rims and tires all around";
    return plural(rim, "rims") + " with " + plural(tire, "tires") + " all around";
}

std::string extra_label(const Job::Extra& e, const CarDef& def, const std::vector<DecalDef>& decals) {
    char b[160];
    switch (e.kind) {
        case Job::Extra::decal:
            return decal_name(decals, e.a) + " sticker" + (e.b >= 0 ? " on the " + part_name(def, e.b) : std::string());
        case Job::Extra::paint: {
            std::string t = std::string("Paint the whole car ") + paint_name(e.a);
            if (e.b > 0) t += std::string(", ") + finish_label(e.b);
            if (e.style >= 0) t += std::string(", with ") + PaintTex::style_name(PaintTex::Style(e.style));
            return t;
        }
        case Job::Extra::upgrade:
            if (!e.parts.empty()) return "Fit the " + package_name(e.b);  // K1
            return "Fit the " + part_name(def, e.a);
        case Job::Extra::remove: return "Take off the " + part_name(def, e.a);
        case Job::Extra::deadline:
            std::snprintf(b, sizeof b, "Back within %d minutes for a $%.0f tip", e.minutes, double(e.pay));
            return b;
        case Job::Extra::rusty: return "Rusty paint for the rat rod look";
        case Job::Extra::inside: return std::string("Interior in ") + paint_name(e.a);
        case Job::Extra::wheels: return wheels_label(e, def);
        case Job::Extra::perf:
            if (e.a == 1) std::snprintf(b, sizeof b, "Handling %s stars or better", stars_text(e.b).c_str());
            else std::snprintf(b, sizeof b, "At least %d horsepower (dyno tip)", e.b);
            return b;
    }
    return {};
}

}  // namespace

std::string extra_text(const Job::Extra& e, const CarDef& def, const std::vector<DecalDef>& decals) { return extra_label(e, def, decals); }

namespace { constexpr size_t kMaxRequest = 320; }

std::string bike_upgrade_line(const std::string& part, const std::function<float()>& rnd) {
    auto has = [&](const char* w) { return part.find(w) != std::string::npos; };
    const bool many = !part.empty() && part.back() == 's';
    const std::string it = "the " + part;
    if (has("Pipe") || has("Exhaust") || has("Muffler") || has("Chamber") || has("Silencer"))
        return rnd() < 0.5f ? "And put " + it + " on it. I want them to hear me coming a mile away."
                            : "Loud pipes save lives, man. Put " + it + " on it.";
    if (has("Solo Seat") || has("Bum-Stop") || has("Ape Hanger") || has("Sissy Bar") || has("Springer"))
        return "I'm going for the bobber look. Put " + it + " on it.";
    if (has("Clip-on") || has("Rearset") || has("Damper") || has("Slider") || has("Fender Eliminator") || has("Tail Tidy") || has("Sport Tire") || has("Sport Tyre") ||
        has("Screen") || has("Fairing"))
        return "I've got a track day coming up. Put " + it + " on it.";
    if (has("Chrome"))
        return "Chrome it! Put " + it + " on.";
    if (has("Saddlebag") || has("Pannier") || has("Windshield") || has("Rack"))
        return "I'm riding to the coast this summer. Put " + it + " on it.";
    return many ? "And put " + it + " on it. I've always wanted some." : "And put " + it + " on it. I've always wanted one.";
}

// ATVs, side-by-sides and karts (Enhanced): what their customers say when they want an upgrade.
std::string offroad_upgrade_line(const std::string& part, const std::string& noun, const std::function<float()>& rnd) {
    auto has = [&](const char* w) { return part.find(w) != std::string::npos; };
    const bool many = !part.empty() && part.back() == 's';
    const std::string it = "the " + part;
    if (has("Winch")) return "I keep getting stuck down by the creek. Put " + it + " on it.";
    if (has("Plow")) return "Winter's coming and I've got a long driveway. Put " + it + " on it.";
    if (has("Light Bar") || has("Lights")) return "I ride after dark a lot. Put " + it + " on it.";
    if (has("Mud") || has("Paddle") || has("Knobby")) return "The trails out back are a swamp. Put " + it + " on it.";
    if (has("Slick") || has("Racing") || has("Big-Bore") || has("Big Bore") || has("Header") || has("Torque Converter") || has("212"))
        return rnd() < 0.5f ? "There's a race at the track Saturday. Put " + it + " on it."
                            : "My buddy's " + noun + " keeps beating mine. Put " + it + " on it.";
    if (has("Gun") || has("Storage") || has("Box") || has("Rack")) return "Hunting season starts soon. Put " + it + " on it.";
    if (has("Roof") || has("Windshield") || has("Door")) return "I'm out there in all weather. Put " + it + " on it.";
    if (has("Exhaust") || has("Muffler") || has("Pipe")) return "I want it to sound mean. Put " + it + " on it.";
    return many ? "And put " + it + " on it. I've always wanted some." : "And put " + it + " on it. I've always wanted one.";
}

void add_extras(Job& job, const CarDef& def, const std::vector<DecalDef>& decals, int skill, const std::function<float()>& rnd,
                const ExtraSay& say, int count) {
    int n = 0;
    if (skill == 1) n = rnd() < 0.25f ? 1 : 0;  // Novice: now and then a customer wants one upgrade, nothing else
    else if (skill == 2) n = rnd() < 0.4f ? 1 : 0;
    else if (skill == 3) n = 1 + (rnd() < 0.5f ? 1 : 0);
    else if (skill >= 4) n = 2 + (rnd() < 0.5f ? 1 : 0);
    if (count >= 0) n = count;
    if (n == 0) return;
    const bool upgrades_only = skill <= 1;
    // Upgrades: aftermarket parts that go straight onto the stock car (bolt-ons), or that take a stock part's place
    // (swaps: headers for the exhausts, a performance radiator), at most four stock parts coming off for it; either way
    // the car is complete with it (the Fairmont's Booster Support would need two $5,000 boosters too). Single wheels
    // (by name, or a swap for a stock wheel a kit rim also replaces: the Cab's Classic wheels, the Doom Buggy's dune
    // wheels) and the rims and tires are left to the wheels extra.
    // Bikes (Enhanced): bolt-on upgrades only, as before the swaps came in; their scores and kit wheels are a car's,
    // so no wheels or performance asks on a bike.
    const bool bike = kind_profile(def).id != "car";  // ATVs, karts and other types too
    Auto stock(def);
    stock.fill_stock(3);
    std::vector<int> wheel_slots;  // the stock wheels kit rims go in place of
    std::set<std::string> rim_spots;
    for (const auto& p : def.parts) {
        if (!p.custom || !wheel_part_id(p.id) || wheel_position(p.name).empty()) continue;
        if (!p.attach_dep.empty() && def.part(p.attach_dep[0]) && def.part(p.attach_dep[0])->custom) continue;  // a tire
        if (!rim_spots.insert(wheel_position(p.name)).second) continue;
        if (auto r = upgrade_route(stock, {p.id})) wheel_slots.insert(wheel_slots.end(), r->begin(), r->end());
    }
    std::vector<const PartDef*> bolt_on, upgrades, body;
    std::map<int, std::vector<int>> off;  // upgrade -> stock parts it replaces
    for (const auto& p : def.parts) {
        if (p.region == Region::body && !p.custom && stock.is_fitted(p.id)) body.push_back(&p);
        if (!p.custom || p.cost_max <= 0 || stock.is_fitted(p.id) || wheel_part_id(p.id)) continue;
        if (stock.can_attach(p.id)) {
            if (auto r = upgrade_route(stock, {p.id}); !r || !r->empty()) continue;
            bolt_on.push_back(&p);
            upgrades.push_back(&p);
            off[p.id] = {};
        } else if (!bike && stock.can_attach(p.id).code == FitCheck::conflict && wheel_position(p.name).empty()) {
            if (auto r = upgrade_route(stock, {p.id}); r && !r->empty() && r->size() <= 4) {
                const bool wheel = std::any_of(r->begin(), r->end(), [&](int q) {
                    return std::find(wheel_slots.begin(), wheel_slots.end(), q) != wheel_slots.end(); });
                if (wheel) continue;
                upgrades.push_back(&p);
                off[p.id] = *r;
            }
        }
    }
    // Wheels: rim styles and tire types found on every wheel position (parts kit ids 1100-1139).
    std::map<std::string, std::map<std::string, int>> rims, tires;  // style -> position -> part
    for (const auto& p : def.parts) {
        if (!p.custom || !wheel_part_id(p.id)) continue;
        const std::string pos = wheel_position(p.name);
        if (pos.empty()) continue;
        const bool is_tyre = !p.attach_dep.empty() && def.part(p.attach_dep[0]) && def.part(p.attach_dep[0])->custom;
        (is_tyre ? tires : rims)[without_position(p.name)][pos] = p.id;
    }
    const Perf stock_scores = perf_scores(stock);
    const float stock_hp = float(stock_horsepower(def));
    auto pick = [&](size_t size) { return std::min(size - 1, size_t(rnd() * float(size))); };
    auto starts_missing = [&](int id) {
        for (const auto& r : job.start) if (r.type == 0 && r.subject == id && r.condition < 0) return true;
        return false;
    };
    auto sits_on_missing = [&](const PartDef* p) {  // it couldn't go on (or come in) while that part is gone
        for (int d : p->attach_dep) if (starts_missing(d)) return true;
        return false;
    };
    std::string said;
    std::vector<int> used_parts;
    std::vector<int> asked;  // every part the wishes so far want fitted: a new wish must go on the car with them,
    // and with all of them on, every score asked for (and the new one, perf_target) must still be reached (a lift
    // kit takes handling away)
    auto goes_with_asked = [&](const std::vector<int>& more, int perf_kind = -1, int perf_target = 0) {
        bool scores = perf_kind >= 0;
        for (const auto& x : job.extras) scores = scores || x.kind == Job::Extra::perf;
        if (asked.empty() && !scores) return true;
        std::vector<int> w = asked;
        w.insert(w.end(), more.begin(), more.end());
        if (!scores) return upgrade_route(stock, w).has_value();
        const auto up = upgraded_car(def, w);
        if (!up) return false;
        const Perf u = perf_scores(*up);
        for (const auto& x : job.extras)
            if (x.kind == Job::Extra::perf && (x.a == 1 ? u.handling : u.hp) < x.b) return false;
        return perf_kind < 0 || (perf_kind == 1 ? u.handling : u.hp) >= perf_target;
    };
    auto used = [&](int id) { return std::find(used_parts.begin(), used_parts.end(), id) != used_parts.end(); };
    auto adds_to_perf = [&](const PartDef* p) {  // with a performance wish asked: a part that raises its score
        const PerfGain g = perf_gain(*p);
        for (const auto& x : job.extras)
            if (x.kind == Job::Extra::perf && (x.a == 0 ? g.hp > 0 : g.handling > 0)) return true;
        return false;
    };
    bool kinds[9] = {};
    // How often each kind comes up: upgrades (and the wheels and performance asks) more than the rest. An interior
    // color (L3) only on a vehicle whose carpet, door panels, headliner or seats take one.
    const bool dyes = std::any_of(def.interior.begin(), def.interior.end(), [&](const std::string& n) { return interior_dyed(n, &def); });
    float weight[9] = {1.0f, 1.0f, 1.5f, 0.75f, 1.0f, 0.5f, 0.75f, 0.75f, dyes ? 0.6f : 0.0f};
    // Campers and RVs (Enhanced): road trips, so a back-by-then ask comes up twice as often
    const bool road_trip = def.kind_id == "camper" || def.kind_id == "rv";
    if (road_trip) weight[Job::Extra::deadline] = 2.0f;
    // Tractors at planting and harvest (F3): the weather won't wait, so a before-the-rain ask comes up twice as often
    const int mo = pick_month();
    const bool farm_rush = def.kind_id == "tractor" && farm_season(mo);
    if (farm_rush) weight[Job::Extra::deadline] = 2.0f;
    // Winter (Enhanced parts kit, December to February): snow tires and block heaters come up a lot. Semis and RVs
    // ask for their winter wheels through the wheels wish (their only one).
    const bool winter = mo == 12 || mo == 1 || mo == 2;
    std::vector<int> winter_wheels;  // a semi's or RV's winter wheel set
    if (winter && (def.kind_id == "rig" || def.kind_id == "rv"))
        for (const auto& p : def.parts)
            if (p.custom && p.name.find(" Winter Wheel") != std::string::npos && !p.stands_for.empty()) winter_wheels.push_back(p.id);
    const PartDef* heater = winter ? def.part(kBlockHeaterId) : nullptr;
    const bool winter_tires = winter && tires.count("Winter Tire");
    if (winter_tires || winter_wheels.size() >= 2) weight[Job::Extra::wheels] = 2.0f;
    if (heater) weight[Job::Extra::upgrade] = 2.0f;
    float total = 0;
    for (float w : weight) total += w;
    for (int tries = 0; tries < 30 && n > 0; ++tries) {
        float r = rnd() * total;
        int kind = 0;
        while (kind < 8 && r >= weight[kind]) r -= weight[kind++];
        if (kinds[kind]) continue;
        if (upgrades_only && kind != Job::Extra::upgrade) continue;
        if (kind == Job::Extra::deadline && g_job_timers == JobTimers::off) continue;  // Job Timers: Off
        if (bike && kind == Job::Extra::perf) continue;
        if (bike && kind == Job::Extra::wheels && winter_wheels.size() < 2) continue;
        Job::Extra e;
        e.kind = Job::Extra::Kind(kind);
        std::string line;
        bool winter_words = false;  // a winter ask keeps its own words
        if (e.kind == Job::Extra::decal) {
            if (decals.empty()) continue;
            const DecalDef& d = decals[pick(decals.size())];
            e.a = d.id;
            if (!body.empty() && rnd() < 0.6f) e.b = body[pick(body.size())]->id;
            e.pay = std::round(d.price * 1.5f) + 50.0f;
            line = "Oh, and my kid wants the " + d.name + " sticker " + (e.b >= 0 ? "on the " + part_name(def, e.b) : std::string("on it somewhere")) + ".";
        } else if (e.kind == Job::Extra::paint) {
            if (job.paint >= 0 || kinds[Job::Extra::rusty]) continue;
            e.a = int(rnd() * 26.999f);
            e.pay = 150;
            line = std::string("While you're at it, paint the whole thing ") + paint_name(e.a) + ".";
            // Paint round 2 (E1), cars from Handy: back in a factory color, a finish, or a paint style too
            if (skill >= 2 && def.kind != VehicleKind::bike) {
                const float w = rnd();
                if (w < 0.2f && !def.factory_colors.empty()) {
                    e.a = def.factory_colors[pick(def.factory_colors.size())] % int(kChartColors);
                    e.pay = 200;
                    line = std::string("I want it back in its factory color, ") + paint_name(e.a) + ", the way it left the showroom.";
                } else if (w < 0.4f) {
                    std::vector<int> fins = {1, 3, 7};  // metallic, matte, satin: open to everyone
                    if (skill >= 2) fins.push_back(10);  // frost (Handy)
                    if (skill >= 3) fins.push_back(9);   // brushed (Expert)
                    if (skill >= 4) fins.push_back(8);   // chrome (Mekada)
                    e.b = fins[pick(fins.size())];
                    e.pay = 150 + float(finish_cost(e.b, false));
                    line = std::string("While you're at it, paint the whole thing ") + paint_name(e.a) + ", " + finish_label(e.b) + ".";
                } else if (w < 0.6f) {
                    static const PaintTex::Style kAsk[] = {PaintTex::Style::stripes, PaintTex::Style::side_stripe, PaintTex::Style::pinstripe,
                                                           PaintTex::Style::flames, PaintTex::Style::scallops, PaintTex::Style::checker_roof,
                                                           PaintTex::Style::tritone};
                    e.style = int(kAsk[pick(7)]);
                    e.pay = 250;
                    line = std::string("And paint it ") + paint_name(e.a) + " with " + PaintTex::style_name(PaintTex::Style(e.style)) + ".";
                }
            }
        } else if (e.kind == Job::Extra::upgrade || e.kind == Job::Extra::remove) {
            std::vector<const PartDef*> free;
            for (const auto* p : e.kind == Job::Extra::upgrade ? upgrades : bolt_on) {
                if (used(p->id) || sits_on_missing(p)) continue;
                if (e.kind == Job::Extra::remove && adds_to_perf(p)) continue;  // on the car as it comes in: would meet the target
                if (upgrades_only && p->cost_max > 250) continue;  // a small one at Novice
                bool clash = false;  // a swap whose stock part the repair wants back on can't be asked for
                for (int q : off[p->id]) clash = clash || starts_missing(q);
                if (!clash && (e.kind == Job::Extra::remove || goes_with_asked({p->id}))) free.push_back(p);
            }
            // K1: from Handy up, now and then the full package of this car (every part of it an upgrade that goes on)
            const std::vector<Package> pks = e.kind == Job::Extra::upgrade && !upgrades_only && !bike ? packages_for(def) : std::vector<Package>{};
            if (!pks.empty() && rnd() < 0.3f) {  // no roll without a package (the Original cars have none)
                std::vector<Package> fit;
                for (const auto& pk : pks) {
                    bool ok = pk.parts.size() >= 2;
                    for (int id : pk.parts) {
                        const PartDef* q = def.part(id);
                        ok = ok && q && !used(id) && !sits_on_missing(q) && off.count(id);
                        if (ok) for (int o : off[id]) ok = ok && !starts_missing(o);
                    }
                    if (ok && upgrade_route(stock, pk.parts) && goes_with_asked(pk.parts)) fit.push_back(pk);
                }
                if (!fit.empty()) {
                    const Package& pk = fit[pick(fit.size())];
                    e.a = pk.parts[0];
                    e.b = pk.index;
                    e.parts = pk.parts;
                    float pay = 0;
                    std::string names;
                    for (size_t k = 0; k < pk.parts.size(); ++k) {
                        const PartDef* q = def.part(pk.parts[k]);
                        pay += q->cost_max * 1.25f + 20.0f * float(off[q->id].size());
                        names += (k == 0 ? "" : k + 1 == pk.parts.size() ? " and " : ", ") + q->name;
                        used_parts.push_back(q->id);
                    }
                    e.pay = std::round(pay);
                    static const char* kPkg[3] = {"And give it the full %s: %s.", "While it's here, I want the whole %s. %s, the works.",
                                                  "My buddy got the %s on his. I want it too: %s."};
                    char b[400];
                    std::snprintf(b, sizeof b, kPkg[pick(3)], pk.name.c_str(), names.c_str());
                    line = b;
                    job.allow_custom = true;
                }
            }
            if (e.parts.empty() && free.empty()) continue;
            if (!e.parts.empty()) {
            } else {
            const PartDef* p = free[pick(free.size())];
            const bool cold = e.kind == Job::Extra::upgrade && heater && rnd() < 0.6f &&
                              std::find(free.begin(), free.end(), heater) != free.end();
            if (cold) p = heater;
            winter_words = cold;
            e.a = p->id;
            used_parts.push_back(p->id);
            if (cold) {
                static const char* kCold[3] = {"And it won't start on these cold mornings. Put a block heater in it.",
                                               "It's been below zero all week. A block heater would save my mornings.",
                                               "Put a block heater in it too, so I can plug it in overnight."};
                e.pay = std::round(p->cost_max * 1.25f);
                line = kCold[pick(3)];
                job.allow_custom = true;
            } else if (e.kind == Job::Extra::upgrade) {
                e.pay = std::round(p->cost_max * 1.25f + 20.0f * float(off[p->id].size()));
                line = "And put a set of " + p->name + " on it. I've always wanted some.";
                if (p->name.empty() || p->name.back() != 's') line = "And put a " + p->name + " on it. I've always wanted one.";
                if (def.kind == VehicleKind::bike) line = bike_upgrade_line(p->name, rnd);
                else if (kind_profile(def).id != "car") line = offroad_upgrade_line(p->name, kind_profile(def).noun, rnd);
                job.allow_custom = true;
            } else {
                e.pay = 40;
                line = "Take that " + p->name + " off too. I hate it.";
            }
            }
        } else if (e.kind == Job::Extra::rusty) {
            if (job.paint >= 0 || kinds[Job::Extra::paint]) continue;  // one paint wish at a time
            e.pay = 150;
            line = def.kind == VehicleKind::bike ? "And I'm going for the rat bike look. Make the paint Rusty, the more the better."
                   : kind_profile(def).id != "car" ? "And make it look like it's been through a few seasons. Rusty paint, the more the better."
                                                 : "And I'm going for the rat rod look. Make the paint Rusty, the more the better.";
        } else if (e.kind == Job::Extra::wheels && winter_wheels.size() >= 2) {  // a semi or RV: its winter wheels
            bool free = true;
            for (int id : winter_wheels) free = free && !used(id) && !sits_on_missing(def.part(id));
            if (!free) continue;
            e.parts = winter_wheels;
            winter_words = true;
            if (!upgrade_route(stock, e.parts) || !goes_with_asked(e.parts)) continue;
            float cost = 0;
            for (int id : e.parts) { cost += def.part(id)->cost_max; used_parts.push_back(id); }
            e.pay = std::round(cost * 1.25f);
            line = def.kind_id == "rig" ? "And put winter wheels on the drive axles. I've got a run over the pass."
                                        : "And winter wheels all around. We're headed for the ski hill.";
            job.allow_custom = true;
        } else if (e.kind == Job::Extra::wheels) {
            std::vector<std::pair<std::string, std::string>> sets;  // rim style, tire type, on every position
            for (const auto& [rs, rpos] : rims)
                for (const auto& [ts, tpos] : tires) {
                    bool all = rpos.size() >= 2 && rpos.size() == tpos.size();
                    for (const auto& [pos, id] : rpos) all = all && tpos.count(pos) && !used(id) && !sits_on_missing(def.part(id));
                    if (all) sets.push_back({rs, ts});
                }
            if (sets.empty()) continue;
            auto [rs, ts] = sets[pick(sets.size())];
            if (winter_tires && rnd() < 0.7f) {  // snow season: winter tires, on whichever rims
                std::vector<std::pair<std::string, std::string>> snow;
                for (const auto& st : sets) if (st.second == "Winter Tire") snow.push_back(st);
                if (!snow.empty()) std::tie(rs, ts) = snow[pick(snow.size())];
            }
            for (const auto& [pos, id] : rims[rs]) { e.parts.push_back(id); e.parts.push_back(tires[ts][pos]); }
            if (!upgrade_route(stock, e.parts) || !goes_with_asked(e.parts)) continue;
            float cost = 0;
            for (int id : e.parts) { cost += def.part(id)->cost_max; used_parts.push_back(id); }
            e.pay = std::round(cost * 1.25f);
            line = "And new shoes: " + plural(rs, "rims") + " with " + plural(ts, "tires") + " all around.";
            winter_words = ts == "Winter Tire";
            if (winter_words) line = "Snow's coming. Put " + plural(rs, "rims") + " with winter tires on it, all around.";
            job.allow_custom = true;
        } else if (e.kind == Job::Extra::perf) {
            // A score over the stock car's, reached by one upgrade from the list (the hint names it).
            e.a = rnd() < 0.6f ? 0 : 1;
            if (e.a == 0 && stock_scores.hp < 0) e.a = 1;  // no engine (a camper): handling only
            bool clash = false;  // a part the customer wants off comes in fitted: it must not count toward the score
            for (const auto& x : job.extras)
                if (x.kind == Job::Extra::remove && def.part(x.a)) {
                    const PerfGain g = perf_gain(*def.part(x.a));
                    clash = clash || (e.a == 0 ? g.hp > 0 : g.handling > 0);
                }
            if (clash) continue;
            std::vector<std::pair<const PartDef*, float>> ways;  // upgrade, what it adds
            for (const auto* p : upgrades) {
                if (used(p->id) || sits_on_missing(p)) continue;
                const PerfGain g = perf_gain(*p);
                const float add = e.a == 0 ? stock_hp * g.hp : float(g.handling);
                if (!(e.a == 0 ? g.hp >= 0.04f : g.handling >= 3)) continue;
                // the hint alone must reach the target on the stock car, and go on with the other wishes
                const auto up = upgraded_car(def, {p->id});
                if (!up) continue;
                const Perf u = perf_scores(*up);
                // handling asks are in stars: the next half star up, which this part alone must reach
                const int target = e.a == 0 ? int(std::floor((float(stock_scores.hp) + add * 0.8f) / 5.0f)) * 5
                                            : next_star_score(stock_scores.handling);
                if ((e.a == 0 ? u.hp : u.handling) < target || !goes_with_asked({p->id}, e.a, target)) continue;
                ways.push_back({p, add});
            }
            if (ways.empty()) continue;
            const auto [p, add] = ways[pick(ways.size())];
            if (e.a == 0) e.b = int(std::floor((float(stock_scores.hp) + add * 0.8f) / 5.0f)) * 5;
            else e.b = next_star_score(stock_scores.handling);
            if (e.b <= (e.a == 0 ? stock_scores.hp : stock_scores.handling)) continue;
            e.parts = {p->id};
            used_parts.push_back(p->id);
            e.pay = std::round(p->cost_max * 1.25f + 50.0f);
            char b[200];
            if (e.a == 0) std::snprintf(b, sizeof b, "And I want %d horsepower or more. Maybe the %s?", e.b, p->name.c_str());
            else std::snprintf(b, sizeof b, "And it corners like a boat. Handling %s stars or better. Maybe the %s?", stars_text(e.b).c_str(), p->name.c_str());
            line = b;
            job.allow_custom = true;
        } else if (e.kind == Job::Extra::inside) {
            // interior colors people really pick: black, gray, blues, reds, green, cream and white (chart indexes)
            static const int kInside[8] = {0, 1, 3, 6, 13, 15, 25, 26};
            e.a = kInside[pick(8)];
            e.pay = 90;
            line = std::string("And I'd love the inside done over in ") + paint_name(e.a) + ". Carpet, seats, the lot.";
        } else {
            e.minutes = job_minutes(15 + 5 * int(rnd() * 4.999f), &def);
            e.pay = std::round(job.fee * 0.25f);
            if (e.pay < 25) e.pay = 25;
            char b[160];
            std::snprintf(b, sizeof b, "I need it back in %d minutes. There's a tip in it for you.", e.minutes);
            if (road_trip) {
                static const char* kTrip[3] = {"We leave on our road trip in %d minutes. Have it ready and there's a tip in it.",
                                               "The campground holds our spot for %d more minutes. Make it and I'll tip you.",
                                               "The family's packed and waiting. %d minutes, and a tip if you make it."};
                std::snprintf(b, sizeof b, kTrip[pick(3)], e.minutes);
            } else if (farm_rush) {
                static const char* kRain[4] = {"Rain's coming in %d minutes and the field isn't done. Beat it and I'll tip you.",
                                               "I need it back before the rain, %d minutes tops. There's a tip in it.",
                                               "The hay's down and a storm's coming. %d minutes, and a tip if you make it.",
                                               "Planting can't wait. Have it back in %d minutes and I'll make it worth your while."};
                std::snprintf(b, sizeof b, kRain[pick(4)], e.minutes);
            }
            line = b;
        }
        if (say) {  // the customer's own words (Enhanced talk)
            static const char* kinds[9] = {"decal", "paint", "upgrade", "remove", "deadline", "rusty", "wheels", "perf", "inside"};
            std::string k = kinds[kind];
            std::map<std::string, std::string> sl;
            if (e.kind == Job::Extra::decal) {
                for (const auto& d : decals) if (d.id == e.a) sl["decal"] = d.name;
                sl["where"] = e.b >= 0 ? "on the " + part_name(def, e.b) : std::string("somewhere on it");
            } else if (e.kind == Job::Extra::paint || e.kind == Job::Extra::inside) {
                sl["color"] = paint_name(e.a);
            } else if (e.kind == Job::Extra::upgrade) {
                const std::string nm = part_name(def, e.a);
                sl["upgrade"] = (!nm.empty() && nm.back() == 's' ? "a set of " : "a ") + nm;
            } else if (e.kind == Job::Extra::remove) {
                sl["part"] = part_name(def, e.a);
            } else if (e.kind == Job::Extra::wheels) {
                const auto ws = wheel_styles(e, def);
                std::string r = plural(ws.first, "rims"), t = plural(ws.second, "tires");
                sl["rims"] = r.substr(0, r.size() - 5);
                sl["tires"] = t.substr(0, t.size() - 6);
            } else if (e.kind == Job::Extra::perf) {
                k = e.a == 0 ? "hp" : "handling";
                sl[k] = e.a == 0 ? std::to_string(e.b) : stars_text(e.b) + " stars";
                if (!e.parts.empty()) sl["upgrade"] = part_name(def, e.parts[0]);
            } else if (e.kind == Job::Extra::deadline) {
                sl["minutes"] = std::to_string(e.minutes);
            }
            const bool bike_upgrade = e.kind == Job::Extra::upgrade && def.kind == VehicleKind::bike && rnd() < 0.5f;
            const bool own_paint_ask = e.kind == Job::Extra::paint && (e.b >= 0 || e.style >= 0 || line.find("factory") != std::string::npos);
            const bool trip_ask = (road_trip || farm_rush) && e.kind == Job::Extra::deadline;  // a road trip or the rain keeps its own words
            const bool package_ask = e.kind == Job::Extra::upgrade && !e.parts.empty();  // K1: names the whole package
            if (!bike_upgrade && !own_paint_ask && !trip_ask && !winter_words && !package_ask) {  // a finish, style or factory color ask keeps its own words  // half the bike upgrades keep the bike lines (loud pipes, the bobber look)
                std::string own = say(k, sl, line);
                if (!own.empty()) line = own;
            }
        }
        // The job box holds about 500 characters with the extras list and the OK line: a wish that would run over is
        // left out (and its parts stay free for a shorter one).
        if (job.request().size() + said.size() + 1 + line.size() > kMaxRequest) {
            for (int id : e.parts) used_parts.erase(std::remove(used_parts.begin(), used_parts.end(), id), used_parts.end());
            if (e.a >= 0) used_parts.erase(std::remove(used_parts.begin(), used_parts.end(), e.a), used_parts.end());
            continue;
        }
        kinds[kind] = true;
        if (e.kind == Job::Extra::upgrade) asked.push_back(e.a);
        if (e.kind == Job::Extra::wheels || e.kind == Job::Extra::perf || e.kind == Job::Extra::upgrade) asked.insert(asked.end(), e.parts.begin(), e.parts.end());
        if (e.kind != Job::Extra::deadline) job.fee += e.pay;
        job.extras.push_back(e);
        said += " " + line;
        --n;
    }
    for (auto& ph : job.phases)
        if (ph.type == 0) { ph.text += said; break; }
}

void extras_setup(const Job& job, Auto& car) {
    for (const auto& e : job.extras)
        if (e.kind == Job::Extra::remove) car.attach(e.a, 2);
}

bool extra_done(const Job::Extra& e, const Job&, const Auto& car, const Mechanic& m) {
    switch (e.kind) {
        case Job::Extra::decal:
            for (const auto& d : m.job_decals)
                if (d[0] == e.a && (e.b < 0 || d[1] == e.b)) return true;
            return false;
        case Job::Extra::paint:
            return m.job_paint == e.a && (e.b < 0 || m.job_finish == e.b) && (e.style < 0 || m.job_style == e.style);
        case Job::Extra::upgrade:  // K1: a package wish wants every part of it
            for (int id : e.parts) if (!car.is_fitted(id)) return false;
            return car.is_fitted(e.a);
        case Job::Extra::remove: return !car.is_fitted(e.a);
        case Job::Extra::deadline: return true;  // a tip, not a must
        case Job::Extra::rusty: return m.job_worn == 3;
        case Job::Extra::wheels:
            for (int id : e.parts) if (!car.is_fitted(id)) return false;
            return !e.parts.empty();
        case Job::Extra::perf: {
            const Perf p = perf_scores(car);
            return (e.a == 1 ? p.handling : p.hp) >= e.b;
        }
        case Job::Extra::inside:  // the job car's interior color (CarLook.inside, the Body Paint Extras list)
            for (const auto& c : m.cars)
                if (c.in_workshop) return c.look.inside == e.a;
            return false;
    }
    return true;
}

bool extras_done(const Job& job, const Auto& car, const Mechanic& m) {
    for (const auto& e : job.extras)
        if (!extra_done(e, job, car, m)) return false;
    return true;
}

float dyno_tip(const Job& job, const DynoSheet& sheet, const Perf& now) {
    if (!dyno_current(sheet, now)) return 0;
    float tip = 0;
    for (const auto& e : job.extras)
        if (e.kind == Job::Extra::perf && e.a == 0 && sheet.hp >= e.b) tip += std::max(40.0f, std::round(e.pay * 0.25f));
    return tip;
}

float extras_tip(const Job& job, int seconds_on_job) {
    float tip = 0;
    for (const auto& e : job.extras)
        if (const int mins = deadline_minutes(job, e); mins > 0 && seconds_on_job <= mins * 60) tip += e.pay;
    return tip;
}

bool missed_deadline(const Job& job, int seconds_on_job) {
    for (const auto& e : job.extras)
        if (e.kind == Job::Extra::deadline && e.pay > 0)
            if (const int mins = deadline_minutes(job, e); mins > 0 && seconds_on_job > mins * 60) return true;
    return false;
}

std::string extras_list(const Job& job, const CarDef& def, const std::vector<DecalDef>& decals) {
    std::string out;
    for (const auto& e : job.extras) {
        if (e.kind != Job::Extra::deadline) { out += (out.empty() ? "Extras: " : "; ") + extra_label(e, def, decals); continue; }
        Job::Extra timed = e;  // the minutes as they play now (Job Timers)
        if ((timed.minutes = deadline_minutes(job, e)) <= 0) continue;
        if (e.pay <= 0) continue;  // a plain time limit (the rank test car): the request already says it, no "$0 tip"
        out += (out.empty() ? "Extras: " : "; ") + extra_label(timed, def, decals);
    }
    return out.empty() ? out : out + ".";
}

std::string extras_status(const Job& job, const Auto* car, const Mechanic& m, const CarDef& def, const std::vector<DecalDef>& decals) {
    std::string out;
    for (const auto& e0 : job.extras) {
        Job::Extra e = e0;
        std::string state;
        if (e.kind == Job::Extra::deadline) {
            if ((e.minutes = deadline_minutes(job, e0)) <= 0) continue;  // Job Timers: Off
            const int left = e.minutes * 60 - (m.work_time - m.job_start_time);
            char b[64];
            if (left > 0) std::snprintf(b, sizeof b, "%d:%02d left", left / 60, left % 60);
            else std::snprintf(b, sizeof b, "too late");
            state = b;
        } else {
            state = car && extra_done(e, job, *car, m) ? "done" : "still to do";
            if (e.kind == Job::Extra::perf && car) {  // where the car is now, and the upgrade that would do it
                const Perf p = perf_scores(*car);
                const bool done = extra_done(e, job, *car, m);
                state += " (now " + (e.a == 1 ? stars_text(p.handling) + " stars" : std::to_string(p.hp));
                if (!e.parts.empty() && !done) state += "; try the " + part_name(def, e.parts[0]);
                state += ")";
            }
        }
        out += (out.empty() ? "" : "\n") + extra_label(e, def, decals) + ": " + state;
    }
    return out;
}

bool is_december_job(int id) { return id >= kDecemberFirst && id <= kDecemberLast; }
bool holiday_job(int id) { return id >= kHolidayFirst && id <= kHolidayLast; }
bool chapter3_job(int id) { return id >= kChapter3First && id <= kChapter3Last; }
bool chapter4_job(int id) { return id >= kChapter4First && id <= kChapter4Last; }
bool chapter5_job(int id) { return id >= kChapter5First && id <= kChapter5Last; }
bool chapter5_special(int id) { return id >= kChapter5SpecialFirst && id <= kChapter5SpecialLast; }

const char* const kChapter2Title = "Business Is Booming";
const char* const kChapter2Note =
    "Business is booming! Word about your shop is getting around town, and new faces are dropping by.";
const char* const kChapter3Title = "Two Wheels";
const char* const kChapter3Note =
    "A rumble outside. Word is out that you fix motorcycles too, and the bikers are lining up at your door.";
const char* const kChapter5Title = "Big Rigs";
const char* const kChapter5Note =
    "Air brakes hiss out on the road. Word is out that your bay takes big rigs now, and the truckers and campers are lining up.";

const char* const kChapter4Title = "Mud Season";
const char* const kChapter4Note =
    "The spring thaw turned every trail in the county to soup. Quads, karts and dune buggies are rolling in caked in mud.";

const char* gate_rumour(int act) {
    switch (act) {
        case 0: case 1: return "Word around town is that folks want a Handy mechanic for the bigger jobs. Keep at it.";
        case 2: case 3: return "Heard Old Hank is looking for a mechanic. Says he only trusts the experts.";
        case 4: return "Some race team was asking around for the best mechanic in town. Only a Mekada will do, they said.";
        case kHeavyBayGate: return "A trucker stopped by asking who in town can take a semi. A shop would need a Heavy Bay for that.";
        default: return "";
    }
}

const Job* story_next(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars, bool enhanced,
                      bool december, int* gate_act) {
    if (gate_act) *gate_act = -1;
    auto usable = [&](const Job& j) { return !j.special && !m.job_done(j.id) && find_car(cars, j.car_id); };
    if (!enhanced) {
        for (const auto& j : jobs)
            if (j.id < kChapter2First && usable(j)) return &j;
        return nullptr;
    }
    const bool ch1 = chapter1_done(m, jobs);
    if (december && ch1)
        for (const auto& j : jobs)
            if (is_december_job(j.id) && usable(j)) return &j;
    // Story order: by place in the story (a job placed "after" another comes right after it), then by number.
    std::vector<const Job*> order;
    for (const auto& j : jobs) order.push_back(&j);
    std::stable_sort(order.begin(), order.end(), [](const Job* a, const Job* b) {
        const int sa = story_slot(*a), sb = story_slot(*b);
        if (sa != sb) return sa < sb;
        if ((a->after >= 0) != (b->after >= 0)) return a->after < 0;
        return a->id < b->id;
    });
    for (const Job* jp : order) {
        const Job& j = *jp;
        if (is_december_job(j.id) || holiday_job(j.id) || !usable(j)) continue;
        const int slot = story_slot(j);
        if (chapter3_job(j.id) && !range_done(m, jobs, kChapter2First, kActs.back().last)) return nullptr;
        if (chapter4_job(j.id) && !range_done(m, jobs, kChapter3First, kChapter3Last)) return nullptr;
        if (chapter5_job(j.id) && !range_done(m, jobs, kChapter4First, kChapter4Last)) return nullptr;
        if (chapter5_job(j.id) && std::find(m.unlocks.begin(), m.unlocks.end(), "equip:heavy_bay") == m.unlocks.end()) {
            if (gate_act) *gate_act = kHeavyBayGate;  // big rigs wait for a Heavy Bay (shop growth G4)
            return nullptr;
        }
        if (slot >= kChapter2First) {
            if (!ch1) return nullptr;
            for (size_t a = 0; a < kActs.size(); ++a)
                if (slot >= kActs[a].first && slot <= kActs[a].last && m.skill < kActs[a].min_skill) {
                    if (gate_act) *gate_act = int(a);
                    return nullptr;
                }
        }
        return &j;
    }
    return nullptr;
}

const Job* holiday_next(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars,
                        const std::string& holiday) {
    if (holiday.empty() || !chapter1_done(m, jobs)) return nullptr;
    for (const auto& j : jobs)  // (the list is sorted by number)
        if (holiday_job(j.id) && j.holiday == holiday && !j.special && !m.job_done(j.id) && find_car(cars, j.car_id)) return &j;
    return nullptr;
}

namespace {

std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

int region_of(const std::string& name) {
    static const std::map<std::string, int> r = {{"car", 0}, {"complete", 0}, {"engine", 1}, {"body", 2}, {"rgear", 3}, {"running gear", 3}};
    auto it = r.find(lower(name));
    return it == r.end() ? -1 : it->second;
}

}  // namespace

bool parse_story(const nlohmann::json& doc, const AssetPack& pack, const std::vector<CarInfo>& cars, std::vector<Job>& out,
                 std::string& error, const AssetPack* kits) {
    std::vector<DecalDef> decals;
    bool decals_loaded = false;
    using nlohmann::json;
    if (!doc.is_object() || !doc.contains("jobs") || !doc["jobs"].is_array()) { error = "no jobs list"; return false; }
    std::map<std::string, CarDef> defs;
    try {
        for (const auto& e : doc["jobs"]) {
            Job job;
            job.id = e.at("id").get<int>();
            const std::string where = "job " + std::to_string(job.id) + ": ";
            if (job.id < kChapter2First || job.id >= 5000) { error = where + "number must be 100 to 4999"; return false; }
            const std::string folder = e.at("car").get<std::string>();
            const CarInfo* info = nullptr;
            for (const auto& c : cars) if (lower(c.folder) == lower(folder)) info = &c;
            if (!info) { error = where + "unknown car " + folder; return false; }
            if (!defs.count(info->folder)) {
                CarDef d;
                std::string err;
                if (!load_cardef(pack, info->folder, d, err, false)) { error = where + err; return false; }
                apply_parts_kit(kits ? *kits : pack, info->folder, d);  // a car with no kit stays as it is
                swap_part_sides(d, true);  // the kit's own parts on a mirrored original car (cardef.h)
                defs[info->folder] = std::move(d);
            }
            const CarDef& def = defs[info->folder];
            if (e.value("kit", false)) {  // a job for the parts kit: left out when its car has no kit (or not these parts)
                std::vector<std::string> names;
                for (const char* key : {"start", "complete"})
                    for (const auto& q : e.value(key, json::array())) if (q.contains("part")) names.push_back(q["part"].get<std::string>());
                for (const char* key : {"fit", "has"})
                    for (const auto& n : e.value(key, json::array())) names.push_back(n.get<std::string>());
                for (const auto& x : e.value("extras", json::array()))
                    for (const char* key : {"upgrade", "remove", "part"}) if (x.contains(key)) names.push_back(x[key].get<std::string>());
                bool all = true;
                for (const auto& n : names) {
                    bool found = false;
                    for (const auto& p : def.parts) found = found || lower(p.name) == lower(n);
                    all = all && found;
                }
                if (!all) continue;
            }
            job.car_id = info->id;
            static const std::map<std::string, int> diff = {{"easy", 0}, {"medium", 1}, {"hard", 2}, {"expert", 3}};
            auto d = diff.find(lower(e.value("difficulty", std::string("easy"))));
            if (d == diff.end()) { error = where + "difficulty must be Easy, Medium, Hard or Expert"; return false; }
            job.anxiety = d->second;
            job.fee = e.at("fee").get<float>();
            const std::string face = e.value("face", std::string("joe"));
            job.images = {"jobs/random/" + face + "-s.jpg", "jobs/random/" + face + "-h.jpg"};
            if (e.contains("faces")) job.images = e["faces"].get<std::vector<std::string>>();  // e.g. a first-chapter customer's own
            job.person = e.value("person", std::string());
            job.person_mood = e.value("person_mood", std::string());  // Enhanced: their own painted portrait (Santa, Mrs. Claus...)
            if (job.images.size() != 2 || !pack.exists(job.images[0]) || !pack.exists(job.images[1])) { error = where + "no face " + face; return false; }
            job.phases.push_back({0, e.at("request").get<std::string>(), 0});
            for (const auto& h : e.value("hints", json::array())) job.phases.push_back({1, h.get<std::string>(), 0});
            job.phases.push_back({2, e.value("thanks", std::string("Thanks!")), 1});
            auto reqs = [&](const json& list, std::vector<JobReq>& to, bool start) -> bool {
                for (const auto& q : list) {
                    JobReq r;
                    r.condition = q.value("cond", start ? 0 : 3);
                    if (q.contains("part")) {
                        const std::string pn = lower(q["part"].get<std::string>());
                        const PartDef* found = nullptr;
                        for (const auto& p : def.parts) if (lower(p.name) == pn) { found = &p; break; }
                        if (!found) { error = where + "no part " + q["part"].get<std::string>() + " on " + info->folder; return false; }
                        r.type = 0;
                        r.subject = found->id;
                    } else {
                        r.type = 1;
                        r.subject = region_of(q.value("region", std::string("car")));
                        if (r.subject < 0) { error = where + "region must be car, engine, body or rgear"; return false; }
                    }
                    if (r.condition < (start ? -1 : 0) || r.condition > 3) { error = where + "cond out of range"; return false; }
                    to.push_back(r);
                }
                return true;
            };
            if (!reqs(e.value("start", json::array()), job.start, true)) return false;
            if (e.contains("complete")) { if (!reqs(e["complete"], job.complete, false)) return false; }
            else job.complete.push_back({1, 0, 3});  // like the original's jobs: the whole car in green
            auto part_named = [&](const std::string& n) -> int {
                for (const auto& p : def.parts) if (lower(p.name) == lower(n)) return p.id;
                return -1;
            };
            for (const auto& n : e.value("fit", json::array())) {  // parts that must be on the car at the end
                int id = part_named(n.get<std::string>());
                if (id < 0) { error = where + "no part " + n.get<std::string>() + " on " + info->folder; return false; }
                job.complete.push_back({0, id, 3});
                job.allow_custom = true;
            }
            for (const auto& n : e.value("has", json::array())) {  // parts already on it when it comes in
                int id = part_named(n.get<std::string>());
                if (id < 0) { error = where + "no part " + n.get<std::string>() + " on " + info->folder; return false; }
                job.has.push_back(id);
            }
            if (e.contains("tabs")) {  // the tabs the job may use besides Complete
                job.legal = {{true, false, false, false}};
                for (const auto& t : e["tabs"]) {
                    int r = region_of(t.get<std::string>());
                    if (r < 1) { error = where + "tabs must be engine, body or rgear"; return false; }
                    job.legal[size_t(r)] = true;
                }
            }
            for (const auto& x : e.value("extras", json::array())) {
                Job::Extra ex;
                auto part_id = [&](const std::string& n) {
                    for (const auto& p : def.parts) if (lower(p.name) == lower(n)) return p.id;
                    return -1;
                };
                if (x.contains("decal")) {
                    if (!decals_loaded) { decals = load_decals(pack); decals_loaded = true; }  // this pack's, once per file
                    ex.kind = Job::Extra::decal;
                    for (const auto& d : decals) if (lower(d.name) == lower(x["decal"].get<std::string>())) ex.a = d.id;
                    if (ex.a < 0) { error = where + "no decal " + x["decal"].get<std::string>(); return false; }
                    if (x.contains("part") && (ex.b = part_id(x["part"].get<std::string>())) < 0) { error = where + "no part " + x["part"].get<std::string>(); return false; }
                } else if (x.contains("paint")) {
                    ex.kind = Job::Extra::paint;
                    ex.a = x["paint"].get<int>();
                    if (ex.a < 0 || ex.a > 26) { error = where + "paint must be 0 to 26"; return false; }
                } else if (x.contains("upgrade") || x.contains("remove")) {
                    ex.kind = x.contains("upgrade") ? Job::Extra::upgrade : Job::Extra::remove;
                    const std::string n = x[x.contains("upgrade") ? "upgrade" : "remove"].get<std::string>();
                    if ((ex.a = part_id(n)) < 0) { error = where + "no part " + n; return false; }
                    if (ex.kind == Job::Extra::upgrade) job.allow_custom = true;
                } else if (x.contains("minutes")) {
                    ex.kind = Job::Extra::deadline;
                    ex.minutes = x["minutes"].get<int>();
                } else if (x.contains("horsepower") || x.contains("handling")) {  // a performance score at least this
                    ex.kind = Job::Extra::perf;
                    ex.a = x.contains("horsepower") ? 0 : 1;
                    ex.b = x[ex.a == 0 ? "horsepower" : "handling"].get<int>();
                    if (ex.b <= 0) { error = where + "horsepower and handling must be over 0"; return false; }
                    job.allow_custom = true;
                } else {
                    error = where + "extras need decal, paint, upgrade, remove, minutes, horsepower or handling";
                    return false;
                }
                ex.pay = x.value("pay", 0.0f);
                job.extras.push_back(ex);
            }
            job.paint = e.value("paint", -1);
            job.special = e.value("special", false);
            job.after = e.value("after", -1);
            job.needs = e.value("needs", -1);
            job.min_skill = std::clamp(e.value("min_skill", 0), 0, 4);
            for (const auto& mo : e.value("months", json::array())) {
                const int v = mo.get<int>();
                if (v < 1 || v > 12) { error = where + "months must be 1 to 12"; return false; }
                job.months.push_back(v);
            }
            if ((job.needs >= 0 || !job.months.empty() || job.min_skill > 0) && !job.special) {
                error = where + "needs, months and min_skill are for special customers";
                return false;
            }
            job.holiday = e.value("holiday", std::string());
            if (e.contains("eggs")) {
                const auto& h = e["eggs"];
                job.eggs = h.value("n", 0);
                job.egg_pay = h.value("pay", 0.0f);
                if (job.eggs < 1 || job.eggs > 12 || job.egg_pay < 0) { error = where + "eggs needs n 1 to 12 and a pay"; return false; }
            }
            if (holiday_job(job.id) != !job.holiday.empty()) {
                error = where + "holiday jobs (and only they) are numbered " + std::to_string(kHolidayFirst) + " to " +
                        std::to_string(kHolidayLast) + " and name their holiday";
                return false;
            }
            if (!job.holiday.empty() && (job.after >= 0 || job.special)) { error = where + "a holiday job can't be placed or special"; return false; }
            if (job.after >= 0 && (job.after < kChapter2First || job.after >= 5000 || is_december_job(job.after) || job.special)) {
                error = where + "after must be a Chapter 2 story job number (not December, not a special customer)";
                return false;
            }
            if (e.contains("worn")) {  // "worn", "weathered" or "rusty": how the car's paint looks as it comes in
                static const std::map<std::string, int> w = {{"fresh", 0}, {"worn", 1}, {"weathered", 2}, {"rusty", 3}};
                auto it = w.find(lower(e["worn"].get<std::string>()));
                if (it == w.end()) { error = where + "worn must be fresh, worn, weathered or rusty"; return false; }
                job.arrive_worn = it->second;
            }
            job.budget = e.value("budget", 0.0f);
            if (e.contains("reward")) {
                const json& r = e["reward"];
                job.reward_title = r.value("title", std::string());
                job.reward_bonus = r.value("bonus", 0.0f);
                job.reward_car = r.value("car", false);
                job.reward_paint = r.value("paint", std::string());
                job.reward_note = r.value("note", std::string());
                job.reward_unlock = r.value("unlock", std::string());
                job.reward_vehicle = r.value("vehicle", std::string());  // a given car or bike for the lot, always
                if (!job.reward_vehicle.empty() &&
                    std::none_of(cars.begin(), cars.end(), [&](const CarInfo& c) { return lower(c.folder) == lower(job.reward_vehicle); })) {
                    error = where + "unknown reward vehicle " + job.reward_vehicle;
                    return false;
                }
                if (!job.reward_paint.empty() && extra_paint_index(job.reward_paint) < 0) {
                    error = where + "unknown reward paint " + job.reward_paint;
                    return false;
                }
            }
            for (const auto& j : out) if (j.id == job.id) { error = where + "number used twice"; return false; }
            out.push_back(std::move(job));
        }
        for (const auto& j : out) {  // a placed job follows a job that is in the list
            if (j.after < 0) continue;
            bool found = false;
            for (const auto& k : out) found = found || (k.id == j.after && k.after < 0 && !k.special);
            if (!found) { error = "job " + std::to_string(j.id) + ": after " + std::to_string(j.after) + " is not a story job in the list"; return false; }
        }
    } catch (const json::exception& ex) {
        error = std::string("bad story file: ") + ex.what();
        return false;
    }
    std::sort(out.begin(), out.end(), [](const Job& a, const Job& b) { return a.id < b.id; });
    return true;
}

bool load_story(const AssetPack& pack, const std::vector<CarInfo>& cars, std::vector<Job>& out, std::string& error,
                const AssetPack* kits) {
    if (!pack.exists("story/chapter2.json")) { error = "no story/chapter2.json"; return false; }
    auto doc = pack.load_json("story/chapter2.json");
    if (!doc) { error = "story/chapter2.json won't parse"; return false; }
    if (!parse_story(*doc, pack, cars, out, error, kits)) return false;
    // Chapters 3 and 5 need the shipped bikes / rigs; a pack without them (or without the file) just skips the chapter
    for (const char* ch : {"3", "4", "5", "farm", "holidays"}) {  // farm: Farmer Earl and the tractor specials (no chapter); holidays: the holiday arcs
        const std::string file = ch[1] ? std::string("story/") + ch + ".json" : std::string("story/chapter") + ch + ".json";
        if (!pack.exists(file)) continue;
        auto doc3 = pack.load_json(file);
        if (!doc3) { error = file + " won't parse"; return false; }
        std::vector<Job> more = out;
        std::string err3;
        if (!parse_story(*doc3, pack, cars, more, err3, kits)) {
            if (err3.find("unknown car") != std::string::npos || err3.find("no decal") != std::string::npos) continue;  // an older pack
            error = std::string("chapter ") + ch + ": " + err3;
            return false;
        }
        out = std::move(more);
    }
    return true;
}

}  // namespace gh

namespace gh {
bool vehicle_in_season(const CarInfo& c, int month) {
    return c.months.empty() || month <= 0 || std::find(c.months.begin(), c.months.end(), month) != c.months.end();
}
// Shop growth U1: rarer vehicles that only come up (jobs, auctions, the lot) once the career has got that far. Kept here,
// by folder, so the asset pack doesn't change; a car.json "unlock" still wins.
const std::vector<ProgressVehicle>& progress_vehicles() {
    static const std::vector<ProgressVehicle> v = {
        {"dodge_challenger_2008", "2008 Dodge Challenger", "handy"}, {"chevrolet_ssr", "Chevrolet SSR", "handy"},
        {"hummer_h2", "Hummer H2", "handy"}, {"yamaha_r1", "Yamaha R1", "handy"}, {"kawasaki_gpz900r", "Kawasaki GPz900R", "handy"},
        {"chevrolet_corvette_2005", "2005 Chevrolet Corvette", "expert"}, {"plymouth_prowler_2002", "Plymouth Prowler", "expert"},
        {"suzuki_hayabusa", "Suzuki Hayabusa", "expert"}, {"ford_gt_2005", "2005 Ford GT", "mekada"},
        {"kawasaki_z1", "Kawasaki Z1", "legend2w"}, {"norton_commando", "Norton Commando", "legend2w"},
        {"triumph_bonneville", "Triumph Bonneville", "legend2w"}, {"honda_cb750", "Honda CB750", "legend2w"},
        {"polaris_rzr_800", "Polaris RZR 800", "mudseason"}, {"yamaha_banshee_350", "Yamaha Banshee 350", "mudseason"},
        {"long_travel_sand_rail", "Long-travel sand rail", "mudseason"},
    };
    return v;
}
const std::string& vehicle_progress_goal(const std::string& folder) {
    static const std::string none;
    for (const auto& p : progress_vehicles())
        if (folder == p.folder) return p.goal;
    return none;
}

bool vehicle_open(const CarInfo& c, const Mechanic& m) {
    // shop growth G4: RVs (and semis, through Chapter 5) need the shop's Heavy Bay
    if (c.kind_id == "rv" && !m.sandbox && std::find(m.unlocks.begin(), m.unlocks.end(), "equip:heavy_bay") == m.unlocks.end()) return false;
    if (c.unlock.empty()) {
        const std::string& g = vehicle_progress_goal(c.folder);
        return g.empty() || m.sandbox || style_goal_met(g, m);
    }
    if (c.unlock == "secret") return false;
    if (std::find(m.unlocks.begin(), m.unlocks.end(), c.unlock) != m.unlocks.end()) return true;
    return style_goal_met(c.unlock, m);
}
const std::vector<std::string>& vehicle_unlock_goals() {
    static const std::vector<std::string> v = {"jobs25", "rival", "pickett", "trackday", "santa", "scrap150", "fit1000", "badges30", "chapters", "secrets3", "owner", "handy", "expert", "mekada", "legend2w", "mudseason"};
    return v;
}
std::string vehicle_unlock_text(const std::string& unlock) {
    if (unlock.empty()) return "always open";
    if (unlock == "secret") return "only from a story or reward";
    if (unlock == "rigs") return "once Chapter 5, Big Rigs, opens";
    const std::string t = style_goal_text(unlock);
    return t.empty() ? unlock : t;
}
}  // namespace gh
