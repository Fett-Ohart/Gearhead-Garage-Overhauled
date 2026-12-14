// Enhanced car shows (src/carshow.h): the monthly calendar, themes and classes, judging, rivals, places and prizes.

#include "carshow.h"

TEST(carshow_one_show_a_shop_month_with_a_flyer_a_week_before) {
    namespace cs = gh::carshow;
    CHECK(cs::show_day(1) == 21 && cs::flyer_day(1) == 14);
    CHECK(cs::show_day(2) == 49 && cs::flyer_day(2) == 42);
    CHECK(cs::next_show(1) == 1 && cs::next_show(21) == 1 && cs::next_show(22) == 2 && cs::next_show(49) == 2);
}

TEST(carshow_themes_turn_and_holidays_take_december_and_october) {
    namespace cs = gh::carshow;
    CHECK(cs::plan(1, 6, {}).theme == cs::Theme::shine);
    CHECK(cs::plan(2, 6, {}).theme == cs::Theme::survivor);
    CHECK(cs::plan(3, 6, {}).theme == cs::Theme::street);
    CHECK(cs::plan(5, 6, {}).theme == cs::Theme::dyno_day);
    CHECK(cs::plan(2, 12, {}).theme == cs::Theme::holiday_lights);
    CHECK(cs::plan(2, 10, {}).theme == cs::Theme::creep_show);
    // cars and trucks always; one more class once its chapter is open
    CHECK(cs::plan(1, 6, {}).classes.size() == 2);
    const cs::Plan p = cs::plan(4, 6, {true, true, true});
    CHECK(p.classes.size() == 3 && p.classes[0] == cs::Cls::cars && p.classes[1] == cs::Cls::trucks);
    // prizes grow month by month, to a cap; rigs pay half again
    CHECK(cs::plan(1, 6, {}).prize[0] == 1000 && cs::plan(5, 6, {}).prize[0] == 2000 && cs::plan(40, 6, {}).prize[0] == 4000);
    CHECK(cs::class_prize(p, cs::Cls::rigs, 1) == p.prize[0] * 3 / 2 && cs::class_prize(p, cs::Cls::cars, 4) == 0);
    CHECK(cs::flyer_text(p).find("Day 105") != std::string::npos);
}

TEST(carshow_vehicles_go_in_their_class) {
    namespace cs = gh::carshow;
    cs::Cls c{};
    CHECK(cs::class_of("muscle", "car", c) && c == cs::Cls::cars);
    CHECK(cs::class_of("suv", "car", c) && c == cs::Cls::trucks);
    CHECK(cs::class_of("bike_sport", "bike", c) && c == cs::Cls::bikes);
    CHECK(cs::class_of("minibike", "bike", c) && c == cs::Cls::offroad);
    CHECK(cs::class_of("semi", "rig", c) && c == cs::Cls::rigs);
    CHECK(cs::class_of("camper", "camper", c) && c == cs::Cls::rigs);
    CHECK(!cs::class_of("camper", "trailer", c));
}

TEST(carshow_judges_reward_a_clean_car_and_a_dyno_sheet) {
    namespace cs = gh::carshow;
    cs::Inputs perfect;
    perfect.condition = 100; perfect.worn = 0; perfect.finish = 2; perfect.styled = true;
    perfect.stock = 40; perfect.hp = 300; perfect.hp_stock = 300; perfect.handling = 60; perfect.handling_stock = 50;
    perfect.looks = 80; perfect.looks_stock = 60; perfect.dyno = true;
    cs::Inputs tired = perfect;
    tired.condition = 55; tired.worn = 3; tired.finish = 0; tired.styled = false; tired.loose = 2; tired.dyno = false;
    for (int t = 0; t < 6; ++t) {
        const cs::Score a = cs::judge(perfect, cs::Theme(t)), b = cs::judge(tired, cs::Theme(t));
        CHECK(a.total > b.total);
        CHECK(a.total >= 0 && a.total <= 100 && b.total >= 0);
        CHECK(a.condition <= 25 && a.paint <= 25 && a.parts <= 25 && a.perf <= 25);
    }
    cs::Inputs nosheet = perfect;
    nosheet.dyno = false;
    CHECK(cs::judge(nosheet, cs::Theme::dyno_day).guessed);
    CHECK(cs::judge(perfect, cs::Theme::dyno_day).total - cs::judge(nosheet, cs::Theme::dyno_day).total >= 8);
    // survivor: original parts win; street machines: custom work wins
    cs::Inputs custom = perfect;
    custom.stock = 28; custom.custom = 12; custom.looks = 95; custom.handling = 75;
    CHECK(cs::judge(perfect, cs::Theme::survivor).total > cs::judge(custom, cs::Theme::survivor).total);
    CHECK(cs::judge(custom, cs::Theme::street).total > cs::judge(perfect, cs::Theme::street).total);
    // holiday trim earns a little extra on the holiday nights only
    cs::Inputs lit = perfect;
    lit.holiday = 3;
    CHECK(cs::judge(lit, cs::Theme::holiday_lights).total > cs::judge(perfect, cs::Theme::holiday_lights).total);
    CHECK(cs::judge(lit, cs::Theme::shine).total == cs::judge(perfect, cs::Theme::shine).total);
    CHECK(cs::holiday_part("Reindeer Antlers") == 1 && cs::holiday_part("Pumpkin Hood Ornament") == 2 &&
          cs::holiday_part("Chrome Bumper") == 0);
    // no engine (a camper): the living area counts
    cs::Inputs camper = perfect;
    camper.hp = -1; camper.comfort = 80;
    CHECK(!cs::judge(camper, cs::Theme::shine).guessed && cs::judge(camper, cs::Theme::shine).perf == 20);
}

