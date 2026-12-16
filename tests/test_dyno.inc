// Enhanced dyno (dyno.h): who may go on it, what the sheet says, the curve, the save file, a current sheet.
#include "dyno.h"

TEST(dyno_sheet_runs_and_saves) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) return;
    gh::load_kind_profiles(p);
    gh::load_vehicle_perf(p);
    std::string err;
    int checked = 0;
    for (const char* folder : {"Mustang", "torino", "escort", "dodge_charger_2006", "suzuki_hayabusa", "peterbilt_379", "airstream_bambi"}) {
        gh::CarDef d;
        if (!gh::load_cardef(p, folder, d, err)) continue;
        ++checked;
        gh::Auto a(d);
        a.fill_stock(3);
        const bool engine = gh::kind_profile(d).engine;
        CHECK(gh::dyno_refusal(a).empty() == engine);  // a camper has nothing to run
        if (!engine) continue;
        const gh::DynoSheet s = gh::dyno_run(a, {}, 7, 1234);
        const gh::Perf now = gh::perf_scores(a);
        CHECK(s.ran() && s.hp == now.hp && s.factory == gh::stock_horsepower(d) && s.run == 1234);
        CHECK(s.curve.size() == size_t(gh::kDynoPoints) && s.redline > s.peak_rpm && s.peak_rpm > 0);
        float top = 0;
        for (float v : s.curve) { CHECK(v > 0 && v <= 1.0f + 1e-5f); top = std::max(top, v); }
        CHECK(std::fabs(top - 1.0f) < 1e-5f);                              // the peak reads the car's horsepower
        CHECK(s.curve.front() < 0.6f && s.curve.back() < 0.95f);           // builds, peaks, falls off at redline
        CHECK(gh::dyno_current(s, now) && gh::dyno_price_factor(s, now) > 1.0f);
        {   // a horsepower ask the sheet proves earns a tip; short of it, or an old sheet, nothing
            gh::Job job;
            gh::Job::Extra e;
            e.kind = gh::Job::Extra::perf;
            e.a = 0;
            e.b = s.hp;
            e.pay = 400;
            job.extras.push_back(e);
            CHECK(gh::dyno_tip(job, s, now) == 100);
            job.extras[0].b = s.hp + 1;
            CHECK(gh::dyno_tip(job, s, now) == 0);
            job.extras[0].b = s.hp;
            job.extras[0].pay = 20;
            CHECK(gh::dyno_tip(job, s, now) == 40);
            CHECK(gh::dyno_tip(job, gh::DynoSheet{}, now) == 0);
        }
        CHECK(gh::dyno_line(s) == "Dyno " + std::to_string(s.hp) + " hp (stock " + std::to_string(s.factory) + ")");
        // a part off: the car won't run (or no longer scores what the sheet says)
        gh::Auto b = a;
        for (const auto& f : std::vector<gh::FittedPart>(b.fitted()))
            if (const gh::PartDef* pd = d.part(f.id); pd && pd->region == gh::Region::engine && b.can_remove(f.id)) { b.remove(f.id); break; }
        CHECK(!gh::dyno_refusal(b).empty());
        // a worn engine reads lower, so repairs show on the dyno
        gh::Auto w = a;
        for (auto& f : std::vector<gh::FittedPart>(w.fitted()))
            if (const gh::PartDef* pd = d.part(f.id); pd && pd->region == gh::Region::engine) w.find(f.id)->condition = 1;
        const gh::DynoSheet ws = gh::dyno_run(w, {}, 7, 0);
        CHECK(ws.hp < s.hp);
        CHECK(!gh::dyno_current(s, gh::perf_scores(w)) && gh::dyno_price_factor(s, gh::perf_scores(w)) == 1.0f);
        // diesels turn slow, bikes fast
        if (std::string(folder) == "peterbilt_379") CHECK(s.redline <= 3000);
        if (std::string(folder) == "suzuki_hayabusa") CHECK(s.redline >= 9000);
        // saved with the car and read back the same; a broken curve reads as never run
        gh::Mechanic m;
        m.name = "Dyno";
        gh::OwnedCar oc;
        oc.car_id = d.id;
        oc.dyno = s;
        m.cars.push_back(oc);
        auto back = gh::Mechanic::from_json(m.to_json());
        CHECK(back && back->cars.size() == 1);
        if (back && !back->cars.empty()) {
            const gh::DynoSheet& r = back->cars[0].dyno;
            CHECK(r.hp == s.hp && r.factory == s.factory && r.handling == s.handling && r.looks == s.looks && r.comfort == s.comfort);
            CHECK(r.peak_rpm == s.peak_rpm && r.redline == s.redline && r.curve.size() == s.curve.size());
            CHECK(std::fabs(r.curve[10] - s.curve[10]) < 1e-4f);
        }
        auto j = m.to_json();
        j["cars"][0]["dyno"]["curve"] = nlohmann::json::array({0.5});
        auto broken = gh::Mechanic::from_json(j);
        CHECK(broken && !broken->cars.empty() && !broken->cars[0].dyno.ran());
        m.cars[0].dyno = gh::DynoSheet{};
        CHECK(!m.to_json()["cars"][0].contains("dyno"));                  // never run: nothing in the save
    }
    CHECK(checked >= 3);
    gh::reset_vehicle_perf();
    gh::reset_kind_profiles();
}

