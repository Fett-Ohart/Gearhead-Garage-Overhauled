// Shop growth Phase 1 (src/shopbays.h, src/calendar.h): bays that each keep their own car and job, building bays,
// and the game calendar that bills and holidays run on.

#include "calendar.h"
#include "mechanic.h"
#include "shopbays.h"
#include "office.h"
#include "flips.h"
#include "wallpaper.h"
#include "unlocks.h"
#include "keepsakes.h"
#include "styleunlock.h"
#include "achievements.h"
#include "bay.h"
#include "bikestand.h"
#include "outdoor.h"
#include "paint.h"
#include "paintunlock.h"
#include "rarehires.h"
#include "rival.h"
#include "rarefinds.h"
#include "crewproject.h"
#include "crew.h"
#include "career.h"
#include <set>

TEST(shopbays_one_bay_unless_enhanced) {
    gh::Mechanic m;
    CHECK((gh::bays::count(m, true)) == (1));
    m.bays = 3;
    CHECK((gh::bays::count(m, true)) == (3));
    CHECK((gh::bays::count(m, false)) == (1));  // Original: one bay, like 1999
    m.sandbox = true;
    CHECK((gh::bays::count(m, true)) == (1));
}

TEST(shopbays_switching_keeps_each_bays_car_and_job) {
    gh::Mechanic m;
    m.bays = 2;
    m.cash = 1000;
    gh::OwnedCar job;
    job.car_id = 7;
    job.job_car = true;
    job.in_workshop = true;
    m.cars.push_back(job);
    gh::OwnedCar own;
    own.car_id = 3;
    own.career_num = 1;
    m.cars.push_back(own);  // out in the lot
    m.job = 12;
    m.job_start_cash = 1000;
    m.cash = 900;  // $100 spent on the job so far
    m.job_spent = 100;
    m.job_start_time = 50;
    m.job_paint = 4;
    CHECK((int(m.lot_cars().size())) == (1));
    CHECK(gh::bays::info(m, 0).state == gh::bays::State::working);
    CHECK(gh::bays::info(m, 1).state == gh::bays::State::empty);
    CHECK((gh::bays::free_bay(m, true)) == (1));

    CHECK(gh::bays::select(m, 1, true));
    CHECK((m.bay) == (1));
    CHECK((m.job) == (-1));
    CHECK(m.workshop_car() == nullptr);  // the new bay is empty
    CHECK((m.cars[0].parked_bay) == (0));
    CHECK((int(m.lot_cars().size())) == (1));  // the job car waits in bay 1, not in the lot
    CHECK(gh::bays::info(m, 0).job);
    CHECK((gh::bays::held_jobs(m).size()) == (size_t(1)));
    CHECK((gh::bays::job_paint_name(m, m.cars[0])) == (std::string("job")));

    m.cash = 2000;  // another job paid in the meantime
    CHECK(gh::bays::select(m, 0, true));
    CHECK((m.job) == (12));
    CHECK((m.job_paint) == (4));
    CHECK((m.job_start_time) == (50));
    CHECK(m.workshop_car() == &m.cars[0]);
    CHECK((m.cars[0].parked_bay) == (-1));
    CHECK((int(m.job_start_cash)) == (2100));  // RESTART gives back only what this job cost
    CHECK((int(m.job_spent)) == (100));
    CHECK(!gh::bays::select(m, 0, true));   // already there
    CHECK(!gh::bays::select(m, 5, true));
}

TEST(shopbays_save_keeps_bays) {
    gh::Mechanic m;
    m.bays = 2;
    gh::OwnedCar job;
    job.car_id = 7;
    job.job_car = true;
    job.in_workshop = true;
    m.cars.push_back(job);
    m.job = 12;
    CHECK(gh::bays::select(m, 1, true));
    m.cal_day = 9;
    auto loaded = gh::Mechanic::from_json(m.to_json());
    CHECK(loaded.has_value());
    if (!loaded) return;
    gh::Mechanic& back = *loaded;
    CHECK((back.bays) == (2));
    CHECK((back.bay) == (1));
    CHECK((back.cars[0].parked_bay) == (0));
    CHECK((back.bay_jobs[0].job) == (12));
    CHECK((back.cal_day) == (9));
    CHECK(gh::bays::select(back, 0, true));
    CHECK((back.job) == (12));
}

TEST(shopbays_building_needs_rank_and_cash) {
    gh::Mechanic m;
    m.cash = 100000;
    m.skill = 0;
    CHECK(!gh::bays::build(m));
    m.skill = gh::bays::build_rank(1);
    CHECK(gh::bays::build(m));
    CHECK((m.bays) == (2));
    CHECK((int(m.cash)) == (100000 - gh::bays::build_price(1)));
    m.skill = 4;
    m.cash = 1000000;
    while (gh::bays::build(m)) {}
    CHECK((m.bays) == (gh::bays::kMaxBays));
    CHECK((gh::bays::build_price(m.bays)) == (0));
}

TEST(calendar_days_weeks_months_follow_work_time) {
    gh::cal::clear_hooks();
    int days = 0, weeks = 0, months = 0, pc = 0;
    gh::cal::on_new_day([&](gh::Mechanic&, int) { ++days; });
    gh::cal::on_new_week([&](gh::Mechanic&, int) { ++weeks; });
    gh::cal::on_new_month([&](gh::Mechanic&, int) { ++months; });
    gh::cal::on_pc_month([&](gh::Mechanic&, int) { ++pc; });
    gh::Mechanic m;
    CHECK((gh::cal::day(m)) == (1));
    CHECK((gh::cal::tick(m, 3)) == (0));
    m.work_time = gh::cal::kDaySeconds * 28;  // day 29: four weeks and a shop month later
    CHECK((gh::cal::tick(m, 3)) == (28));
    CHECK((days) == (28));
    CHECK((weeks) == (4));
    CHECK((months) == (1));
    CHECK((pc) == (0));
    gh::cal::tick(m, 4);
    CHECK((pc) == (1));
    CHECK((gh::cal::weekday(8)) == (1));
    CHECK((gh::cal::month(29)) == (2));
    CHECK(gh::calendar_label(m).rfind("Day 29 ", 0) == 0);
    gh::cal::clear_hooks();
}

#include "bills.h"
#include "economy.h"

TEST(bills_paid_by_themselves_when_the_cash_is_there) {
    gh::Mechanic m;
    m.cash = 5000;
    auto c = gh::bills::costs(m);
    auto ev = gh::bills::day(m, 8, true, false);  // a new week: power
    CHECK(ev.size() == 1 && ev[0].kind == gh::bills::Kind::paid);
    CHECK(int(m.cash) == 5000 - c.power);
    ev = gh::bills::day(m, 11, true, false);  // mid-week: rent (economy X1)
    CHECK(ev.size() == 1 && ev[0].title == "Rent");
    CHECK(int(m.cash) == 5000 - c.power - c.rent);
    m.unlocks.push_back("equip:lift");  // equipment: more power, and a service bill every shop month (X3)
    CHECK(gh::bills::costs(m).power > c.power);
    CHECK(gh::econ::upkeep_total(m) == 40);
    const float before = m.cash;
    ev = gh::bills::day(m, 29, true, false);  // a new week and a new shop month
    CHECK(ev.size() == 2 && ev[1].title == "Equipment Service");
    CHECK(int(before - m.cash) == gh::bills::costs(m).power + 40);
    m.bays = 3;
    CHECK(gh::bills::costs(m).rent > c.rent);
    gh::Mechanic up = m;
    up.skill = 4;
    CHECK(gh::bills::costs(up).rent > gh::bills::costs(m).rent);  // a better street as you rank up
    gh::Mechanic own = m;
    own.owner = true;
    CHECK(gh::bills::costs(own).rent >= gh::bills::costs(m).rent);  // T4: Owner mode pays no less (option C: the same bills, less pay)
    CHECK(gh::bills::day(m, 30, true, false).empty());  // nothing due on other days
    gh::Mechanic sb;
    sb.sandbox = true;
    sb.cash = 0;
    CHECK(gh::bills::day(sb, 8, true, false).empty());
}

