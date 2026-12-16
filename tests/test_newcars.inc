// The shipped 2002-2010 cars (Enhanced, tools/carmodels/ship_cars.py): ids 200-299 in the "2000s" set of the car type,
// every one loads and passes the checks, Original mode never offers them, Enhanced random jobs, the Auction and reward
// cars draw from every installed car with the set's share, so the original cars still come up in about 4 car picks in 10.
#include <algorithm>
#include <cstdlib>
#include <set>

#include "cardef.h"
#include "career.h"
#include "editor.h"
#include "jobgen.h"
#include "kinds.h"

namespace {
std::vector<gh::CarInfo> new_cars(const std::vector<gh::CarInfo>& all) {
    std::vector<gh::CarInfo> out;
    for (const auto& ci : all)
        if (!ci.set.empty() && !gh::holiday_car_id(ci.id) && ci.set != "rare") out.push_back(ci);  // the holiday cars and rare vehicles have their own sets
    return out;
}
}  // namespace

TEST(new_cars_set_and_ids) {
    gh::reset_kind_profiles();
    const auto& car = gh::kind_profile("car");
    CHECK(car.sets.size() == 1 && car.sets[0].id == "2000s" && car.sets[0].share > 0.5f && car.sets[0].share < 0.66f);
    CHECK(car.sets[0].id_first == gh::kFirstNewCarId && car.sets[0].id_last == gh::kLastNewCarId);
    CHECK(gh::kLastNewCarId < gh::kFirstBikeId && !gh::shipped_new_car_id(127) && gh::shipped_new_car_id(250));
    // sets go through the kinds file and back; a pack car.json from before sets keeps the built-in ones
    gh::KindProfile back;
    std::string err;
    CHECK(gh::kind_profile_from_json(gh::kind_profile_to_json(car), back, err) && back.sets.size() == 1 && back.sets[0].id == "2000s");
    gh::CarInfo orig{"Mustang", "1967 Ford Mustang", 4, 0, gh::VehicleKind::car};
    gh::CarInfo fresh{"scion_xb", "2004 Scion xB", 200, 1, gh::VehicleKind::car};
    fresh.set = "2000s";
    gh::CarInfo bike{"hd", "Bike", 500, 1, gh::VehicleKind::bike};
    bike.kind_id = "bike";
    gh::CarInfo own{"mine", "Mine", 1003, 0, gh::VehicleKind::car};
    gh::CarInfo santa{"santa", "Santa's Sleigh", gh::kSantaCarId, 1, gh::VehicleKind::car};
    CHECK(gh::original_vehicle(orig) && !gh::original_vehicle(fresh) && !gh::original_vehicle(bike) &&
          !gh::original_vehicle(own) && !gh::original_vehicle(santa));
    gh::CarInfo unmarked = fresh;  // an index row without its set still counts by its id
    unmarked.set.clear();
    CHECK(!gh::original_vehicle(unmarked));
}

