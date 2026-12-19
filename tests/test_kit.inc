// Enhanced parts kit (parts/cars/<car>/ beside the official car, data/parts in the repo): merged only while the kit
// is switched on (Enhanced), never replaces official parts, rules hold, old saves get the stock parts once.
#include <set>

#include "career.h"
#include "jobgen.h"

namespace {

// A small pack: the official car.json and model of every car with a kit in the repo (data/parts/cars/<car>, the
// Mustang first) plus the kits. Empty string when the repo has no Mustang kit or the asset pack is missing.
std::vector<std::string> kit_cars() {
    namespace fs = std::filesystem;
    std::vector<std::string> out;
    const fs::path dir = gh::u8path(GH_SOURCE_DIR) / "data" / "parts" / "cars";
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(dir, ec))
        if (fs::exists(e.path() / "parts.json") && fs::exists(gh::u8path(assets_dir()) / "cars" / e.path().filename() / "car.json"))
            out.push_back(gh::u8str(e.path().filename()));
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) {
        return (a == "Mustang") != (b == "Mustang") ? a == "Mustang" : a < b;
    });
    return out;
}

std::string kit_pack_dir() {
    namespace fs = std::filesystem;
    const auto cars = kit_cars();
    if (cars.empty() || cars[0] != "Mustang") return {};
    const fs::path root = fs::temp_directory_path() / "gh_kit_test";
    std::error_code ec;
    fs::remove_all(root, ec);
    std::string lines;
    for (const auto& car : cars) {
        const fs::path kit = gh::u8path(GH_SOURCE_DIR) / "data" / "parts" / "cars" / car;
        const fs::path src = gh::u8path(assets_dir()) / "cars" / car;
        fs::create_directories(root / "cars" / car);
        fs::create_directories(root / "parts" / "cars" / car);
        for (const auto& e : fs::directory_iterator(src)) fs::copy_file(e.path(), root / "cars" / car / e.path().filename());
        for (const auto& e : fs::directory_iterator(kit)) fs::copy_file(e.path(), root / "parts" / "cars" / car / e.path().filename());
        lines += std::string(64, '0') + "  cars/" + car + "/car.json\n";
    }
    std::ofstream(root / "MANIFEST.txt") << lines;
    return gh::u8str(root);
}

struct KitOff {  // the kit switch is global: always leave it off for the other tests
    ~KitOff() { gh::set_parts_kit(false); }
};

}  // namespace