TEST(bills_late_steps_then_standard_starts_over) {
    gh::Mechanic m;
    m.cash = 0;
    gh::OwnedCar own;
    own.car_id = 3;
    own.career_num = 1;
    m.cars.push_back(own);
    m.skill = 3;
    m.titles.push_back("Ace");
    auto has = [](const std::vector<gh::bills::Event>& ev, gh::bills::Kind k) {
        for (const auto& e : ev) if (e.kind == k) return true;
        return false;
    };
    CHECK(has(gh::bills::day(m, 8, true, false), gh::bills::Kind::late_notice));
    CHECK(gh::bills::owed(m) > 0);
    CHECK(gh::bills::power_on(m));
    auto ev = gh::bills::day(m, 15, true, false);
    CHECK(has(ev, gh::bills::Kind::late_fee));
    CHECK(has(ev, gh::bills::Kind::power_cut));
    CHECK(!gh::bills::power_on(m));
    // paying up turns the power back on
    gh::Mechanic paid = m;
    paid.cash = 10000;
    CHECK(has(gh::bills::settle(paid), gh::bills::Kind::power_back));
    CHECK(gh::bills::owed(paid) == 0);
    // Chapter 1 never goes further
    gh::Mechanic early = m;
    CHECK(!has(gh::bills::day(early, 40, false, false), gh::bills::Kind::fresh_start));
    CHECK(has(gh::bills::day(m, 29, true, false), gh::bills::Kind::seize_car));
    CHECK(has(gh::bills::day(m, 36, true, false), gh::bills::Kind::bank_meeting));
    CHECK(!has(gh::bills::day(m, 43, true, true), gh::bills::Kind::fresh_start));  // never mid-job
    CHECK(has(gh::bills::day(m, 44, true, false), gh::bills::Kind::fresh_start));
    gh::bills::fresh_start(m);
    CHECK(m.cars.empty());
    CHECK(m.skill == 3);
    CHECK(m.titles.size() == 1);
    CHECK(gh::bills::owed(m) == 0);
    CHECK(m.bills.fresh_starts == 1);
}

TEST(bills_owner_gets_one_last_chance_then_game_over) {
    gh::Mechanic m;
    m.owner = true;
    m.bays = 2;
    m.cash = 0;
    auto broke = [&](int from) {
        for (int d = from; d < from + 60; ++d)
            for (const auto& e : gh::bills::day(m, d, true, false))
                if (e.kind == gh::bills::Kind::last_chance || e.kind == gh::bills::Kind::sell_off) return e.kind;
        return gh::bills::Kind::paid;
    };
    CHECK(broke(2) == gh::bills::Kind::last_chance);
    gh::bills::last_chance(m);
    CHECK(m.bays == 1);  // the newest bay is sold
    CHECK(m.bills.loan > 0);
    CHECK(m.bills.last_chance_used);
    float fee = 1000;
    const float cut = gh::bills::on_fee(m, fee);
    CHECK(cut == 250 && fee == 750);
    m.cash = 0;
    CHECK(broke(100) == gh::bills::Kind::sell_off);  // after the last chance: sell what it takes (game over only with nothing left)
    m.cash = gh::bills::owed(m) + 10;
    CHECK(gh::bills::cover_debt(m));
    CHECK(gh::bills::owed(m) == 0 && int(m.cash) == 10);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->owner && back->bills.last_chance_used && back->bills.loan > 0);
}

#include "staff.h"

TEST(staff_saves_hints_loyalty_and_decisions) {
    gh::Mechanic m;
    gh::Staff s;
    s.id = gh::staff::next_id(m.staff, gh::StaffRole::crew);
    CHECK(s.id == "crew_1");
    s.name = "Dale";
    s.skill = 0.9f;
    s.honesty = 0.2f;
    s.nature = gh::StaffNature::lifer;
    s.traits = {"careful"};
    s.waiting.push_back({"lift", "The lift is acting up. Fix it now?", {{"Fix it", "$400", {{"cash", -400}}}, {"Wait", "", {{"risk", 1}}}}, 20});
    m.staff.push_back(s);
    CHECK(gh::staff::next_id(m.staff, gh::StaffRole::crew) == "crew_2");
    CHECK(gh::staff::next_id(m.staff, gh::StaffRole::manager) == "mgr_1");
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->staff.size() == 1);
    if (!back) return;
    gh::Staff& b = back->staff[0];
    CHECK(b.name == "Dale" && b.nature == gh::StaffNature::lifer && b.traits.size() == 1 && b.waiting.size() == 1);
    CHECK(gh::staff::skill_hint(b, 2) == "Too soon to tell.");
    CHECK(gh::staff::skill_hint(b, 40) != gh::staff::skill_hint(b, 2));
    CHECK(gh::staff::honesty_hint(b, 40) == "Something's off.");
    const float before = b.loyalty;
    gh::staff::week_loyalty(b, gh::staff::fair_pay(b.rank) * 1.2f, gh::staff::fair_pay(b.rank));
    CHECK(b.loyalty > before);
    gh::staff::week_loyalty(b, 0, gh::staff::fair_pay(b.rank));
    CHECK(b.loyalty < before + 0.1f);
    gh::Staff c = b;
    CHECK(gh::staff::expire(c, 21).size() == 1 && c.waiting.empty());  // skipped: the hire decides
    CHECK(gh::staff::answer(b, "lift", 0).value("cash", 0) == -400);
    CHECK(b.waiting.empty());
}

#include <memory>
#include <set>

#include "crew.h"

namespace {
// A fixed sequence of "random" numbers for the crew tests.
gh::crew::Rng seq(std::vector<float> v) {
    auto i = std::make_shared<size_t>(0);
    return [v, i] { return v[(*i)++ % v.size()]; };
}
}  // namespace

TEST(crew_ads_come_weekly_and_go_stale) {
    gh::Mechanic m;
    m.bays = 2;
    // 0.9 -> three replies; the rest of the numbers make people.
    gh::crew::weekly_ads(m, 8, false, 0, false, seq({0.9f, 0.3f, 0.5f, 0.1f, 0.7f, 0.2f, 0.4f, 0.6f, 0.8f}));
    auto ads = gh::crew::ads(m);
    CHECK(ads.size() == 3);
    std::set<std::string> ids;
    for (const auto& a : ads) {
        ids.insert(a.who.id);
        CHECK(!a.who.name.empty());
        CHECK(a.who.rank >= 0 && a.who.rank <= 4);
        CHECK(a.ask >= 0.1f && a.ask <= 0.85f);
        CHECK(a.until == 18);
    }
    CHECK(ids.size() == 3);  // every reply its own id
    // 0.1 -> nobody this week (P1); last week's replies are still there until day 18.
    gh::crew::weekly_ads(m, 15, false, 0, false, seq({0.1f}));
    CHECK(gh::crew::ads(m).size() == 3);
    gh::crew::weekly_ads(m, 22, false, 0, false, seq({0.1f}));
    CHECK(gh::crew::ads(m).empty());
    // The player's own made person marked for crew ads turns up under their own name.
    gh::crew::weekly_ads(m, 29, false, 0, false, seq({0.1f, 0.1f, 0.0f, 0.5f}), {{"bob", "Bob Jones"}});
    bool own = false;
    for (const auto& a : gh::crew::ads(m)) own |= a.who.person == "own:bob" && a.who.name == "Bob Jones";
    CHECK(own);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && gh::crew::ads(*back).size() == gh::crew::ads(m).size());
}

TEST(crew_hire_needs_a_spare_bay_and_works_while_you_are_away) {
    gh::Mechanic m;
    gh::crew::weekly_ads(m, 8, false, 0, false, seq({0.9f, 0.3f, 0.5f, 0.1f, 0.7f, 0.2f, 0.4f, 0.6f, 0.8f}));
    CHECK(gh::crew::max_crew(m) == 0);
    CHECK(!gh::crew::hire(m, 0, 8));  // a one-bay shop is just you
    m.bays = 2;
    m.bay_jobs.resize(2);
    CHECK(gh::crew::hire(m, 0, 8));
    CHECK(!gh::crew::hire(m, 0, 8));  // every spare bay has someone
    CHECK(gh::crew::ads(m).size() == 2);
    gh::Staff* s = gh::crew::in_bay(m, 1);
    CHECK(s != nullptr);
    if (!s) return;
    s->skill = 0.9f;
    s->rank = 3;
    s->traits = {"careful"};
    gh::crew::start_work(m, 1, 1000);
    const float need = gh::crew::work(m, 1).need;
    CHECK(need >= 300 && need <= 2400 * 1.6f);
    // You standing in their bay: they wait.
    CHECK(gh::crew::tick(m, 1, seq({0.99f})).empty() && gh::crew::work(m, 1).done == 0);
    std::vector<gh::crew::Step> steps;
    for (int t = 0; t < 5000 && steps.empty(); ++t) steps = gh::crew::tick(m, 0, seq({0.99f}));
    CHECK(steps.size() == 1 && steps[0].bay == 1 && !steps[0].botched);
    const float share = s->share;
    const auto p = gh::crew::job_paid(m, 1, 1000);
    CHECK(int(p.theirs) == int(std::round(1000 * share)) && int(p.yours + p.theirs) == 1000);
    CHECK(gh::crew::work(m, 1).bay < 0);  // done: the bay is free for the next job
    CHECK(s->jobs == 1);
}

