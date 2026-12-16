// Enhanced hauling (src/haul.h): trailer types, the board, money per run, trips, events, the weekly report, save.
#include "haul.h"
#include "haulmap.h"
#include "shopplans.h"
#include "sites.h"

namespace {
struct HaulRng {
    uint32_t s = 7;
    float operator()() { s = s * 1664525u + 1013904223u; return float(s >> 8) / float(1u << 24); }
};
gh::Staff haul_driver(const std::string& id, float skill, float honesty) {
    gh::Staff d;
    d.id = id; d.name = "Dale"; d.role = gh::StaffRole::driver; d.skill = skill; d.honesty = honesty;
    d.base_pay = 250; d.share = 0.25f;
    return d;
}
}  // namespace

TEST(haul_types_board_and_money) {
    CHECK(gh::haul::trailer_type("utility_reefer") == "reefer" && gh::haul::trailer_type("pup_trailer") == "van");
    CHECK(gh::haul::trailer_type("F350").empty());
    CHECK(gh::haul::takes("reefer", "van") && !gh::haul::takes("van", "reefer") && gh::haul::takes("step", "flatbed"));
    gh::Mechanic m;
    CHECK(!gh::haul::open(m));
    m.chapter5_opened = true;
    CHECK(gh::haul::open(m) && gh::haul::max_out(m, 0) == 1 && gh::haul::max_out(m, 3) == 3);
    {  // F1: Heavy Bay 2 and 3 show in Shop Plans one at a time, each one more rig out
        gh::Mechanic hb;
        hb.skill = 4; hb.cash = 200000;
        CHECK(gh::plans::heavy_bays(hb) == 0 && !gh::plans::find(gh::plans::steps(hb), "heavy_bay_2"));
        CHECK(gh::plans::buy(hb, "heavy_bay") && gh::plans::find(gh::plans::steps(hb), "heavy_bay_2") && !gh::plans::find(gh::plans::steps(hb), "heavy_bay_3"));
        CHECK(gh::plans::buy(hb, "heavy_bay_2") && gh::plans::buy(hb, "heavy_bay_3") && gh::plans::heavy_bays(hb) == 3);
        CHECK(gh::haul::max_out(hb, gh::plans::heavy_bays(hb)) == 3);
    }
    HaulRng rnd;
    for (int d = 1; d <= 30; ++d) gh::haul::daily_board(m, d, 6, [&] { return rnd(); });
    const auto b = gh::haul::board(m);
    CHECK(!b.empty() && b.size() <= 15);
    const gh::Staff fair = haul_driver("drv_1", 0.6f, 0.9f);
    float lo = 1e9f, hi = 0;
    for (const auto& l : b) {
        CHECK(l.until >= 30 && !l.cargo.empty() && !gh::haul::type_label(l.type).empty() && l.from != l.to);
        if (l.kind.empty()) {
            const float net = gh::haul::money(l, fair).yours;
            lo = std::min(lo, net); hi = std::max(hi, net);
        }
    }
    CHECK(lo > 500 && hi < 4000);  // C2: about $1k to $3k a load for the shop
    // rush pays double on time
    gh::haul::Load rush;
    rush.pay = 2000; rush.days = 1; rush.kind = "rush";
    CHECK(gh::haul::money(rush, fair, 0, true).gross == 4000 && gh::haul::money(rush, fair, 0, false).gross < 2000);
    // best load: long runs only with a sleeper
    std::vector<gh::haul::Load> two(2);
    two[0].type = "van"; two[0].pay = 2000; two[0].days = 2; two[0].run = gh::haul::Run::medium;
    two[1].type = "van"; two[1].pay = 9000; two[1].days = 4; two[1].run = gh::haul::Run::long_run;
    CHECK(gh::haul::best_load(two, "van", false) == 0 && gh::haul::best_load(two, "van", true) == 1);
    CHECK(gh::haul::best_load(two, "tanker", true) == -1);
}

