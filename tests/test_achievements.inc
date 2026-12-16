#include <set>
#include "autocar.h"
#include "jobs.h"
#include "achievements.h"

TEST(achievements_list_and_awards) {
    const auto& list = gh::badges();
    CHECK(list.size() == 142 && std::string(list.back().id) == "legend" && list.back().secret);
    int secret = 0;
    std::set<std::string> ids;
    for (const auto& b : list) {
        secret += b.secret ? 1 : 0;
        ids.insert(b.id);
        CHECK(std::string(b.name).find('\'') == std::string::npos);  // the fonts have no apostrophe
    }
    CHECK(secret == 20 && ids.size() == 142);  // (2 crew flip badges) 15 secret badges plus Legend (8 bike + 5 Chapter 5 + 10 customer + Shafted by Santa + Every Holiday + 2 paint + 8 off-road after the first 57; 4 JunkYard; 6 car shows with Judges Pet; 6 diagnose with Sherlock; 8 farm with Old Friend and Mower Madness; 6 holiday arcs; 2 StoreRoom; 2 rare hires; 3 extra shops)
    gh::Mechanic m;
    gh::BadgeFacts f;
    CHECK(gh::award_badges(m, f, "Dec 12 2026").empty());  // a new mechanic has earned nothing
    m.random_done = 10;
    m.cash = 12000;
    m.skill = 2;
    f.photos = 1;
    auto got = gh::award_badges(m, f, "Dec 12 2026");
    std::set<std::string> names;
    for (int i : got) names.insert(list[size_t(i)].id);
    CHECK((names == std::set<std::string>{"first_wrench", "open_for_business", "say_cheese", "handy_now", "five_figures"}));
    CHECK(gh::badge_date(m, "handy_now") == "Dec 12 2026" && gh::badges_earned(m) == 5);
    CHECK(gh::award_badges(m, f, "Jan 1 2027").empty() && gh::badge_date(m, "handy_now") == "Dec 12 2026");  // once
    auto back = gh::Mechanic::from_json(m.to_json());  // kept in the save
    CHECK(back && gh::badges_earned(*back) == 5);
    // story jobs by number; specials; the six story colors
    for (int j : {101, 103, 105, 107, 109, 120, 141}) m.set_job_done(j);
    m.paints = {"ranger_green", "candy_apple_red", "primer_grey", "barn_red", "harvest_gold", "pit_crew_orange"};
    got = gh::award_badges(m, f, "d");
    names.clear();
    for (int i : got) names.insert(list[size_t(i)].id);
    CHECK(names.count("picketts_favourite") && names.count("barn_red") && names.count("special_guest") &&
          names.count("rare_colours") && !names.count("all_the_specials") && !names.count("chapter_one"));
    // One of Each: every official car owned at some point (a car sold still counts)
    f.official_cars = {1, 2};
    gh::OwnedCar c1;
    c1.car_id = 1;
    m.cars.push_back(c1);
    gh::award_badges(m, f, "d");
    CHECK(!gh::badge_earned(m, "one_of_each") && gh::stat(m, "car:1") == 1);
    m.cars.clear();
    gh::OwnedCar c2;
    c2.car_id = 2;
    m.cars.push_back(c2);
    gh::award_badges(m, f, "d");
    CHECK(gh::badge_earned(m, "one_of_each"));
    // counts with prefixes: 20 colors, 25 stickers
    for (int i = 0; i < 19; ++i) m.stats["color:" + std::to_string(i)] = 1;
    gh::award_badges(m, f, "d");
    CHECK(!gh::badge_earned(m, "rainbow"));
    m.stats["color:19"] = 1;
    gh::award_badges(m, f, "d");
    CHECK(gh::badge_earned(m, "rainbow"));
}

TEST(achievements_car_and_job_bookkeeping) {
    gh::Mechanic m;
    gh::OwnedCar c;
    c.career_num = 7;
    c.worn = 3;  // rusty when bought
    gh::note_car_bought(m, c, 450);
    CHECK(gh::stat(m, "cars_bought") == 1 && gh::stat(m, "cheap_wins") == 1 && m.stats.count("rusty:7"));
    c.purchase_cost = 450;
    c.repair_cost = 1000;
    gh::note_car_sold(m, c, 1200);  // still rusty, and a loss
    CHECK(gh::stat(m, "flips") == 0 && gh::stat(m, "barn_finds") == 0 && gh::stat(m, "cars_sold") == 1);
    c.worn = 0;  // repainted
    gh::note_car_sold(m, c, 9000);
    CHECK(gh::stat(m, "flips") == 1 && gh::stat(m, "barn_finds") == 1 && gh::stat(m, "best_sale") == 9000);
    // a job with a deadline and a rat rod extra, done in under half the time
    gh::Job j;
    j.extras.push_back({gh::Job::Extra::deadline, -1, -1, 60, 50});
    gh::CarDef def;
    gh::Auto car(def);
    gh::note_job_paid(m, j, &car, 25 * 60, "dbuggy");
    CHECK(gh::stat(m, "job_car:dbuggy") == 1 && gh::stat(m, "half_time") == 1 && gh::stat(m, "extras_jobs") == 1 &&
          gh::stat(m, "extras_streak") == 1);
    gh::note_job_paid(m, j, &car, 70 * 60, "Indycar");  // late: the streak ends
    CHECK(gh::stat(m, "extras_streak") == 0 && gh::stat(m, "extras_streak_best") == 1 && gh::stat(m, "job_car:indycar") == 1);
    gh::note_job_paid(m, gh::Job{}, nullptr, 10, "");  // no extras, no car: only counted when there is one
    CHECK(gh::stat(m, "extras_jobs") == 1);
    // the workshop car: a bare frame first
    gh::note_workshop_car(m, c, car);
    CHECK(m.stats.count("bare:7") == 1 && !m.stats.count("like_new"));
}