TEST(crew_slip_ups_ranks_raises_and_leaving) {
    gh::Mechanic m;
    m.bays = 2;
    m.bay_jobs.resize(2);
    gh::Staff s;
    s.id = "crew_1";
    s.name = "Kim";
    s.bay = 1;
    s.skill = 0.1f;
    s.share = 0.1f;  // under the market
    m.staff.push_back(s);
    CHECK(gh::crew::botch_chance(s) > gh::crew::botch_chance([] { gh::Staff c; c.skill = 0.9f; c.rank = 3; return c; }()));
    gh::Staff careful = s;
    careful.traits = {"careful"};
    CHECK(gh::crew::botch_chance(careful) < gh::crew::botch_chance(s));
    gh::crew::start_work(m, 1, 600);
    std::vector<gh::crew::Step> steps;
    for (int t = 0; t < 5000 && steps.empty(); ++t) steps = gh::crew::tick(m, -1, seq({0.0f}));
    CHECK(steps.size() == 1 && steps[0].botched && steps[0].botch_cost == 60);  // N7: back to 40%, a part costs 10%
    CHECK(gh::crew::work(m, 1).redo == 1);
    // Rank steps: two jobs a step at Learning, three steps a rank.
    bool ranked = false, asked = false;
    for (int k = 0; k < 6; ++k) {
        gh::crew::start_work(m, 1, 500);
        const auto p = gh::crew::job_paid(m, 1, 500);
        ranked |= p.ranked_up;
        asked |= p.asks_raise;
    }
    CHECK(ranked && m.staff[0].rank == 1);
    CHECK(asked && m.staff[0].raise_asked);  // C10: once per rank, only when underpaid
    // A lifer at the top retires after long service; an ambitious one may move on.
    m.staff[0].nature = gh::StaffNature::lifer;
    m.staff[0].rank = 4;
    CHECK(gh::crew::retiring(m, 100).empty());
    CHECK(gh::crew::retiring(m, 400).size() == 1);
    m.staff[0].nature = gh::StaffNature::ambitious;
    m.staff[0].loyalty = 0;
    CHECK(gh::crew::weekly(m, 400, seq({0.0f})).size() == 1);
    gh::crew::leave(m, "crew_1", "moved on", 400);
    CHECK(gh::crew::crew(m).empty());
    const auto f = gh::crew::former(m);
    CHECK(f.size() == 1 && f[0].name == "Kim" && f[0].why == "moved on");
    // A shop that loses bays lets the hires in them go.
    m.staff.push_back(s);
    m.bays = 1;
    gh::crew::fit_bays(m);
    CHECK(gh::crew::crew(m).empty() && gh::crew::former(m).size() == 2);
}

#include "dialog.h"

TEST(crew_letting_go_needs_a_click_on_yes) {
    gh::Dialog d = gh::Dialog::confirm(gh::Dialog::Style::game, "Crew", "Sure?", "crewfire:crew_1");
    d.careful();
    CHECK(d.key(SDLK_RETURN) == "no");  // Enter keeps them
    gh::Dialog e = gh::Dialog::confirm(gh::Dialog::Style::game, "Crew", "Sure?", "crewfire:crew_1");
    e.careful();
    CHECK(e.key(SDLK_ESCAPE) == "no");
}

TEST(crew_replies_get_painted_faces_never_twice) {
    gh::Mechanic m;
    m.bays = 2;
    const std::vector<gh::crew::Face> faces = {{"crew_001", "Ann Rook", false}, {"crew_002", "Bo Rook", false}, {"crew_019", "Cy Old", true}};
    gh::crew::weekly_ads(m, 8, false, 0, false, seq({0.9f, 0.1f, 0.2f, 0.3f, 0.4f, 0.6f, 0.7f, 0.05f}), {}, faces);
    std::set<std::string> seen;
    for (const auto& a : gh::crew::ads(m)) {
        CHECK(a.who.person.rfind("crew_0", 0) == 0);
        CHECK(seen.insert(a.who.person).second);  // no face twice
        if (a.who.person == "crew_001") CHECK(a.who.name == "Ann Rook");
    }
    CHECK(seen.size() == 3);
    gh::crew::weekly_ads(m, 15, false, 0, false, seq({0.9f, 0.1f, 0.2f, 0.3f}), {}, faces);
    for (const auto& a : gh::crew::ads(m)) CHECK(a.who.person.rfind("seed:", 0) == 0 || a.until == 18);  // out of faces: made-up people
}

#include "career.h"
#include "shopplans.h"

TEST(shopplans_steps_need_rank_and_cash_and_open_things) {
    gh::Mechanic m;
    m.cash = 100;
    const auto all = gh::plans::steps(m);
    CHECK(gh::plans::find(all, "bay") && gh::plans::find(all, "heavy_bay") && gh::plans::find(all, "air_tools") && gh::plans::find(all, "paint_booth"));
    CHECK(gh::plans::can_buy(m, "air_tools") == gh::plans::Can::rank);
    m.skill = 1;
    CHECK(gh::plans::can_buy(m, "air_tools") == gh::plans::Can::cash);
    m.cash = 3000;
    CHECK(!gh::plans::air_tools(m) && gh::plans::buy(m, "air_tools") && gh::plans::air_tools(m) && int(m.cash) == 500);
    CHECK(gh::plans::can_buy(m, "air_tools") == gh::plans::Can::owned && !gh::plans::buy(m, "air_tools"));
    CHECK(gh::plans::can_buy(m, "nope") == gh::plans::Can::none);
    // the Heavy Bay opens RVs (and Chapter 5's semis)
    gh::CarInfo rv;
    rv.kind_id = "rv";
    CHECK(!gh::vehicle_open(rv, m));
    m.skill = 3;
    m.cash = 50000;
    CHECK(gh::plans::buy(m, "heavy_bay") && gh::plans::heavy_bay(m) && gh::vehicle_open(rv, m));
    // the next bay is a step too
    m.skill = 2;
    m.cash = 1e6f;
    CHECK(gh::plans::buy(m, "bay") && m.bays == 2);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && gh::plans::heavy_bay(*back) && gh::plans::air_tools(*back));
}

TEST(shopplans_bike_bay_is_a_small_extra_bay) {
    gh::Mechanic m;
    m.cash = 100000;
    m.skill = 0;
    CHECK(gh::plans::can_buy(m, "bike_bay") == gh::plans::Can::rank);
    m.skill = gh::bays::kBikeBayRank;
    CHECK(gh::plans::buy(m, "bike_bay"));
    CHECK(m.bays == 2 && m.bike_bay == 1 && gh::bays::full(m) == 1 && gh::bays::is_bike_bay(m, 1));
    CHECK(int(m.cash) == 100000 - gh::bays::kBikeBayPrice);
    CHECK(gh::plans::can_buy(m, "bike_bay") == gh::plans::Can::owned);
    CHECK(gh::bays::info(m, 1).label == "Bike Bay" && gh::bays::info(m, 0).label == "Bay 1");
    // bikes, ATVs and karts fit; cars and rigs don't; the big bays take anything
    CHECK(gh::bays::fits(m, 1, "bike") && gh::bays::fits(m, 1, "atv") && gh::bays::fits(m, 1, "kart"));
    CHECK(!gh::bays::fits(m, 1, "car") && !gh::bays::fits(m, 1, "rig") && gh::bays::fits(m, 0, "car"));
    // the next full bay is still priced as the second one, and all four full bays still come
    CHECK(gh::plans::find(gh::plans::steps(m), "bay")->cost == gh::bays::build_price(1));
    m.skill = 4;
    m.cash = 1e7f;
    while (gh::bays::build(m)) {}
    CHECK(gh::bays::full(m) == gh::bays::kMaxBays && m.bays == gh::bays::kMaxBays + 1);
    CHECK(gh::bays::count(m, true) == gh::bays::kMaxBays + 1);
    // half bills, and it saves
    gh::Mechanic one;
    const auto base = gh::bills::costs(one);
    gh::Mechanic bike;
    bike.bays = 2;
    bike.bike_bay = 1;
    gh::Mechanic two;
    two.bays = 2;
    CHECK(gh::bills::costs(bike).rent - base.rent == (gh::bills::costs(two).rent - base.rent) / 2);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->bike_bay == 1 && back->bays == 5);
    // sold back for half; selling the bike bay clears it
    gh::Mechanic s;
    s.bays = 2;
    s.bike_bay = 1;
    s.cash = 0;
    CHECK(gh::bills::sell_newest_bay(s) == float(gh::bays::kBikeBayPrice) / 2 && s.bays == 1 && s.bike_bay == -1);
}

#include "bikestand.h"
#include "camera.h"