TEST(carshow_rivals_get_better_and_places_are_given) {
    namespace cs = gh::carshow;
    uint32_t s = 7;
    auto rnd = [&]() { s = s * 1664525u + 1013904223u; return float(s >> 8) / 16777216.0f; };
    double early = 0, late = 0;
    for (int k = 0; k < 40; ++k) {
        for (const auto& e : cs::rivals(cs::plan(1, 6, {}), cs::Cls::cars, rnd)) early += e.score.total;
        for (const auto& e : cs::rivals(cs::plan(14, 6, {}), cs::Cls::cars, rnd)) late += e.score.total;
    }
    CHECK(late > early + 40 * 3 * 20);
    auto rv = cs::rivals(cs::plan(3, 6, {}), cs::Cls::trucks, rnd);
    CHECK(rv.size() == size_t(cs::kRivals));
    CHECK(rv[0].who != rv[1].who && rv[1].who != rv[2].who);
    for (const auto& e : rv) CHECK(e.score.total >= 35 && e.score.total <= 100 && !e.player());
    // the player's entry ranks, a tie goes to the rival
    std::vector<cs::Entrant> all = rv;
    cs::Entrant me;
    me.who = "You"; me.car_num = 4; me.cls = cs::Cls::trucks; me.vehicle = "F-150";
    me.score.total = std::max({rv[0].score.total, rv[1].score.total, rv[2].score.total});
    all.push_back(me);
    cs::rank(all);
    CHECK(all.back().place == 2);
    all.back().score.total = 100;
    cs::rank(all);
    CHECK(all.back().place == 1 && cs::best_in_show(all) == int(all.size()) - 1);
}

TEST(carshow_record_pays_out_and_opens_stickers) {
    namespace cs = gh::carshow;
    gh::Mechanic m;
    m.cash = 0;
    gh::OwnedCar c;
    c.car_id = 1;
    c.career_num = 3;
    m.cars.push_back(c);
    const cs::Plan p = cs::plan(2, 6, {});  // survivor
    std::vector<cs::Entrant> all;
    for (int k = 0; k < 3; ++k) {
        cs::Entrant e;
        e.who = cs::regulars()[size_t(k)].name; e.cls = cs::Cls::cars; e.score.total = 60 + k;
        all.push_back(e);
    }
    cs::Entrant me;
    me.who = "You"; me.car_num = 3; me.cls = cs::Cls::cars; me.vehicle = "Mustang"; me.score.total = 90;
    all.push_back(me);
    cs::rank(all);
    const cs::Result r = cs::record(m, p, all);
    CHECK(r.entries == 1 && r.wins == 1 && r.trophies == 1 && r.best_in_show);
    CHECK(r.prize == p.prize[0] + p.best_in_show && int(m.cash) == r.prize);
    CHECK(m.cars[0].show_trophies == 1 && m.cars[0].show_best == 90);
    CHECK(gh::stat(m, "show_wins") == 1 && gh::stat(m, "show_best_score") == 90 && gh::stat(m, "show:survivor") == 1);
    for (const char* k : {"decal:show_car", "decal:show_first_place", "decal:show_survivor", "decal:best_in_show"})
        CHECK(std::find(m.unlocks.begin(), m.unlocks.end(), k) != m.unlocks.end());
    CHECK(cs::results_text(p, all, r).find("took 1st") != std::string::npos);
    CHECK(cs::trophy_price_factor(1) > 1.0f && cs::trophy_price_factor(99) == cs::trophy_price_factor(5));
    // the save keeps a car's trophies
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->cars[0].show_trophies == 1 && back->cars[0].show_best == 90);
}
