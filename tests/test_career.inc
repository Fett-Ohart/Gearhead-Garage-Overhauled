#include "economy.h"
// Enhanced career pacing (career.h).
#include "achievements.h"
#include "career.h"
#include "rarehires.h"
#include "talk.h"
#include "upgrades.h"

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
    // Handy needs 20 story jobs, $10,000 and 5 random jobs all at once (economy W3).
    done_range(m, 9, 19);
    m.cash = 20000;
    m.random_done = 4;
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 1);
    m.random_done = 5;
    CHECK(gh::rank_test_due(m, jobs) == 2);  // shop growth R3: the trade school's test car first
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 1);
    m.stats["rank_test_2"] = 1;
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
    m.stats["rank_test_3"] = 1;
    CHECK(gh::check_skill_enhanced(m, jobs) && m.skill == 3);
    done_range(m, 117, 123);
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 3);
    m.set_job_done(124);
    m.cash = 1000000;
    CHECK(gh::mekada_test_ready(m, jobs));
    CHECK(!gh::check_skill_enhanced(m, jobs) && m.skill == 3);  // economy W2: cash in hand isn't enough, the test's fee is
    CHECK(gh::econ::pay_mekada_fee(m));
    CHECK(gh::rank_test_due(m, jobs) == 4 && !gh::check_skill_enhanced(m, jobs));  // the fee pays for the test car
    m.stats["rank_test_4"] = 1;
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

TEST(career_story_file) {
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) { std::puts("skip: no assets"); return; }
    const auto cars = gh::list_cars(pack);
    auto doc = nlohmann::json::parse(R"({"jobs": [
        {"id": 101, "car": "torino", "face": "granny", "fee": 500, "difficulty": "Medium",
         "request": "My Torino needs a new hood.", "hints": ["Body tab."], "thanks": "Lovely, dear.",
         "start": [{"part": "Hood", "cond": -1}, {"region": "engine", "cond": 1}], "tabs": ["body"],
         "paint": 4, "budget": 400, "reward": {"title": "Favorite", "bonus": 500}},
        {"id": 100, "car": "Bronco", "fee": 300, "request": "Fix my Bronco.", "start": [{"part": "front left wheel"}],
         "complete": [{"region": "rgear", "cond": 2}], "reward": {"car": true}}
    ]})");
    std::vector<gh::Job> out;
    std::string err;
    CHECK(gh::parse_story(doc, pack, cars, out, err));
    if (out.size() != 2) { CHECK(false); return; }
    CHECK(out[0].id == 100 && out[1].id == 101);  // sorted
    const gh::Job& t = out[1];
    CHECK(t.anxiety == 1 && t.fee == 500 && t.request() == "My Torino needs a new hood." && t.hints().size() == 1 && t.thanks()->text == "Lovely, dear.");
    CHECK(t.images.size() == 2 && t.images[0] == "jobs/random/granny-s.jpg" && t.thanks()->image == 1);
    CHECK(t.start.size() == 2 && t.start[0].type == 0 && t.start[0].condition == -1 && t.start[1].type == 1 && t.start[1].subject == 1);
    CHECK(t.complete.size() == 1 && t.complete[0].type == 1 && t.complete[0].subject == 0 && t.complete[0].condition == 3);
    CHECK(t.legal[0] && !t.legal[1] && t.legal[2] && !t.legal[3]);
    CHECK(t.paint == 4 && t.budget == 400 && t.reward_title == "Favorite" && t.reward_bonus == 500 && !t.reward_car);
    CHECK(out[0].reward_car && out[0].start[0].condition == 0 && out[0].complete[0].subject == 3 && out[0].complete[0].condition == 2);
    CHECK(out[0].legal[1] && out[0].legal[3]);  // no tabs given: all allowed
    // Mistakes are named.
    auto bad = [&](const char* text, const char* want) {
        std::vector<gh::Job> o;
        std::string e;
        bool ok = gh::parse_story(nlohmann::json::parse(text), pack, cars, o, e);
        CHECK(!ok && e.find(want) != std::string::npos);
    };
    bad(R"({"jobs": [{"id": 100, "car": "nope", "fee": 1, "request": "x"}]})", "unknown car");
    bad(R"({"jobs": [{"id": 100, "car": "bronco", "fee": 1, "request": "x", "start": [{"part": "Warp Drive"}]}]})", "no part Warp Drive");
    bad(R"({"jobs": [{"id": 50, "car": "bronco", "fee": 1, "request": "x"}]})", "100 to 4999");
    bad(R"({"jobs": [{"id": 100, "car": "bronco", "fee": 1, "request": "x", "face": "nobody"}]})", "no face");
    bad(R"({"jobs": [{"id": 100, "car": "bronco", "request": "x"}]})", "bad story file");
    bad(R"({"jobs": [{"id": 100, "car": "bronco", "fee": 1, "request": "x", "difficulty": "Silly"}]})", "difficulty");
    bad(R"({"jobs": [{"id": 100, "car": "bronco", "fee": 1, "request": "x"}, {"id": 100, "car": "bronco", "fee": 1, "request": "y"}]})", "twice");
    // The shipped file loads.
    std::vector<gh::Job> shipped;
    CHECK(gh::load_story(pack, cars, shipped, err) || err == "no story/chapter2.json");
}