TEST(haul_trip_runs_and_reports) {
    gh::Mechanic m;
    m.chapter5_opened = true;
    m.staff.push_back(haul_driver("drv_1", 0.9f, 0.95f));
    m.staff.push_back(haul_driver("drv_2", 0.2f, 0.1f));
    gh::haul::Load l;
    l.id = 5; l.type = "van"; l.cargo = "Canned soup"; l.to = "Harlan"; l.days = 2; l.pay = 4000; l.until = 9;
    gh::haul::Load l2 = l;
    l2.id = 6;
    gh::haul::set_board(m, {l, l2});
    CHECK(gh::haul::start(m, "drv_1", 11, 0, 5, 1));
    CHECK(!gh::haul::start(m, "drv_1", 12, 0, 6, 1));  // busy driver
    CHECK(!gh::haul::start(m, "drv_2", 11, 0, 6, 1));  // rig already out
    CHECK(gh::haul::start(m, "drv_2", 12, 0, 6, 1));
    CHECK(gh::haul::on_road(m, 11) && gh::haul::on_road(m, 12) && gh::haul::board(m).empty());
    gh::haul::assign(m, "drv_1", 11);
    CHECK(gh::haul::driver_of(m, 11) == "drv_1");
    // save round trip keeps the trips
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && gh::haul::trips(*back).size() == 2 && gh::haul::driver_of(*back, 11) == "drv_1");
    HaulRng rnd;
    float cash = 0;
    int home = 0;
    for (int d = 2; d < 20 && !gh::haul::trips(m).empty(); ++d)
        for (const auto& e : gh::haul::day(m, d, [&] { return rnd(); }, [](int) { return 1.0f; }, [](int) { return true; })) {
            cash += e.cash;
            if (e.kind == gh::haul::Event::Kind::back) { ++home; CHECK(e.wear > 0 && e.wear <= 1 && !e.text.empty()); }
        }
    CHECK(home == 2 && cash > 0 && !gh::haul::on_road(m, 11));
    const auto r = gh::haul::weekly(m, 20);
    CHECK(r.loads == 2 && r.lines.size() == 2 && r.net >= -gh::haul::kWeekLossCap && r.gross >= 6000);  // two 4000 loads in borrowed trailers (20% less)
    CHECK(gh::haul::weekly(m, 27).loads == 0);  // the tally starts over
}

TEST(haul_driver_ads_hire_and_fire) {
    gh::Mechanic m;
    m.chapter5_opened = true;
    HaulRng rnd;
    const std::vector<std::pair<std::string, std::string>> faces = {{"drv_001", "Dale"}, {"drv_002", "Rosa"}, {"drv_003", "Earl"}};
    int seen = 0;
    for (int w = 0; w < 8 && gh::haul::driver_ads(m).empty(); ++w) gh::haul::weekly_driver_ads(m, 1 + 7 * w, [&] { return rnd(); }, faces);
    auto ads = gh::haul::driver_ads(m);
    CHECK(!ads.empty() && ads.size() <= 3);
    for (const auto& a : ads) { CHECK(a.who.role == gh::StaffRole::driver && !a.who.name.empty() && a.who.base_pay > 0); seen += 1; }
    const std::string id = ads[0].who.id, person = ads[0].who.person;
    CHECK(gh::haul::hire_driver(m, 0, 10) && gh::haul::drivers(m).size() == 1 && m.staff[0].hired_day == 10);
    for (int w = 0; w < 6; ++w) gh::haul::weekly_driver_ads(m, 20 + 7 * w, [&] { return rnd(); }, faces);
    for (const auto& a : gh::haul::driver_ads(m)) CHECK(a.who.person != person && a.who.id != id);  // no repeats
    gh::haul::assign(m, id, 11);
    gh::haul::fire_driver(m, id);
    CHECK(gh::haul::drivers(m).empty() && gh::haul::driver_of(m, 11).empty() && seen > 0);
}