TEST(shopplans_car_lift_stands_clear_and_lets_the_camera_under) {
    gh::Mechanic m;
    m.cash = 10000;
    m.skill = 1;
    CHECK(!gh::plans::lift(m) && gh::plans::buy(m, "lift") && gh::plans::lift(m));
    const gh::Vec3 lo{-220, 0, -90}, hi{220, 130, 90};
    const gh::Model lift = gh::make_car_lift(lo, hi, 0);
    bool posts = false, arms = false, pads = false;
    for (const auto& p : lift.parts) {
        posts |= p.node == "lift:posts";
        arms |= p.node == "lift:arms";
        pads |= p.node == "lift:pads";
        if (p.node != "lift:posts") continue;
        for (uint32_t i = p.first; i < p.first + p.count; ++i) {  // the posts stand outside the car's sides
            const float z = lift.vertices[i].pos[2];
            CHECK(z < lo.z || z > hi.z);
        }
    }
    CHECK(posts && arms && pads);
    CHECK(lift.max.y > hi.y + gh::kLiftRaise);  // tall enough to clear the roof with the car up
    CHECK(lift.min.y >= -0.01f);
    gh::Camera cam;
    cam.pitch = 0;
    cam.drag(0, -1000);
    CHECK(cam.pitch == gh::Camera::kMinPitch);
    cam.min_pitch = -0.8f;  // up on the lift
    cam.drag(0, -1000);
    CHECK(cam.pitch < -0.79f && cam.pitch > -0.81f);
}

#include "bay.h"

TEST(shopplans_looks_dress_the_bay) {
    gh::Mechanic m;
    m.cash = 10000;
    int looks = 0;
    for (const auto& st : gh::plans::steps(m)) looks += st.group == "looks";
    CHECK(looks == 7);
    CHECK(gh::plans::buy(m, "radio") && gh::plans::look(m, "radio") && !gh::plans::look(m, "fridge"));
    auto nodes = [](const gh::Model& b) { std::set<std::string> n; for (const auto& p : b.parts) n.insert(p.node); return n; };
    const auto plain = nodes(gh::make_bay({-160, 0, -70}, {160, 110, 70}, 0));
    gh::BayLooks all;
    all.radio = all.coffee = all.fridge = all.posters = all.floor_paint = all.lights = all.trophies = all.store_door = true;
    const auto dressed = nodes(gh::make_bay({-160, 0, -70}, {160, 110, 70}, 0, {}, nullptr, "", nullptr, all));
    for (const char* n : {"bay:right:radio", "bay:right:coffee", "bay:left:fridge", "bay:left:poster0", "bay:ceiling:extralight0", "bay:back:cups", "bay:left:storedoor"}) {
        CHECK(!plain.count(n));
        CHECK(dressed.count(n));
    }
}

#include "ranks.h"

TEST(ranks_steps_inside_ranks_and_past_mekada) {
    gh::Mechanic m;
    CHECK(gh::ranks::name(m) == "Learning I" && gh::ranks::tier(m) == 0 && gh::ranks::step(m) == 0);
    CHECK(!gh::ranks::check_with(m, false, false));  // first look: the count starts here
    m.random_done = gh::ranks::per_step(0);
    auto line = gh::ranks::check_with(m, false, false);
    CHECK(line && *line == "You're Learning II now." && gh::ranks::step(m) == 1);
    m.random_done = 100;  // steps stop at III
    gh::ranks::check_with(m, false, false);
    CHECK(gh::ranks::step(m) == 2 && gh::ranks::name(m) == "Learning III");
    m.skill = 2;  // a new rank starts at step I
    CHECK(gh::ranks::step(m) == 0);
    gh::ranks::check_with(m, false, false);
    CHECK(gh::ranks::name(m) == "Handy I");
    m.random_done += gh::ranks::per_step(2);
    gh::ranks::check_with(m, false, false);
    CHECK(gh::ranks::name(m) == "Handy II");
    // Master Mekada needs Mekada III and Chapters 3 and 4; Grand Mekada, Master III and Chapter 5
    m.skill = 4;
    gh::ranks::check_with(m, true, true);
    m.random_done += 3 * gh::ranks::per_step(4);
    gh::ranks::check_with(m, false, false);
    CHECK(gh::ranks::name(m) == "Mekada III");
    CHECK(!gh::ranks::check_with(m, false, false) && gh::ranks::tier(m) == 4);
    line = gh::ranks::check_with(m, true, false);
    CHECK(line && *line == "You've made Master Mekada." && gh::ranks::name(m) == "Master Mekada I");
    m.random_done += 3 * gh::ranks::per_step(5);
    gh::ranks::check_with(m, true, false);
    gh::ranks::check_with(m, true, true);
    CHECK(gh::ranks::name(m) == "Grand Mekada I" && gh::ranks::total_steps(m) == 18);
    CHECK(gh::ranks::catalog_discount(m) > 0.07f && gh::ranks::catalog_discount(m) <= 0.08f);
    auto back = gh::Mechanic::from_json(m.to_json());  // it all lives in the save's stats
    CHECK(back && gh::ranks::name(*back) == "Grand Mekada I");
    CHECK(gh::ranks::shop_rank(m) == "Corner Shop");
    m.bays = 3;
    CHECK(gh::ranks::shop_rank(m) == "Auto Center");
}

TEST(ranks_specialties_come_from_the_work) {
    gh::Mechanic m;
    CHECK(gh::ranks::specialties(m).empty());
    m.stats["bike_jobs"] = 6;
    m.stats["rig_jobs"] = 25;
    m.stats["repaints"] = 60;
    const auto sp = gh::ranks::specialties(m);
    CHECK(sp.size() == 3 && sp[0] == "Bike Hand" && sp[1] == "Big Rig Pro" && sp[2] == "Paint Master");
}

TEST(ranks_test_car_gates_handy_expert_and_mekada) {
    gh::Mechanic m;
    m.random_done = 10;
    gh::Job j;
    j.id = gh::kRandomJobId;
    j.start.resize(4);
    gh::ranks::make_test(j, 2);
    CHECK(gh::ranks::is_test(j) && gh::ranks::test_level(j) == 2 && j.extras.size() == 1 && j.extras[0].minutes >= 15);
    CHECK(j.request().find("Handy") != std::string::npos);
    const int mins = j.extras[0].minutes;
    auto line = gh::ranks::test_result(m, j, mins * 60 + 5, true);  // late: fail, another in three jobs
    CHECK(!gh::ranks::test_passed(m, 2) && line.find("Out of time") == 0 && !gh::ranks::test_ready(m));
    m.random_done += 3;
    CHECK(gh::ranks::test_ready(m));
    line = gh::ranks::test_result(m, j, mins * 60 - 5, true);
    CHECK(gh::ranks::test_passed(m, 2) && line == "You passed the Handy test.");
    gh::Staff s;
    s.rank = 1;
    s.steps = 2;
    CHECK(gh::crew::rank_label(s) == "Novice III");
}

TEST(office_pc_is_an_early_shop_plans_buy_with_an_inbox) {
    gh::Mechanic m;
    m.cash = 1000;
    CHECK(!gh::office::has_pc(m) && gh::plans::can_buy(m, "office_pc") == gh::plans::Can::cash);
    m.cash = 2000;
    CHECK(gh::plans::can_buy(m, "office_pc") == gh::plans::Can::yes);  // a Novice can have one
    CHECK(gh::plans::buy(m, "office_pc") && gh::office::has_pc(m) && m.cash == 500.0f);
    gh::office::welcome(m, 3);
    CHECK(gh::office::inbox(m).size() == 1 && gh::office::unread(m) == 1);
    for (int i = 0; i < gh::office::kMailKeep + 5; ++i) gh::office::mail(m, 4, "Shop Floor", "News " + std::to_string(i), "Body");
    auto box = gh::office::inbox(m);
    CHECK(int(box.size()) == gh::office::kMailKeep && box.back().subject == "News " + std::to_string(gh::office::kMailKeep + 4));
    gh::office::mark_read(m, 0);
    CHECK(gh::office::unread(m) == gh::office::kMailKeep - 1);
    gh::office::remove_mail(m, 0);
    CHECK(int(gh::office::inbox(m).size()) == gh::office::kMailKeep - 1);
    CHECK(gh::office::subject_of("Help Wanted: 2 replies to your ad. Click CREW over the view.") == "Help Wanted: 2 replies to your ad");
    CHECK(gh::office::subject_of("Sam finished the 1967 Ford Mustang in Bay 2 and the shop made money").size() <= 37);
    // Control Panel and listing survive a save
    gh::office::set_wallpaper(m, "lighthouse");
    gh::office::set_desk_color(m, 99);
    gh::office::set_flag(m, "clock24", true);
    gh::office::set_listing(m, {2, {"mustang", "camaro"}, "camaro"});
    const gh::Mechanic back = *gh::Mechanic::from_json(m.to_json());
    CHECK(gh::office::wallpaper(back) == "lighthouse" && gh::office::desk_color(back) == int(gh::office::desk_colors().size()) - 1);
    CHECK(gh::office::clock24(back) && !gh::office::trails(back) && !gh::office::news_popups(back));
    const auto l = gh::office::listing(back);
    CHECK(l.sale == 2 && l.lots.size() == 2 && l.watch == "camaro");
    gh::Mechanic b2 = back;
    gh::office::clear_listing(b2);
    CHECK(gh::office::listing(b2).empty() && gh::office::inbox(b2).size() == gh::office::inbox(back).size());
}