TEST(kit_merges_only_when_switched_on) {
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    KitOff guard;
    gh::AssetPack p;
    CHECK(p.open(dir));
    gh::CarDef off, on;
    std::string err;
    CHECK(!gh::parts_kit());
    CHECK(gh::load_cardef(p, "Mustang", off, err));
    CHECK(off.parts.size() == 42 && !gh::has_kit(off));          // Original: the official parts only
    gh::set_parts_kit(true);
    CHECK(gh::load_cardef(p, "Mustang", on, err));
    CHECK(gh::has_kit(on) && on.parts.size() > 42);
    gh::CarDef editor;
    CHECK(gh::load_cardef(p, "Mustang", editor, err, false) && editor.parts.size() == 42);   // car editor: car.json as is
    // official parts keep their place and data; kit parts come after, in their own id ranges
    for (size_t i = 0; i < off.parts.size(); ++i) {
        CHECK(on.parts[i].id == off.parts[i].id && on.parts[i].name == off.parts[i].name && !on.parts[i].kit);
        CHECK(on.parts[i].cost_max == off.parts[i].cost_max && on.parts[i].bolts.size() == off.parts[i].bolts.size());
    }
    std::set<int> ids;
    int stock = 0, bolts = 0;
    for (const auto& d : on.parts) {
        CHECK(ids.insert(d.id).second);
        if (!d.kit) continue;
        CHECK(gh::kit_part_id(d.id));
        CHECK(d.cost_max > 0 && d.cost_min <= d.cost_max && !d.mesh.empty() && !d.name.empty());
        for (int dep : d.attach_dep) CHECK(on.part(dep) != nullptr);
        for (int dep : d.remove_dep) CHECK(on.part(dep) != nullptr);
    }
    for (const auto& d : on.parts) if (!d.custom) { ++stock; bolts += int(d.bolts.size()); }
    CHECK(stock <= 80 && bolts <= 140);   // inside parts + the full-range stock systems + the bolt standard; job timers scale with bolts (Fett: no 73 cap)
    // the parts Fett approved, with real bolt counts
    const gh::PartDef* rad = on.part(60);
    CHECK(rad && rad->name == "Radiator" && rad->region == gh::Region::engine && !rad->custom && rad->bolts.size() == 4);
    CHECK(rad && !rad->remove_dep.empty() && rad->remove_dep[0] == 10);   // behind the cooling fan (then the coolant bottle)
    const gh::PartDef* brake = on.part(1060);
    CHECK(brake && brake->bolts.size() == 2 && !brake->remove_dep.empty() && brake->remove_dep[0] == 1002);  // behind the wheel (then the pads)
    CHECK(on.part(166) && on.part(166)->bolts.size() == 2);           // bolt standard: small parts at least 2
    CHECK(on.part(64) && on.part(64)->bolts.empty());                 // plug wires clip on
    CHECK(on.part(73) && on.part(73)->mesh == "$nitro" && on.part(73)->custom);   // the car's own unused nitrous art
    // patches: the stock carb now swaps with the 4-barrel; official parts that carry add-ons wait for them
    CHECK(off.part(6)->mutex == 0 && on.part(6)->mutex != 0 && (on.part(6)->mutex & on.part(71)->mutex));
    CHECK(std::count(on.part(110)->remove_dep.begin(), on.part(110)->remove_dep.end(), 171) == 1);
    gh::set_parts_kit(false);
    gh::CarDef again;
    CHECK(gh::load_cardef(p, "Mustang", again, err) && again.parts.size() == 42 && again.part(6)->mutex == 0);
}

TEST(kit_rules_swap_and_cover) {
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    KitOff guard;
    gh::AssetPack p;
    CHECK(p.open(dir));
    gh::set_parts_kit(true);
    gh::CarDef d;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", d, err));
    gh::Auto car(d);
    car.fill_stock(3);
    int stock = 0;
    for (const auto& pd : d.parts) stock += !pd.custom;
    CHECK(int(car.fitted().size()) == stock);                     // every stock kit part goes on
    CHECK(gh::car_complete(car, 0));
    // radiator behind the fan; the performance radiator swaps with it
    CHECK(!car.can_remove(60));
    CHECK(car.can_attach(70).code == gh::FitCheck::conflict);
    CHECK(car.remove(10) && car.remove(60));
    CHECK(car.attach(70, 3) && car.attach(10, 3) && gh::car_complete(car, 1));  // the upgrade stands in for the radiator
    // brakes come off only with the wheel off
    CHECK(car.can_remove(1060).code == gh::FitCheck::blocked);
    CHECK(car.remove(1002) && car.remove(1060));
    CHECK(car.attach(1060, 3) && car.attach(1002, 3));
    // 4-barrel carb: the air filter sits on it like on the stock carb
    CHECK(car.remove(8) && car.remove(6));
    CHECK(!car.can_attach(8));
    CHECK(car.attach(71, 3) && car.attach(8, 3));
    CHECK(!car.can_remove(71));                                    // the filter comes off first
    // headers swap with the stock exhausts; side pipes need the headers
    CHECK(car.can_attach(72).code == gh::FitCheck::conflict);
    CHECK(!car.can_attach(1072));
    CHECK(car.remove(1008) && car.remove(1009) && car.attach(72, 3) && car.attach(1072, 3));
    CHECK(gh::car_complete(car, 3));                               // no exhaust missing: the headers took their place
    CHECK(!car.can_remove(72));
    // add-ons on official panels: the spoiler must come off before the trunk
    CHECK(car.attach(171, 3) && !car.can_remove(110));
    // random cars, junk and jobs just work from the part list
    for (int s = 0; s < 5; ++s) {
        std::mt19937 g{unsigned(s)};
        std::uniform_real_distribution<float> u(0, 1);
        gh::Auto r(d);
        r.random_fill(gh::skill_level(s), [&] { return u(g); });
        for (const auto& f : r.fitted()) CHECK(d.part(f.id) && !d.part(f.id)->custom);
    }
    gh::CommentBook book;
    gh::AssetPack real;
    if (real.open(assets_dir()) && gh::load_comments(real, book)) {
        std::mt19937 g(5);
        std::uniform_real_distribution<float> u(0, 1);
        int kit_jobs = 0;
        for (int i = 0; i < 200; ++i) {
            auto j = gh::make_random_job(book, d, [&] { return u(g); });
            if (!j) continue;
            for (const auto& r : j->start) if (r.type == 0 && gh::kit_part_id(r.subject)) ++kit_jobs;
        }
        CHECK(kit_jobs > 0);                                       // customers ask about the new parts too
    }
}