TEST(haul_check_ins_first_load_grime_and_fuel) {
    gh::Mechanic m;
    m.chapter5_opened = true;
    m.staff.push_back(haul_driver("drv_1", 0.5f, 0.9f));
    CHECK(gh::haul::first_load_due(m));
    HaulRng rnd;
    // A3: the first load, driven yourself
    const auto fl = gh::haul::first_load(m, 1, "reefer", [&] { return rnd(); });
    CHECK(fl.type == "reefer" && !fl.cargo.empty() && fl.days == 1 && fl.pay > 0);
    const auto fe = gh::haul::finish_first_load(m, fl, true, [&] { return rnd(); });
    CHECK(fe.cash == fl.pay - 150 - 60 && !fe.text.empty() && !gh::haul::first_load_due(m));
    // E2/D3: questions come up on long runs, skipped ones get the driver's answer the next day
    gh::haul::Load l;
    l.id = 1; l.type = "van"; l.cargo = "Lawn chairs"; l.to = "Red Oak"; l.days = 30; l.pay = 9000; l.until = 9;
    gh::haul::set_board(m, {l});
    CHECK(gh::haul::start(m, "drv_1", 11, 21, 1, 1));
    int asked = 0, decided = 0;
    for (int d = 2; d < 40; ++d)
        for (const auto& e : gh::haul::day(m, d, [&] { return rnd(); }, [](int) { return 0.5f; }, [](int) { return true; })) {
            asked += e.kind == gh::haul::Event::Kind::check_in && e.text.find("question") != std::string::npos;
            asked += e.kind == gh::haul::Event::Kind::breakdown;
            decided += e.text.find("decided") != std::string::npos;
        }
    CHECK(asked > 0 && decided > 0);
    CHECK(m.staff[0].waiting.size() <= 1);
    // an answer: extra pay and a day late on the trip
    gh::haul::set_board(m, {l});
    gh::haul::set_trips(m, {});
    CHECK(gh::haul::start(m, "drv_1", 11, 21, 1, 50));
    const float pay0 = gh::haul::trips(m)[0].load.pay;
    const auto ev = gh::haul::settle(m, "drv_1", {{"pay", 400}, {"late", 1}, {"say", "they took it."}}, [&] { return rnd(); });
    CHECK(ev.rig == 11 && ev.text == "they took it." && gh::haul::trips(m)[0].load.pay == pay0 + 400 && gh::haul::trips(m)[0].late == 1);
    // P1: grime on the rig and the trailer once home, washed off in the workshop
    for (int d = 51; d < 100 && !gh::haul::trips(m).empty(); ++d)
        gh::haul::day(m, d, [&] { return rnd(); }, [](int) { return 1.0f; }, [](int) { return true; });
    CHECK(gh::haul::trips(m).empty() && gh::haul::grime(m, 11) > 0.3f && gh::haul::grime(m, 21) > 0.3f && gh::haul::grime(m, 11) <= 0.85f);
    const float g = gh::haul::grime(m, 11);
    gh::haul::day(m, 200, [&] { return rnd(); }, [](int) { return 1.0f; }, [](int) { return true; });
    CHECK(gh::haul::grime(m, 11) < g);  // rain
    gh::haul::wash(m, 11);
    CHECK(gh::haul::grime(m, 11) == 0 && gh::haul::grime(m, 21) > 0);
    // D4: aero parts cut fuel, a few clear steps
    CHECK(gh::haul::fuel_cut_for({"Roof Fairing", "Hood"}, {"Trailer Side Skirts"}) > 0.14f);
    CHECK(gh::haul::fuel_cut_for({"Hood"}, {}) == 0);
    gh::Staff s = m.staff[0];
    CHECK(gh::haul::money(l, s, 0.15f).fuel < gh::haul::money(l, s, 0).fuel);
}

