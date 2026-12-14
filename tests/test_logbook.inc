// Enhanced vehicle logbook (src/logbook.h, gap check C4): past owners, entries written from changes, the resale
// bonus, the save round trip and the lines screens draw.
#include "logbook.h"

namespace {
gh::OwnedCar logbook_car() {
    gh::OwnedCar c;
    c.car_id = 3;
    c.career_num = 5;
    c.paint = 2;
    for (int i = 0; i < 4; ++i) c.parts.push_back({100 + i, 3, 1, 0, true, 0});
    return c;
}
gh::logbook::Namer logbook_names() {
    gh::logbook::Namer n;
    n.part = [](int, int id) { return "Part " + std::to_string(id); };
    n.paint = [](int i) { return i == 7 ? std::string("Brick Red") : std::string(); };
    return n;
}
}  // namespace

TEST(logbook_past_owners_by_age_class_and_seed) {
    namespace lb = gh::logbook;
    const auto a = lb::past_owners("muscle", 1967, 2026, 42), b = lb::past_owners("muscle", 1967, 2026, 42);
    CHECK(a == b);                                      // same seed, same story
    CHECK(!a.empty() && int(a.size()) <= lb::kMaxOwners);
    CHECK(a.front().rfind("1967 to ", 0) == 0);          // the first owner had it new
    CHECK(a.back().find(" to 2026: ") != std::string::npos);
    CHECK(lb::past_owners("sport", 2025, 2026, 1).size() == 1);  // a nearly new bike: one owner
    const auto santa = lb::past_owners("holiday", 1900, 2026, 9);
    CHECK(santa.size() == 1 && santa[0].find("North Pole") != std::string::npos);
    const auto unknown = lb::past_owners("", 0, 2026, 3);  // no year: no years shown
    CHECK(!unknown.empty() && unknown[0].find(" to ") == std::string::npos);
    bool varied = false;
    for (uint32_t s = 0; s < 20 && !varied; ++s) varied = lb::past_owners("work", 1977, 2026, s) != a;
    CHECK(varied);
    for (uint32_t s = 0; s < 200; ++s)  // never the same owner twice on one car
        for (const char* cls : {"family", "work", "muscle", "luxury", "race", "police", "cruiser", "offroad", "camper", "rig", "cab"}) {
            const auto v = lb::past_owners(cls, 1950, 2026, s);
            for (size_t i = 0; i < v.size(); ++i)
                for (size_t k = i + 1; k < v.size(); ++k) CHECK(v[i].substr(v[i].find(':')) != v[k].substr(v[k].find(':')));
        }
}

