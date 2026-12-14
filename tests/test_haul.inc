// Enhanced hauling (src/haul.h): trailer types, the board, money per run, trips, events, the weekly report, save.
#include "haul.h"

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
