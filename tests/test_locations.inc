// Shop growth Phase 6: extra locations run by managers (locations.h; X1, L1-L8, L10-L15).
#include "locations.h"
#include "bills.h"
#include "shopplans.h"
#include "sites.h"
#include "staff.h"

namespace {
struct LocRng {
    uint32_t s;
    explicit LocRng(uint32_t seed) : s(seed) {}
    float operator()() { s = s * 1664525u + 1013904223u; return float((s >> 8) & 0xFFFFFF) / float(0x1000000); }
};
gh::Mechanic loc_mech() {
    gh::Mechanic m;
    m.name = "Tess";
    m.skill = 3;
    m.cash = 500000;
    m.unlocks.push_back("equip:office_pc");
    return m;
}
// A manager reply with set skill and honesty, hired to run shop `index`.
void loc_hire(gh::Mechanic& m, int index, float skill, float honesty, int day) {
    gh::locs::Ad a;
    a.who.id = "mad_t" + std::to_string(index);
    a.who.name = "Manager " + std::to_string(index);
    a.who.role = gh::StaffRole::manager;
    a.who.skill = skill;
    a.who.honesty = honesty;
    a.ask = gh::locs::fair_base(skill);
    a.until = day + 10;
    nlohmann::json arr = m.crew.is_object() && m.crew.contains("mgr_ads") ? m.crew["mgr_ads"] : nlohmann::json::array();
    arr.push_back({{"who", a.who.to_json()}, {"ask", a.ask}, {"until", a.until}, {"line", "test"}});
    m.crew["mgr_ads"] = arr;
    CHECK(gh::locs::hire(m, a.who.id, index, day));
}
}  // namespace

// X1, L10, L12: one shop at a time, Expert / Mekada / Chapter 2, from Shop Plans, with the office PC.
TEST(locations_open_gates) {
    gh::Mechanic m = loc_mech();
    m.skill = 2;
    CHECK(gh::locs::next(m, false, false).waiting.find("Office Computer") != std::string::npos);
    auto n = gh::locs::next(m, true, false);
    CHECK(n.index == 0 && n.price == 25000 && n.waiting.find("Expert") != std::string::npos);
    CHECK(gh::plans::can_buy(m, "location") == gh::plans::Can::rank);
    m.skill = 3;
    CHECK(gh::plans::can_buy(m, "location") == gh::plans::Can::yes);
    const auto st = gh::plans::steps(m);
    CHECK(gh::plans::find(st, "location") && gh::plans::find(st, "location")->name == "Second Shop" && gh::plans::find(st, "location")->cost == 25000);
    CHECK(gh::plans::buy(m, "location") && gh::locs::count(m) == 1 && int(m.cash) == 475000);
    const auto sh = gh::locs::shops(m);
    CHECK(sh[0].site.kind == "shop" && sh[0].site.name.find("Garage") != std::string::npos && sh[0].paid == 25000);
    // the third waits for Mekada, then for the second's four profitable weeks
    n = gh::locs::next(m, true, false);
    CHECK(n.index == 1 && n.price == 60000 && n.waiting.find("Mekada") != std::string::npos);
    m.skill = 4;
    n = gh::locs::next(m, true, false);
    CHECK(n.waiting.find("4 weeks") != std::string::npos && gh::plans::can_buy(m, "location") == gh::plans::Can::wait);
    CHECK(!gh::plans::buy(m, "location") && gh::locs::count(m) == 1);
    m.crew["locs"][sh[0].site.id]["streak"] = 4;
    CHECK(gh::plans::buy(m, "location") && gh::locs::count(m) == 2);
    // the fourth also needs Chapter 2
    m.crew["locs"][gh::locs::shops(m)[1].site.id]["streak"] = 5;
    n = gh::locs::next(m, true, false);
    CHECK(n.index == 2 && n.price == 120000 && n.waiting.find("Chapter 2") != std::string::npos);
    CHECK(gh::locs::open_next(m, 30, true, true) && gh::locs::count(m) == 3);
    CHECK(gh::locs::next(m, true, true).index < 0 && gh::plans::has(m, "location"));
    // names differ, and the semis thread's store yards see them
    const auto all = gh::locs::shops(m);
    CHECK(all[0].site.name != all[1].site.name && all[1].site.name != all[2].site.name);
    CHECK(gh::sites::stores_without_yard(m).size() == 3);
    // the Sandbox skips rank and record
    gh::Mechanic sb = loc_mech();
    sb.sandbox = true;
    sb.skill = 0;
    CHECK(gh::locs::open_next(sb, 1, true, false) && gh::locs::open_next(sb, 1, true, false));
}