TEST(achievements_legend_needs_everything) {
    gh::Mechanic m;
    gh::BadgeFacts f;
    for (int j = 100; j <= 129; ++j) m.set_job_done(j);
    m.skill = 4;
    m.stats["junk_restored"] = 1;
    for (int i = 0; i < gh::kLegendNeeds - 1; ++i) m.dates["badge:" + std::string(gh::badges()[size_t(i)].id)] = "d";
    gh::award_badges(m, f, "d");
    CHECK(!gh::badge_earned(m, "legend"));  // badge 50 still missing
    m.dates["badge:" + std::string(gh::badges()[size_t(gh::kLegendNeeds - 1)].id)] = "d";
    m.stats.erase("junk_restored");
    gh::award_badges(m, f, "d");
    CHECK(!gh::badge_earned(m, "legend"));  // no junk car restored
    m.stats["junk_restored"] = 1;
    auto got = gh::award_badges(m, f, "d");
    CHECK(gh::badge_earned(m, "legend") && !got.empty() && got.back() == int(gh::badges().size()) - 1);
}

TEST(sandbox_mechanic_saves_its_flag) {
    gh::Mechanic m;
    CHECK(!m.to_json().contains("sandbox"));
    m.sandbox = true;
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->sandbox);
    namespace fs = std::filesystem;
    const fs::path dir = fs::temp_directory_path() / "gh_sandbox_test";
    fs::remove_all(dir);
    gh::Roster career(dir), sandbox(dir / "sandbox");
    CHECK(career.create(0, "Ann") && sandbox.create(0, "Ann Sandbox"));
    career.load();
    sandbox.load();
    CHECK(career.at(0)->name == "Ann" && sandbox.at(0)->name == "Ann Sandbox");  // apart: one never reads the other
    sandbox.remove(0);
    career.load();
    CHECK(career.at(0).has_value() && !sandbox.at(0));
    fs::remove_all(dir);
}

TEST(achievements_customer_badges) {
    gh::Mechanic m;
    gh::BadgeFacts f;
    m.stats["people_met"] = 24; m.stats["rush_on_time"] = 5; m.stats["met_everyone"] = 1;
    m.titles.push_back("Legends Mechanic");
    gh::award_badges(m, f, "Dec 13 2026");
    CHECK(!gh::badge_earned(m, "familiar_faces") && gh::badge_earned(m, "rush_hour"));
    CHECK(gh::badge_earned(m, "know_everybody") && gh::badge_earned(m, "legends_mechanic") && !gh::badge_earned(m, "the_usual"));
    m.stats["people_met"] = 25;
    gh::award_badges(m, f, "Dec 14 2026");
    CHECK(gh::badge_earned(m, "familiar_faces") && gh::badge_date(m, "familiar_faces") == "Dec 14 2026");
}

TEST(achievements_gap_check_badges) {  // L3: dyno, big rigs, every kind of vehicle, bays, sell pile
    gh::Mechanic m;
    gh::BadgeFacts f;
    auto got = [&](const char* id) { return gh::badge_earned(m, id); };
    gh::award_badges(m, f, "Dec 13 2026");
    CHECK(!got("first_pull") && !got("room_to_grow") && !got("every_wheel"));
    gh::add_stat(m, "dyno_runs");
    gh::best_stat(m, "dyno_best", 312);
    m.bays = 2;
    for (const char* k : {"car_jobs", "bike_jobs", "offroad_jobs"}) gh::add_stat(m, k);
    gh::add_stat(m, "rig_jobs", 10);
    gh::best_stat(m, "pile_best", 12);
    gh::award_badges(m, f, "Dec 13 2026");
    CHECK(got("first_pull") && got("three_hundred_club") && got("big_rig_regular") && got("every_wheel"));
    CHECK(got("room_to_grow") && !got("four_bay_garage") && got("clean_sweep"));
    CHECK(!got("pack_rat") && !got("called_it"));
    gh::add_stat(m, "parts_stored", 100);
    gh::add_stat(m, "called_it");
    gh::award_badges(m, f, "Dec 16 2026");
    CHECK(got("pack_rat") && got("called_it"));
    auto lines = gh::stat_lines(m, 0);
    bool dyno = false, bays = false;
    for (const auto& [k, v] : lines) {
        if (k == "Best Dyno Pull") dyno = v == "312 hp";
        if (k == "Shop Bays") bays = v == "2";
    }
    CHECK(dyno && bays);
}
