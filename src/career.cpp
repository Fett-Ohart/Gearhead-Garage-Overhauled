#include "career.h"

#include <cmath>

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
    if (random_job) {
        ++m.random_done;
        ++m.random_since_story;
    } else {
        m.random_since_story = 0;
        m.story_roll = roll;
    }
}

}  // namespace gh