TEST(kit_meshes_follow_the_switch) {
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    KitOff guard;
    gh::AssetPack p;
    CHECK(p.open(dir));
    gh::Model off, on;
    std::string err;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", off, err));
    gh::set_parts_kit(true);
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", on, err));
    auto find = [](const gh::Model& m, const std::string& n) {
        for (const auto& dp : m.parts) if (dp.node == n) return &dp;
        return static_cast<const gh::DrawPart*>(nullptr);
    };
    CHECK(!find(off, "#radiator") && find(on, "#radiator"));
    CHECK(on.vertices.size() > off.vertices.size() && on.textures.size() > off.textures.size());
    CHECK(on.min.x == off.min.x && on.max.y == off.max.y);         // the kit doesn't change how the car is framed
    CHECK(find(on, "$spoiler") && find(on, "$spoiler")->open_state);   // upgrades hidden unless fitted
    CHECK(find(on, "#radiator") && !find(on, "#radiator")->open_state);
    CHECK(find(off, "$nitro") && !find(off, "$nitro")->open_state);    // Original: drawn as it always was
    CHECK(find(on, "$nitro") && find(on, "$nitro")->open_state);       // Enhanced: a part you buy
    bool rubber = false;
    for (const auto& dp : on.parts) rubber = rubber || (dp.node == "#radiator" && dp.rubber);   // matte hoses
    CHECK(rubber);
    for (const auto& dp : on.parts) {
        CHECK(dp.first + dp.count <= on.vertices.size());
        CHECK(dp.texture < int(on.textures.size()));
    }
    // every kit part has its mesh
    gh::CarDef d;
    CHECK(gh::load_cardef(p, "Mustang", d, err));
    for (const auto& pd : d.parts) if (pd.kit) CHECK(find(on, pd.mesh) != nullptr);
}

TEST(kit_old_saves_get_the_stock_parts_once) {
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
    // an old save: no "kit" key, a stock car missing its hood
    gh::Mechanic m;
    m.name = "Old";
    gh::Auto a(plain);
    a.fill_stock(2);
    gh::OwnedCar c;
    c.car_id = plain.id;
    for (const auto& f : a.fitted()) if (f.id != 109) c.parts.push_back({f.id, plain.id, f.condition, f.wiggle, true, 0});
    m.cars.push_back(c);
    nlohmann::json j = m.to_json();
    CHECK(!j["cars"][0].contains("kit"));
    auto back = gh::Mechanic::from_json(j);
    CHECK(back && !back->cars[0].kit);
    const size_t before = back->cars[0].parts.size();
    auto def_of = [&](int id) { return id == kit.id ? &kit : nullptr; };
    CHECK(gh::give_kit_parts(*back, def_of) == 1);
    const auto& oc = back->cars[0];
    CHECK(oc.kit && oc.parts.size() > before);
    auto has = [&](int id) { return std::any_of(oc.parts.begin(), oc.parts.end(), [&](const gh::OwnedPart& q) { return q.id == id; }); };
    CHECK(has(60) && has(1060) && has(164) && !has(70) && !has(109));   // stock kit parts in, upgrades and the missing hood not
    CHECK(gh::give_kit_parts(*back, def_of) == 0);                       // only once
    auto again = gh::Mechanic::from_json(back->to_json());
    CHECK(again && again->cars[0].kit && again->cars[0].parts.size() == oc.parts.size());
    // Original with an Enhanced save: the kit parts are left out of the car, not lost from the save
    gh::Auto orig(plain);
    std::vector<gh::FittedPart> fp;
    for (const auto& q : oc.parts) fp.push_back({q.id, q.condition, q.bolted, q.wiggle, q.bolts_out});
    orig.set_fitted(fp);
    CHECK(orig.fitted().size() == before);
    // a model with no kit is left alone
    gh::Mechanic other;
    other.cars.push_back(gh::OwnedCar{});
    other.cars[0].car_id = 999;
    CHECK(gh::give_kit_parts(other, def_of) == 0 && !other.cars[0].kit);
}

