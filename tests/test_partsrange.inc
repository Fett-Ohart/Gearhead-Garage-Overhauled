// Full parts range (Fett, 2026-12-13): every vehicle type has a standard parts list (data/kinds/<kind>.json
// "standard", checked by tools/kitcheck.py), and customer time limits grow with the work a vehicle takes.
#include <cmath>
#include <cstdlib>

#include "cardef.h"
#include "career.h"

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
