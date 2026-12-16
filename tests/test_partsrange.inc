// Full parts range (Fett, 2026-12-13): every vehicle type has a standard parts list (data/kinds/<kind>.json
// "standard", checked by tools/kitcheck.py), and customer time limits grow with the work a vehicle takes.
#include <cmath>
#include <cstdlib>
#include <random>

#include "cardef.h"
#include "career.h"
#include "catalog.h"
#include "jobgen.h"
#include "upgrades.h"

namespace {
gh::CarDef bolted(int stock_bolts, int custom_bolts) {
    gh::CarDef d;
    gh::PartDef s, c;
    s.bolts.resize(stock_bolts);
    c.custom = true;
    c.bolts.resize(custom_bolts);
    d.parts = {s, c};
    return d;
}
}  // namespace

TEST(job_time_grows_with_the_vehicles_work) {
    const auto small = bolted(40, 30), longest = bolted(73, 0), twice = bolted(146, 50), huge = bolted(2000, 0), hundred = bolted(100, 0);
    CHECK(gh::work_time_scale(small) == 1.0f);   // never shorter than today
    CHECK(gh::work_time_scale(longest) == 1.0f);  // the longest original car keeps today's time
    CHECK(std::abs(gh::work_time_scale(twice) - 2.0f) < 0.01f);  // upgrades (custom) don't count
    CHECK(gh::work_time_scale(huge) == 4.0f);     // at most four times
    CHECK(gh::job_minutes(15, &small) == 15);
    CHECK(gh::job_minutes(15, &twice) == 30);
    CHECK(gh::job_minutes(25, &hundred) == 35);  // 34.2 to the nearest 5
    CHECK(gh::job_minutes(20, nullptr) == 20);
}

TEST(original_cars_keep_todays_time_limits) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    const bool was = gh::parts_kit();
    gh::set_parts_kit(false);  // Original: the 1999 cars as shipped
    int n = 0;
    for (const auto& ci : gh::list_cars(p)) {
        if (!gh::original_vehicle(ci)) continue;
        gh::CarDef d;
        std::string err;
        if (!gh::load_cardef(p, ci.folder, d, err)) continue;
        CHECK(gh::work_time_scale(d) == 1.0f);
        ++n;
    }
    gh::set_parts_kit(was);
    CHECK(n >= 13);
}

TEST(shipped_vehicles_have_the_full_parts_range) {
    if (std::system("python3 -I -c 'import json' >/dev/null 2>&1") != 0) { std::puts("  skip: no python3"); return; }
    const std::string cmd = "python3 -I '" GH_SOURCE_DIR "/tools/kitcheck.py' '" + assets_dir() + "' --enforce " +
                            std::string(gh::kKitEnforced);
    const bool clean = std::system((cmd + " > /dev/null").c_str()) == 0;
    if (!clean && std::system((cmd + " | grep FAIL").c_str()) != 0) std::puts("  kitcheck failed");
    CHECK(clean);
}

TEST(catalog_packages_bundle_a_cars_parts) {  // parts pick K1
    gh::AssetPack pack;
    if (!pack.open(assets_dir())) { CHECK(false); return; }
    const bool was = gh::parts_kit();
    gh::set_parts_kit(true);
    gh::CarDef def;
    std::string err;
    CHECK(gh::load_cardef(pack, "fairmont", def, err));
    const auto pks = gh::packages_for(def);
    auto find = [&](const std::string& n) -> const gh::Package* {
        for (const auto& p : pks) if (p.name == n) return &p;
        return nullptr;
    };
    CHECK(find("Street Package") && find("Police Package") && find("Show Package"));
    CHECK(!find("Ambulance Package"));  // the Fairmont is no ambulance
    for (const auto& p : pks) {
        CHECK(p.parts.size() >= 2);
        CHECK(gh::package_name(p.index) == p.name);
        uint64_t used = 0;
        for (int id : p.parts) {  // aftermarket parts of this car, never two of one swap group
            const gh::PartDef* d = def.part(id);
            CHECK(d && d->custom);
            if (d) { CHECK((d->mutex & used) == 0); used |= d->mutex; }
        }
    }
    gh::set_parts_kit(false);  // Original: the cars as shipped have none
    gh::CarDef orig;
    CHECK(gh::load_cardef(pack, "fairmont", orig, err));
    CHECK(gh::packages_for(orig).empty());
    gh::set_parts_kit(was);
    // A customer's package wish names the package and wants every part of it
    gh::Job j;
    gh::Job::Extra e;
    e.kind = gh::Job::Extra::upgrade;
    if (const gh::Package* st = find("Street Package")) {
        e.a = st->parts[0]; e.b = st->index; e.parts = st->parts;
        j.extras.push_back(e);
        CHECK(gh::extras_list(j, def, {}) == "Extras: Fit the Street Package.");
        gh::Auto car(def);
        car.fill_stock(3);
        gh::Mechanic m;
        CHECK(!gh::extras_done(j, car, m));
        CHECK(gh::fit_upgrades(car, {st->parts[0]}));
        CHECK(!gh::extras_done(j, car, m));  // one part is not the package
        CHECK(gh::fit_upgrades(car, st->parts));
        CHECK(gh::extras_done(j, car, m));
    }
    // customers ask for them now and then from Handy up, and every package wish can be done
    gh::set_parts_kit(true);
    gh::CommentBook book;
    CHECK(gh::load_comments(pack, book));
    std::mt19937 g(5);
    std::uniform_real_distribution<float> U(0, 1);
    auto rnd = [&] { return U(g); };
    int wishes = 0;
    for (int n = 0; n < 300; ++n) {
        auto jb = gh::make_random_job(book, def, rnd, {3, true, true, true});
        if (!jb) continue;
        gh::add_extras(*jb, def, {}, 3, rnd);
        for (const auto& x : jb->extras) {
            if (x.kind != gh::Job::Extra::upgrade || x.parts.empty()) continue;
            ++wishes;
            CHECK(jb->request().find(gh::package_name(x.b)) != std::string::npos);
            gh::Auto car(def);
            gh::setup_job_car(*jb, car);
            CHECK(gh::fit_upgrades(car, x.parts));
        }
    }
    CHECK(wishes > 5);
    gh::set_parts_kit(was);
}