TEST(career_story_order) {
    std::vector<gh::CarInfo> cars = {{"a", "A", 1, 0}};
    std::vector<gh::Job> jobs;
    for (int id : {0, 1, 2, 100, 101, 110, 117, 125, 130, 131}) { gh::Job j; j.id = id; j.car_id = 1; jobs.push_back(j); }
    gh::Mechanic m;
    int gate = 0;
    CHECK(gh::story_next(jobs, m, cars, false, false)->id == 0);
    CHECK(gh::story_next(jobs, m, cars, true, true, &gate)->id == 0 && gate == -1);  // no December jobs before Chapter 2
    done_range(m, 0, 2);
    CHECK(!gh::story_next(jobs, m, cars, false, false));  // Original: Chapter 2 is skipped
    CHECK(!gh::story_next(jobs, m, cars, true, false, &gate) && gate == 0);  // Act 1 waits for Handy
    m.skill = 2;
    CHECK(gh::story_next(jobs, m, cars, true, false, &gate)->id == 100 && gate == -1);
    CHECK(gh::story_next(jobs, m, cars, true, true)->id == 130);  // December jobs first
    m.set_job_done(130); m.set_job_done(131);
    CHECK(gh::story_next(jobs, m, cars, true, true)->id == 100);
    done_range(m, 100, 110);
    CHECK(!gh::story_next(jobs, m, cars, true, false, &gate) && gate == 2);  // Act 3 waits for Expert
    m.skill = 3;
    CHECK(gh::story_next(jobs, m, cars, true, false)->id == 117);
    m.set_job_done(117);
    CHECK(!gh::story_next(jobs, m, cars, true, false, &gate) && gate == 4);
    CHECK(std::string(gh::gate_rumour(2)).find("Old Hank") != std::string::npos && std::string(gh::gate_rumour(9)).empty());
    m.skill = 4;
    CHECK(gh::story_next(jobs, m, cars, true, false)->id == 125);
    gh::Mechanic s;  // saved flags
    s.name = "X"; s.rumour_act = 2; s.chapter2_opened = true;
    auto back = gh::Mechanic::from_json(s.to_json());
    CHECK(back && back->rumour_act == 2 && back->chapter2_opened);
}

TEST(career_job_rules) {
    CHECK(std::string(gh::paint_name(15)) == "Forest Green" && std::string(gh::paint_name(0)) == "Black" && std::string(gh::paint_name(27)) == "Barn Red" && std::string(gh::paint_name(99)).empty());
    gh::Job j;
    CHECK(gh::job_rules(j).empty());
    j.paint = 15; j.budget = 400; j.legal = {{true, true, false, false}};
    CHECK(gh::job_rules(j) == "Paint: the whole car Forest Green. Budget: $400. Engine only.");
    j.paint = -1; j.budget = 0; j.legal = {{true, false, true, true}};
    CHECK(gh::job_rules(j) == "Body and Running Gear only.");
    j.budget = 400;
    CHECK(!gh::over_budget(j, 400) && gh::over_budget(j, 401) && !gh::over_budget(gh::Job{}, 99999));
}