TEST(kit_ignores_clashing_ids) {
    namespace fs = std::filesystem;
    if (!fs::exists(gh::u8path(assets_dir()) / "cars" / "Mustang" / "car.json")) return;
    const fs::path root = fs::temp_directory_path() / "gh_kit_clash";
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root / "cars" / "Mustang");
    fs::create_directories(root / "parts" / "cars" / "Mustang");
    fs::copy_file(gh::u8path(assets_dir()) / "cars" / "Mustang" / "car.json", root / "cars" / "Mustang" / "car.json");
    std::ofstream(root / "MANIFEST.txt") << std::string(64, '0') << "  cars/Mustang/car.json\n";
    auto rec = [](int id, const char* name) {
        return nlohmann::json{{"record", {{{"tag", 300}, {"value", id}}, {{"tag", 301}, {"value", name}}, {{"tag", 303}, {"value", 1}},
                                          {{"tag", 304}, {"value", "#x"}}, {{"tag", 306}, {"value", 10.0}}}}};
    };
    nlohmann::json doc = {{"parts", {rec(6, "Not A Carb"), rec(500, "Out Of Range"), rec(61, "Battery")}},
                          {"patch", {{{"id", 999}, {"mutex", 4}}, {{"id", 6}, {"remove_dep", {61, 4242}}}}}};
    std::ofstream(root / "parts" / "cars" / "Mustang" / "parts.json") << doc.dump();
    KitOff guard;
    gh::set_parts_kit(true);
    gh::AssetPack p;
    CHECK(p.open(gh::u8str(root)));
    gh::CarDef d;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", d, err));
    CHECK(d.parts.size() == 43 && d.part(6)->name == "Carb" && !d.part(500) && d.part(61) && d.part(61)->kit);
    CHECK(d.part(6)->remove_dep.back() == 61);                    // unknown ids in patches are skipped
    // a broken kit file leaves the car as it is
    std::ofstream(root / "parts" / "cars" / "Mustang" / "parts.json") << "{ not json";
    gh::CarDef e;
    CHECK(gh::load_cardef(p, "Mustang", e, err) && e.parts.size() == 42);
}

