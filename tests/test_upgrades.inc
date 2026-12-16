// Upgrades worth buying (Enhanced): resale markup on fitted aftermarket parts, performance scores (horsepower,
// handling, looks), upgrade routes on a stock car. GH_PERF_REPORT=1 prints each kit car's numbers.
#include <chrono>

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

int named_upgrade(const gh::CarDef& d, const std::string& n) {  // the Doom Buggy's Headers are stock
    for (const auto& p : d.parts) if (p.name == n && p.custom) return p.id;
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

TEST(perf_line_comfort_and_no_engine) {
    gh::Perf p;
    p.hp = 225; p.handling = 50; p.looks = 60;
    CHECK(gh::perf_line(p) == "HP 225  Handling 2.5  Looks 3");
    p.comfort = 80;
    CHECK(gh::perf_line(p) == "HP 225  Handling 2.5  Looks 3  Comfort 4");
    p.hp = -1;
    CHECK(gh::perf_line(p) == "Handling 2.5  Looks 3  Comfort 4");
    // stars: half steps of 10 points, at least half a star, at most 5
    CHECK(gh::perf_stars(0) == 0.5f && gh::perf_stars(14) == 0.5f && gh::perf_stars(15) == 1.0f && gh::perf_stars(44) == 2.0f);
    CHECK(gh::perf_stars(45) == 2.5f && gh::perf_stars(94) == 4.5f && gh::perf_stars(95) == 5.0f && gh::perf_stars(100) == 5.0f);
    CHECK(gh::next_star_score(50) == 55 && gh::perf_stars(gh::next_star_score(50)) == gh::perf_stars(50) + 0.5f);
    CHECK(gh::next_star_score(97) == 100);
    gh::Perf s = p;
    s.comfort = 60;
    CHECK(gh::perf_price_factor(p, s) > 1.0f);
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
        CHECK(s.handling == gh::vehicle_perf(d).handling && s.looks == gh::vehicle_perf(d).looks);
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
    {   // its class's figure (no class: family, 165), nudged by its engine parts' price within 75%..125%
        const int hp = gh::stock_horsepower(own);
        CHECK(hp >= 120 && hp <= 210 && hp % 5 == 0);
        own.cls = "muscle";
        CHECK(gh::stock_horsepower(own) >= 225 && gh::stock_horsepower(own) <= 375);
        own.cls = "scooter";
        CHECK(gh::stock_horsepower(own) <= 13);
    }
    if (dir.empty()) return;
    gh::AssetPack p;
    CHECK(p.open(dir));
    gh::set_parts_kit(true);
    int road_cars = 0;
    for (const auto& folder : kit_cars()) {
        gh::CarDef d;
        CHECK(gh::load_cardef(p, folder, d, err));
        const gh::Perf s = gh::stock_perf(d);
        CHECK(s.handling == gh::vehicle_perf(d).handling && s.looks == gh::vehicle_perf(d).looks);
        // bolt-ons need no route; swaps take the stock part off; tires need a rim first. The headers take the stock
        // exhausts' place where the kit has them (a swap bit); on the cars whose kit leaves the stock exhausts out
        // for job length (Bronco, Cab, Econoline, Escort, Fairmont) they bolt straight on.
        const int headers = named_upgrade(d, "Headers"), pipes = named_upgrade(d, "Side Pipes");
        if (headers >= 0) {
            auto r = gh::upgrade_route(d, {headers});
            CHECK(r && r->empty() == !d.part(headers)->mutex);
            if (r) for (int id : *r) CHECK(!d.part(id)->custom);
            if (pipes >= 0) CHECK(gh::upgrade_route(d, {headers, pipes}).has_value());
            if (pipes >= 0) CHECK(!gh::upgrade_route(d, {pipes}).has_value());   // pipes sit on the headers
            auto car = gh::upgraded_car(d, {headers});
            CHECK(car && gh::car_complete(*car, 0) && car->is_fitted(headers));
            CHECK(car && gh::perf_scores(*car).hp > s.hp);
        }
        // an upgrade never makes a score worse than stock than its own points say, even a swap that leaves stock parts
        // off for good (the Econoline's Fuel Injection Manifold takes the carb and air filter with the intake)
        for (const auto& pd : d.parts) {
            if (!pd.custom) continue;
            const auto up = gh::upgraded_car(d, {pd.id});
            if (!up) continue;
            const gh::Perf us = gh::perf_scores(*up);
            const gh::PerfGain g = gh::perf_gain(pd);
            if (g.hp >= 0) CHECK(us.hp >= s.hp);
            if (g.handling >= 0) CHECK(us.handling >= s.handling);
            if (g.looks >= 0) CHECK(us.looks >= s.looks);
        }
        const int dice = named(d, "Fuzzy Dice");
        if (dice >= 0) {
            auto r = gh::upgrade_route(d, {dice});
            CHECK(r && r->empty());
        }
        const bool racer = folder == "Indycar";  // racing rims and tires only (no chrome or whitewalls)
        const std::string rim_name = racer ? "Alloy Rim" : "Chrome 5-Spoke";
        const int rim = named(d, "Front Left " + rim_name), tire = named(d, racer ? "Front Left Drag Slick Tire" : "Front Left Whitewall Tire");
        if (named(d, "Front Left Wheel") >= 0) {  // every car with wheels (not the Sleigh) takes rims and tires
            if (rim < 0 || tire < 0) std::printf("  %s: no %s rim or tire\n", folder.c_str(), rim_name.c_str());
            CHECK(rim >= 0 && tire >= 0);
            if (rim >= 0 && tire >= 0) {
                CHECK(!gh::upgrade_route(d, {tire}).has_value());
                auto wr = gh::upgrade_route(d, {rim, tire});
                CHECK(wr && wr->size() == 1 && d.part(wr->front())->name == "Front Left Wheel");
                CHECK(gh::without_position(d.part(rim)->name) == rim_name && gh::wheel_position(d.part(tire)->name) == "Front Left");
            }
        }
        // everything an upgrade-happy owner bolts on: scores up, worth more than it cost at the auction
        gh::Auto all(d);
        all.fill_stock(3);
        std::vector<int> fitted;
        float spent = 0;
        gh::PerfGain adds;  // what the fitted upgrades add (perf_gain), and whether the car has performance parts
        bool hp_part = false, handling_part = false;
        for (int pass = 0; pass < 3; ++pass)
            for (const auto& pd : d.parts) {
                if (!pd.custom || !pd.kit || all.is_fitted(pd.id)) continue;
                if (!gh::talk::holiday_part_theme(pd.name).empty()) continue;   // seasonal fun, not an upgrade that pays
                auto r = gh::upgrade_route(d, [&] { auto w = fitted; w.push_back(pd.id); return w; }());
                if (!r) continue;
                auto car = gh::upgraded_car(d, [&] { auto w = fitted; w.push_back(pd.id); return w; }());
                if (!car) continue;
                fitted.push_back(pd.id);
                all = *car;
                spent += gh::Catalog::price(pd);
                const gh::PerfGain g = gh::perf_gain(pd);
                adds.hp += g.hp;
                adds.handling += g.handling;
                adds.looks += g.looks;
                hp_part = hp_part || g.hp > 0;
                handling_part = handling_part || (g.handling > 0 && !gh::wheel_part_id(pd.id));
            }
        // each score goes up where the upgrades add to it (the Sleigh has no engine parts, the Doom Buggy no kit
        // engine upgrade, the Indycar no kit handling part but the rims, here the plain steel ones), and never down
        const gh::Perf u = gh::perf_scores(all);
        CHECK(u.hp >= s.hp && u.handling >= s.handling && u.looks >= s.looks && u.looks <= 100 && u.handling <= 100);
        // (the Sleigh Bells' 5% of 9 reindeer-power rounds away)
        CHECK((adds.hp * float(s.hp) >= 1) == (u.hp > s.hp) && (adds.handling > 0) == (u.handling > s.handling) && (adds.looks > 0) == (u.looks > s.looks));
        CHECK(adds.looks > 0);
        // a road car with kit performance parts (horsepower and handling) is the full set: the original five, F350,
        // Bronco, Cab, Econoline, Escort, Fairmont; Santa, the Indycar and the Doom Buggy aren't
        const bool road = hp_part && handling_part && gh::stock_horsepower(d) < 500;
        gh::Auto stock(d);
        stock.fill_stock(3);
        const float v0 = gh::car_value(stock), v1 = gh::car_resale_value(all, true) * gh::perf_price_factor(u, s);
        const float f = gh::perf_price_factor(u, s);
        CHECK(f > 1.0f && f <= 1.15f + 1e-6f);
        if (road) CHECK(v1 - v0 > spent);                                // the upgrades pay off when sold
        if (road) ++road_cars;
        else CHECK(folder == "santa" || folder == "Indycar" || folder == "dbuggy");
        CHECK(gh::car_resale_value(all, false) == gh::car_value(all));
        if (std::getenv("GH_PERF_REPORT")) {
            const auto t0 = std::chrono::steady_clock::now();
            for (int k = 0; k < 200; ++k) { (void)gh::perf_scores(all); (void)gh::stock_perf(d); }
            const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 200;
            std::printf("  %-8s scores + stock scores: %.3f ms a frame\n", folder.c_str(), ms);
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
    CHECK(road_cars >= 1);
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

TEST(upgrades_job_extras_on_kit_cars) {
    // Random customers on the kit cars ask for kit upgrades (bolt-ons and swaps), rims and tires, and horsepower or
    // handling; every such job can be finished, extras and all, and pays over the parts.
    const std::string dir = kit_pack_dir();
    gh::AssetPack real;
    if (dir.empty() || !real.open(GH_DEFAULT_ASSETS)) return;
    KitOff guard;
    gh::AssetPack p;
    CHECK(p.open(dir));
    gh::set_parts_kit(true);
    gh::CommentBook book;
    CHECK(gh::load_comments(real, book));
    const auto decals = gh::load_decals(real);
    std::mt19937 g(21);
    std::uniform_real_distribution<float> U(0, 1);
    auto rnd = [&] { return U(g); };
    int kinds[9] = {}, swaps = 0, kit_asks = 0, jobs = 0, solved = 0, novice = 0;
    std::vector<int> lengths;
    double fee_x = 0, fee_plain = 0;
    int n_x = 0, n_plain = 0;
    std::string err;
    for (const auto& folder : kit_cars()) {
        gh::CarDef d;
        CHECK(gh::load_cardef(p, folder, d, err));
        gh::Auto stock(d);
        stock.fill_stock(3);
        for (int skill = 1; skill <= 4; ++skill)
            for (int i = 0; i < 60; ++i) {
                auto j = gh::make_random_job(book, d, rnd, {skill, true, true, true});
                if (!j) continue;
                const float fee0 = j->fee;
                gh::add_extras(*j, d, decals, skill, rnd);
                ++jobs;
                float pay = 0;
                for (const auto& e : j->extras) {
                    ++kinds[e.kind];
                    if (e.kind != gh::Job::Extra::deadline) pay += e.pay;
                    if (e.kind == gh::Job::Extra::upgrade) {
                        swaps += !stock.can_attach(e.a);
                        kit_asks += gh::kit_part_id(e.a);
                        CHECK(!gh::wheel_part_id(e.a));
                        CHECK(gh::upgrade_route(d, {e.a}).has_value());   // goes on, and the car is complete with it
                    }
                    if (e.kind == gh::Job::Extra::wheels) {
                        CHECK(e.parts.size() == 8);
                        for (int id : e.parts) CHECK(gh::wheel_part_id(id) && d.part(id)->custom);
                        CHECK(e.pay >= 8 * 25);
                    }
                    if (e.kind == gh::Job::Extra::perf) {
                        CHECK(e.parts.size() == 1 && (e.a == 0 || e.a == 1));
                        const gh::Perf s = gh::stock_perf(d);
                        CHECK(e.b > (e.a == 0 ? s.hp : s.handling));
                        auto up = gh::upgraded_car(d, e.parts);   // the hinted upgrade is enough
                        CHECK(up && (e.a == 0 ? gh::perf_scores(*up).hp : gh::perf_scores(*up).handling) >= e.b);
                    }
                }
                if (skill == 1) { novice += int(j->extras.size()); CHECK(j->extras.size() <= 1); }
                CHECK(std::fabs(j->fee - fee0 - pay) < 0.01f);
                CHECK(j->fee >= gh::kMinFee);
                (j->extras.empty() ? fee_plain : fee_x) += j->fee;
                (j->extras.empty() ? n_plain : n_x) += 1;
                // kept in the save
                auto back = gh::job_from_json(gh::job_to_json(*j));
                CHECK(back && back->extras.size() == j->extras.size());
                for (size_t k = 0; back && k < j->extras.size(); ++k)
                    CHECK(back->extras[k].kind == j->extras[k].kind && back->extras[k].parts == j->extras[k].parts && back->extras[k].b == j->extras[k].b);
                // labels and the Job Help lines read right
                const std::string list = gh::extras_list(*j, d, decals);
                lengths.push_back(int(j->request().size() + list.size()));
                CHECK(list.find("  ") == std::string::npos && list.find("New rims") == std::string::npos);
                // the whole job, extras included, can be done
                bool asks_parts = false;
                for (const auto& e : j->extras)
                    asks_parts = asks_parts || e.kind == gh::Job::Extra::upgrade || e.kind == gh::Job::Extra::wheels || e.kind == gh::Job::Extra::perf;
                if (!asks_parts) continue;
                gh::Job only = *j;  // decals and paint are not the solver's business
                only.extras.erase(std::remove_if(only.extras.begin(), only.extras.end(), [](const gh::Job::Extra& e) {
                    return e.kind == gh::Job::Extra::decal || e.kind == gh::Job::Extra::paint || e.kind == gh::Job::Extra::rusty ||
                           e.kind == gh::Job::Extra::inside; }), only.extras.end());
                only.paint = -1;
                const StorySolve s = solve_story_job(only, d);
                if (!s.ok) std::printf("  %s job: %s\n", folder.c_str(), s.why.c_str());
                CHECK(s.ok);
                CHECK(j->fee > s.cost);   // pays over the parts
                solved += s.ok;
                gh::Auto in(d);
                gh::setup_job_car(*j, in);
                gh::extras_setup(*j, in);
                gh::Mechanic m;
                for (const auto& e : j->extras)
                    if (e.kind == gh::Job::Extra::wheels || e.kind == gh::Job::Extra::perf) CHECK(!gh::extra_done(e, *j, in, m));
            }
    }
    std::sort(lengths.begin(), lengths.end());
    if (std::getenv("GH_PERF_REPORT") && !lengths.empty())
        std::printf("  request + extras list: median %d, 95%% %d, longest %d characters\n", lengths[lengths.size() / 2],
                    lengths[lengths.size() * 95 / 100], lengths.back());
    if (std::getenv("GH_PERF_REPORT"))
        std::printf("  %d jobs: upgrade %d (swaps %d, kit %d), wheels %d, perf %d, remove %d, novice extras %d; fee with extras $%.0f, without $%.0f; %d solved\n",
                    jobs, kinds[2], swaps, kit_asks, kinds[6], kinds[7], kinds[3], novice, fee_x / std::max(1, n_x), fee_plain / std::max(1, n_plain), solved);
    CHECK(kinds[gh::Job::Extra::wheels] > 10 && kinds[gh::Job::Extra::perf] > 10 && swaps > 5 && kit_asks > 20 && novice > 5 && solved > 50);
}

TEST(story_kit_jobs) {
    // The handful of Chapter 2 customers who ask for the new parts (data/story/chapter2.json, "kit": true, placed with
    // "after"): finishable with the kit, paying well, in the story right after the job they follow, left out quietly
    // when the car has no kit.
    const std::string dir = kit_pack_dir();
    gh::AssetPack pack, kits;
    if (dir.empty() || !pack.open(GH_DEFAULT_ASSETS) || !kits.open(dir)) return;
    std::ifstream f(gh::u8path(GH_SOURCE_DIR) / "data" / "story" / "chapter2.json");
    const auto doc = nlohmann::json::parse(f, nullptr, false);
    CHECK(!doc.is_discarded());
    const auto cars = gh::list_cars(pack);
    std::vector<gh::Job> story, without;
    std::string err;
    CHECK(gh::parse_story(doc, pack, cars, story, err, &kits));
    // no kits: those jobs left out (an empty kits pack, as the default pack may ship parts/ like build_assets makes it)
    gh::AssetPack no_kits;
    {
        const auto none = std::filesystem::temp_directory_path() / "gh_no_kits";
        std::error_code ec;
        std::filesystem::create_directories(none, ec);
        std::ofstream(none / "MANIFEST.txt") << std::string(64, '0') << "  none\n";
        CHECK(no_kits.open(gh::u8str(none)));
    }
    CHECK(gh::parse_story(doc, pack, cars, without, err, &no_kits));
    int placed = 0;
    for (const auto& j : story) {
        if (j.after < 0) continue;
        ++placed;
        CHECK(std::none_of(without.begin(), without.end(), [&](const gh::Job& k) { return k.id == j.id; }));
        CHECK(!j.special && j.id > gh::kDecemberLast && j.id < 140);
        const gh::CarInfo* info = gh::find_car(cars, j.car_id);
        gh::CarDef def;
        CHECK(info && gh::load_cardef(pack, info->folder, def, err, false) && gh::apply_parts_kit(kits, info->folder, def));
        bool kit_part = false;
        for (const auto& r : j.complete) kit_part = kit_part || (r.type == 0 && gh::kit_part_id(r.subject));
        CHECK(kit_part);
        gh::Auto in(def);
        gh::setup_job_car(j, in);
        gh::Mechanic fresh;
        CHECK(!gh::job_done(j, in));
        const StorySolve s = solve_story_job(j, def);
        if (!s.ok) std::printf("  job %d: %s\n", j.id, s.why.c_str());
        CHECK(s.ok);
        CHECK(j.fee >= 1.15f * s.cost);
        if (std::getenv("GH_PERF_REPORT"))
            std::printf("  story job %d (after %d) %s: fee %.0f parts %.0f (x%.1f) %s\n", j.id, j.after, info->folder.c_str(), double(j.fee),
                        double(s.cost), double(j.fee / s.cost), j.request().c_str());
        for (const auto& p : j.phases) CHECK(p.text.find("  ") == std::string::npos);
    }
    CHECK(placed >= 3 && placed <= 8 && story.size() == without.size() + size_t(placed));
    // the story order: each placed job comes right after the one it follows, gated with that job's act
    gh::Mechanic m;
    m.skill = 2;
    for (const auto& j : story) if (j.id < gh::kChapter2First) m.set_job_done(j.id);
    std::vector<gh::Job> all = gh::load_jobs(pack);
    all.insert(all.end(), story.begin(), story.end());
    for (const auto& j : all) if (j.id < gh::kChapter2First) m.set_job_done(j.id);
    std::vector<int> seen;
    for (int step = 0; step < 60; ++step) {
        int gate = -1;
        const gh::Job* next = gh::story_next(all, m, cars, true, false, &gate);
        if (!next) {
            if (gate < 0 || m.skill >= 4) break;
            ++m.skill;
            continue;
        }
        seen.push_back(next->id);
        m.set_job_done(next->id);
    }
    for (const auto& j : story) {
        if (j.after < 0) continue;
        auto at = std::find(seen.begin(), seen.end(), j.id), prev = std::find(seen.begin(), seen.end(), j.after);
        CHECK(at != seen.end() && prev != seen.end() && at == prev + 1);
    }
    CHECK(gh::act_done(m, all, 0) && gh::act_done(m, all, 4));
    // a placed job counts in its act: not done, the act isn't
    gh::Mechanic part = m;
    for (const auto& j : story)
        if (j.after >= 100 && j.after <= 109) {
            part.completed_jobs = {};
            for (const auto& k : all) if (k.id != j.id) part.set_job_done(k.id);
            CHECK(!gh::act_done(part, all, 0));
        }
    // bad placements are refused
    std::vector<gh::Job> o;
    auto bad = nlohmann::json::parse(R"({"jobs": [{"id": 150, "after": 999, "car": "bronco", "fee": 9, "request": "x"}]})");
    CHECK(!gh::parse_story(bad, pack, cars, o, err) && err.find("after") != std::string::npos);
    o.clear();
    auto dangling = nlohmann::json::parse(R"({"jobs": [{"id": 150, "after": 101, "car": "bronco", "fee": 9, "request": "x"}]})");
    CHECK(!gh::parse_story(dangling, pack, cars, o, err) && err.find("not a story job") != std::string::npos);
    o.clear();
    auto perf = nlohmann::json::parse(R"({"jobs": [{"id": 101, "car": "bronco", "fee": 9, "request": "x", "extras": [{"horsepower": 160}, {"handling": 52}]}]})");
    CHECK(gh::parse_story(perf, pack, cars, o, err) && o.size() == 1 && o[0].extras.size() == 2 && o[0].extras[1].kind == gh::Job::Extra::perf &&
          o[0].extras[1].a == 1 && o[0].extras[1].b == 52 && o[0].allow_custom);
}

// Enhanced performance figures (data/perf/vehicles.json): every shipped vehicle has its own line, the figures make
// sense for its class, and no two vehicles of one class read the same horsepower unless one is a version of the other
// (Fett: "not all sports cars have the exact same number").
TEST(perf_figures_every_vehicle_its_own) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) return;
    gh::load_kind_profiles(p);
    gh::load_vehicle_perf(p);
    if (!gh::vehicle_perf_loaded()) { gh::reset_kind_profiles(); return; }  // a pack from before the figures
    std::string err;
    std::map<std::string, std::vector<std::pair<int, std::string>>> by_class;
    int n = 0;
    for (const auto& ci : gh::list_cars(p)) {
        gh::CarDef d;
        if (!gh::load_cardef(p, ci.folder, d, err, false)) continue;
        ++n;
        const std::string cls = gh::perf_class(d);
        const int hp = gh::stock_horsepower(d);
        const gh::Perf s = gh::stock_perf(d);
        CHECK(!cls.empty());
        if (!gh::kind_profile(d).engine) { CHECK(hp < 0 && s.hp < 0); continue; }
        if (!(hp > 0)) std::printf("  %s: no horsepower\n", ci.folder.c_str());
        CHECK(hp > 0);
        if (cls.rfind("bike", 0) == 0) CHECK(hp >= 15 && hp <= 200);
        if (cls == "scooter") CHECK(hp <= 30);
        if (cls == "economy") CHECK(hp >= 70 && hp <= 170);
        if (cls == "sports" || cls == "muscle") CHECK(hp >= 160);
        if (cls == "semi") CHECK(hp >= 200 && hp <= 600);
        if (cls == "kart" || cls == "minibike") CHECK(hp >= 2 && hp <= 25);
        if (cls == "atv" || cls == "sxs") CHECK(hp >= 5 && hp <= 60);
        CHECK(s.handling > 0 && s.handling <= 100 && s.looks > 0 && s.looks <= 100);
        by_class[cls].push_back({hp, ci.folder});
    }
    CHECK(n > 100);
    auto stem = [](std::string f) {  // crown_victoria_police -> crown_victoria
        const size_t u = f.rfind('_');
        return u == std::string::npos ? f : f.substr(0, u);
    };
    for (auto& [cls, v] : by_class) {
        std::sort(v.begin(), v.end());
        for (size_t i = 1; i < v.size(); ++i)
            if (v[i].first == v[i - 1].first && cls != "special" && stem(v[i].second) != stem(v[i - 1].second)) {
                std::printf("  %s: %s and %s both %d hp\n", cls.c_str(), v[i - 1].second.c_str(), v[i].second.c_str(), v[i].first);
                CHECK(false);
            }
    }
    // sensible order inside a class: the Ford GT outruns the Miata, the Hayabusa the Ninja 250, the Prius trails the Civic
    auto hp_of = [&](const char* f) {
        gh::CarDef d;
        return gh::load_cardef(p, f, d, err, false) ? gh::stock_horsepower(d) : -1;
    };
    if (hp_of("ford_gt_2005") > 0) CHECK(hp_of("ford_gt_2005") > hp_of("mazda_mx5_2006"));
    if (hp_of("suzuki_hayabusa") > 0) CHECK(hp_of("suzuki_hayabusa") > hp_of("kawasaki_ninja_250r"));
    if (hp_of("toyota_prius_2004") > 0) CHECK(hp_of("toyota_prius_2004") < hp_of("honda_civic"));
    gh::reset_vehicle_perf();
    gh::reset_kind_profiles();
}

TEST(perf_holiday_bolt_ons_are_only_a_little_looks) {
    // "Mirror Bat Wings" must not count as a wing, a hood ornament not as a hood
    for (const char* name : {"Mirror Bat Wings", "Pumpkin Hood Ornament", "Cupid Hood Ornament", "Reindeer Antlers", "Heart Lights",
                             "Parade Streamers", "Fender Pumpkin", "Bunny Ears"}) {
        gh::PartDef d;
        d.id = 180; d.name = name; d.custom = true; d.region = gh::Region::body;
        const gh::PerfGain g = gh::perf_gain(d);
        CHECK(g.hp == 0 && g.handling == 0 && g.comfort == 0 && g.looks == 1);
    }
}