TEST(haul_driver_ranks_moving_on_and_dispatcher) {
    gh::Mechanic m;
    m.chapter5_opened = true;
    auto d1 = haul_driver("drv_1", 0.6f, 0.9f);
    d1.nature = gh::StaffNature::ambitious;
    m.staff.push_back(d1);
    HaulRng rnd;
    // B5: loads make steps and ranks
    gh::haul::Load l;
    l.type = "van"; l.cargo = "Office paper"; l.to = "Harlan"; l.days = 1; l.pay = 3000;
    int day = 1, ranked = 0;
    for (int k = 0; k < 40; ++k) {
        l.id = 100 + k; l.until = day + 5;
        gh::haul::set_board(m, {l});
        CHECK(gh::haul::start(m, "drv_1", 11, 0, l.id, day));
        for (int g = 0; g < 10 && !gh::haul::trips(m).empty(); ++g)
            for (const auto& e : gh::haul::day(m, ++day, [&] { return rnd(); }, [](int) { return 1.0f; }, [](int) { return true; }))
                ranked += e.text.find(" now.") != std::string::npos;
        for (auto& s : m.staff) s.waiting.clear();
    }
    CHECK(ranked >= 2 && m.staff[0].rank >= 2 && std::string(gh::haul::driver_rank_name(m.staff[0].rank)) != "Rookie");
    // an ambitious Veteran with no loyalty moves on in time and sends loads later
    m.staff[0].rank = 3; m.staff[0].loyalty = 0; m.staff[0].base_pay = 50; m.staff[0].share = 0.05f;
    std::vector<std::string> news;
    for (int w = 0; w < 200 && !m.staff.empty(); ++w)
        for (const auto& n : gh::haul::weekly_people(m, day + 7 * w, [&] { return rnd(); })) news.push_back(n);
    CHECK(m.staff.empty() && !news.empty() && news.back().find("own") != std::string::npos);
    int friends = 0;
    for (int dd = 0; dd < 200; ++dd) {
        gh::haul::daily_board(m, 2000 + dd, 5, [&] { return rnd(); });
        for (const auto& b : gh::haul::board(m)) friends += b.kind == "friend";
        gh::haul::set_board(m, {});
    }
    CHECK(friends > 0);
    // F3: dispatcher ads only with 3+ rigs, hire, pay effect, fire
    const std::vector<std::pair<std::string, std::string>> faces = {{"dsp_001", "Marge"}};
    for (int w = 0; w < 10; ++w) gh::haul::weekly_dispatcher_ads(m, 3000 + 7 * w, 2, [&] { return rnd(); }, faces);
    CHECK(gh::haul::dispatcher_ads(m).empty());
    for (int w = 0; w < 20 && gh::haul::dispatcher_ads(m).empty(); ++w) gh::haul::weekly_dispatcher_ads(m, 3200 + 7 * w, 3, [&] { return rnd(); }, faces);
    CHECK(gh::haul::dispatcher_ads(m).size() == 1 && gh::haul::dispatch_pay(m) == 0);
    CHECK(gh::haul::hire_dispatcher(m, 0, 3400) && gh::haul::dispatcher(m) && gh::haul::dispatcher(m)->name == "Marge");
    const float dp = gh::haul::dispatch_pay(m);
    CHECK(dp >= -0.1f && dp <= 0.08f);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && gh::haul::dispatcher(*back));
    gh::haul::fire_dispatcher(m, 3500);
    CHECK(!gh::haul::dispatcher(m));
}

TEST(haul_road_map) {
    // every town on the loads has a place on the map, inside the paper
    for (const auto& name : gh::haulmap::towns()) {
        const auto s = gh::haulmap::town(name);
        CHECK(s.x > 0.03f && s.x < 0.97f && s.y > 0.05f && s.y < 0.97f);
    }
    CHECK(gh::haulmap::towns().size() >= 14 && gh::haulmap::towns()[0] == "Millbrook");
    for (const auto& [a, b] : gh::haulmap::roads()) CHECK(a != b && a < int(gh::haulmap::towns().size()) && b < int(gh::haulmap::towns().size()));
    // a trip starts and ends at the shop, halfway is out on the road
    const auto h = gh::haulmap::town("Millbrook"), s0 = gh::haulmap::along("Harlan", "Iron Hill", 0), s1 = gh::haulmap::along("Harlan", "Iron Hill", 1);
    CHECK(s0.x == h.x && s0.y == h.y && std::fabs(s1.x - h.x) < 1e-4f && std::fabs(s1.y - h.y) < 1e-4f);
    const auto mid = gh::haulmap::along("Harlan", "Iron Hill", 0.5f);
    CHECK(std::hypot(mid.x - h.x, mid.y - h.y) > 0.1f);
    const gh::Image img = gh::haulmap::paper(128, 90);
    CHECK(img.width == 128 && img.height == 90 && img.rgba.size() == size_t(128 * 90 * 4));
}