TEST(office_wallpapers_are_painted_the_same_every_time) {
    CHECK(gh::wallpaper::all().size() >= 20 && std::string(gh::wallpaper::all()[0].id) == "plain");
    CHECK(gh::wallpaper::paint("plain", 64, 48).rgba.empty() && gh::wallpaper::paint("nope", 64, 48).rgba.empty());
    for (const auto& w : gh::wallpaper::all()) {
        if (std::string(w.id) == "plain") continue;
        const auto a = gh::wallpaper::paint(w.id, 64, 48), b = gh::wallpaper::paint(w.id, 64, 48);
        CHECK(a.w == 64 && a.h == 48 && a.rgba.size() == size_t(64 * 48 * 4) && a.rgba == b.rgba);
        std::set<uint32_t> colors;  // a picture, not one flat color
        for (size_t i = 0; i < a.rgba.size(); i += 4) colors.insert(uint32_t(a.rgba[i]) << 16 | uint32_t(a.rgba[i + 1]) << 8 | a.rgba[i + 2]);
        CHECK(colors.size() > 8);
    }
}

TEST(flips_buy_fix_and_sell_with_real_risk) {
    gh::Mechanic m;
    m.cash = 50000;
    gh::Staff s;
    s.id = "crew_1";
    s.name = "Sam Ortiz";
    s.bay = 1;
    s.share = 0.3f;
    s.skill = 0.6f;
    m.staff.push_back(s);
    const std::vector<gh::flips::Candidate> cars = {{"cheap", "Cheap Car", 4000}, {"mid", "Mid Car", 12000}, {"dear", "Dear Car", 60000}};
    float r = 0.5f;
    const gh::flips::Rng rnd = [&] { r = std::fmod(r * 7.31f + 0.137f, 1.0f); return r; };
    CHECK(!gh::flips::start(m, "nobody", 5000, false, cars, 1, rnd));
    CHECK(!gh::flips::start(m, "crew_1", 500, false, cars, 1, rnd));  // nothing fits the budget
    CHECK(gh::flips::start(m, "crew_1", 10000, true, cars, 1, rnd));
    auto f = gh::flips::of(m, "crew_1");
    CHECK(f && f->name != "Dear Car" && f->paid > 0 && f->paid + f->parts <= 10000 && m.cash == 50000 - f->paid);
    CHECK(!gh::flips::start(m, "crew_1", 10000, true, cars, 1, rnd));  // one flip at a time
    int asks = 0;
    for (int t = 0; t < 20000 && gh::flips::of(m, "crew_1")->state != gh::flips::State::ready; ++t) {
        gh::flips::tick(m, "crew_1", 1, rnd);
        if (gh::flips::of(m, "crew_1")->state == gh::flips::State::needs_ok) { ++asks; CHECK(gh::flips::approve(m, "crew_1")); }
    }
    f = gh::flips::of(m, "crew_1");
    CHECK(f->state == gh::flips::State::ready && gh::flips::progress(*f) == 1.0f && f->found && asks <= 1);
    const float before = m.cash;
    const auto sale = gh::flips::sell(m, "crew_1", false, rnd);
    CHECK(!gh::flips::of(m, "crew_1") && sale.price > 0 && std::abs(m.cash - (before + sale.price - sale.theirs)) < 0.01f);
    CHECK(sale.profit > 0 ? sale.theirs == std::round(sale.profit * 0.3f) : sale.theirs == 0);  // F4: never a loss share
    CHECK(m.stats["flips"] == 1);
    // the money pit and the gem both happen across many flips, and a loss is never shared
    int pits = 0, gems = 0, losses = 0;
    for (int i = 0; i < 300; ++i) {
        m.cash = 50000;
        CHECK(gh::flips::start(m, "crew_1", 20000, i % 2 == 0, cars, 1, rnd));
        if (gh::flips::of(m, "crew_1")->trouble < 0) ++pits;
        if (gh::flips::of(m, "crew_1")->trouble > 0) ++gems;
        for (int t = 0; t < 20000 && gh::flips::of(m, "crew_1")->state != gh::flips::State::ready; ++t) {
            gh::flips::tick(m, "crew_1", 2, rnd);
            if (gh::flips::of(m, "crew_1")->state == gh::flips::State::needs_ok) gh::flips::approve(m, "crew_1");
        }
        const auto sl = gh::flips::sell(m, "crew_1", false, rnd);
        if (sl.profit < 0) { ++losses; CHECK(sl.theirs == 0); }
    }
    CHECK(pits > 15 && gems > 10 && losses > 0);
    // sold as it stands early: less than paid
    m.cash = 50000;
    CHECK(gh::flips::start(m, "crew_1", 5000, false, cars, 1, rnd));
    const float paid = gh::flips::of(m, "crew_1")->paid;
    CHECK(gh::flips::as_is(*gh::flips::of(m, "crew_1")) < paid);
    // a hire leaving sells their flip as it stands
    gh::crew::leave(m, "crew_1", "moved on", 5);
    CHECK(!gh::flips::of(m, "crew_1") && m.cash > 50000 - paid);
}

TEST(owner_mode_goal_rewards_titles_and_collection) {
    gh::Mechanic m;
    m.owner = true;
    CHECK(!gh::unlocks::owner_goal(m, 0).met() && gh::unlocks::owner_progress(m, 0) == "0 of 4 goals");
    for (const char* b : {"chapter_one", "every_last_job", "two_wheel_legend", "mud_season_champion", "king_of_the_road"})
        m.dates[std::string("badge:") + b] = "2026-12-14";
    m.random_done = gh::unlocks::kOwnerJobs;
    m.bays = 4;
    CHECK(gh::unlocks::owner_progress(m, 3) == "3 of 4 goals");
    CHECK(!gh::unlocks::mark_owner_beaten(m, gh::unlocks::kOwnerPeople - 1, "d"));
    gh::Mechanic standard = m;
    standard.owner = false;  // only Owner mode counts
    CHECK(!gh::unlocks::mark_owner_beaten(standard, gh::unlocks::kOwnerPeople, "d"));
    CHECK(gh::unlocks::mark_owner_beaten(m, gh::unlocks::kOwnerPeople, "d") && gh::unlocks::owner_beaten(m));
    CHECK(!gh::unlocks::mark_owner_beaten(m, gh::unlocks::kOwnerPeople, "d"));  // once
    CHECK(std::find(m.titles.begin(), m.titles.end(), "Proprietor") != m.titles.end() && gh::unlocks::owner_progress(m, 0) == "Beaten");
    // K2/K4: another career on the same computer gets looks only, never money or rank
    gh::Mechanic other;
    other.cash = 1000;
    const auto mc = gh::unlocks::machine({&m, &other});
    CHECK(mc.owner && !mc.grand);
    const auto got = gh::unlocks::carry(other, mc, "d");
    CHECK(got.size() == 3 && other.cash == 1000 && other.skill == 0);
    CHECK(std::find(other.paints.begin(), other.paints.end(), std::string(gh::unlocks::kOwnersGold)) != other.paints.end());
    CHECK(gh::unlocks::carry(other, mc, "d").empty());  // nothing twice
    CHECK(gh::unlocks::grand_fee_factor(other) == 1.0f);
    // U14: shop titles are earned once and kept
    gh::Mechanic t;
    t.bays = 2;
    auto titles = gh::unlocks::award_titles(t, "d");
    CHECK(titles.size() == 1 && titles[0] == "Shop Owner");
    CHECK(gh::unlocks::award_titles(t, "d").empty());
    t.bays = 1;
    CHECK(std::find(t.titles.begin(), t.titles.end(), "Shop Owner") != t.titles.end());  // never taken away
    gh::Mechanic sb;
    sb.sandbox = true;
    sb.bays = 4;
    CHECK(gh::unlocks::award_titles(sb, "d").empty());
    // U15: the Collection lists paints, shop steps, titles, wallpapers and Owner rewards; secrets stay hidden
    const auto col = gh::unlocks::collection(t, gh::unlocks::Machine{});
    std::set<std::string> groups;
    bool secret_hidden = false, gold_locked = false;
    for (const auto& c : col) {
        groups.insert(c.group);
        CHECK(!c.name.empty() && (c.open || !c.hint.empty()));
        if (c.group == "Titles" && c.name == "???") secret_hidden = true;
        if (c.name == "Owner's Gold paint") gold_locked = !c.open;
    }
    CHECK(groups.count("Plans") && groups.count("Titles") && groups.count("Wallpaper") && groups.count("Owner"));
    CHECK(secret_hidden && gold_locked && col.size() > 40);
    bool listed = false;
    for (const auto& p : gh::extra_paints()) listed = listed || std::string(p.key) == gh::unlocks::kOwnersGold;
    CHECK(listed);
}