TEST(career_reward_cars) {
    gh::Job pay; pay.id = 116; pay.reward_car = true;
    gh::Job plain; plain.id = 115;
    gh::Mechanic m;
    CHECK(!gh::story_car_due(m, pay, 0.0f));  // too soon
    m.jobs_since_car = 15;
    CHECK(gh::story_car_due(m, pay, 0.2f) && !gh::story_car_due(m, pay, 0.3f) && !gh::story_car_due(m, plain, 0.0f));
    m.story_cars = 2;
    CHECK(!gh::story_car_due(m, pay, 0.0f));  // two at most
    gh::Job fin; fin.id = gh::kFinaleJob; fin.reward_car = true;
    gh::Mechanic none; none.jobs_since_car = 1;
    CHECK(gh::story_car_due(none, fin, 0.99f));  // nobody leaves without one
    none.reward_cars = 1;
    CHECK(!gh::story_car_due(none, fin, 0.99f));
    gh::Mechanic r; r.jobs_since_car = 30; r.skill = 1;
    CHECK(!gh::random_car_due(r, 0.0f));  // Handy and up
    r.skill = 2;
    CHECK(gh::random_car_due(r, 0.005f) && !gh::random_car_due(r, 0.01f));
    gh::count_job(r, true, 0);
    CHECK(r.jobs_since_car == 31);
    const std::string t = gh::car_offer_text("Bronco", 250, 0.0f);
    CHECK(t.find("old Bronco") != std::string::npos && t.find("$250?") != std::string::npos);
    for (float f : {0.0f, 0.3f, 0.5f, 0.7f, 0.99f}) CHECK(gh::car_offer_text("Torino", 10, f).find("Torino") != std::string::npos);
    std::vector<gh::CarInfo> cars = {{"a", "A", 1, 0}, {"b", "B", 2, 0}, {"c", "C", 3, 0}};
    gh::Mechanic own;
    own.cars.push_back({}); own.cars.back().car_id = 1;
    own.cars.push_back({}); own.cars.back().car_id = 3;
    for (float f : {0.0f, 0.5f, 0.99f}) CHECK(gh::pick_reward_car(cars, own, f) == 2);  // the one not owned yet
    own.cars.push_back({}); own.cars.back().car_id = 2;
    CHECK(gh::pick_reward_car(cars, own, 0.99f) == 3 && gh::pick_reward_car({}, own, 0.5f) == -1);
    // Condition: every stock part, never a wreck, now and then perfect.
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) return;
    gh::CarDef def;
    std::string err;
    if (!gh::load_cardef(pack, "bronco", def, err)) { CHECK(false); return; }
    std::mt19937 g(5);
    std::uniform_real_distribution<float> U(0, 1);
    int perfect = 0, worst_sum = 1000;
    gh::Auto stock(def); stock.fill_stock(3);
    for (int n = 0; n < 2000; ++n) {
        gh::Auto a(def);
        gh::reward_condition(a, [&] { return U(g); });
        int sum = 0, all3 = 1;
        for (const auto& f : a.fitted()) { sum += f.condition; all3 &= f.condition == 3; if (def.part(f.id)->custom) CHECK(false); }
        CHECK(a.fitted().size() == stock.fitted().size());
        worst_sum = std::min(worst_sum, sum);
        perfect += all3;
    }
    CHECK(worst_sum >= int(stock.fitted().size()));  // averages at least 1 (worn)
    CHECK(perfect >= 3 && perfect <= 25);              // about 1 in 200
    gh::Mechanic s; s.name = "T"; s.jobs_since_car = 4; s.story_cars = 1; s.reward_cars = 2; s.titles = {"Rival Beaten"}; s.job_paint = 6;
    auto back = gh::Mechanic::from_json(s.to_json());
    CHECK(back && back->jobs_since_car == 4 && back->story_cars == 1 && back->reward_cars == 2 && back->titles.size() == 1 && back->job_paint == 6);
}

TEST(career_extra_paints) {
    CHECK(gh::extra_paint_index("barn_red") == 27);
    CHECK(gh::extra_paint_index("nope") == -1);
    CHECK(std::string(gh::paint_name(27)) == "Barn Red");
    CHECK(std::string(gh::paint_name(6)) == "Brick Red");
    gh::AssetPack pack;
    if (pack.open(GH_DEFAULT_ASSETS)) {
        const auto colors = gh::load_paint_colors(pack);
        CHECK(colors.size() == gh::kChartColors + gh::extra_paints().size());
        // Every extra color is its own, clearly apart from the chart and from each other.
        for (size_t e = gh::kChartColors; e < colors.size(); ++e)
            for (size_t i = 0; i < e; ++i) {
                float d = 0;
                for (int k = 0; k < 3; ++k) d += std::abs(colors[i][size_t(k)] - colors[e][size_t(k)]);
                if (d <= 0.12f) std::printf("  paint %zu too close to %zu\n", e, i);
                CHECK(d > 0.12f);
            }
        std::vector<gh::Job> story;
        std::string err;
        CHECK(gh::load_story(pack, gh::list_cars(pack), story, err));
        bool hank = false;
        for (const auto& j : story) if (j.id == 120) hank = j.reward_paint == "barn_red";
        CHECK(hank);
        // Each extra color is unlocked by exactly one story job, with a short note (the naughty Sleigh's by the secret).
        for (const auto& e : gh::extra_paints()) {
            const auto& np = gh::naughty::paints();
            if (std::find(np.begin(), np.end(), std::string(e.key)) != np.end()) continue;
            if (std::string(e.source).rfind("holiday:", 0) == 0) {  // holiday colors: a holiday that has a visitor (or the Sleigh)
                CHECK(!gh::holiday_paints(std::string(e.source).substr(8)).empty());
                const std::string h = std::string(e.source).substr(8);
                CHECK(h == "christmas" || !gh::talk::visitor_cars(h).empty());
                continue;
            }
            if (std::string(e.source) == "trade" || std::string(e.source) == "owner" || std::string(e.source) == "secret") continue;  // trade-only and Owner reward colors: a customer trades them (trades.cpp)
            if (std::string(e.source) == "diag:hard") continue;  // diagnose job rare rewards (test_diagnose.inc)
            if (*e.source) {  // badge colors (paint round 2): the badge must exist
                const std::string id = std::string(e.source).substr(6);
                CHECK(std::string(e.source).rfind("badge:", 0) == 0);
                bool there = false;
                for (const auto& b : gh::badges()) there = there || id == b.id;
                CHECK(there);
                continue;
            }
            int n = 0;
            for (const auto& j : story)
                if (j.reward_paint == e.key) { ++n; CHECK(!j.reward_note.empty() && j.reward_note.size() < 160); }
            if (n != 1) std::printf("  paint %s unlocked by %d jobs\n", e.key, n);
            CHECK(n == 1);
        }
        auto bad = nlohmann::json::parse(R"({"jobs": [{"id": 100, "car": "Bronco", "fee": 1, "request": "x", "reward": {"paint": "gold"}}]})");
        std::vector<gh::Job> o;
        CHECK(!gh::parse_story(bad, pack, gh::list_cars(pack), o, err) && err.find("gold") != std::string::npos);
    }
    gh::Mechanic s; s.name = "T"; s.paints = {"barn_red"};
    gh::OwnedCar oc; oc.car_id = 5; oc.paint = 27; oc.finish = 2; s.cars.push_back(oc);
    auto back = gh::Mechanic::from_json(s.to_json());
    CHECK(back && back->paints.size() == 1 && back->paints[0] == "barn_red");
    CHECK(back && back->cars.size() == 1 && back->cars[0].finish == 2 && back->cars[0].paint == 27);
}

