// Enhanced trades (src/trades.h): fair value, part plus cash, any vehicle, regulars, shifty, the bin.
#include "trades.h"
#include "achievements.h"
#include "autocar.h"

namespace {
gh::CarDef trades_car(int id, const char* name) {
    gh::CarDef d;
    d.id = id;
    d.name = name;
    const float prices[] = {60, 150, 400, 1200, 6000};  // a whole engine last
    for (int i = 0; i < 5; ++i) {
        gh::PartDef p;
        p.id = i;
        p.name = "Part " + std::to_string(i);
        p.cost_min = prices[i] * 0.2f;
        p.cost_max = prices[i];
        d.parts.push_back(p);
    }
    gh::PartDef up;  // aftermarket: too pricey for a rookie's trade (K3)
    up.id = 9;
    up.name = "Hood Scoop";
    up.custom = true;
    up.cost_max = 900;
    d.parts.push_back(up);
    return d;
}
}  // namespace

TEST(trades_fair_value_and_rules) {
    namespace tr = gh::trades;
    const gh::CarDef a = trades_car(4, "1967 Mustang"), b = trades_car(750, "Mack Superliner");
    const std::vector<tr::Candidate> pool = {{4, &a, true}, {750, &b, false}};
    std::mt19937 gen(9);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    int offers = 0, owned = 0, with_cash = 0, shifty_lower = 0, big_engine_small_job = 0;
    for (int i = 0; i < 2000; ++i) {
        const float fee = i % 2 ? 300.0f : 3000.0f;
        auto o = tr::make(pool, fee, tr::Regard::normal, i % 4 == 0, rnd);
        if (!o) continue;
        ++offers;
        owned += o->owned;
        with_cash += o->cash > 0;
        CHECK(o->part_id != 9);                                  // a rookie: stock and cheap aftermarket only (K1, K3)
        CHECK(o->worth * 0.85f <= fee + 1 && o->worth * 0.85f >= fee * 0.25f - 1);  // worth about the cash it replaces
        CHECK(o->cash >= 0 && o->cash < fee && std::fmod(o->cash, 5.0f) == 0);
        CHECK(o->cond >= 1 && o->cond <= 3 && o->cond <= o->told_cond && o->told_cond - o->cond <= 1);
        if (o->cond < o->told_cond) { ++shifty_lower; CHECK(i % 4 == 0); }  // only shifty customers oversell (X4)
        if (o->part_id == 4 && fee < 1000) ++big_engine_small_job;
        CHECK(!tr::value_text(*o).empty() && tr::value_text(*o).find(o->part) != std::string::npos);
    }
    CHECK(offers > 1500 && owned > offers / 2 && with_cash > offers / 2 && shifty_lower > 10);
    CHECK(big_engine_small_job == 0);  // a whole engine only as the pay for a big job
    CHECK(!tr::make(pool, 20, tr::Regard::normal, false, rnd));  // tiny jobs: cash only
    // a regular who likes you gives a better trade: less cash given up for the same part
    float better = 0, worse = 0;
    int nb = 0, nw = 0;
    for (int i = 0; i < 500; ++i) {
        if (auto o = tr::make(pool, 1000, tr::Regard::better, false, rnd)) { better += (o->fee - o->cash) / o->worth; ++nb; }
        if (auto o = tr::make(pool, 1000, tr::Regard::worse, false, rnd)) { worse += (o->fee - o->cash) / o->worth; ++nw; }
    }
    CHECK(nb > 0 && nw > 0 && better / float(nb) < worse / float(nw));
    // taking it: the cash and the part in its model's bin, also for a model the player doesn't have; a full bin says no
    gh::Mechanic m;
    m.cash = 0;
    auto o = tr::make(pool, 3000, tr::Regard::normal, false, rnd);
    CHECK(o.has_value());
    if (o) {
        CHECK(tr::take(m, *o) && m.cash == o->cash && m.bank(o->car_id).bin.size() == 1);
        CHECK(m.bank(o->car_id).bin[0].id == o->part_id && m.bank(o->car_id).bin[0].condition == o->cond);
        m.bank(o->car_id).bin.resize(tr::kBinRoom);
        CHECK(!tr::bin_has_room(m, o->car_id) && !tr::take(m, *o));
    }
}