TEST(keepsakes_and_reward_equipment_come_from_titles) {
    gh::Mechanic m;
    CHECK(gh::keepsakes::shelf(m).empty() && !gh::keepsakes::vintage_chest(m) && !gh::keepsakes::racing_lift(m));
    m.random_done = 1;
    auto sh = gh::keepsakes::shelf(m);
    CHECK(sh.size() == 1 && std::string(sh[0]->id) == "first_dollar");
    m.titles = {"Hank's Pick", "Pit Crew Legend", "Track Day Tuner", "Two-Wheel Legend", "Mud Season Champion", "County Fair Champ",
                "Best of Show", "Grand Marshal", "King of the Road", "Legends Mechanic", "Some Bunny Special"};
    CHECK(gh::keepsakes::vintage_chest(m) && gh::keepsakes::racing_lift(m));
    CHECK(int(gh::keepsakes::shelf(m).size()) == gh::keepsakes::kShelfMax);  // the shelf holds eight
    for (const auto& k : gh::keepsakes::all()) CHECK(gh::keepsakes::earned(m, k));
    // the bay draws them: a shelf piece and one piece per keepsake, the chest in machinist green
    gh::BayLooks looks;
    looks.vintage_chest = true;
    for (const auto* k : gh::keepsakes::shelf(m)) looks.keepsakes.push_back({int(k->kind), k->r, k->g, k->b});
    const gh::Model bay = gh::make_bay({-200, 0, -90}, {200, 130, 90}, 0, {}, nullptr, "", nullptr, looks);
    int keeps = 0;
    bool shelf = false, green = false;
    for (const auto& p : bay.parts) {
        if (p.node == "bay:right:keepshelf") shelf = true;
        if (p.node.rfind("bay:right:keep", 0) == 0 && p.node.size() == 15) ++keeps;
        if (p.node == "bay:left:chest") green = p.color[1] > p.color[0];
    }
    CHECK(shelf && keeps == gh::keepsakes::kShelfMax && green);
    const gh::Model lift = gh::make_car_lift({-200, 0, -90}, {200, 130, 90}, 0, true);
    bool orange = false;
    for (const auto& p : lift.parts) if (p.node == "lift:posts") orange = p.color[0] > 0.8f && p.color[2] < 0.2f;
    CHECK(orange);
}

TEST(office_screensaver_and_reward_style_goals) {
    gh::Mechanic m;
    CHECK(gh::office::screensaver(m) == "stars");
    gh::office::set_screensaver(m, "pipes");
    CHECK(gh::office::screensaver(*gh::Mechanic::from_json(m.to_json())) == "pipes");
    gh::office::set_screensaver(m, "nonsense");
    CHECK(gh::office::screensaver(m) == "stars");
    CHECK(!gh::style_goal_met("owner", m) && !gh::style_goal_met("secrets3", m));
    m.stats["owner_beaten"] = 1;
    CHECK(gh::style_goal_met("owner", m) && gh::style_goal_text("owner") == "Beat Owner mode");
    int n = 0;
    for (const auto& b : gh::badges())
        if (b.secret && n < 3) { m.dates[std::string("badge:") + b.id] = "d"; ++n; }
    CHECK(n == 3 && gh::style_goal_met("secrets3", m));
}

TEST(sign_styles_lot_decor_shirts_and_patches_are_earned) {
    gh::Mechanic m;
    CHECK(gh::keepsakes::sign(m, false) == "classic" && gh::keepsakes::next_sign(m, false) == "classic");
    CHECK(!gh::keepsakes::lot_pump(m) && !gh::keepsakes::lot_clock(m) && !gh::keepsakes::lot_tow(m));
    m.skill = 3;  // Expert: neon, the newest earned, shows until one is chosen
    m.dates["badge:chapter_one"] = "d";
    CHECK(gh::keepsakes::sign(m, false) == "neon" && gh::keepsakes::sign(m, true) == "gold");
    gh::keepsakes::set_sign(m, gh::keepsakes::next_sign(m, false));  // neon -> classic (gold is shut)
    CHECK(gh::keepsakes::sign(m, false) == "classic");
    gh::keepsakes::set_sign(m, gh::keepsakes::next_sign(m, false));
    CHECK(gh::keepsakes::sign(*gh::Mechanic::from_json(m.to_json()), false) == "gas");
    m.dates["badge:every_last_job"] = "d";
    m.dates["badge:king_of_the_road"] = "d";
    m.random_done = 100;
    CHECK(gh::keepsakes::lot_pump(m) && gh::keepsakes::lot_clock(m) && gh::keepsakes::lot_tow(m));
    // shirts and patches open with rank; the newest shows until one is chosen, and a choice is kept
    gh::Mechanic r;
    CHECK(std::string(gh::keepsakes::uniform(r, false).id) == "gray" && std::string(gh::keepsakes::patch(r, false).id) == "wrench");
    r.skill = 3;
    CHECK(std::string(gh::keepsakes::uniform(r, false).id) == "green" && std::string(gh::keepsakes::patch(r, false).id) == "piston");
    CHECK(std::string(gh::keepsakes::patch(r, true).id) == "crest" && !gh::keepsakes::patch_open(r, "star", false));
    gh::keepsakes::next_patch(r, false);  // piston -> wrench (star is shut)
    gh::keepsakes::next_uniform(r, false);
    const gh::Mechanic back = *gh::Mechanic::from_json(r.to_json());
    CHECK(std::string(gh::keepsakes::patch(back, false).id) == "wrench" && std::string(gh::keepsakes::uniform(back, false).id) == "gray");
    for (const auto& p : gh::keepsakes::patches()) {
        const auto pic = gh::keepsakes::patch_picture(p.id, 32);
        CHECK(pic.size() == 32 * 32 * 4 && pic[3] == 0 && pic[(16 * 32 + 16) * 4 + 3] == 255);  // round: clear corners, solid middle
    }
    // the lot draws them
    gh::Scene lot;
    gh::LotLooks looks;
    looks.sign = "neon";
    looks.patch = "star";
    looks.pump = looks.clock = looks.tow = true;
    const gh::Model dress = gh::make_lot_dressing(lot, "Test", 6, 0, "", looks);
    std::set<std::string> nodes;
    for (const auto& p : dress.parts) nodes.insert(p.node);
    CHECK(nodes.count("lot:garage:pump") && nodes.count("lot:garage:clockneon") && nodes.count("lot:tow:body") && nodes.count("lot:roadsign:neon"));
}

TEST(progress_vehicles_wait_for_ranks_and_chapters) {
    gh::Mechanic m;
    gh::CarInfo c;
    c.folder = "ford_gt_2005";
    CHECK(gh::vehicle_progress_goal(c.folder) == "mekada" && !gh::vehicle_open(c, m));
    c.folder = "dodge_challenger_2008";
    CHECK(!gh::vehicle_open(c, m));
    m.skill = 2;
    CHECK(gh::vehicle_open(c, m));
    c.folder = "ford_gt_2005";
    CHECK(!gh::vehicle_open(c, m));
    m.skill = 4;
    CHECK(gh::vehicle_open(c, m));
    c.folder = "norton_commando";
    CHECK(!gh::vehicle_open(c, m));
    m.dates["badge:two_wheel_legend"] = "d";
    CHECK(gh::vehicle_open(c, m));
    c.folder = "polaris_rzr_800";
    CHECK(!gh::vehicle_open(c, m));
    gh::Mechanic sb;
    sb.sandbox = true;
    CHECK(gh::vehicle_open(c, sb));  // sandbox: all open
    c.folder = "Mustang";
    CHECK(gh::vehicle_progress_goal(c.folder).empty() && gh::vehicle_open(c, gh::Mechanic()));
    int rows = 0;
    for (const auto& pv : gh::progress_vehicles()) {
        CHECK(!gh::style_goal_text(pv.goal).empty() && !pv.name.empty());
        CHECK(std::find(gh::vehicle_unlock_goals().begin(), gh::vehicle_unlock_goals().end(), pv.goal) != gh::vehicle_unlock_goals().end());
    }
    for (const auto& it : gh::unlocks::collection(m, {})) rows += it.group == "Vehicles";
    CHECK(rows == (int)gh::progress_vehicles().size());
}

