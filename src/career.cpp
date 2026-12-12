#include "career.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>

namespace gh {

namespace {

bool range_done(const Mechanic& m, const std::vector<Job>& jobs, int first, int last) {
    for (const auto& j : jobs)
        if (j.id >= first && j.id <= last && !m.job_done(j.id)) return false;
    return true;
}

}  // namespace

bool chapter1_done(const Mechanic& m, const std::vector<Job>& jobs) { return range_done(m, jobs, 0, kChapter2First - 1); }

bool act_done(const Mechanic& m, const std::vector<Job>& jobs, int act) {
    if (act < 0 || act >= int(kActs.size())) return false;
    return range_done(m, jobs, kActs[size_t(act)].first, kActs[size_t(act)].last);
}

std::array<bool, 5> enhanced_levels(const Mechanic& m, const std::vector<Job>& jobs) {
    const int story = m.completed_job_count();
    std::array<bool, 5> r{};
    r[1] = story >= 9;
    r[2] = story >= 20 && m.cash >= 15000.0f && m.random_done >= 5;
    r[3] = chapter1_done(m, jobs) && act_done(m, jobs, 0) && act_done(m, jobs, 1) && m.cash >= 35000.0f && m.random_done >= 15;
    r[4] = act_done(m, jobs, 2) && act_done(m, jobs, 3) && m.cash >= 100000.0f && m.random_done >= 30;
    return r;
}

std::optional<std::string> check_skill_enhanced(Mechanic& m, const std::vector<Job>& jobs) {
    return m.advance_skill(enhanced_levels(m, jobs));
}

float story_fee(const Job& j, bool enhanced) {
    if (enhanced && j.id == 80 && j.fee > 4000.0f) return 4000.0f;  // the Fairmont: $12,555 in the original
    return j.fee;
}

int story_gap(const Mechanic& m, const Job& next) {
    if (m.completed_job_count() < 3) return 0;
    const float r = std::clamp(m.story_roll, 0.0f, 0.999f);
    return next.id < kChapter2First ? 1 + int(r * 2.0f) : 2 + int(r * 3.0f);
}

bool story_ready(const Mechanic& m, const Job& next) { return m.random_since_story >= story_gap(m, next); }

void count_job(Mechanic& m, bool random_job, float roll) {
    ++m.jobs_since_car;
    if (random_job) {
        ++m.random_done;
        ++m.random_since_story;
    } else {
        m.random_since_story = 0;
        m.story_roll = roll;
    }
}

const char* paint_name(int index) {
    static const char* names[27] = {"Black", "Midnight Blue", "Royal Blue", "Rust Brown", "Plum", "Violet", "Brick Red",
        "Raspberry", "Orchid", "Orange", "Dusty Rose", "Lilac", "Olive", "Grey", "Periwinkle", "Forest Green", "Teal",
        "Sky Blue", "Green", "Sea Green", "Aqua", "Lime", "Mint", "Ice Blue", "Yellow", "Cream", "White"};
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

int pick_reward_car(const std::vector<CarInfo>& cars, const Mechanic& m, float roll) {
    std::vector<const CarInfo*> fresh, all;
    for (const auto& c : cars) {
        all.push_back(&c);
        bool owned = false;
        for (const auto& o : m.cars) owned |= !o.job_car && o.car_id == c.id;
        if (!owned) fresh.push_back(&c);
    }
    const auto& pool = fresh.empty() ? all : fresh;
    if (pool.empty()) return -1;
    return pool[std::min(pool.size() - 1, size_t(std::clamp(roll, 0.0f, 0.999f) * float(pool.size())))]->id;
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

bool is_december_job(int id) { return id >= kDecemberFirst && id <= kDecemberLast; }

const char* const kChapter2Title = "Business Is Booming";
const char* const kChapter2Note =
    "Business is booming! Word about your shop is getting around town, and some new faces are starting to drop by. "
    "Some of them have heard about you from old customers.";

const char* gate_rumour(int act) {
    switch (act) {
        case 0: case 1: return "Word around town is that folks want a Handy mechanic for the bigger jobs. Keep at it.";
        case 2: case 3: return "Heard Old Hank is looking for a mechanic. Says he only trusts the experts.";
        case 4: return "Some race team was asking around for the best mechanic in town. Only a Mekada will do, they said.";
        default: return "";
    }
}

const Job* story_next(const std::vector<Job>& jobs, const Mechanic& m, const std::vector<CarInfo>& cars, bool enhanced,
                      bool december, int* gate_act) {
    if (gate_act) *gate_act = -1;
    auto usable = [&](const Job& j) { return !m.job_done(j.id) && find_car(cars, j.car_id); };
    if (!enhanced) {
        for (const auto& j : jobs)
            if (j.id < kChapter2First && usable(j)) return &j;
        return nullptr;
    }
    const bool ch1 = chapter1_done(m, jobs);
    if (december && ch1)
        for (const auto& j : jobs)
            if (is_december_job(j.id) && usable(j)) return &j;
    for (const auto& j : jobs) {
        if (is_december_job(j.id) || !usable(j)) continue;
        if (j.id >= kChapter2First) {
            if (!ch1) return nullptr;
            for (size_t a = 0; a < kActs.size(); ++a)
                if (j.id >= kActs[a].first && j.id <= kActs[a].last && m.skill < kActs[a].min_skill) {
                    if (gate_act) *gate_act = int(a);
                    return nullptr;
                }
        }
        return &j;
    }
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
                 std::string& error) {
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
                if (!load_cardef(pack, info->folder, d, err)) { error = where + err; return false; }
                defs[info->folder] = std::move(d);
            }
            const CarDef& def = defs[info->folder];
            job.car_id = info->id;
            static const std::map<std::string, int> diff = {{"easy", 0}, {"medium", 1}, {"hard", 2}, {"expert", 3}};
            auto d = diff.find(lower(e.value("difficulty", std::string("easy"))));
            if (d == diff.end()) { error = where + "difficulty must be Easy, Medium, Hard or Expert"; return false; }
            job.anxiety = d->second;
            job.fee = e.at("fee").get<float>();
            const std::string face = e.value("face", std::string("joe"));
            job.images = {"jobs/random/" + face + "-s.jpg", "jobs/random/" + face + "-h.jpg"};
            if (!pack.exists(job.images[0]) || !pack.exists(job.images[1])) { error = where + "no face " + face; return false; }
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
            if (e.contains("tabs")) {  // the tabs the job may use besides Complete
                job.legal = {{true, false, false, false}};
                for (const auto& t : e["tabs"]) {
                    int r = region_of(t.get<std::string>());
                    if (r < 1) { error = where + "tabs must be engine, body or rgear"; return false; }
                    job.legal[size_t(r)] = true;
                }
            }
            job.paint = e.value("paint", -1);
            job.budget = e.value("budget", 0.0f);
            if (e.contains("reward")) {
                const json& r = e["reward"];
                job.reward_title = r.value("title", std::string());
                job.reward_bonus = r.value("bonus", 0.0f);
                job.reward_car = r.value("car", false);
            }
            for (const auto& j : out) if (j.id == job.id) { error = where + "number used twice"; return false; }
            out.push_back(std::move(job));
        }
    } catch (const json::exception& ex) {
        error = std::string("bad story file: ") + ex.what();
        return false;
    }
    std::sort(out.begin(), out.end(), [](const Job& a, const Job& b) { return a.id < b.id; });
    return true;
}

bool load_story(const AssetPack& pack, const std::vector<CarInfo>& cars, std::vector<Job>& out, std::string& error) {
    if (!pack.exists("story/chapter2.json")) { error = "no story/chapter2.json"; return false; }
    auto doc = pack.load_json("story/chapter2.json");
    if (!doc) { error = "story/chapter2.json won't parse"; return false; }
    return parse_story(*doc, pack, cars, out, error);
}

}  // namespace gh
