// Enhanced career pacing (career.h).
#include "career.h"

namespace {
std::vector<gh::Job> career_jobs() {
    std::vector<gh::Job> v;
    auto add = [&](int first, int last) { for (int i = first; i <= last; ++i) { gh::Job j; j.id = i; j.fee = 100; v.push_back(j); } };
    add(0, 24);
    add(100, 124);
    return v;
}
void done_range(gh::Mechanic& m, int first, int last) { for (int i = first; i <= last; ++i) m.set_job_done(i); }
}  // namespace

TEST(career_enhanced_levels) {
    const auto jobs = career_jobs();
    gh::Mechanic m;
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 0);
    done_range(m, 0, 8);
    CHECK(gh::check_skill_enhanced(m, jobs) && m.skill == 1);
    // Handy needs 20 story jobs, $15,000 and 5 random jobs all at once.
    done_range(m, 9, 19);
    m.cash = 20000;
    m.random_done = 4;
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 1);
    m.random_done = 5;
    CHECK(gh::check_skill_enhanced(m, jobs) && m.skill == 2);
    // Lots of cash and cars: no Expert without Chapter 1 and Acts 1-2 (the original would jump to Mekada).
    m.cash = 500000;
    m.cars.resize(12);
    m.random_done = 40;
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 2);
    done_range(m, 20, 24);
    done_range(m, 100, 115);
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 2);  // job 116 still open
    m.set_job_done(116);
    CHECK(gh::check_skill_enhanced(m, jobs) && m.skill == 3);
    done_range(m, 117, 123);
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 3);
    m.set_job_done(124);
    m.cash = 99999;
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 3);
    m.cash = 100000;
    auto msg = gh::check_skill_enhanced(m, jobs);
    CHECK(msg && m.skill == 4 && msg->find("to the Mekada skill level") != std::string::npos);
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 4);
    // Acts that have no jobs yet count as done.
    gh::Mechanic n;
    CHECK(gh::act_done(n, {}, 0) && !gh::act_done(n, jobs, 0) && !gh::act_done(n, jobs, 9));
}

TEST(career_original_rules_unchanged) {
    gh::Mechanic m;  // the original only checks for exactly 9 and 20 jobs
    done_range(m, 0, 9);
    CHECK(!m.check_skill_advance() && m.skill == 0);
    gh::Mechanic c;
    done_range(c, 0, 8);
    CHECK(c.check_skill_advance() && c.skill == 1);
    c.cars.resize(11);
    CHECK(c.check_skill_advance() && c.skill == 3);  // cars count in the original: Handy then Expert
}

TEST(career_fees_and_gaps) {
    gh::Job fair; fair.id = 80; fair.fee = 12555;
    CHECK(gh::story_fee(fair, false) == 12555.0f && gh::story_fee(fair, true) == 4000.0f);
    gh::Job other; other.id = 31; other.fee = 3574;
    CHECK(gh::story_fee(other, true) == 3574.0f);
    gh::Job ch1; ch1.id = 20;
    gh::Job ch2; ch2.id = 105;
    gh::Mechanic m;
    done_range(m, 0, 1);
    CHECK(gh::story_gap(m, ch1) == 0 && gh::story_ready(m, ch1));  // the first story jobs come straight away
    m.set_job_done(2);
    m.story_roll = 0;
    CHECK(gh::story_gap(m, ch1) == 1 && gh::story_gap(m, ch2) == 2);
    m.story_roll = 0.999f;
    CHECK(gh::story_gap(m, ch1) == 2 && gh::story_gap(m, ch2) == 4);
    m.story_roll = 5;  // a bad save can't push it further
    CHECK(gh::story_gap(m, ch2) == 4);
    CHECK(!gh::story_ready(m, ch1));
    gh::count_job(m, true, 0);
    gh::count_job(m, true, 0);
    CHECK(m.random_done == 2 && m.random_since_story == 2 && gh::story_ready(m, ch1) && !gh::story_ready(m, ch2));
    gh::count_job(m, false, 0.25f);
    CHECK(m.random_done == 2 && m.random_since_story == 0 && m.story_roll == 0.25f);
    // Saved and read back.
    m.name = "Pace";
    m.random_done = 7;
    m.random_since_story = 3;
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->random_done == 7 && back->random_since_story == 3 && back->story_roll == 0.25f);
    nlohmann::json bad = m.to_json();
    bad["random_done"] = -4;
    back = gh::Mechanic::from_json(bad);
    CHECK(back && back->random_done == 0);
}