TEST(logbook_entries_from_changes_resale_and_rows) {
    namespace lb = gh::logbook;
    const auto names = logbook_names();
    gh::OwnedCar c = logbook_car();
    lb::start(c, 3, {"1967 to 1990: Someone.", "1990 to 2026: Someone else."}, "Bought at auction for $1,200.");
    CHECK(c.log.size() == 3 && c.log_snap.set);
    CHECK(lb::past_owner_count(c) == 2 && lb::own_work(c) == 0 && lb::resale_factor(c) == 1.0f);
    CHECK(!lb::pending(c) && lb::sync(c, 4, names) == 0);
    // wear alone is not news
    c.parts[0].condition = 1;
    CHECK(!lb::pending(c) && lb::sync(c, 4, names) == 0 && c.log.size() == 3);
    // a part fixed up, one fitted, one taken off, a tire size, a fresh coat and a dyno best
    c.parts[0].condition = 3;
    c.parts.erase(c.parts.begin() + 1);
    c.parts.push_back({200, 3, 0, 0, true, 0});
    c.parts[1].size = 1;
    c.paint = 7;
    c.finish = 1;
    c.dyno_best = 240;
    CHECK(lb::pending(c) && lb::own_work(c) == 1);
    CHECK(lb::sync(c, 6, names) == 3);
    CHECK(!lb::pending(c));
    const auto& w = c.log[3];
    CHECK(w.kind == "work" && w.day == 6);
    CHECK(w.text.find("New: Part 200.") != std::string::npos);
    CHECK(w.text.find("Renewed: Part 100.") != std::string::npos);
    CHECK(w.text.find("Taken off: Part 101.") != std::string::npos);
    CHECK(w.text.find("New tire size.") != std::string::npos);
    CHECK(c.log[4].kind == "paint" && c.log[4].text == "Painted Brick Red metallic.");
    CHECK(c.log[5].kind == "dyno" && c.log[5].text == "Dyno best: 240 hp.");
    CHECK(lb::own_work(c) == 3 && !lb::full(c));
    CHECK(std::abs(lb::resale_factor(c) - 1.03f) < 1e-5f);
    // a fresh coat over tired paint counts; paint aging does not
    c.worn = 2;
    CHECK(lb::sync(c, 7, names) == 0);
    c.worn = 0;
    CHECK(lb::sync(c, 8, names) == 1 && c.log.back().kind == "paint");
    CHECK(lb::full(c) && std::abs(lb::resale_factor(c) - 1.04f) < 1e-5f);
    c.dyno_best = 300;
    lb::sync(c, 9, names);
    CHECK(std::abs(lb::resale_factor(c) - 1.04f) < 1e-5f);  // capped
    lb::add(c, 9, "auction", "Went to auction. Nobody bid.");
    // the lines screens draw
    CHECK(lb::summary(c) == "Logbook: 2 owners before you, 7 entries (full)");
    const auto card = lb::card_lines(c, 2);
    CHECK(card.size() == 3 && card[1] == "Day 9: Went to auction. Nobody bid." && card[2] == "Day 9: Dyno best: 300 hp.");
    const auto rows = lb::rows(c);
    CHECK(rows.size() == c.log.size() && rows.front().kind == "auction");
    CHECK(rows[rows.size() - 1].text == "1967 to 1990: Someone." && rows[rows.size() - 2].kind == "owner");
    CHECK(lb::when(rows.back()) == "Before you" && lb::when(rows.front()) == "Day 9");
    // many entries: your oldest drop off, past owners stay
    for (int i = 0; i < 100; ++i) lb::add(c, 10 + i, "work", "Entry " + std::to_string(i));
    CHECK(c.log.size() == lb::kMaxEntries && lb::past_owner_count(c) == 2 && c.log.back().text == "Entry 99");
    // a vehicle with no logbook yet only gets its snapshot
    gh::OwnedCar fresh = logbook_car();
    CHECK(lb::sync(fresh, 1, names) == 0 && fresh.log_snap.set && fresh.log.empty() && lb::card_lines(fresh, 2).empty());
    CHECK(lb::resale_factor(fresh) == 1.0f);
}

TEST(logbook_save_round_trip) {
    namespace lb = gh::logbook;
    gh::Mechanic m;
    m.name = "Fett";
    gh::OwnedCar c = logbook_car();
    lb::start(c, 2, {"1977 to 2026: A farmer."}, "Came to you as a reward.");
    c.parts[2].condition = 0;
    c.style = "Flames";
    m.cars.push_back(c);
    m.cars.push_back(logbook_car());  // no logbook: nothing saved for it
    const auto j = m.to_json();
    CHECK(!j["cars"][1].contains("log") && !j["cars"][1].contains("log_snap"));
    auto back = gh::Mechanic::from_json(j);
    CHECK(back.has_value() && back->cars.size() == 2);
    const gh::OwnedCar& b = back->cars[0];
    CHECK(b.log.size() == 2 && b.log[0].kind == "owner" && b.log[1].text == "Came to you as a reward." && b.log[1].day == 2);
    CHECK(b.log_snap.set && b.log_snap.parts == c.log_snap.parts && b.log_snap.paint == 2);
    CHECK(lb::pending(b) == lb::pending(c));
    CHECK(!back->cars[1].log_snap.set && back->cars[1].log.empty());
    // a broken logbook in a save is skipped, not fatal
    auto bad = j;
    bad["cars"][0]["log"] = {{1, 2}, "x", {3, "work", "Fine."}};
    bad["cars"][0]["log_snap"]["parts"] = {{1}, "y"};
    auto back2 = gh::Mechanic::from_json(bad);
    CHECK(back2.has_value() && back2->cars[0].log.size() == 1 && back2->cars[0].log_snap.parts.empty());
}