// L1, L2, L5, L10: a good manager's shop loses money for its first weeks, then makes a steady profit; reports and
// mail every week.
TEST(locations_weeks_and_reports) {
    gh::Mechanic m = loc_mech();
    CHECK(gh::locs::open_next(m, 1, true, false));
    LocRng rnd(7);
    // no manager: shut, the rent is still a loss
    auto w = gh::locs::weekly(m, 8, 20000, false, std::ref(rnd));
    CHECK(w.cash_in == 0 && w.cash_out > 0 && w.mail.size() == 1);
    CHECK(gh::locs::reports(m, 0).front().notes.front().find("No manager") != std::string::npos);
    loc_hire(m, 0, 0.8f, 0.95f, 8);
    CHECK(gh::locs::manager(m, 0) && gh::locs::manager(m, 0)->role == gh::StaffRole::manager && gh::locs::ads(m).empty());
    const float cash0 = m.cash;
    float first = 0, later = 0;
    for (int k = 0; k < 14; ++k) {
        w = gh::locs::weekly(m, 15 + 7 * k, 20000, false, std::ref(rnd));
        const auto r = gh::locs::reports(m, 0).front();
        if (k == 0) first = float(r.yours);
        if (k >= 6) later += float(r.yours);
        CHECK(!w.mail.empty());
    }
    CHECK(first >= 0);             // F1: the opening budget covers the first weeks
    CHECK(later / 8 > 800);        // then a steady profit
    CHECK(later / 8 < 5500);       // but no gold mine
    CHECK(m.cash > cash0);
    CHECK(gh::locs::reports(m, 0).size() == 6);
    CHECK(gh::locs::shops(m)[0].streak >= 4 && gh::locs::shops(m)[0].rating > 0.5f);
    CHECK(m.stats["shop_profit_weeks"] >= 6);
    // L5: the share setting
    gh::locs::set_share(m, 0, 2);
    CHECK(gh::locs::shops(m)[0].share_level == 2 && gh::locs::manager(m, 0)->share > 0.25f);
    const auto txt = gh::locs::report_text(gh::locs::shops(m)[0], gh::locs::reports(m, 0).front(), "Manager 0");
    CHECK(txt.find("Your share") != std::string::npos && txt.find("Rating") != std::string::npos);
    // it all survives a save
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && gh::locs::count(*back) == 1 && gh::locs::manager(*back, 0) && gh::locs::reports(*back, 0).size() == 6);
}

// L13: all the shops together bring in at most about half of your own week; L11 each one earns less per other shop.
TEST(locations_money_target) {
    gh::Mechanic m = loc_mech();
    m.skill = 4;
    for (int k = 0; k < 3; ++k) {
        CHECK(gh::locs::open_next(m, 1, true, true));
        m.crew["locs"][gh::locs::shops(m)[size_t(k)].site.id]["streak"] = 4;
        m.crew["locs"][gh::locs::shops(m)[size_t(k)].site.id]["weeks"] = 10;
        m.crew["locs"][gh::locs::shops(m)[size_t(k)].site.id]["rating"] = 0.9f;
        loc_hire(m, k, 1.0f, 1.0f, 1);
    }
    LocRng rnd(11);
    for (int k = 0; k < 6; ++k) {
        const auto w = gh::locs::weekly(m, 8 + 7 * k, 30000, false, std::ref(rnd));
        CHECK(w.cash_in <= 15000.5f);
        float sum = 0;
        for (int i = 0; i < 3; ++i) sum += float(gh::locs::reports(m, i).front().yours);
        CHECK(sum <= 15000.5f);
    }
    // a small own week caps them lower (never below half the floor)
    const auto w = gh::locs::weekly(m, 60, 0, false, std::ref(rnd));
    CHECK(w.cash_in <= std::max(gh::locs::tuning().own_floor * gh::locs::tuning().own_cap, gh::locs::tuning().per_shop_cap * 3) + 0.5f);
    // at most one question a week across all shops
    int qs = 0;
    for (int k = 0; k < 8; ++k) {
        const auto wk = gh::locs::weekly(m, 67 + 7 * k, 30000, false, std::ref(rnd));
        CHECK(wk.questions <= 1);
        qs += wk.questions;
    }
    CHECK(qs >= 1);
}