TEST(themed_kits_open_with_their_story_job) {  // parts pick K4
    gh::AssetPack pack;
    if (!pack.open(assets_dir())) { CHECK(false); return; }
    const bool was = gh::parts_kit();
    gh::set_parts_kit(true);
    const std::pair<const char*, const char*> kits[4] = {{"fairmont", "kit:surf"}, {"f150", "kit:hotrod"}, {"escort", "kit:rally"}, {"ecoline", "kit:mail"}};
    gh::set_part_unlock_check([](const std::string&, const std::string&, const std::string&) { return false; });
    for (const auto& [car, key] : kits) {
        auto j = pack.load_json(std::string("parts/cars/") + car + "/parts.json");
        int locked = 0;
        if (j) for (const auto& p : (*j)["parts"]) locked += p.value("unlock", std::string()) == key;
        CHECK(locked >= 2);
        gh::CarDef d;
        std::string err;
        CHECK(gh::load_cardef(pack, car, d, err));
        for (const auto& p : d.parts) CHECK(p.unlock != key);  // out of the game until the job's reward
    }
    gh::set_part_unlock_check(nullptr);
    gh::set_parts_kit(was);
    // and each key is a Chapter 2 reward
    auto story = pack.load_json("story/chapter2.json");
    int rewards = 0;
    if (story) {
        const auto& jobs = story->is_object() ? (*story)["jobs"] : *story;
        for (const auto& jb : jobs)
            if (jb.contains("reward"))
                for (const auto& [car, key] : kits) rewards += jb["reward"].value("unlock", std::string()) == key && jb.value("car", std::string()) == car;
    }
    CHECK(rewards == 4);
}

TEST(part_grades_change_price_worth_and_wear) {  // parts pick B2
    using gh::Grade;
    for (float r : {0.0f, 0.5f, 1.0f}) {
        CHECK(gh::grade_of(gh::grade_wiggle(Grade::budget, r)) == Grade::budget);
        CHECK(gh::grade_of(gh::grade_wiggle(Grade::factory, r)) == Grade::factory);
        CHECK(gh::grade_of(gh::grade_wiggle(Grade::performance, r)) == Grade::performance);
    }
    for (float w = -0.1f; w <= 0.1f; w += 0.01f) CHECK(gh::grade_of(w) == Grade::factory);  // every old part stays Factory
    CHECK(gh::grade_price(Grade::budget) < 1.0f && gh::grade_price(Grade::factory) == 1.0f && gh::grade_price(Grade::performance) > 1.0f);
    gh::PartDef d;
    d.cost_min = 10; d.cost_max = 100;
    const float b = gh::part_value(d, 3, gh::grade_wiggle(Grade::budget, 0.5f)), f = gh::part_value(d, 3, 0),
                p = gh::part_value(d, 3, gh::grade_wiggle(Grade::performance, 0.5f));
    CHECK(b < f * 0.7f && p > f * 1.2f);  // worth less or more in a sale and in the car's value
    int wb = 0, wf = 0, wp = 0;
    for (int i = 0; i < 100; ++i) {
        const float r = float(i) / 100.0f;
        wb += gh::grade_wear(Grade::budget, r); wf += gh::grade_wear(Grade::factory, r); wp += gh::grade_wear(Grade::performance, r);
    }
    CHECK(wb > wf && wf > wp && wf == 100);
    CHECK(std::string(gh::grade_name(Grade::performance)) == "Performance");
}