TEST(kit_story_jobs_still_pay) {
    const std::string dir = kit_pack_dir();
    gh::AssetPack pack, kitp;
    if (dir.empty() || !pack.open(GH_DEFAULT_ASSETS) || !kitp.open(dir)) return;
    const auto cars = gh::list_cars(pack);
    std::vector<gh::Job> jobs = gh::load_jobs(pack), story;
    std::string err;
    if (gh::load_story(pack, cars, story, err)) jobs.insert(jobs.end(), story.begin(), story.end());
    int checked = 0;
    for (const auto& j : jobs) {
        const gh::CarInfo* info = gh::find_car(cars, j.car_id);
        gh::CarDef def;
        if (!info || !gh::load_cardef(pack, info->folder, def, err)) continue;
        const gh::CarDef plain = def;
        if (!gh::apply_parts_kit(kitp, info->folder, def)) continue;   // cars with a kit
        // original-chapter jobs the plain take-off/put-on solver can't finish without the kit either (they need
        // a custom chain the solver doesn't pick, like the T-bird's HotRod Blower job 51) are left out
        const StorySolve ps = solve_story_job(j, plain);
        if (j.id < gh::kChapter2First && !ps.ok) continue;
        const StorySolve s = solve_story_job(j, def);
        const float ratio = s.cost > 0 ? j.fee / s.cost : 99;
        // a few original-chapter jobs already pay under cost for this plain solver without the kit (escort 22 and
        // 24, cab 32: new body parts the solver buys outright): there the kit must not make it worse
        const float plain_ratio = ps.cost > 0 ? j.fee / ps.cost : 99;
        if (std::getenv("GH_STORY_REPORT")) std::printf("  kit: job %d %s fee %.0f cost %.0f (x%.1f)%s\n", j.id, info->folder.c_str(),
                                                        double(j.fee), double(s.cost), double(ratio), s.ok ? "" : (" FAIL " + s.why).c_str());
        CHECK(s.ok);
        CHECK(j.budget <= 0 || s.cost <= j.budget);
        CHECK(ratio >= std::min(j.id >= gh::kChapter2First ? 1.15f : 1.0f, plain_ratio - 0.001f));
        ++checked;
    }
    CHECK(checked > 0);
}