TEST(career_job_extras) {
    gh::AssetPack pack;
    if (!pack.open(GH_DEFAULT_ASSETS)) return;
    gh::CarDef def;
    std::string err;
    if (!gh::load_cardef(pack, "bronco", def, err)) { CHECK(false); return; }
    const auto decals = gh::load_decals(pack);
    CHECK(!decals.empty());
    std::mt19937 g(9);
    std::uniform_real_distribution<float> U(0, 1);
    auto rnd = [&] { return U(g); };
    gh::CommentBook book;
    CHECK(gh::load_comments(pack, book));
    int counts[9] = {}, by_skill[5] = {};
    for (int skill = 0; skill <= 4; ++skill)
        for (int n = 0; n < 300; ++n) {
            auto j = gh::make_random_job(book, def, rnd, {skill, true, true, true});
            if (!j) continue;
            const float fee0 = j->fee;
            const std::string req0 = j->request();
            gh::add_extras(*j, def, decals, skill, rnd);
            float pay = 0;
            for (const auto& e : j->extras) { ++counts[e.kind]; if (e.kind != gh::Job::Extra::deadline) pay += e.pay; }
            by_skill[skill] += int(j->extras.size());
            CHECK(std::fabs(j->fee - fee0 - pay) < 0.01f);
            CHECK(j->extras.empty() ? j->request() == req0 : j->request().size() > req0.size());
            if (skill == 0) CHECK(j->extras.empty());
            if (skill == 1) CHECK(j->extras.size() <= 1 && (j->extras.empty() || j->extras[0].kind == gh::Job::Extra::upgrade));
            if (skill == 3) CHECK(j->extras.size() <= 2 && (j->extras.size() >= 1 || j->request().size() > 250));
            if (skill == 4) CHECK(j->extras.size() <= 3 && (j->extras.size() >= 2 || j->request().size() > 250));  // long ones: fewer
            CHECK(j->extras.empty() || j->request().size() <= 320);           // fits the job box
            // Kept in the save while the job runs.
            auto back = gh::job_from_json(gh::job_to_json(*j));
            CHECK(back && back->extras.size() == j->extras.size());
            for (size_t i = 0; back && i < j->extras.size(); ++i)
                CHECK(back->extras[i].kind == j->extras[i].kind && back->extras[i].a == j->extras[i].a && back->extras[i].b == j->extras[i].b);
            if (skill == 4 && n < 60) {  // every extra can be done on the car
                gh::Auto car(def);
                gh::setup_job_car(*j, car);
                gh::extras_setup(*j, car);
                gh::Mechanic m;
                for (const auto& e : j->extras) if (e.kind == gh::Job::Extra::remove) CHECK(car.is_fitted(e.a));
                CHECK(j->extras.empty() || !gh::extras_done(*j, car, m) || std::all_of(j->extras.begin(), j->extras.end(),
                      [](const gh::Job::Extra& e) { return e.kind == gh::Job::Extra::deadline; }));
                for (const auto& e : j->extras) {
                    if (e.kind == gh::Job::Extra::decal) m.job_decals.push_back({e.a, e.b});
                    if (e.kind == gh::Job::Extra::paint) { m.job_paint = e.a; m.job_finish = e.b; m.job_style = e.style; }
                    if (e.kind == gh::Job::Extra::rusty) m.job_worn = 3;
                    if (e.kind == gh::Job::Extra::inside) { gh::OwnedCar oc; oc.in_workshop = true; oc.look.inside = e.a; m.cars.push_back(oc); }
                    if (e.kind == gh::Job::Extra::upgrade) CHECK(gh::fit_upgrades(car, e.parts.empty() ? std::vector<int>{e.a} : e.parts));   // a bolt-on, a swap, or a package (K1)
                    if (e.kind == gh::Job::Extra::wheels || e.kind == gh::Job::Extra::perf) CHECK(gh::fit_upgrades(car, e.parts));
                    if (e.kind == gh::Job::Extra::remove) CHECK(car.remove(e.a));
                }
                CHECK(gh::extras_done(*j, car, m));
                const std::string st = gh::extras_status(*j, &car, m, def, decals);
                CHECK(st.find("still to do") == std::string::npos);
            }
        }
    CHECK(by_skill[0] == 0 && by_skill[1] > 20 && by_skill[1] < 120 && by_skill[2] > 50 && by_skill[4] > by_skill[3]);
    for (int k = 0; k < 6; ++k) CHECK(counts[k] > 10);  // every kind comes up (the Bronco has no rims and tires)
    CHECK(counts[gh::Job::Extra::wheels] == 0);   // (the kit cars: upgrades_job_extras_on_kit_cars)
    // Tips and labels.
    gh::Job j;
    j.extras.push_back({gh::Job::Extra::deadline, -1, -1, 20, 60});
    CHECK(gh::extras_tip(j, 20 * 60) == 60 && gh::extras_tip(j, 20 * 60 + 1) == 0);
    j.extras.push_back({gh::Job::Extra::paint, 15, -1, 0, 150});
    CHECK(gh::extras_list(j, def, decals) == "Extras: Back within 20 minutes for a $60 tip; Paint the whole car Forest Green.");
    gh::Mechanic m;
    m.work_time = 100; m.job_start_time = 40;
    CHECK(gh::extras_status(j, nullptr, m, def, decals) == "Back within 20 minutes for a $60 tip: 19:00 left\nPaint the whole car Forest Green: still to do");
    // Story extras by name.
    const auto cars = gh::list_cars(pack);
    std::vector<gh::Job> out;
    auto doc = nlohmann::json::parse(std::string(R"({"jobs": [{"id": 121, "car": "bronco", "fee": 900, "request": "Restore it.",
        "extras": [{"decal": ")") + decals[0].name + R"(", "part": "Hood", "pay": 20}, {"paint": 15}, {"upgrade": "Spotlights"}, {"minutes": 30, "pay": 100}]}]})");
    CHECK(gh::parse_story(doc, pack, cars, out, err));
    CHECK(out.size() == 1 && out[0].extras.size() == 4 && out[0].extras[0].a == decals[0].id && out[0].extras[0].pay == 20 && out[0].allow_custom);
    std::vector<gh::Job> o2;
    CHECK(!gh::parse_story(nlohmann::json::parse(R"({"jobs": [{"id": 121, "car": "bronco", "fee": 9, "request": "x", "extras": [{"decal": "Nope"}]}]})"), pack, cars, o2, err) && err.find("no decal") != std::string::npos);
    gh::Mechanic sv; sv.name = "D"; sv.job_decals = {{3, 103}}; sv.job_start_time = 77;
    auto back = gh::Mechanic::from_json(sv.to_json());
    CHECK(back && back->job_decals.size() == 1 && back->job_decals[0][1] == 103 && back->job_start_time == 77);
}