TEST(new_cars_weighting_keeps_the_originals) {
    gh::reset_kind_profiles();
    std::vector<gh::CarInfo> infos;
    for (int i = 0; i < 14; ++i) infos.push_back({"c" + std::to_string(i), "", i, 0, gh::VehicleKind::car});
    for (int i = 0; i < 81; ++i) {
        infos.push_back({"n" + std::to_string(i), "", 200 + i, 0, gh::VehicleKind::car});
        infos.back().set = "2000s";
    }
    for (int i = 0; i < 42; ++i) {
        infos.push_back({"b" + std::to_string(i), "", 500 + i, 0, gh::VehicleKind::bike});
        infos.back().kind_id = "bike";
    }
    std::vector<const gh::CarInfo*> pool;
    for (const auto& c : infos) pool.push_back(&c);
    uint32_t seed = 11;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
    int bikes = 0, originals = 0, fresh = 0;
    std::vector<int> seen(infos.size());
    const int n = 20000;
    for (int i = 0; i < n; ++i) {
        const gh::CarInfo* c = gh::pick_vehicle(pool, rnd(), rnd());
        ++seen[size_t(c - infos.data())];
        if (c->kind == gh::VehicleKind::bike) ++bikes;
        else if (c->set.empty()) ++originals;
        else ++fresh;
    }
    CHECK(bikes > n * 0.22 && bikes < n * 0.28);                                   // bikes keep their 1 in 4
    const float share = float(originals) / float(originals + fresh);
    std::printf("  originals %.1f%% of car picks, 2000s %.1f%%, bikes %.1f%% of all\n", 100.0 * share, 100.0 * (1 - share), 100.0 * bikes / n);
    CHECK(share > 0.36f && share < 0.44f);                                         // the originals: about 4 car picks in 10
    for (int s : seen) CHECK(s > 0);                                               // every installed vehicle comes up
    // only one side present: it takes all the car picks
    pool.clear();
    for (const auto& c : infos) if (!c.set.empty()) pool.push_back(&c);
    for (int i = 0; i < 50; ++i) CHECK(!gh::pick_vehicle(pool, rnd(), rnd())->set.empty());
    pool.clear();
    for (const auto& c : infos) if (c.set.empty() && c.kind == gh::VehicleKind::car) pool.push_back(&c);
    for (int i = 0; i < 50; ++i) CHECK(gh::pick_vehicle(pool, rnd(), rnd())->set.empty());
    // reward cars take the same shares when given a kind roll; without one, any (as before)
    gh::Mechanic m;
    int reward_orig = 0, reward_cars = 0;
    for (int i = 0; i < 4000; ++i) {
        const int id = gh::pick_reward_car(infos, m, rnd(), rnd());
        const gh::CarInfo* c = gh::find_car(infos, id);
        if (!c || c->kind == gh::VehicleKind::bike) continue;
        ++reward_cars;
        reward_orig += c->set.empty();
    }
    CHECK(reward_cars > 0 && float(reward_orig) / float(reward_cars) > 0.35f);
}

TEST(new_cars_pools_by_mode) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);
    const auto cars = gh::list_cars(p);
    const auto fresh = new_cars(cars);
    for (bool december : {false, true}) {
        // Original: never a 2000s car (nor a bike, nor the player's own) in random jobs or at the Auction
        for (const gh::CarInfo* c : gh::random_job_pool(cars, 4, false, december)) CHECK(gh::original_vehicle(*c) && c->set.empty());
        for (const gh::CarInfo* c : gh::auction_pool(cars, 4, false)) CHECK(gh::original_vehicle(*c) && c->set.empty());
    }
    int originals = 0;
    for (const auto& ci : cars) originals += gh::original_vehicle(ci);
    CHECK(int(gh::random_job_pool(cars, 4, false, false).size()) == originals);
    CHECK(originals >= 13);
    // Enhanced: every installed new car, read from the pack at run time (no list), from its skill level up
    const auto job = gh::random_job_pool(cars, 4, true, false), auc = gh::auction_pool(cars, 4, true);
    for (const auto& ci : fresh) {
        CHECK(std::find_if(job.begin(), job.end(), [&](const gh::CarInfo* c) { return c->id == ci.id; }) != job.end());
        CHECK(std::find_if(auc.begin(), auc.end(), [&](const gh::CarInfo* c) { return c->id == ci.id; }) != auc.end());
        CHECK(ci.min_skill >= 1 && ci.min_skill <= 3);  // Novices keep the originals
    }
    for (const gh::CarInfo* c : gh::random_job_pool(cars, 0, true, false)) CHECK(c->set.empty());
    if (fresh.empty()) { gh::reset_kind_profiles(); return; }  // a pack without the new cars
    // the real pack's picks at Expert: the originals keep about 4 car jobs in 10
    uint32_t seed = 5;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
    int o = 0, f = 0;
    for (int i = 0; i < 20000; ++i) {
        const gh::CarInfo* c = gh::pick_vehicle(job, rnd(), rnd());
        if (c->kind == gh::VehicleKind::bike) continue;
        (c->set.empty() ? o : f)++;
    }
    std::printf("  pack at Expert: originals %.1f%% of car jobs\n", 100.0 * o / (o + f));
    CHECK(float(o) / float(o + f) > 0.35f);
    gh::reset_kind_profiles();
}