TEST(kit_every_car) {
    // the same rules for every car with a kit (batch 2: torino, tbird, cammod, f150; batch 3: the other 9), checked generically
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    KitOff guard;
    gh::AssetPack p;
    CHECK(p.open(dir));
    int cars = 0;
    for (const auto& folder : kit_cars()) {
        gh::set_parts_kit(false);
        gh::CarDef off, on;
        std::string err;
        CHECK(gh::load_cardef(p, folder, off, err) && !gh::has_kit(off));
        gh::set_parts_kit(true);
        CHECK(gh::load_cardef(p, folder, on, err) && gh::has_kit(on) && on.parts.size() > off.parts.size());
        ++cars;
        for (size_t i = 0; i < off.parts.size(); ++i) {   // official parts keep their place and data
            CHECK(on.parts[i].id == off.parts[i].id && on.parts[i].name == off.parts[i].name && !on.parts[i].kit);
            CHECK(on.parts[i].cost_max == off.parts[i].cost_max && on.parts[i].bolts.size() == off.parts[i].bolts.size());
        }
        std::set<int> ids;
        int stock = 0, bolts = 0;
        for (const auto& d : on.parts) {
            CHECK(ids.insert(d.id).second);
            if (!d.custom) { ++stock; bolts += int(d.bolts.size()); }
            if (!d.kit) continue;
            CHECK(gh::kit_part_id(d.id));
            CHECK(d.cost_max > 0 && d.cost_min <= d.cost_max && !d.mesh.empty() && !d.name.empty());
            for (int dep : d.attach_dep) CHECK(on.part(dep) != nullptr);
            for (int dep : d.remove_dep) CHECK(on.part(dep) != nullptr);
            for (int sf : d.stands_for) CHECK(on.part(sf) != nullptr);
        }
        // realistic but sane job length: the INTERIOR tab added ~10 parts and ~8 bolts a car; deadlines scale with
        // stock bolts (career work_time_scale), so the old 73-bolt cap is gone (Fett, Dec 13); the full-parts rule then
        // put every car's missing stock systems in (F-350, Bronco, Cab ~100 bolts), and the bolt standard
        // (data/parts/bolt_standard.json) adds more: a sanity ceiling only
        CHECK(bolts <= 140);
        CHECK(stock <= 80);
        // every kit part has its mesh, upgrades start hidden
        gh::Model model;
        CHECK(gh::load_model(p, "cars/" + folder + "/" + folder + ".gltf", model, err));
        for (const auto& pd : on.parts) {
            if (!pd.kit) continue;
            const gh::DrawPart* dp = nullptr;
            for (const auto& q : model.parts) if (q.node == pd.mesh) dp = &q;
            CHECK(dp != nullptr);
            if (dp && pd.custom) CHECK(dp->open_state);
        }
        // every stock part goes on, the car is complete, upgrades that swap a stock part are blocked by it
        gh::Auto car(on);
        car.fill_stock(3);
        gh::Auto plain_car(off);
        plain_car.fill_stock(3);
        int kit_stock = 0;
        for (const auto& pd : on.parts) kit_stock += pd.kit && !pd.custom;
        // official stock parts that hang off a custom part (HotRod Dual Carbs) don't go on by themselves
        CHECK(car.fitted().size() == plain_car.fitted().size() + size_t(kit_stock));
        if (car.fitted().size() != plain_car.fitted().size() + size_t(kit_stock))
            for (const auto& pd : on.parts)
                if (!pd.custom && !car.is_fitted(pd.id) && plain_car.is_fitted(pd.id)) std::printf("  %s: stock part %d %s did not go on\n", folder.c_str(), pd.id, pd.name.c_str());
        CHECK(gh::car_complete(car, 0));
        for (const auto& pd : on.parts) {
            if (!pd.kit || !pd.custom || pd.stands_for.empty() || !pd.mutex) continue;
            CHECK(car.can_attach(pd.id).code == gh::FitCheck::conflict);
        }
        // kit brakes come off only with their wheel off
        for (int id : {1060, 1061, 1062, 1063})
            if (on.part(id)) CHECK(car.can_remove(id).code == gh::FitCheck::blocked);
        // an old save of this car (no "kit" key) gets the stock kit parts once; Original leaves them out
        gh::Mechanic m;
        gh::Auto a(off);
        a.fill_stock(2);
        gh::OwnedCar oc;
        oc.car_id = off.id;
        for (const auto& f : a.fitted()) oc.parts.push_back({f.id, off.id, f.condition, f.wiggle, true, 0});
        m.cars.push_back(oc);
        auto back = gh::Mechanic::from_json(m.to_json());
        CHECK(back && !back->cars[0].kit);
        const size_t before = back->cars[0].parts.size();
        auto def_of = [&](int id) { return id == on.id ? &on : nullptr; };
        // (the sleigh's kit is all upgrades: nothing to give, the save is still marked)
        CHECK(gh::give_kit_parts(*back, def_of) == (kit_stock > 0 ? 1 : 0) && back->cars[0].kit);
        CHECK(kit_stock > 0 ? back->cars[0].parts.size() > before : back->cars[0].parts.size() == before);
        CHECK(gh::give_kit_parts(*back, def_of) == 0);
        gh::Auto orig(off);
        std::vector<gh::FittedPart> fp;
        for (const auto& q : back->cars[0].parts) fp.push_back({q.id, q.condition, q.bolted, q.wiggle, q.bolts_out});
        orig.set_fitted(fp);
        CHECK(orig.fitted().size() == before);
        // random cars only use stock parts
        std::mt19937 g{7};
        std::uniform_real_distribution<float> u(0, 1);
        gh::Auto r(on);
        r.random_fill(gh::skill_level(3), [&] { return u(g); });
        for (const auto& f : r.fitted()) CHECK(on.part(f.id) && !on.part(f.id)->custom);
    }
    CHECK(cars == 14);   // every official car has a kit
}