TEST(decal_extra_pack) {
    gh::AssetPack p;
    if (!p.open(GH_DEFAULT_ASSETS)) return;
    auto all = gh::load_decals(p);
    int added = 0, locked = 0;
    for (const auto& d : all) {
        if (!d.added) continue;
        ++added;
        locked += !d.unlock.empty();
        CHECK(d.id >= 6000 && p.exists(d.image));
        if (d.name.size() > 0 && !d.recolor) CHECK(d.price >= 15);  // only the flags keep their own colors
    }
    CHECK(added >= 21 && locked >= 8);
    const auto original = gh::decals_on_sale(all, {}, false);
    for (const auto& d : original) CHECK(!d.added);
    const auto start = gh::decals_on_sale(all, {}, true);
    CHECK(start.size() == original.size() + size_t(added - locked));
    const auto hank = gh::decals_on_sale(all, {"decal:bar_h_brand"}, true);
    CHECK(hank.size() == start.size() + 1);
    // Every story unlock names a decal that exists.
    std::vector<gh::Job> story;
    std::string err;
    CHECK(gh::load_story(p, gh::list_cars(p), story, err));
    int unlocks = 0, special_unlocks = 0, farm_unlocks = 0, kit_unlocks = 0;
    for (const auto& j : story) {
        if (j.reward_unlock.empty()) continue;
        if (j.reward_unlock.rfind("kit:", 0) == 0) { ++kit_unlocks; continue; }  // K4 themed kits (parts, not decals)
        if (j.special && j.id >= 300 && j.id <= 310) ++farm_unlocks;  // Farmer Earl and the farm specials
        else ++(j.special ? special_unlocks : unlocks);
        bool found = j.reward_unlock.rfind("finish:", 0) == 0;
        for (const auto& d : all) found |= d.unlock == j.reward_unlock;
        CHECK(found);
    }
    const bool ch3 = p.exists("story/chapter3.json");  // Chapter 3 adds 4 story and 5 bike special unlocks
    const bool ch4 = p.exists("story/chapter4.json");  // Chapter 4: 4 decals, 1 special
    CHECK(unlocks == (ch3 ? 9 : 5) + (ch4 ? 4 : 0) && special_unlocks == (ch3 ? 10 : 5) + (ch4 ? 1 : 0));  // + Chapter 2's Candy finish
    CHECK(farm_unlocks == 0 || farm_unlocks == 3);
    CHECK(kit_unlocks == 0 || kit_unlocks == 4);  // surf, hot rod, rally, mail  // best in show, full pull champ, parade star
    gh::Mechanic m; m.name = "U"; m.unlocks = {"decal:pit_crew"};
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->unlocks.size() == 1 && back->unlocks[0] == "decal:pit_crew");
}