// L3: a question waits for an answer; an answer changes the shop; unanswered, the manager decides.
TEST(locations_questions) {
    gh::Mechanic m = loc_mech();
    CHECK(gh::locs::open_next(m, 1, true, false));
    loc_hire(m, 0, 0.7f, 0.9f, 1);
    LocRng rnd(5);
    int day = 8;
    for (int k = 0; k < 20 && !gh::locs::question(m, 0); ++k, day += 7) gh::locs::weekly(m, day, 20000, false, std::ref(rnd));
    const gh::StaffDecision* q = gh::locs::question(m, 0);
    CHECK(q && q->choices.size() >= 2 && !q->question.empty());
    const std::string res = gh::locs::answer(m, 0, 0, day);
    CHECK(!res.empty() && !gh::locs::question(m, 0));
    // the next one, left alone: the manager decides and the report says so
    for (int k = 0; k < 20 && !gh::locs::question(m, 0); ++k, day += 7) gh::locs::weekly(m, day, 20000, false, std::ref(rnd));
    CHECK(gh::locs::question(m, 0));
    gh::locs::weekly(m, day + 7, 20000, false, std::ref(rnd));
    gh::locs::weekly(m, day + 14, 20000, false, std::ref(rnd));
    bool decided = false;
    for (const auto& r : gh::locs::reports(m, 0))
        for (const auto& n : r.notes) decided |= n.find("decided") != std::string::npos;
    CHECK(decided);
}

// L4: a dishonest manager skims and it shows as hints; firing them catches them, starts the count over and shuts the
// shop until someone new comes. L6: a loss beyond the cash becomes a bill owed.
TEST(locations_skim_fire_losses) {
    gh::Mechanic m = loc_mech();
    CHECK(gh::locs::open_next(m, 1, true, false));
    loc_hire(m, 0, 0.7f, 0.1f, 1);
    LocRng rnd(3);
    bool hint = false;
    for (int k = 0; k < 12; ++k) {
        gh::locs::weekly(m, 8 + 7 * k, 20000, false, std::ref(rnd));
        const auto reps = gh::locs::reports(m, 0);
        for (const auto& n : reps.front().notes) hint |= n.find("short of the register") != std::string::npos;
    }
    CHECK(hint && gh::locs::shops(m)[0].skimmed > 300);
    const gh::Staff* mg = gh::locs::manager(m, 0);
    CHECK(gh::staff::honesty_hint(*mg, 60) != "Honest enough.");
    CHECK(gh::locs::fire(m, 0, 100) && m.stats["caught_skimmer"] == 1 && !gh::locs::manager(m, 0));
    CHECK(gh::locs::shops(m)[0].streak == 0);
    // shut with no cash: the rent becomes a bill owed with a late notice
    m.cash = 0;
    const auto w = gh::locs::weekly(m, 120, 20000, false, std::ref(rnd));
    CHECK(w.cash_out > 0 && w.cash_out <= float(gh::locs::tuning().loss_cap[0]));
    const auto ev = gh::bills::charge(m, 120, w.cash_out, "The extra shops' loss");
    CHECK(!ev.empty() && ev[0].kind == gh::bills::Kind::late_notice && gh::bills::owed(m) == std::round(w.cash_out));
    // and paid at once when the cash is there
    gh::Mechanic r = loc_mech();
    const auto ev2 = gh::bills::charge(r, 5, 700, "Loss");
    CHECK(ev2.size() == 1 && ev2[0].kind == gh::bills::Kind::paid && int(r.cash) == 499300);
}