// C5 + G2: fleet customers sign a standing weekly load once your rigs have run a few, their load is on the board on
// its day, on time brings one of their semis in for work, twice missed ends the contract.
TEST(haul_fleet_customers) {
    gh::Mechanic m;
    m.chapter5_opened = true;
    std::mt19937 g(5);
    auto rnd = [&] { return float(g() % 100000) / 100000.0f; };
    for (int w = 0; w < 30; ++w) CHECK(gh::haul::weekly_fleet(m, w * 7, rnd).empty());  // no loads home yet: none sign
    m.haul["loads_home"] = gh::haul::kFleetLoadsNeeded;
    int news = 0;
    for (int w = 0; w < 60; ++w) news += int(gh::haul::weekly_fleet(m, w * 7, rnd).size());
    const auto fl = gh::haul::fleet(m);
    CHECK(news == 3 && fl.size() == 3);  // at most three at once
    // their load shows up on their day, with their trailer type and cargo
    bool seen = false;
    for (int d = 0; d < 7; ++d) {
        gh::haul::daily_board(m, 1000 + d, 5, rnd);
        for (const auto& l : gh::haul::board(m))
            if (l.kind == "fleet" && l.client == fl[0]) {
                seen = true;
                bool known = false;
                for (const auto& c : gh::haul::fleet_roster()) if (fl[0] == c.name) known = l.type == c.type && l.cargo == c.cargo;
                CHECK(known);
            }
    }
    CHECK(seen);
    // a fleet load left on the board counts against them; twice and they go
    for (auto& f : m.haul["fleet"]) f["missed"] = 0;  // the week above left some on the board
    gh::haul::set_board(m, {});
    gh::haul::Load l;
    l.id = 1; l.kind = "fleet"; l.client = fl[1]; l.until = 5000;
    gh::haul::set_board(m, {l});
    gh::haul::daily_board(m, 5001, 5, rnd);
    CHECK(gh::haul::fleet(m).size() == 3);
    l.id = 2; l.until = 5002;
    auto b = gh::haul::board(m);
    b.push_back(l);
    gh::haul::set_board(m, b);
    gh::haul::daily_board(m, 5003, 5, rnd);
    CHECK(gh::haul::fleet(m).size() == 2);
    // G2: on time brings a fleet job, used up once
    CHECK(!gh::haul::fleet_job_due(m));
    m.haul["fleet_jobs"] = nlohmann::json::array({fl[0]});
    CHECK(gh::haul::fleet_job_due(m) && gh::haul::take_fleet_job(m) == fl[0] && !gh::haul::fleet_job_due(m));
    // the fleet survives a save
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && gh::haul::fleet(*back).size() == 2);
}

// H2: an extra store (shop growth's sites) can buy its own small truck yard in Shop Plans; each yard lets one more
// semi out hauling.
TEST(haul_store_yards) {
    gh::Mechanic m;
    m.skill = 3; m.cash = 100000;
    CHECK(!gh::plans::find(gh::plans::steps(m), "store_yard") && gh::plans::haul_slots(m) == 0);
    gh::sites::add(m, {"shop_1", "Cedar Falls Garage", "shop", 10, ""});
    gh::sites::add(m, {"shop_2", "Harlan Garage", "shop", 20, ""});
    const auto all = gh::plans::steps(m);
    const gh::plans::Step* st = gh::plans::find(all, "store_yard");
    CHECK(st && st->name == "Cedar Falls Garage Yard" && gh::plans::can_buy(m, "store_yard") == gh::plans::Can::yes);
    CHECK(gh::plans::buy(m, "store_yard") && gh::sites::count_kind(m, "yard") == 1 && int(m.cash) == 75000);
    CHECK(gh::plans::find(gh::plans::steps(m), "store_yard")->name == "Harlan Garage Yard");
    CHECK(gh::plans::buy(m, "store_yard") && gh::plans::has(m, "store_yard") && !gh::plans::find(gh::plans::steps(m), "store_yard"));
    CHECK(gh::plans::buy(m, "heavy_bay") && gh::plans::haul_slots(m) == 3 && gh::haul::max_out(m, gh::plans::haul_slots(m)) == 3);
    const auto ys = gh::sites::list(m);
    CHECK(ys.size() == 4 && ys[2].kind == "yard" && ys[2].of == "shop_1");
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && gh::sites::count_kind(*back, "yard") == 2);
}
