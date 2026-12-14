#include "ranks.h"

#include <algorithm>
#include <cmath>

#include "career.h"
#include "jobs.h"
#include "shopbays.h"
#include "skill.h"

namespace gh::ranks {

namespace {
double stat(const Mechanic& m, const char* k) {
    const auto it = m.stats.find(k);
    return it == m.stats.end() ? 0.0 : it->second;
}
const char* roman(int s) { return s <= 0 ? "I" : s == 1 ? "II" : "III"; }
}  // namespace

int points(const Mechanic& m) { return 2 * m.completed_job_count() + m.random_done; }

int per_step(int t) {
    static const int k[kTiers] = {3, 5, 8, 12, 16, 20, 24};
    return k[std::clamp(t, 0, kTiers - 1)];
}

int tier(const Mechanic& m) {
    const int s = std::clamp(m.skill, 0, 4);
    return s < 4 ? s : 4 + std::clamp(int(stat(m, "rank_mastery")), 0, 2);
}

int step(const Mechanic& m) {
    // rank_step only ever goes up while the tier stays (check() keeps it), so a step is never lost
    if (int(stat(m, "rank_tier")) != tier(m)) return 0;
    return std::clamp(int(stat(m, "rank_step")), 0, kSteps - 1);
}

int total_steps(const Mechanic& m) { return tier(m) * kSteps + step(m); }

std::string tier_name(int t) {
    if (t == 5) return "Master Mekada";
    if (t >= 6) return "Grand Mekada";
    return skill_level(t).name;
}

std::string name(const Mechanic& m) { return tier_name(tier(m)) + " " + roman(step(m)); }

std::optional<std::string> check_with(Mechanic& m, bool chapters_3_4_done, bool chapter_5_done) {
    const int pts = points(m);
    std::string out;
    // R2: past Mekada, earned through the later chapters at the top step of the rank below
    int mastery = std::clamp(int(stat(m, "rank_mastery")), 0, 2);
    if (m.skill >= 4 && tier(m) == 4 && step(m) == kSteps - 1 && chapters_3_4_done && mastery < 1) mastery = 1;
    else if (m.skill >= 4 && tier(m) == 5 && step(m) == kSteps - 1 && chapter_5_done && mastery < 2) mastery = 2;
    if (mastery != int(stat(m, "rank_mastery"))) {
        m.stats["rank_mastery"] = mastery;
        out = "You've made " + tier_name(4 + mastery) + ".";
    }
    const int t = tier(m);
    if (int(stat(m, "rank_tier")) != t || !m.stats.count("rank_tier")) {  // a new rank: its steps count from here
        m.stats["rank_tier"] = t;
        m.stats["rank_step"] = 0;
        m.stats["rank_at"] = pts;
        return out.empty() ? std::nullopt : std::optional<std::string>(out);
    }
    const int want = std::clamp((pts - int(stat(m, "rank_at"))) / per_step(t), 0, kSteps - 1);
    if (want > int(stat(m, "rank_step"))) {
        m.stats["rank_step"] = want;
        if (out.empty()) out = "You're " + name(m) + " now.";
    }
    return out.empty() ? std::nullopt : std::optional<std::string>(out);
}

std::optional<std::string> check(Mechanic& m, const std::vector<Job>& jobs) {
    const bool c34 = story_range_done(m, jobs, kChapter3First, kChapter3Last) && story_range_done(m, jobs, kChapter4First, kChapter4Last);
    const bool c5 = story_range_done(m, jobs, kChapter5First, kChapter5Last);
    return check_with(m, c34, c5);
}

bool test_passed(const Mechanic& m, int level) { return stat(m, ("rank_test_" + std::to_string(level)).c_str()) > 0; }
bool test_ready(const Mechanic& m) { return double(m.random_done) >= stat(m, "rank_test_wait"); }
bool is_test(const Job& j) { return j.talk.is_object() && j.talk.contains("rank_test"); }
int test_level(const Job& j) { return is_test(j) ? j.talk.value("rank_test", -1) : -1; }

void make_test(Job& j, int level) {
    const std::string rank = skill_level(level).name;
    const int broken = int(j.start.size());
    const int minutes = std::clamp(12 + broken * 3, 15, 45);
    j.phases.clear();
    j.phases.push_back({0, "The trade school sends its test car for the " + rank + " rank. Put it right inside " +
                               std::to_string(minutes) + " minutes and the rank is yours.", 0});
    j.phases.push_back({1, "Rank test for " + rank + ": fix everything on this car before the time runs out.", 0});
    j.phases.push_back({2, "The examiner looks it over and nods.", 1});
    j.extras.clear();
    Job::Extra e;
    e.kind = Job::Extra::deadline;
    e.minutes = minutes;
    j.extras.push_back(e);
    j.fee = 300;  // the school's voucher for your parts and time
    j.talk = nlohmann::json::object();
    j.talk["rank_test"] = level;
    j.talk["caption"] = "Trade School";
}

std::string test_result(Mechanic& m, const Job& j, int seconds, bool timers_on) {
    const int level = test_level(j);
    if (level < 0) return {};
    int minutes = 0;
    for (const auto& e : j.extras) if (e.kind == Job::Extra::deadline) minutes = e.minutes;
    const std::string rank = skill_level(level).name;
    m.stats["rank_tests"] += 1;
    if (!timers_on || minutes <= 0 || seconds <= minutes * 60) {
        m.stats["rank_test_" + std::to_string(level)] = 1;
        return "You passed the " + rank + " test.";
    }
    m.stats["rank_test_wait"] = double(m.random_done + 3);  // another test car after three more jobs
    return "Out of time on the " + rank + " test. The school will send another car in a few jobs.";
}

float catalog_discount(const Mechanic& m) { return std::min(0.08f, 0.004f * float(total_steps(m))); }

std::vector<std::string> specialties(const Mechanic& m) {
    static const std::pair<const char*, const char*> kFields[] = {
        {"bike_jobs", "Bike"}, {"offroad_jobs", "Off-Road"}, {"rig_jobs", "Big Rig"}, {"tractor_jobs", "Tractor"}, {"repaints", "Paint"}};
    std::vector<std::string> out;
    for (const auto& [key, field] : kFields) {
        const double n = stat(m, key);
        if (n >= 50) out.push_back(std::string(field) + " Master");
        else if (n >= 20) out.push_back(std::string(field) + " Pro");
        else if (n >= 5) out.push_back(std::string(field) + " Hand");
    }
    return out;
}

std::string shop_rank(const Mechanic& m) {
    switch (bays::full(m)) {
        case 1: return "Corner Shop";
        case 2: return "Garage";
        case 3: return "Auto Center";
        default: return "Big Garage";
    }
}

}  // namespace gh::ranks
