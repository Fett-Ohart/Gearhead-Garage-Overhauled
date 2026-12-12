// Upgrades worth buying (Enhanced): resale markup on fitted aftermarket parts, performance scores (horsepower,
// handling, looks), upgrade routes on a stock car. GH_PERF_REPORT=1 prints each kit car's numbers.
#include "catalog.h"
#include "upgrades.h"

namespace {

gh::PartDef test_part(int id, const char* name, gh::Region r, bool custom, float lo, float hi) {
    gh::PartDef d;
    d.id = id;
    d.name = name;
    d.region = r;
    d.custom = custom;
    d.cost_min = lo;
    d.cost_max = hi;
    return d;
}

int named(const gh::CarDef& d, const std::string& n) {
    for (const auto& p : d.parts) if (p.name == n) return p.id;
    return -1;
}

}  // namespace

TEST(upgrades_resale_markup) {
    using gh::Region;
    const gh::PartDef carb = test_part(71, "4-Barrel Carb", Region::engine, true, 40, 440);
    const gh::PartDef rim = test_part(1101, "Front Left Chrome 5-Spoke", Region::running_gear, true, 23, 213);
    const gh::PartDef bumper = test_part(173, "Chrome Front Bumper", Region::body, true, 9, 92);
    const gh::PartDef dice = test_part(180, "Fuzzy Dice", Region::body, true, 1, 6);
    const gh::PartDef hood = test_part(109, "Hood", Region::body, false, 20, 200);
    CHECK(gh::aftermarket_markup(carb, 3) == 0.35f && gh::aftermarket_markup(rim, 3) == 0.25f);
    CHECK(gh::aftermarket_markup(bumper, 3) == 0.20f && gh::aftermarket_markup(dice, 3) == 0.10f);
    CHECK(std::fabs(gh::aftermarket_markup(carb, 2) - 0.14f) < 1e-6f);
    CHECK(gh::aftermarket_markup(carb, 1) == 0 && gh::aftermarket_markup(hood, 3) == 0);
    // Enhanced: an Excellent upgrade sells for more than the catalog asks; Good still above it; Poor as before
    CHECK(gh::resale_value(carb, 3, 0, true) > gh::Catalog::price(carb) * 1.34f);
    CHECK(gh::resale_value(carb, 2, 0, true) > gh::Catalog::price(carb));
    CHECK(gh::resale_value(carb, 1, 0, true) == gh::part_value(carb, 1, 0));
    CHECK(gh::resale_value(hood, 3, 0.05f, true) == gh::part_value(hood, 3, 0.05f));
    // Original: never
    for (int c = 0; c < 4; ++c) CHECK(gh::resale_value(carb, c, 0.03f, false) == gh::part_value(carb, c, 0.03f));
}