TEST(decal_catalog_sections) {
    gh::AssetPack p;
    if (!p.open(GH_DEFAULT_ASSETS)) return;
    auto all = gh::load_decals(p);
    auto sale = gh::decals_on_sale(all, {}, true);
    // sorted by section, then id
    for (size_t i = 1; i < sale.size(); ++i) {
        int a = gh::decal_section_index(sale[i - 1].section), b = gh::decal_section_index(sale[i].section);
        CHECK(a < b || (a == b && sale[i - 1].id < sale[i].id));
    }
    auto starts = gh::section_starts(sale);
    CHECK(starts.size() == gh::decal_sections().size());
    int last = -1;
    for (size_t k = 0; k < starts.size(); ++k) {
        if (starts[k] < 0) continue;
        CHECK(starts[k] > last);
        CHECK(gh::decal_section_index(sale[size_t(starts[k])].section) == int(k));
        last = starts[k];
    }
    // every section a player can see without unlocks has a good amount
    for (size_t k = 0; k < starts.size(); ++k) {
        if (std::string(gh::decal_sections()[k].key) == "unlocked") continue;
        int n = 0;
        for (const auto& d : sale) n += d.section == gh::decal_sections()[k].key;
        CHECK(n == 0 || n >= 12);  // an older pack may not have a newer section yet
    }
    // holiday stickers have no date limit: all on sale
    int hol = 0;
    for (const auto& d : sale) hol += d.section == "holiday";
    CHECK(hol >= 40);
    // original mode keeps the original packs only, in id order
    auto orig = gh::decals_on_sale(all, {}, false);
    for (size_t i = 1; i < orig.size(); ++i) CHECK(orig[i - 1].id < orig[i].id && !orig[i].added);
}

TEST(special_customers) {
    gh::AssetPack p;
    if (!p.open(GH_DEFAULT_ASSETS)) return;
    const auto cars = gh::list_cars(p);
    std::vector<gh::Job> story;
    std::string err;
    CHECK(gh::load_story(p, cars, story, err));
    int specials = 0;
    for (const auto& j : story) specials += j.special && j.id != gh::rarehires::kTruckJob;  // Roy's truck: only with the rare hire (rarehires.h)
    int rig_specials = 0, offroad_specials = 0, farm_specials = 0, secret_specials = 0;  // Chapters 4 and 5 and the farm, when the pack has the vehicles
    for (const auto& j : story) {
        rig_specials += j.special && gh::chapter5_special(j.id);
        offroad_specials += j.special && j.id >= 250 && j.id <= 254;  // Chapter 4 specials
        farm_specials += j.special && j.id >= 300 && j.id <= 310;     // Farmer Earl and the farm specials (story/farm.json)
        secret_specials += j.special && gh::secret_customer(j.id);    // shop growth U13 (story/farm.json too)
    }
    CHECK(rig_specials == 0 || rig_specials == 5);
    CHECK(offroad_specials == 0 || offroad_specials == 5);
    CHECK(farm_specials == 0 || farm_specials == 11);
    CHECK(secret_specials == 0 || secret_specials == 5);
    CHECK(specials == (p.exists("story/chapter3.json") ? 10 : 5) + offroad_specials + rig_specials + farm_specials + secret_specials);  // 5 car, 5 bike, 5 off-road and 5 rig special customers
    gh::Mechanic m;
    m.skill = 1;
    CHECK(!gh::special_due(m, 0.0f));  // not before Handy
    m.skill = 2;
    CHECK(gh::special_due(m, 0.0f) && !gh::special_due(m, 1.0f / 39.0f));  // about 1 in 40
    // story_next never hands out a special, even when every story job is done
    for (const auto& j : story) if (!j.special) m.set_job_done(j.id);
    m.skill = 4;
    CHECK(gh::story_next(story, m, cars, true, false) == nullptr);
    CHECK(gh::story_next(story, m, cars, true, true) == nullptr);
    m.chapter5_opened = true;  // the rig specials wait for Chapter 5
    for (const char* k : {"trades", "rig_jobs", "flip_big_score", "phoenix"}) m.stats[k] = 20;  // and the secret ones for their conditions
    m.random_done = 250;
    // each one only once, then a 10 random job gap
    std::set<int> seen;
    for (int k = 0; k < specials; ++k) {
        const gh::Job* s = gh::pick_special(story, m, cars, 0.99f);
        CHECK(s && s->special && !seen.count(s->id));
        if (!s) break;
        seen.insert(s->id);
        m.set_job_done(s->id);
        gh::count_job(m, false, 0.5f, true);
        CHECK(m.jobs_since_special == 0 && !gh::special_due(m, 0.0f));
        for (int r = 0; r < gh::kSpecialGap; ++r) gh::count_job(m, true, 0.5f);
        CHECK(gh::special_due(m, 0.0f));
    }
    CHECK(gh::pick_special(story, m, cars, 0.0f) == nullptr);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->jobs_since_special == m.jobs_since_special);
}