TEST(trades_sets_aftermarket_and_goods) {
    namespace tr = gh::trades;
    CHECK(tr::set_name("Front Left Whitewall Tire") == "Whitewall Tire" && tr::set_name("Back Right Chrome Rim") == "Chrome Rim");
    CHECK(tr::set_name("Front Left Fender").empty() && tr::set_name("Whitewall Tire").empty());
    gh::CarDef c = trades_car(4, "1967 Mustang");
    for (const char* corner : {"Front Left ", "Front Right ", "Back Left ", "Back Right "}) {
        gh::PartDef t;
        t.id = int(c.parts.size()) + 100;
        t.name = std::string(corner) + "Whitewall Tire";
        t.custom = true;
        t.cost_min = 30;
        t.cost_max = 120;
        c.parts.push_back(t);
    }
    gh::PartDef locked;  // an unlock-key part stays a reward, never a trade
    locked.id = 50;
    locked.name = "Gold Grille";
    locked.cost_max = 200;
    locked.unlock = "badge:gold";
    c.parts.push_back(locked);
    CHECK(!tr::aftermarket_ok(locked, 4));
    CHECK(!tr::aftermarket_ok(c.parts[5], 0) && tr::aftermarket_ok(c.parts[5], 1));  // the 900 Hood Scoop from skill 1
    tr::Goods g;
    g.cars = {{4, &c, true}};
    g.skill = 1;
    g.paints = {{"swap_meet_blue", "Swap Meet Blue"}};
    g.decals = {{1200, "Flames", 150, 6}};
    std::mt19937 gen(4);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    int sets = 0, paints = 0, decals = 0, scoops = 0;
    for (int i = 0; i < 3000; ++i) {
        auto o = tr::make(g, 400, tr::Regard::normal, false, rnd);
        if (!o) continue;
        CHECK(o->part_id != 50);
        CHECK(o->worth * 0.85f <= 401);
        if (o->kind == tr::Kind::set) {
            ++sets;
            CHECK(o->part_ids.size() == 4 && o->bin_parts() == 4 && o->part == "set of four Whitewall Tires");
            CHECK(tr::value_text(*o).find("all four") != std::string::npos);
        }
        if (o->kind == tr::Kind::paint) { ++paints; CHECK(o->paint_key == "swap_meet_blue" && o->bin_parts() == 0); }
        if (o->kind == tr::Kind::decal) { ++decals; CHECK(o->decal_id == 1200 && o->copies == 6 && o->car.empty()); }
        if (o->part_id == 9 && o->kind == tr::Kind::part) ++scoops;
    }
    std::printf("  trades at $400: %d sets, %d colors, %d decal packs, %d scoops\n", sets, paints, decals, scoops);
    CHECK(sets > 100 && paints > 20 && paints < 400 && decals > 100 && scoops > 0);
    // taking each kind
    gh::Mechanic m;
    m.cash = 0;
    for (int i = 0; i < 3000; ++i) {
        auto o = tr::make(g, 400, tr::Regard::normal, false, rnd);
        if (!o) continue;
        if (o->kind == tr::Kind::paint && m.paints.empty()) {
            CHECK(tr::take(m, *o) && m.paints.size() == 1 && m.paints[0] == "swap_meet_blue");
        } else if (o->kind == tr::Kind::decal && m.decals.empty()) {
            CHECK(tr::take(m, *o) && m.decals.size() == 1 && m.decals[0].copies == 6);
        } else if (o->kind == tr::Kind::set && m.bank(4).bin.empty()) {
            CHECK(tr::take(m, *o) && m.bank(4).bin.size() == 4);
            m.bank(4).bin.resize(tr::kBinRoom - 2);  // four more don't fit
            CHECK(!tr::bin_has_room(m, 4, 4) && tr::bin_has_room(m, 4, 2) && !tr::take(m, *o));
        }
    }
    CHECK(!m.paints.empty() && !m.decals.empty() && !m.bank(4).bin.empty());
    // trade-only colors exist, are on the paint list and open once had
    int trade_colors = 0;
    for (size_t k = 0; k < gh::extra_paints().size(); ++k)
        if (std::string(gh::extra_paints()[k].source) == "trade") ++trade_colors;
    CHECK(trade_colors == 6);
}