TEST(secret_customers_wait_for_their_conditions) {
    gh::AssetPack p;
    if (!p.open(GH_DEFAULT_ASSETS)) return;
    const auto cars = gh::list_cars(p);
    std::vector<gh::Job> story;
    std::string err;
    CHECK(gh::load_story(p, cars, story, err));
    int found = 0;
    for (const auto& j : story) {
        if (!gh::secret_customer(j.id)) continue;
        ++found;
        CHECK(j.special && (!j.reward_paint.empty() || !j.reward_vehicle.empty()));
        if (!j.reward_paint.empty()) {
            const int idx = gh::extra_paint_index(j.reward_paint);
            CHECK(idx >= 0 && std::string(gh::extra_paints()[size_t(idx) - gh::kChartColors].source) == "secret");
        }
    }
    if (found == 0) return;  // an older pack
    CHECK(found == (int)gh::secret_customers().size());
    gh::Mechanic m;
    m.skill = 4;
    m.chapter5_opened = true;
    for (const auto& j : story) if (j.special && !gh::secret_customer(j.id)) m.set_job_done(j.id);
    auto offered = [&](int id) {
        for (int k = 0; k < 40; ++k) {
            const gh::Job* s = gh::pick_special(story, m, cars, (float(k) + 0.5f) / 40.0f);
            if (s && s->id == id) return true;
        }
        return false;
    };
    CHECK(gh::pick_special(story, m, cars, 0.5f) == nullptr);  // none met yet
    m.stats["trades"] = 10;
    CHECK(offered(320) && !offered(321));
    m.stats["rig_jobs"] = 15;
    m.stats["flip_big_score"] = 1;
    m.stats["phoenix"] = 1;
    m.random_done = 250;
    for (int id : {321, 322, 323, 324}) CHECK(offered(id));
    // Collection: hidden until met, then named; the paint stays off the paint list until given
    auto secret_rows = [&](const gh::Mechanic& mm) {
        int hidden = 0;
        for (const auto& it : gh::unlocks::collection(mm, {})) hidden += it.group == "Secret" && it.name == "???";
        return hidden;
    };
    CHECK(secret_rows(m) == 5);
    m.set_job_done(320);
    CHECK(secret_rows(m) == 4 && gh::secret_customer_line(m) == "Secret customer 1 of 5 met, 4 left.");
    bool teal_listed = false;
    for (const auto& pc : gh::paint_collection(m)) teal_listed = teal_listed || pc.name == "Swap Teal";
    CHECK(!teal_listed);
    m.paints.push_back("swap_teal");
    for (const auto& pc : gh::paint_collection(m)) teal_listed = teal_listed || pc.name == "Swap Teal";
    CHECK(teal_listed);
}

TEST(rare_hires_turn_up_once_and_grow_loyal) {
    namespace rh = gh::rarehires;
    gh::Mechanic m;
    m.bays = 2;
    float seq = 0.1f;
    auto rnd = [&] { seq = seq + 0.37f; if (seq >= 1.0f) seq -= 1.0f; return seq; };
    CHECK(!rh::planned(m));
    rh::plan(m, 0, {{"teen", 0}, {"oldtimer", 2}, {"second", 2}, {"prodigy", 2}, {"comeback", 2}}, [] { return 0.0f; });
    CHECK(rh::planned(m) && rh::planned_count(m) == 3);  // roll 0: the rare third
    gh::Mechanic one;
    one.bays = 2;
    rh::plan(one, 0, {{"teen", 1}, {"oldtimer", 1}, {"second", 0}, {"prodigy", 1}, {"comeback", 1}}, [] { return 0.9f; });
    CHECK(rh::planned_count(one) == 1);  // one for sure
    CHECK(rh::day_check(one, 5).empty());  // not yet
    CHECK(rh::day_check(one, 400) == "second" && rh::asking(one) == "second");  // the one met least elsewhere
    gh::Mechanic full = one;
    full.bays = 1;  // no bay for a hire: the question still waits to be answered, taking fails
    CHECK(!rh::take(full, "second", 400));
    CHECK(rh::take(one, "second", 400) && rh::asking(one).empty() && one.staff.size() == 1);
    const gh::Staff& dale = one.staff.back();
    CHECK(rh::kind_of(dale) == "second" && dale.person == "hire_second_chance" && dale.bay == 1);
    CHECK(rh::fee_factor(one, dale, 410) < 1.0f && rh::fee_factor(one, dale, 430) == 1.0f);  // N4: grumbling at first
    CHECK(rh::met(*gh::Mechanic::from_json(one.to_json())) == std::vector<std::string>{"second"});
    // N9: sent away, their story goes on a while later
    gh::Mechanic sent;
    sent.bays = 2;
    rh::send(sent, "teen", 10);
    CHECK(rh::weekly(sent, 20).empty());
    const auto later = rh::weekly(sent, 60);
    CHECK(later.size() == 1 && later[0].find("Courtney") != std::string::npos);
    CHECK(rh::weekly(sent, 90).empty());  // once
    // the old-timer: his truck first
    gh::Mechanic roy;
    roy.bays = 2;
    roy.crew = {{"rare", {{"plan", {{{"kind", "oldtimer"}, {"day", 3}}}}}}};
    CHECK(rh::day_check(roy, 3) == "oldtimer" && rh::truck_open(roy) && rh::asking(roy).empty());
    CHECK(gh::secret_customer_open(rh::kTruckJob, roy) && gh::special_due(roy, 0.99f) == (roy.jobs_since_special >= 2));
    rh::truck_done(roy);
    CHECK(!rh::truck_open(roy) && rh::asking(roy) == "oldtimer");
    CHECK(rh::take(roy, "oldtimer", 3));
    gh::Staff& old = roy.staff.back();
    CHECK(old.rank == 4 && rh::speed_factor(old) > 1.0f && !rh::retires(old, 50) && rh::retires(old, 120));
    // teen: slips up more early, learns slowly, loyal fast; the old-timer helps everyone learn
    gh::Staff teen;
    teen.traits = {"rare:teen"};
    teen.skill = 0.15f;
    gh::Staff rookie;
    rookie.skill = 0.15f;
    CHECK(gh::crew::botch_chance(teen) > gh::crew::botch_chance(rookie));
    CHECK(rh::learn_factor(gh::Mechanic(), teen) > 1.0f && rh::learn_factor(roy, rookie) < 1.0f);
    CHECK(rh::loyalty_boost(teen) > 0 && rh::loyalty_boost(rookie) == 0);
    teen.loyalty = 0.6f;
    CHECK(rh::stars(teen) == 3 && rh::stars_text(teen) == "loyalty 3 of 5");
    // N10
    gh::Mechanic fam;
    fam.bays = 3;
    CHECK(!gh::badge_earned(fam, "family"));
    fam.crew = {{"rare", {{"plan", nlohmann::json::array()}}}};
    CHECK(rh::take(fam, "teen", 0));
    fam.staff.back().rank = 3;
    rh::weekly(fam, 10);
    CHECK(fam.stats["rare_teen_expert"] == 1 && fam.stats.count("rare_family") == 0);
    rh::weekly(fam, 310);
    CHECK(fam.stats["rare_family"] == 1);
    for (const auto& k : rh::kinds()) {
        CHECK(std::string(k.intro).size() <= 320 && std::string(k.take).find("%d") != std::string::npos);
        char b[400];
        std::snprintf(b, sizeof b, k.take, 2);
        CHECK(std::string(b).size() <= 320);
    }
}

TEST(rival_shop_comes_in_some_careers_and_ends_in_peace) {
    namespace rv = gh::rival;
    gh::Mechanic none;
    rv::plan(none, 0, [] { return 0.9f; });
    CHECK(rv::planned(none) && rv::phase(none) == rv::Phase::none);
    rv::plan(none, 0, [] { return 0.0f; });  // once per career
    CHECK(rv::phase(none) == rv::Phase::none && rv::weekly(none, 300, 0, {}, "d").title.empty());
    // the written helper: a few weeks at your counter, then his own shop, then peace
    gh::Mechanic m;
    rv::plan(m, 0, [] { return 0.1f; });
    CHECK(rv::phase(m) == rv::Phase::waiting);
    CHECK(rv::weekly(m, 10, 0, [] { return 0.5f; }, "d").title.empty());
    auto w = rv::weekly(m, 300, 0, [] { return 0.5f; }, "d");
    CHECK(rv::phase(m) == rv::Phase::helping && rv::name(m) == "Vince Darrow" && rv::person(m) == "rival" && !w.text.empty());
    w = rv::weekly(m, 307, 0, [] { return 0.5f; }, "d");
    CHECK(w.cash > 0 && w.news.size() == 1);
    CHECK(!rv::bids_today(m, 0.0f) && !rv::takes_customer(m, 0.0f));
    w = rv::weekly(m, 340, 5, [] { return 0.5f; }, "d");
    CHECK(rv::phase(m) == rv::Phase::open && w.title == "Darrow Motors" && w.cash == 0);
    CHECK(rv::bids_today(m, 0.1f) && !rv::bids_today(m, 0.9f) && rv::takes_customer(m, 0.05f));
    rv::customer_lost(m);
    rv::customer_lost(m);
    w = rv::weekly(m, 347, 8, [] { return 0.5f; }, "d");
    CHECK(w.news.size() == 1 && w.news[0].find("took 2 customers") != std::string::npos);
    w = rv::weekly(m, 400, 10, [] { return 0.5f; }, "d");  // long enough, not enough work yet
    CHECK(rv::phase(m) == rv::Phase::open);
    w = rv::weekly(m, 407, 20, [] { return 0.5f; }, "d");
    CHECK(w.peace && rv::phase(m) == rv::Phase::peace && !rv::bids_today(m, 0.0f));
    CHECK(std::find(m.titles.begin(), m.titles.end(), "Good Neighbor") != m.titles.end());
    CHECK(rv::phase(*gh::Mechanic::from_json(m.to_json())) == rv::Phase::peace);
    // a hire who left sore: they open the shop themselves, no helper weeks
    gh::Mechanic sore;
    rv::plan(sore, 0, [] { return 0.9f; });
    rv::sore_leaver(sore, "Pat Kowalski", "crew_012", 50, 0.1f);
    CHECK(rv::phase(sore) == rv::Phase::waiting);
    w = rv::weekly(sore, 80, 3, [] { return 0.5f; }, "d");
    CHECK(rv::phase(sore) == rv::Phase::open && rv::ex_hire(sore) && rv::shop(sore) == "Kowalski Auto" && w.text.find("bad terms") != std::string::npos);
    for (const char* t : {"A Helping Hand", "Darrow Motors", "Making Peace"}) CHECK(std::string(t).size() < 30);
}