TEST(upgrades_perf_scores_and_routes) {
    const std::string dir = kit_pack_dir();
    gh::AssetPack plain;
    if (!plain.open(GH_DEFAULT_ASSETS)) return;
    KitOff guard;
    std::string err;
    // every official car without the kit: stock scores are the factory figures, Original values unchanged
    for (const auto& ci : gh::list_cars(plain)) {
        gh::CarDef d;
        if (!gh::load_cardef(plain, ci.folder, d, err)) continue;
        const gh::Perf s = gh::stock_perf(d);
        CHECK(s.hp == gh::stock_horsepower(d) && s.hp > 0);
        CHECK(s.handling == 50 && s.looks == 60);
        gh::Auto a(d);
        a.fill_stock(3);
        CHECK(gh::car_resale_value(a, false) == gh::car_value(a));
        CHECK(gh::car_resale_value(a, true) == gh::car_value(a));       // stock parts: no markup
        CHECK(gh::perf_price_factor(s, s) == 1.0f);
        for (auto& f : std::vector<gh::FittedPart>(a.fitted())) a.find(f.id)->condition = 1;   // a tired car scores lower
        const gh::Perf t = gh::perf_scores(a, {2, 0});
        CHECK(t.hp < s.hp && t.handling < s.handling && t.looks < s.looks);
        CHECK(gh::perf_price_factor(t, s) == 1.0f);                     // never a penalty
    }
    // a car of our own (no figure): from its engine parts, within 80..400
    gh::CarDef own;
    own.folder = "my_car";
    own.parts.push_back(test_part(0, "Block", gh::Region::engine, false, 50, 700));
    CHECK(gh::stock_horsepower(own) == 100);
    if (dir.empty()) return;
    gh::AssetPack p;
    CHECK(p.open(dir));
    gh::set_parts_kit(true);
    for (const auto& folder : kit_cars()) {
        gh::CarDef d;
        CHECK(gh::load_cardef(p, folder, d, err));
        const gh::Perf s = gh::stock_perf(d);
        CHECK(s.handling == 50 && s.looks == 60);
        // bolt-ons need no route; swaps take the stock part off; tyres need a rim first
        const int headers = named(d, "Headers"), pipes = named(d, "Side Pipes");
        if (headers >= 0) {
            auto r = gh::upgrade_route(d, {headers});
            CHECK(r && !r->empty());
            for (int id : *r) CHECK(!d.part(id)->custom);
            if (pipes >= 0) CHECK(gh::upgrade_route(d, {headers, pipes}).has_value());
            if (pipes >= 0) CHECK(!gh::upgrade_route(d, {pipes}).has_value());   // pipes sit on the headers
            auto car = gh::upgraded_car(d, {headers});
            CHECK(car && gh::car_complete(*car, 0) && car->is_fitted(headers));
            CHECK(car && gh::perf_scores(*car).hp > s.hp);
        }
        const int dice = named(d, "Fuzzy Dice");
        if (dice >= 0) {
            auto r = gh::upgrade_route(d, {dice});
            CHECK(r && r->empty());
        }
        const int rim = named(d, "Front Left Chrome 5-Spoke"), tyre = named(d, "Front Left Whitewall Tyre");
        CHECK(rim >= 0 && tyre >= 0);
        CHECK(!gh::upgrade_route(d, {tyre}).has_value());
        auto wr = gh::upgrade_route(d, {rim, tyre});
        CHECK(wr && wr->size() == 1 && d.part(wr->front())->name == "Front Left Wheel");
        CHECK(gh::without_position(d.part(rim)->name) == "Chrome 5-Spoke" && gh::wheel_position(d.part(tyre)->name) == "Front Left");
        // everything an upgrade-happy owner bolts on: scores up, worth more than it cost at the auction
        gh::Auto all(d);
        all.fill_stock(3);
        std::vector<int> fitted;
        float spent = 0;
        for (int pass = 0; pass < 3; ++pass)
            for (const auto& pd : d.parts) {
                if (!pd.custom || !pd.kit || all.is_fitted(pd.id)) continue;
                auto r = gh::upgrade_route(d, [&] { auto w = fitted; w.push_back(pd.id); return w; }());
                if (!r) continue;
                auto car = gh::upgraded_car(d, [&] { auto w = fitted; w.push_back(pd.id); return w; }());
                if (!car) continue;
                fitted.push_back(pd.id);
                all = *car;
                spent += gh::Catalog::price(pd);
            }
        const gh::Perf u = gh::perf_scores(all);
        CHECK(u.hp > s.hp && u.handling > s.handling && u.looks > s.looks && u.looks <= 100 && u.handling <= 100);
        gh::Auto stock(d);
        stock.fill_stock(3);
        const float v0 = gh::car_value(stock), v1 = gh::car_resale_value(all, true) * gh::perf_price_factor(u, s);
        const float f = gh::perf_price_factor(u, s);
        CHECK(f > 1.0f && f <= 1.15f + 1e-6f);
        CHECK(v1 - v0 > spent);                                          // the upgrades pay off when sold
        CHECK(gh::car_resale_value(all, false) == gh::car_value(all));
        if (std::getenv("GH_PERF_REPORT")) {
            std::printf("  %-8s stock %s value $%.0f | %zu upgrades $%.0f: %s x%.3f value $%.0f (+$%.0f, %.2fx the parts)\n", folder.c_str(),
                        gh::perf_line(s).c_str(), double(v0), fitted.size(), double(spent), gh::perf_line(u).c_str(), double(f), double(v1),
                        double(v1 - v0), double((v1 - v0) / spent));
            for (const char* n : {"Headers", "4-Barrel Carb", "Nitrous Bottle", "Side Pipes", "Front Left Disc Brake", "Back Left Disc Brake",
                                  "Rear Spoiler", "Chrome Front Bumper", "Lift Kit", "Hood Scoop"}) {
                const int id = named(d, n);
                if (id < 0) continue;
                const gh::PerfGain g = gh::perf_gain(*d.part(id));
                std::printf("      %-22s $%4.0f  hp +%.0f%%  handling %+d  looks %+d  resale $%.0f\n", n, double(d.part(id)->cost_max),
                            double(g.hp * 100), g.handling, g.looks, double(gh::resale_value(*d.part(id), 3, 0, true)));
            }
        }
    }
}

TEST(junkyard_kit_parts) {
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    KitOff guard;
    gh::AssetPack p;
    CHECK(p.open(dir));
    gh::CarDef plain, kit;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", plain, err));
    gh::set_parts_kit(true);
    CHECK(gh::load_cardef(p, "Mustang", kit, err));
    auto always = [] { return 0.1f; };
    // Enhanced, a new yard: the kit's stock parts lie there like the official ones, never an upgrade
    gh::PartsBank fresh;
    fresh.car_id = kit.id;
    int stock = 0, kit_stock = 0;
    for (const auto& d : kit.parts) if (!d.custom) { ++stock; kit_stock += d.kit; }
    CHECK(gh::stock_yard(kit, fresh, always) == stock && fresh.kit);
    int kit_in_yard = 0;
    for (const auto& o : fresh.yard) { CHECK(!kit.part(o.id)->custom); kit_in_yard += kit.part(o.id)->kit; }
    CHECK(kit_in_yard == kit_stock && kit_stock > 10);
    CHECK(gh::stock_yard(kit, fresh, always) == 0);
    // a yard stocked before the kit: the kit's stock parts put out once, nothing else added
    gh::PartsBank old;
    old.car_id = plain.id;
    CHECK(gh::stock_yard(plain, old, always) == 32 && !old.kit);   // Original: official stock parts only, no flag
    const size_t before = old.yard.size();
    CHECK(gh::stock_yard(kit, old, always) == kit_stock && old.kit && old.yard.size() == before + size_t(kit_stock));
    CHECK(gh::stock_yard(kit, old, always) == 0);
    // Original sees only the official parts on the shelves; the kit ones stay in the save
    size_t shown = 0;
    for (int r = 1; r <= 3; ++r) shown += gh::yard_parts(plain, old, r).size();
    CHECK(shown == before);
    for (const auto& o : old.yard) if (kit.part(o.id)->kit) CHECK(gh::yard_price(*kit.part(o.id), o) >= 1.0f);
    // the flag is saved
    gh::Mechanic m;
    m.banks.push_back(old);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->banks.size() == 1 && back->banks[0].kit && back->banks[0].yard.size() == old.yard.size());
    gh::Mechanic m2;
    m2.banks.push_back(gh::PartsBank{plain.id, {}, {}, false});
    CHECK(!m2.to_json()["banks"][0].contains("kit"));
}