// Player report on 1.3: a door "can't be taken off" (Assembly Error) while the Door Panels holding it are on the
// INTERIOR tab, which the Body tab hides. The error now says where the part in the way is, both ways round.
TEST(kit_door_blocked_by_inside_part_says_which_tab) {
    KitOff guard;
    gh::set_parts_kit(true);
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    CHECK(!d.interior.empty());
    gh::Auto a(d);
    a.fill_stock();
    int door = -1, panels = -1, seats = -1;
    for (const auto& p : d.parts) {
        if (p.name == "Left Door") door = p.id;
        if (p.name == "Door Panels") panels = p.id;
        if (p.name == "Front Seats") seats = p.id;
    }
    CHECK(door >= 0 && panels >= 0 && seats >= 0);
    if (!a.is_fitted(panels)) CHECK(a.attach(panels, 3));
    gh::Workshop w;
    w.tab = int(gh::Region::body);
    w.interior = false;
    for (int id : d.part(door)->remove_dep)  // only the panels in the way
        if (id != panels && a.is_fitted(id)) a.remove(id);
    CHECK(w.start_remove(a, door) == gh::Workshop::Start::refused);
    CHECK(w.error == "You can't remove that part until the Door Panels are taken off. They're on the INTERIOR tab.");
    CHECK(!w.click_part(a, door));
    CHECK(w.error.find("They're on the INTERIOR tab.") != std::string::npos);
    // On the INTERIOR tab the panels show: no note. The seats wait for the door, which only the Body tab shows.
    w.interior = true;
    CHECK(w.other_tab_note(a, panels).empty());
    CHECK(w.other_tab_note(a, door) == " It's on the BODY tab.");
    if (a.is_fitted(seats) && !a.can_remove(seats)) {
        CHECK(!w.click_part(a, seats));
        CHECK(w.error.find(" on the BODY tab.") != std::string::npos);
    }
    // Engine tab and cars with no INTERIOR tab: no note.
    w.tab = int(gh::Region::engine);
    CHECK(w.other_tab_note(a, door).empty());
    gh::set_parts_kit(false);
    gh::CarDef plain;
    CHECK(load_def("Mustang", plain));
    gh::Auto b(plain);
    b.fill_stock();
    gh::Workshop w2;
    w2.tab = int(gh::Region::body);
    CHECK(w2.other_tab_note(b, door).empty());
}

// Overhauled "take those off too" (Fett, Dec 18): what's in the way comes off first, chains included, in order.
TEST(kit_removal_chain_takes_blockers_off_in_order) {
    KitOff guard;
    gh::set_parts_kit(true);
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    a.fill_stock();
    auto id_of = [&](const char* name) { for (const auto& p : d.parts) if (p.name == name) return p.id; return -1; };
    const int door = id_of("Left Door"), panels = id_of("Door Panels"), custom = id_of("Custom Door Panels"), hood = id_of("Hood");
    CHECK(door >= 0 && panels >= 0 && custom >= 0 && hood >= 0);
    if (!a.is_fitted(panels)) CHECK(a.attach(panels, 3));
    for (int id : d.part(door)->remove_dep) if (id != panels && a.is_fitted(id)) a.remove(id);
    gh::Workshop w;
    // one part in the way
    std::vector<int> chain = w.removal_chain(a, door);
    CHECK(chain == std::vector<int>{panels});
    CHECK(gh::Workshop::chain_question(a, chain) ==
          "The Door Panels come off with it. You'll need to put them back on later. Take them off?");
    // a chain: Custom Door Panels sit on the Door Panels, so they come off first
    if (!a.is_fitted(custom)) CHECK(a.attach(custom, 3));
    chain = w.removal_chain(a, door);
    CHECK(chain == (std::vector<int>{custom, panels}));
    CHECK(gh::Workshop::chain_question(a, chain).rfind("The Custom Door Panels and Door Panels come off with it.", 0) == 0);
    // taking them off for you puts them in the bin, bolts and all; then the door is free
    for (int id : chain) CHECK(w.take_off_now(a, id));
    CHECK(!a.is_fitted(custom) && !a.is_fitted(panels) && w.bin.size() == 2 && w.bin[0].id == custom && w.bin[0].bolts_out == 0);
    CHECK(bool(a.can_remove(door)) && w.removal_chain(a, door).empty());
    CHECK(!w.take_off_now(a, 999999));
    // nothing in the way: no chain; the original car (no kit) still chains its own blockers
    CHECK(w.removal_chain(a, hood).empty() || !a.can_remove(hood));
    std::vector<int> hc = w.removal_chain(a, hood);
    for (int id : hc) CHECK(a.is_fitted(id));
    // the input car is never changed by working out a chain
    const size_t fitted = a.fitted().size();
    (void)w.removal_chain(a, hood);
    CHECK(a.fitted().size() == fitted);
}