TEST(trades_rare_chassis) {
    namespace tr = gh::trades;
    // earned, not rolled (C2): Handy and up, a regular with 5 jobs, at most once every 40 jobs
    CHECK(tr::chassis_earned(1, 5, 100, 60) && !tr::chassis_earned(0, 9, 100, -100) && !tr::chassis_earned(2, 4, 100, -100));
    CHECK(!tr::chassis_earned(3, 9, 100, 61) && tr::chassis_earned(3, 9, 100, 60));
    gh::PartDef fender, glass, seat, block, wheel, shock;
    fender.name = "Front Left Fender"; fender.region = gh::Region::body;
    glass.name = "Front Windshield"; glass.region = gh::Region::body;
    seat.name = "Front Seats"; seat.region = gh::Region::body;
    block.name = "V8 block"; block.region = gh::Region::engine;
    wheel.name = "Front Left Wheel"; wheel.region = gh::Region::running_gear;
    shock.name = "Left Shock"; shock.region = gh::Region::running_gear;
    CHECK(tr::chassis_keeps(fender) && tr::chassis_keeps(wheel));
    CHECK(!tr::chassis_keeps(glass) && !tr::chassis_keeps(seat) && !tr::chassis_keeps(block) && !tr::chassis_keeps(shock));
    // the estimate (C4): every stock part at 100%, and the missing ones new
    gh::CarDef d;
    d.id = 7;
    d.name = "1964 Thunderbird";
    const gh::PartDef* src[] = {&fender, &glass, &block, &wheel};
    const float prices[] = {170, 100, 450, 210};
    for (int i = 0; i < 4; ++i) {
        gh::PartDef p = *src[i];
        p.id = i;
        p.cost_min = prices[i] * 0.3f;
        p.cost_max = prices[i];
        d.parts.push_back(p);
    }
    const tr::Chassis c = tr::chassis_estimate(d, {0, 1, 2, 3}, 900);
    CHECK(c.car_id == 7 && c.parts_new == 550 && c.worth_done > c.parts_new && c.fee == 900);
    const std::string t = tr::chassis_text(c);
    CHECK(t.find("1964 Thunderbird") != std::string::npos && t.find("Done: about $") != std::string::npos && t.find("$900") != std::string::npos);
    // C3: the pricier ones (the top third)
    std::vector<tr::Chassis> opts(9);
    for (int i = 0; i < 9; ++i) { opts[size_t(i)].car_id = i; opts[size_t(i)].worth_done = float(1000 * (i + 1)); }
    std::mt19937 gen(5);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    for (int i = 0; i < 100; ++i) { auto p = tr::pick_chassis(opts, rnd); CHECK(p && p->car_id >= 6); }
    CHECK(!tr::pick_chassis({}, rnd));
    // C5: Phoenix when a traded chassis is back to 100% on every part
    gh::Auto car(d);
    car.fill_stock(3);
    gh::OwnedCar oc;
    oc.career_num = 12;
    gh::Mechanic m;
    gh::note_workshop_car(m, oc, car);
    CHECK(!gh::badge_earned(m, "phoenix") && !m.stats.count("phoenix"));
    m.stats["chassis:12"] = 1;
    gh::note_workshop_car(m, oc, car);
    gh::note_workshop_car(m, oc, car);  // once per car
    CHECK(m.stats["phoenix"] == 1 && m.stats["phoenix_last"] == 12);
    gh::award_badges(m, {}, "2026-12-14");
    CHECK(gh::badge_earned(m, "phoenix"));
}