// L7: sell or close; L14: the bank's last chance sells the newest shop before any bay; going broke loses them all;
// a shop that keeps losing goes under on its own.
TEST(locations_sell_close_bank) {
    gh::Mechanic m = loc_mech();
    m.skill = 4;
    CHECK(gh::locs::open_next(m, 1, true, true));
    m.crew["locs"][gh::locs::shops(m)[0].site.id]["streak"] = 4;
    CHECK(gh::locs::open_next(m, 2, true, true));
    loc_hire(m, 0, 0.5f, 0.9f, 2);
    loc_hire(m, 1, 0.5f, 0.9f, 2);
    CHECK(gh::sites::build_store_yard(m, 3) && gh::sites::count_kind(m, "yard") == 1);
    const int v = gh::locs::sell_value(m, 0);
    CHECK(v >= 15000 && v < 25000);
    const std::string second = gh::locs::shops(m)[1].site.name;
    const float cash = m.cash;
    CHECK(gh::locs::sell(m, 0, 10) == v && int(m.cash - cash) == v);
    CHECK(gh::locs::count(m) == 1 && gh::locs::shops(m)[0].site.name == second && gh::sites::count_kind(m, "yard") == 0);
    CHECK(gh::locs::manager(m, 0) && gh::locs::manager(m, 0)->location == 0);
    int managers = 0;
    for (const auto& s : m.staff) managers += s.role == gh::StaffRole::manager;
    CHECK(managers == 1);
    // closed: rent only, no takings
    gh::locs::set_closed(m, 0, true);
    m.crew["locs"][gh::locs::shops(m)[0].site.id]["weeks"] = 10; // past the opening weeks
    LocRng rnd(9);
    auto w = gh::locs::weekly(m, 15, 20000, false, std::ref(rnd));
    CHECK(w.cash_in == 0 && w.cash_out > 0 && w.cash_out < float(gh::locs::tuning().rent[0]));
    gh::locs::set_closed(m, 0, false);
    // last chance: the shop goes, the bays stay
    m.owner = true;
    m.bays = 3;
    m.bay_jobs.resize(3);
    m.bills.owed = 5000;
    gh::bills::last_chance(m);
    CHECK(gh::locs::count(m) == 0 && m.bays == 3 && m.bills.last_chance_used);
    // a fresh start loses every shop and manager
    gh::Mechanic f = loc_mech();
    CHECK(gh::locs::open_next(f, 1, true, false));
    loc_hire(f, 0, 0.5f, 0.9f, 1);
    gh::bills::fresh_start(f);
    CHECK(gh::locs::count(f) == 0 && f.staff.empty());
    // a terrible manager's shop goes under after enough losing weeks
    gh::Mechanic u = loc_mech();
    CHECK(gh::locs::open_next(u, 1, true, false));
    loc_hire(u, 0, 0.0f, 0.2f, 1);
    u.crew["locs"][gh::locs::shops(u)[0].site.id]["rating"] = 0.05f;
    bool under = false;
    for (int k = 0; k < 12 && !under; ++k) {
        w = gh::locs::weekly(u, 8 + 7 * k, 20000, false, std::ref(rnd));
        for (const auto& n : w.news) under |= n.find("gone under") != std::string::npos;
    }
    CHECK(under && !gh::locs::manager(u, 0) && gh::locs::shops(u)[0].closed && gh::locs::count(u) == 1);
}