TEST(aged_cars) {
    gh::AssetPack p;
    if (!p.open(GH_DEFAULT_ASSETS)) return;
    const auto cars = gh::list_cars(p);
    std::vector<gh::Job> story;
    std::string err;
    CHECK(gh::load_story(p, cars, story, err));
    int barn = 0;
    for (const auto& j : story) barn += j.arrive_worn >= 2;
    CHECK(barn >= 6);
    // a bad worn value is an error
    nlohmann::json doc = {{"jobs", {{{"id", 150}, {"car", "bronco"}, {"fee", 500}, {"worn", "moldy"}, {"request", "x"},
                                     {"hints", {"y"}}, {"thanks", "z"}}}}};
    std::vector<gh::Job> one;
    CHECK(!gh::parse_story(doc, p, cars, one, err) && err.find("worn") != std::string::npos);
    // the paint matches the parts
    const gh::CarInfo* bronco = nullptr;
    for (const auto& c : cars) if (c.folder == "bronco") bronco = &c;
    gh::CarDef def;
    if (!bronco || !gh::load_cardef(p, bronco->folder, def, err)) { CHECK(false); return; }
    gh::Auto a(def);
    a.fill_stock(3);
    CHECK(gh::worn_for_condition(a) == 0);
    auto parts = a.fitted();
    for (auto& f : parts) f.condition = 0;
    a.set_fitted(parts);
    CHECK(gh::worn_for_condition(a) == 3);
    for (auto& f : parts) f.condition = 2;
    a.set_fitted(parts);
    CHECK(gh::worn_for_condition(a) == 2);
    // random arrivals: mostly fresh
    int aged = 0;
    for (int i = 0; i < 1000; ++i) aged += gh::random_arrival_worn(float(i) / 1000.0f) > 0;
    CHECK(aged == 150);
    // the rat rod extra needs Rusty paint sprayed during the job
    gh::Job job;
    gh::Job::Extra e;
    e.kind = gh::Job::Extra::rusty;
    job.extras.push_back(e);
    gh::Mechanic m;
    CHECK(!gh::extras_done(job, a, m));
    m.job_worn = 2;
    CHECK(!gh::extras_done(job, a, m));
    m.job_worn = 3;
    CHECK(gh::extras_done(job, a, m));
    // saved
    m.name = "R";
    gh::OwnedCar c; c.car_id = bronco->id; c.worn = 3;
    m.cars.push_back(c);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->job_worn == 3 && back->cars.size() == 1 && back->cars[0].worn == 3);
    job.arrive_worn = 2;
    job.id = gh::kRandomJobId;
    auto jj = gh::job_from_json(gh::job_to_json(job));
    CHECK(jj && jj->arrive_worn == 2 && jj->extras.size() == 1 && jj->extras[0].kind == gh::Job::Extra::rusty);
}

TEST(paint_value) {
    CHECK(gh::paint_value_factor(0) == 1.0f);
    for (int w = 1; w <= 3; ++w) CHECK(gh::paint_value_factor(w) < gh::paint_value_factor(w - 1) && gh::paint_value_factor(w) >= 0.85f);
    CHECK(gh::paint_value_factor(9) == gh::paint_value_factor(3));
}

TEST(career_vehicle_unlock_goals) {
    gh::Mechanic m;
    gh::CarInfo c;
    CHECK(gh::vehicle_open(c, m));  // no unlock: always
    c.unlock = "secret";
    CHECK(!gh::vehicle_open(c, m));
    c.unlock = "jobs25";
    CHECK(!gh::vehicle_open(c, m));
    m.random_done = 25;
    CHECK(gh::vehicle_open(c, m));
    c.unlock = "finish:candy";  // an unlock key the mechanic holds
    CHECK(!gh::vehicle_open(c, m));
    m.unlocks.push_back("finish:candy");
    CHECK(gh::vehicle_open(c, m));
    for (const auto& g : gh::vehicle_unlock_goals()) CHECK(!gh::vehicle_unlock_text(g).empty() && gh::vehicle_unlock_text(g) != g);
    CHECK(gh::vehicle_unlock_text("") == "always open");
}

TEST(career_vehicle_unlock_read_from_car_json_and_index) {
    const auto dir = std::filesystem::temp_directory_path() / "gh_unlock_pack";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir / "cars" / "lockme");
    { std::ofstream o(dir / "cars" / "index.json"); o << R"([{"folder":"lockme","name":"Lock Me","id":1200,"unlock":"rival"}])"; }
    { std::ofstream o(dir / "MANIFEST.txt"); o << std::string(64, '0') << "  cars/index.json\n"; }
    gh::AssetPack p;
    CHECK(p.open(gh::u8str(dir)));
    const auto cars = gh::list_cars(p);
    CHECK(cars.size() == 1 && cars[0].unlock == "rival");
    std::filesystem::remove_all(dir);
}

