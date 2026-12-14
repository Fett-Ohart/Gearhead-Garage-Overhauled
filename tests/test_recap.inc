// Gap-check N11 (src/recap.h): the finale only once, only after the story, and a recap that reads well.
#include "recap.h"

TEST(recap_finale_and_lines) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    const auto jobs = gh::load_jobs(p);
    gh::Mechanic m;
    m.name = "Fett";
    CHECK(!gh::recap::story_finished(m, jobs) && !gh::recap::finale_due(m, jobs));  // a fresh career
    gh::recap::mark_seen(m);
    CHECK(m.stats["finale"] == 1);
    CHECK(gh::recap::farewells().size() >= 5);
    for (const auto& f : gh::recap::farewells()) CHECK(!f.face.empty() && !f.text.empty() && f.text.size() < 200);
    auto has = [](const std::vector<gh::recap::Line>& ls, const std::string& w) {
        for (const auto& l : ls)
            if (l.words.find(w) != std::string::npos) return true;
        return false;
    };
    gh::recap::Facts f;
    f.rank = "Learning";
    f.badges = 1;
    f.badges_total = 95;
    auto short_career = gh::recap::lines(m, f);
    CHECK(short_career.front().kind == gh::recap::Line::title && short_career.front().words == "Fett's Garage");
    CHECK(!has(short_career, "The People") && !has(short_career, "Best Dyno Pull"));  // empty sections are left out
    CHECK(has(short_career, "Ratloop") && short_career.back().words == "There's always another car.");
    // a long career fills every section
    m.stats["people_met"] = 120;
    m.stats["earned"] = 254300;
    m.stats["trades"] = 3;
    f.fixed_by_kind = {{"car", 40}, {"bike", 6}, {"rig", 1}};
    gh::Staff s;
    s.name = "Dusty";
    s.jobs = 30;
    m.staff.push_back(s);
    gh::DynoBest d;
    d.name = "Mustang";
    d.sheet.hp = 412;
    m.dyno_wall.push_back(d);
    auto long_career = gh::recap::lines(m, f);
    CHECK(has(long_career, "$254,300") && has(long_career, "40 cars, 6 bikes, 1 big rig") && has(long_career, "Vehicles sent home: 47"));
    CHECK(has(long_career, "412 hp, Mustang") && has(long_career, "Dusty") && has(long_career, "3 trades taken"));
    for (const auto& l : long_career) CHECK(l.words.size() < 48);  // one line each at 640 wide
}