TEST(shipped_new_cars_load) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    const auto fresh = new_cars(gh::list_cars(p));
    if (fresh.empty()) return;  // a pack without the new cars
    CHECK(fresh.size() == 82);  // 80 cars, the Crown Victoria as Sedan, Police and Taxi
    gh::set_parts_kit(true);
    std::set<int> ids;
    int jobs = 0;
    gh::CommentBook book;
    gh::load_comments(p, book);
    for (const auto& ci : fresh) {
        CHECK(gh::shipped_new_car_id(ci.id) && ci.set == "2000s" && ci.kind == gh::VehicleKind::car && ci.kind_id == "car");
        CHECK(ids.insert(ci.id).second);
        CHECK(ci.year >= 2002 && ci.year <= 2010);
        gh::CarDef d;
        std::string err;
        CHECK(gh::load_cardef(p, ci.folder, d, err));
        if (!err.empty()) std::printf("    %s: %s\n", ci.folder.c_str(), err.c_str());
        CHECK(d.id == ci.id && d.kind == gh::VehicleKind::car && d.name == ci.name);
        CHECK(gh::has_kit(d));  // the library's tires and rims, as MAKE CAR fits them
        int stock = 0, bolts = 0, custom = 0;
        for (const auto& pd : d.parts) {
            CHECK(pd.cost_max >= pd.cost_min);
            if (pd.custom) { ++custom; continue; }
            ++stock;
            bolts += int(pd.bolts.size());
        }
        CHECK(stock >= 30 && stock <= 80 && bolts >= 30 && custom >= 10);
        const auto issues = gh::take_apart_check(d);
        for (const auto& is : issues) std::printf("    take-apart %s: %s\n", ci.folder.c_str(), is.text.c_str());
        CHECK(issues.empty());
        CHECK(p.exists("cars/" + ci.folder + "/" + ci.folder + ".gltf"));
        uint32_t seed = uint32_t(ci.id);
        auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
        jobs += bool(gh::make_random_job(book, d, rnd, {3, true, true, true, true}));
    }
    CHECK(jobs >= 75);  // random customers bring them
    gh::set_parts_kit(false);
    for (const char* trim : {"crown_victoria_sedan", "crown_victoria_police", "crown_victoria_taxi"}) {
        bool found = false;
        for (const auto& ci : fresh) found |= ci.folder == trim;
        CHECK(found);
    }
}

// The same check the cars were made with (tools/carmodels/check_car.py: bolts on their parts, nothing floating, the
// workshop rules). Needs python3 with numpy; skipped without.
TEST(shipped_new_cars_check_car_clean) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    const auto fresh = new_cars(gh::list_cars(p));
    if (fresh.empty()) return;
    if (std::system("python3 -I -c 'import numpy' >/dev/null 2>&1") != 0) { std::puts("  skip: no python3 with numpy"); return; }
    std::string cmd = "python3 -I '" GH_SOURCE_DIR "/tools/carmodels/check_car.py'";
    for (const auto& ci : fresh) cmd += " '" + assets_dir() + "/cars/" + ci.folder + "'";
    const bool clean = std::system((cmd + " > /dev/null").c_str()) == 0;
    if (!clean && std::system((cmd + " | grep -B1 PROBLEM").c_str()) != 0) std::puts("  check_car failed");  // name what is wrong
    CHECK(clean);
}

// The bolt standard (data/parts/bolt_standard.json, Fett: realistic for the game): every shipped vehicle's parts in
// Enhanced (new cars, bikes, rigs, campers, RVs, off-road, the official cars' Enhanced copy) have a sensible bolt
// count for their kind of part. tools/parts/bolt_standard.py does the check; skipped without python3.
TEST(bolt_standard_every_vehicle) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    if (new_cars(gh::list_cars(p)).empty()) return;  // a pack without the shipped vehicles
    if (std::system("python3 -I -c 'import json' >/dev/null 2>&1") != 0) { std::puts("  skip: no python3"); return; }
    const std::string cmd = "python3 -I '" GH_SOURCE_DIR "/tools/parts/bolt_standard.py' '" + assets_dir() + "'";
    const bool ok = std::system((cmd + " > /dev/null").c_str()) == 0;
    if (!ok && std::system((cmd + " --all | head -40").c_str()) != 0) std::puts("  bolt_standard failed");
    CHECK(ok);
}