TEST(career_vehicle_months_owners_steers_and_part_unlock) {
    namespace fs = std::filesystem;
    const auto dir = fs::temp_directory_path() / "gh_round2_pack";
    fs::remove_all(dir);
    fs::create_directories(dir / "cars" / "sleighish");
    { std::ofstream o(dir / "cars" / "index.json");
      o << R"([{"folder":"sleighish","name":"Sleighish","id":1201,"months":[12,11,12,13],"owner_roles":["collector","farmer"],"surprise_owner":"granny"}])"; }
    { std::ofstream o(dir / "cars" / "sleighish" / "car.json");
      o << R"({"name":"Sleighish","id":1201,"months":[12],"owner_roles":["collector"],"surprise_owner":"granny",
               "steers":[{"node":"^lfwheel","pivot":[50,10,-30]}],
               "parts":[{"record":[{"tag":300,"value":1},{"tag":301,"value":"Seat"}]},
                        {"record":[{"tag":300,"value":2},{"tag":301,"value":"Gold Bell"}],"unlock":"secret"}]})"; }
    { std::ofstream o(dir / "MANIFEST.txt");
      o << std::string(64, '0') << "  cars/index.json\n" << std::string(64, '0') << "  cars/sleighish/car.json\n"; }
    gh::AssetPack p;
    CHECK(p.open(gh::u8str(dir)));
    const auto cars = gh::list_cars(p);
    CHECK(cars.size() == 1);
    if (cars.size() != 1) return;
    CHECK(cars[0].months == (std::vector<int>{12, 11}));                      // bad and repeated months left out
    CHECK(gh::vehicle_in_season(cars[0], 12) && gh::vehicle_in_season(cars[0], 11) && !gh::vehicle_in_season(cars[0], 6));
    CHECK(gh::vehicle_in_season(cars[0], 0));                                 // no clock: always
    gh::talk::Library lib;
    const gh::talk::VehicleTag t = gh::talk::vehicle_tag(lib, &cars[0], "car");
    CHECK(t.owners == (std::vector<std::string>{"collector", "farmer"}) && t.surprise == "granny");
    gh::CarDef def;
    std::string err;
    CHECK(gh::load_cardef(p, "sleighish", def, err, false));
    CHECK(def.steers.size() == 1 && def.steers[0].node == "^lfwheel" && std::fabs(def.steers[0].angle) > 0.2f && def.steers[0].axis.y == 1);
    CHECK(def.part(2) && def.part(2)->unlock == "secret");                    // read without the kit: all parts
    // the game's load (with the kit): a locked part stays out until the check opens it
    gh::set_parts_kit(true);
    gh::set_part_unlock_check(nullptr);
    gh::CarDef game;
    CHECK(gh::load_cardef(p, "sleighish", game, err, true) && game.part(1) && !game.part(2));
    gh::set_part_unlock_check([](const std::string& k, const std::string& f, const std::string& n) {
        return k == "secret" && f == "sleighish" && n == "Gold Bell";
    });
    CHECK(gh::load_cardef(p, "sleighish", game, err, true) && game.part(2));
    gh::set_part_unlock_check(nullptr);
    gh::set_parts_kit(false);
    fs::remove_all(dir);
}

TEST(farm_specials_wait_for_their_month_and_earl) {
    gh::AssetPack p;
    if (!p.open(GH_DEFAULT_ASSETS) || !p.exists("story/farm.json")) return;
    const auto cars = gh::list_cars(p);
    std::vector<gh::Job> story;
    std::string err;
    CHECK(gh::load_story(p, cars, story, err));
    auto find = [&](int id) -> const gh::Job* { for (const auto& j : story) if (j.id == id) return &j; return nullptr; };
    const gh::Job* earl2 = find(301);
    const gh::Job* parade = find(303);
    CHECK(earl2 && earl2->needs == 300 && earl2->min_skill == 2);
    CHECK(parade && parade->months.size() == 2);
    gh::Mechanic m;
    m.skill = 4;
    for (const auto& j : story) if (j.special && (j.id < 300 || j.id > 310)) m.set_job_done(j.id);  // only the farm ones left
    auto offered = [&](int id) {
        for (int k = 0; k < 40; ++k) {
            const gh::Job* s = gh::pick_special(story, m, cars, (float(k) + 0.5f) / 40.0f);
            if (s && s->id == id) return true;
        }
        return false;
    };
    gh::set_pick_month(1);
    CHECK(!offered(301));  // Earl's second job waits for the first
    CHECK(!offered(303) && offered(307));  // no July 4 parade in January, snow jobs yes
    m.set_job_done(300);
    CHECK(offered(301));
    gh::set_pick_month(7);
    CHECK(offered(303) && !offered(307));
    m.skill = 1;
    CHECK(!offered(302));  // the county fair pull wants a seasoned mechanic
    gh::set_pick_month(0);
    CHECK(gh::farm_season(4) && gh::farm_season(10) && !gh::farm_season(7) && !gh::farm_season(1));
}