// L1: a lifer from the crew can be promoted; L15: a trusted manager can run a second shop too.
TEST(locations_promote_and_area) {
    gh::Mechanic m = loc_mech();
    m.skill = 4;
    CHECK(gh::locs::open_next(m, 1, true, true));
    m.crew["locs"][gh::locs::shops(m)[0].site.id]["streak"] = 4;
    CHECK(gh::locs::open_next(m, 1, true, true));
    gh::Staff c;
    c.id = "crew_1"; c.name = "Old Lou"; c.role = gh::StaffRole::crew; c.nature = gh::StaffNature::lifer; c.rank = 2; c.jobs = 25; c.bay = 1;
    m.staff.push_back(c);
    CHECK(gh::locs::promotable(m).size() == 1);
    CHECK(gh::locs::promote(m, "crew_1", 0, 50));
    const gh::Staff* lou = gh::locs::manager(m, 0);
    CHECK(lou && lou->name == "Old Lou" && lou->bay == -1 && lou->honesty >= 0.8f && gh::locs::promotable(m).empty());
    CHECK(gh::locs::area_candidates(m, 1).empty());  // not long enough in the job yet
    for (auto& s : m.staff) if (s.id == lou->id) { s.jobs = 10; s.loyalty = 0.8f; }
    const float base = gh::locs::manager(m, 0)->base_pay;
    CHECK(gh::locs::area_candidates(m, 1).size() == 1 && gh::locs::make_area(m, lou->id, 1));
    CHECK(gh::locs::manager(m, 1) && gh::locs::manager(m, 1)->name == "Old Lou" && gh::locs::manager(m, 0)->base_pay > base * 1.4f);
    LocRng rnd(2);
    gh::locs::weekly(m, 57, 20000, false, std::ref(rnd));
    CHECK(gh::locs::reports(m, 1).front().takings > 0);
    // hiring a manager of its own for the second shop ends the area job, and the pay goes back down
    loc_hire(m, 1, 0.5f, 0.9f, 60);
    CHECK(gh::locs::manager(m, 1)->name != "Old Lou" && std::abs(gh::locs::manager(m, 0)->base_pay - base) < 15);
    // an area manager let go leaves both shops
    for (auto& s : m.staff) if (s.name == "Old Lou") { s.jobs = 10; s.loyalty = 0.8f; }
    gh::locs::fire(m, 1, 61);
    CHECK(gh::locs::make_area(m, gh::locs::manager(m, 0)->id, 1) && gh::locs::manager(m, 1));
    gh::locs::fire(m, 0, 62);
    CHECK(!gh::locs::manager(m, 0) && !gh::locs::manager(m, 1));
}

// L1: weekly manager replies only while a shop needs one; sometimes none, hints but never numbers.
TEST(locations_manager_ads) {
    gh::Mechanic m = loc_mech();
    LocRng rnd(21);
    gh::locs::weekly_ads(m, 1, std::ref(rnd));
    CHECK(gh::locs::ads(m).empty());
    CHECK(gh::locs::open_next(m, 1, true, false));
    int total = 0, empty_weeks = 0, pricey = 0;
    std::vector<gh::locs::Face> faces = {{"mgr_001", "Vern Miller"}, {"mgr_002", "Hector Fisk"}};
    for (int k = 0; k < 30; ++k) {
        const size_t before = gh::locs::ads(m).size();
        gh::locs::weekly_ads(m, 8 + 7 * k, std::ref(rnd), faces);
        const auto a = gh::locs::ads(m);
        CHECK(a.size() <= 4);
        int fresh = 0;
        for (const auto& ad : a) {
            fresh += ad.until == 8 + 7 * k + 10;
            CHECK(!ad.line.empty() && ad.line.find_first_of("0123456789") == std::string::npos && ad.ask >= 200);
            if (ad.until == 8 + 7 * k + 10 && ad.ask > gh::locs::fair_base(ad.who.skill) * 1.5f) ++pricey;
        }
        total += fresh;
        empty_weeks += fresh == 0;
        (void)before;
    }
    CHECK(total > 10 && empty_weeks >= 2 && pricey >= 1);
    // the painted faces come first, once each
    int vern = 0;
    for (const auto& s : m.crew["mgr_faces"]) vern += s == "mgr_001";
    CHECK(vern == 1);
    // once the shop has a manager, the ad stops
    const auto a = gh::locs::ads(m);
    CHECK(!a.empty() && gh::locs::hire(m, a[0].who.id, 0, 300));
    gh::locs::weekly_ads(m, 301, std::ref(rnd));
    CHECK(gh::locs::ads(m).empty());
    CHECK(gh::locs::pins(m).size() == 1 && gh::locs::pins(m)[0].find("Garage") != std::string::npos);
}
