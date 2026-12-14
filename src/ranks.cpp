#include "ranks.h"

#include <algorithm>
#include <cmath>

#include "career.h"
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

float catalog_discount(const Mechanic& m) { return std::min(0.08f, 0.004f * float(total_steps(m))); }

std::string shop_rank(const Mechanic& m) {
    switch (bays::full(m)) {
        case 1: return "Corner Shop";
        case 2: return "Garage";
        case 3: return "Auto Center";
        default: return "Big Garage";
    }
}

}  // namespace gh::ranks