TEST(rare_finds_are_earned_and_turn_up_for_sure) {
    namespace rf = gh::rarefinds;
    auto all = [](const std::string&) { return true; };
    auto none = [](const std::string&) { return false; };
    std::set<std::string> ids, prizes;
    for (const auto& f : rf::finds()) {
        CHECK(ids.insert(f.id).second);
        CHECK(std::string(f.text).size() <= 320 && std::string(f.after).size() <= 320 && std::string(f.title).size() < 30);
        for (const char* t : f.tips) CHECK(std::string(t).size() <= 320);
        if (!rf::prize(f).empty()) prizes.insert(rf::prize(f));
        CHECK((f.route == rf::Route::rumor) == !f.tips.empty());
    }
    CHECK(prizes.size() == 30 && rf::collection(gh::Mechanic()).size() == 30);  // every rare vehicle has a way in
    // nothing before its moment, nothing whose vehicle isn't in the pack
    gh::Mechanic m;
    CHECK(!rf::visit_due(m, 10, all, [] { return 0.0f; }));
    m.dates["badge:barn_red"] = "d";
    m.skill = 2;
    CHECK(!rf::visit_due(m, 10, none, [] { return 0.0f; }));
    const rf::Find* hank = rf::visit_due(m, 10, all, [] { return 0.0f; });
    CHECK(hank && std::string(hank->id) == "model_t");
    rf::set_active(m, "model_t");
    CHECK(!rf::visit_due(m, 10, all, [] { return 0.0f; }));  // one visit at a time
    const auto a = rf::visit_done(m, "model_t", 12);
    CHECK(a.folder == "ford_model_t_1915" && a.price == 0 && !rf::done(m, "model_t"));  // waits until it's in the lot
    rf::owe(m, "model_t");  // the lot was full
    auto w = rf::weekly(m, 14, all, [] { return 0.99f; });
    CHECK(w.offer && std::string(w.offer->id) == "model_t" && w.owed);
    rf::delivered(m, "model_t", 15);
    CHECK(rf::done(m, "model_t") && rf::collection(m)[0].found && rf::collection(m)[0].name == "Ford Model T");
    // U21: Hank's second visit, 20 random jobs later
    float r = 0.0f;
    auto rnd = [&] { return r; };
    CHECK(!rf::open(m, *rf::find("model_aa"), 20));
    m.random_done += 20;
    CHECK(rf::open(m, *rf::find("model_aa"), 20));
    // U24: the chance grows with every job once it's open, sure in the end
    gh::Mechanic c;
    c.skill = 2;
    c.random_done = 30;  // the collector's first visit is open
    const rf::Find* col = rf::find("collector_1");
    CHECK(rf::open(c, *col, 5));
    r = 0.9f;
    bool came = false;
    for (int k = 0; k < 60 && !came; ++k) {
        const rf::Find* v = rf::visit_due(c, 5, all, rnd);
        came = v != nullptr;
        ++c.random_done;
    }
    CHECK(came && rf::chance(c, *col) > 0.9f);
    // a visit that leaves nothing yet: done at once; the collector's return wants 25 more jobs
    rf::visit_done(c, "collector_1", 6);
    CHECK(rf::done(c, "collector_1") && !rf::open(c, *rf::find("collector_2"), 6));
    // U23: rumor tips, one a week, then the barn
    gh::Mechanic t;
    t.skill = 2;
    t.random_done = 50;
    int tips = 0;
    const rf::Find* offer = nullptr;
    for (int wk = 0; wk < 12 && !offer; ++wk) {
        const auto tw = rf::weekly(t, wk * 7, all, [] { return 0.1f; });
        for (const auto& n : tw.news) tips += n.find("headlight") != std::string::npos || n.find("Tucker") != std::string::npos || n.find("Miller") != std::string::npos;
        if (tw.offer && std::string(tw.offer->id) == "tucker") offer = tw.offer;
    }
    CHECK(tips == 3 && offer && offer->price > 0);
    rf::declined(t, "tucker", 80);  // the barn can wait
    CHECK(!rf::done(t, "tucker") && !rf::open(t, *offer, 100) && rf::open(t, *offer, 140));
    // a passed-up offer is gone; two routes to one car give it only once
    gh::Mechanic p;
    p.dates["badge:two_wheel_legend"] = "d";
    rf::declined(p, "vincent", 1);
    CHECK(rf::done(p, "vincent") && !rf::collection(p)[22].found);
    gh::Mechanic tw2;
    tw2.skill = 3;
    tw2.random_done = 200;
    tw2.crew = {{"rival", {{"phase", "peace"}}}};
    CHECK(rf::open(tw2, *rf::find("turbine_lead"), 400) && !rf::open(tw2, *rf::find("turbine_rumor"), 400));  // a rival story: the lead
    rf::delivered(tw2, "turbine_lead", 401);
    CHECK(!rf::open(tw2, *rf::find("avanti_lot"), 500));
    gh::Mechanic sb;
    sb.sandbox = true;
    CHECK(!rf::visit_due(sb, 900, all, [] { return 0.0f; }) && !rf::weekly(sb, 900, all, [] { return 0.0f; }).offer);
}

TEST(crew_project_pools_spare_time_on_one_car) {
    namespace cp = gh::crewproject;
    gh::Mechanic m;
    m.cash = 1000;
    CHECK(!cp::running(m) && !cp::start(m, 3, "Cord 810", 2000, 10));  // short of the parts money
    CHECK(cp::start(m, 3, "Cord 810", 800, 10) && m.cash == 200 && cp::running(m));
    CHECK(!cp::start(m, 4, "Other", 10, 1));  // one at a time
    const float need = cp::get(m).need;
    CHECK(need == cp::seconds_for(10) && cp::tick(m, 0).empty());
    std::string line;
    int secs = 0;
    while (line.empty() && secs < 10000) { line = cp::tick(m, 2); ++secs; }  // two hires: half the time
    CHECK(line.find("Cord 810") != std::string::npos && secs == int(std::ceil(need / 2)));
    CHECK(cp::get(*gh::Mechanic::from_json(m.to_json())).ready);
    cp::finish(m);
    CHECK(!cp::running(m));
}

TEST(rare_finds_load_from_the_pack) {  // U19-U25: every prize is a vehicle in the pack that the lot can load
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    const auto cars = gh::list_cars(p);
    bool any = false;
    for (const auto& ci : cars) if (ci.folder == "ford_model_t_1915") any = true;
    if (!any) return;  // a pack from before the rare vehicles
    gh::set_parts_kit(true);
    std::set<std::string> kinds;
    for (const auto& f : gh::rarefinds::finds()) {
        const std::string folder = gh::rarefinds::prize(f);
        if (folder.empty()) continue;  // a visit that only brings the vehicle in for a job
        const gh::CarInfo* info = nullptr;
        for (const auto& ci : cars) if (ci.folder == folder) info = &ci;
        CHECK(info != nullptr);
        if (!info) { std::printf("    missing %s\n", folder.c_str()); continue; }
        gh::CarDef d;
        std::string err;
        CHECK(gh::load_cardef(p, folder, d, err) && !d.parts.empty());
        if (!err.empty()) std::printf("    %s: %s\n", folder.c_str(), err.c_str());
        kinds.insert(info->kind_id);
    }
    CHECK(kinds.count("car") && kinds.count("bike"));
}