#include "bay.h"

// D4 dyno bay: the wall of best pulls keeps the best sheet per model, best gain first, eight at most, and survives a
// save; the dyno cell has its rollers, straps, fan, console and a sheet on the wall for each best pull.
TEST(dyno_bay_wall_and_cell) {
    auto sheet = [](int hp, int factory) {
        gh::DynoSheet s;
        s.hp = hp;
        s.factory = factory;
        s.peak_rpm = 5000;
        s.redline = 6000;
        for (int i = 0; i < gh::kDynoPoints; ++i) s.curve.push_back(0.3f + 0.7f * float(i) / float(gh::kDynoPoints - 1));
        return s;
    };
    std::vector<gh::DynoBest> wall;
    CHECK(gh::dyno_wall_add(wall, {1, "A", sheet(250, 200)}));
    CHECK(gh::dyno_wall_add(wall, {2, "B", sheet(300, 200)}));
    CHECK(wall.size() == 2 && wall[0].car_id == 2);                       // the bigger gain first
    CHECK(!gh::dyno_wall_add(wall, {1, "A", sheet(240, 200)}));           // a worse pull of the same model stays off
    CHECK(gh::dyno_wall_add(wall, {1, "A", sheet(360, 200)}) && wall.size() == 2 && wall[0].car_id == 1);
    CHECK(!gh::dyno_wall_add(wall, {9, "never", gh::DynoSheet{}}));
    for (int i = 0; i < 12; ++i) gh::dyno_wall_add(wall, {10 + i, "X", sheet(200 + i * 3, 200)});
    CHECK(wall.size() == gh::kDynoWall);
    for (size_t i = 1; i < wall.size(); ++i)
        CHECK(wall[i - 1].sheet.hp - wall[i - 1].sheet.factory >= wall[i].sheet.hp - wall[i].sheet.factory);
    // PIN TO WALL: a pinned sheet stays up whatever beats it, and isn't replaced by a better pull of its model
    const int low = wall.back().car_id;
    CHECK(gh::dyno_wall_pin(wall, {99, "Pinned", sheet(150, 200)}) && gh::dyno_wall_pinned(wall, 99) && wall.size() == gh::kDynoWall);
    CHECK(std::none_of(wall.begin(), wall.end(), [&](const gh::DynoBest& w) { return w.car_id == low; }));  // the worst went
    for (int i = 0; i < 6; ++i) gh::dyno_wall_add(wall, {40 + i, "Y", sheet(400, 200)});
    CHECK(gh::dyno_wall_pinned(wall, 99) && wall.size() == gh::kDynoWall);
    CHECK(!gh::dyno_wall_add(wall, {99, "Pinned", sheet(500, 200)}));
    gh::Mechanic pm;
    pm.dyno_wall = wall;
    auto pback = gh::Mechanic::from_json(pm.to_json());
    CHECK(pback && gh::dyno_wall_pinned(pback->dyno_wall, 99));
    gh::dyno_wall_unpin(wall, 99);
    CHECK(!gh::dyno_wall_pinned(wall, 99));
    gh::dyno_wall_add(wall, {77, "Z", sheet(390, 200)});
    CHECK(std::none_of(wall.begin(), wall.end(), [](const gh::DynoBest& w) { return w.car_id == 99; }));  // the next better pull takes its place
    gh::Mechanic m;
    m.name = "Wall";
    m.dyno_wall = wall;
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->dyno_wall.size() == wall.size());
    if (back && !back->dyno_wall.empty()) CHECK(back->dyno_wall[0].name == wall[0].name && back->dyno_wall[0].sheet.hp == wall[0].sheet.hp);
    CHECK(!gh::Mechanic().to_json().contains("dyno_wall"));
    // torque rises to its peak before peak power and falls after; runs and the best ever are saved with the car
    {
        gh::DynoSheet t = sheet(300, 250);
        t.peak_rpm = 5200;
        t.redline = 6000;
        for (int i = 0; i < gh::kDynoPoints; ++i) {
            const float x = float(i) / float(gh::kDynoPoints - 1), xp = (5200.0f - 1000.0f) / 5000.0f;
            t.curve[size_t(i)] = x <= xp ? 0.28f + 0.72f * std::sin(1.5707963f * x / xp) : 1.0f - (x - xp);
        }
        int at = 0;
        const int tq = gh::dyno_peak_torque(t, &at);
        CHECK(tq > 250 && tq < 450 && at > 1500 && at < 5200);
        CHECK(gh::dyno_torque_at(t, 0.0f) < float(tq) && gh::dyno_torque_at(t, 1.0f) < float(tq));
        CHECK(gh::dyno_peak_torque(gh::DynoSheet{}) == 0);
        gh::Mechanic rm;
        gh::OwnedCar oc;
        oc.car_id = 5;
        oc.dyno_runs = 3;
        oc.dyno_best = 241;
        rm.cars.push_back(oc);
        auto rb = gh::Mechanic::from_json(rm.to_json());
        CHECK(rb && rb->cars.size() == 1 && rb->cars[0].dyno_runs == 3 && rb->cars[0].dyno_best == 241);
    }
    // pictures
    const gh::Image pic = gh::dyno_sheet_picture(wall[0].sheet, 3), scr = gh::dyno_screen_picture(wall[0].sheet);
    CHECK(pic.width == 96 && pic.height == 128 && pic.rgba.size() == size_t(96 * 128 * 4));
    CHECK(scr.width == 128 && scr.height == 80 && gh::dyno_screen_picture(gh::DynoSheet{}).width == 128);
    // the cell around a car-sized box
    gh::DynoBay cell;
    cell.drive_x = 100;
    cell.wheel_r = 22;
    cell.track_z0 = -60;
    cell.track_z1 = 60;
    cell.screen = scr;
    for (size_t i = 0; i < 3; ++i) cell.sheets.push_back(pic);
    const gh::Model bay = gh::make_bay({-160, 0, -70}, {160, 110, 70}, 0, {}, &cell);
    auto count = [&](const std::string& node) {
        int n = 0;
        for (const auto& p : bay.parts) n += p.node == node;
        return n;
    };
    for (const char* node : {"bay:floor:rollers", "bay:floor:straps", "bay:front:fanbody", "bay:left:screen", "bay:left:printer",
                             "bay:back:sheetboard", "bay:floor:hazard"})
        CHECK(count(node) >= 1);
    CHECK(count("bay:back:sheets") == 3 && count("bay:right:benchtop") == 0 && count("bay:back:photos") == 0);
    CHECK(bay.textures.size() == 4 + 1 + 3);                              // floor, blocks, door, pegboard + screen + sheets
    // the rollers sit under the driven wheels, mostly below the floor
    for (const auto& p : bay.parts)
        if (p.node == "bay:floor:rollers") {
            float lo = 1e9f, hi = -1e9f;
            for (uint32_t i = p.first; i < p.first + p.count; ++i) { lo = std::min(lo, bay.vertices[i].pos[1]); hi = std::max(hi, bay.vertices[i].pos[1]); }
            CHECK(hi > 0 && hi < 6 && lo < -10);
        }
    const gh::Model shop = gh::make_bay({-160, 0, -70}, {160, 110, 70}, 0);
    for (const auto& p : shop.parts) CHECK(p.node != "bay:floor:rollers");
}

TEST(dyno_pull_night_row_keeps_the_best_four_tractor_pulls) {
    std::vector<gh::DynoBest> wall;
    for (int k = 0; k < 6; ++k) {
        gh::DynoSheet s;
        s.hp = 40 + k * 10;
        s.factory = 40;
        s.peak_rpm = 1800;
        s.curve.assign(size_t(gh::kDynoPoints), 0.8f);  // a full curve, so the sheet survives the save round trip
        if (!s.ran()) { CHECK(false); return; }
        gh::pull_wall_add(wall, {950 + k, "Tractor", s});
    }
    CHECK(wall.size() == gh::kPullWall);
    CHECK(wall.front().car_id == 955);  // the biggest gain first
    auto back = gh::Mechanic::from_json([&] { gh::Mechanic m; m.name = "P"; m.pull_wall = wall; return m.to_json(); }());
    CHECK(back && back->pull_wall.size() == gh::kPullWall && back->pull_wall.front().car_id == 955);
}
