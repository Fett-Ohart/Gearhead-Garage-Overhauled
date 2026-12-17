// Parts library (Enhanced): library parts saved and read back, mount spots, fitting one part to many vehicles (ids,
// rules by role, kind), and the player's overlay merged after the shipped kit (src/kit.*, src/partlib.*).
#include "kit.h"
#include "modeler.h"
#include "partlib.h"

namespace {

// The kit test pack plus the official library and one car without a kit (escort, mounts.json only: all 14 official
// cars have a kit since batch 3, so the escort's kit is left out of this pack; the kit tests use kit_pack_dir()).
std::string lib_pack_dir() {
    namespace fs = std::filesystem;
    const std::string dir = kit_pack_dir();
    const fs::path lib = gh::u8path(GH_SOURCE_DIR) / "data" / "parts" / "library";
    if (dir.empty() || !fs::exists(lib / "fuzzy_dice" / "part.json")) return {};
    const fs::path root = gh::u8path(dir);
    fs::copy(lib, root / "parts" / "library", fs::copy_options::recursive);
    const fs::path src = gh::u8path(assets_dir()) / "cars" / "escort";
    if (fs::exists(src / "car.json")) {
        const fs::path kit = root / "parts" / "cars" / "escort";
        std::error_code ec;
        fs::remove_all(kit, ec);
        fs::create_directories(root / "cars" / "escort");
        for (const auto& e : fs::directory_iterator(src))
            fs::copy_file(e.path(), root / "cars" / "escort" / e.path().filename(), fs::copy_options::overwrite_existing);
        fs::create_directories(kit);
        fs::copy_file(gh::u8path(GH_SOURCE_DIR) / "data" / "parts" / "cars" / "escort" / "mounts.json", kit / "mounts.json");
    }
    return dir;
}

std::string temp_custom(const char* name) {
    namespace fs = std::filesystem;
    const fs::path root = fs::temp_directory_path() / name;
    std::error_code ec;
    fs::remove_all(root, ec);
    fs::create_directories(root);
    return gh::u8str(root);
}

const gh::LibPart* lib_find(const std::vector<gh::LibPart>& lib, const std::string& id) {
    for (const auto& p : lib) if (p.id == id) return &p;
    return nullptr;
}

gh::Vec3 mesh_lo(const gh::ImportedModel& m, gh::Vec3* hi) {
    gh::Vec3 lo{1e30f, 1e30f, 1e30f}, h{-1e30f, -1e30f, -1e30f};
    for (const auto& im : m.meshes)
        for (const auto& v : im.verts) {
            lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
            h = {std::max(h.x, v.pos[0]), std::max(h.y, v.pos[1]), std::max(h.z, v.pos[2])};
        }
    *hi = h;
    return lo;
}

struct OverlayOff {  // global switches: always leave them off for the other tests
    ~OverlayOff() { gh::set_parts_kit(false); gh::set_overlay_pack(nullptr); }
};

}  // namespace

TEST(partlib_save_and_load) {
    gh::LibPart p;
    p.id = "scoop";
    p.name = "Big Scoop";
    p.region = 2;
    p.cost_min = 40; p.cost_max = 300;
    p.fits = gh::Fits::both;
    p.spot = "hood_top";
    p.size = {30, 8, 20};
    p.uniform = false;
    p.needs = {"Hood"};
    p.blocked_by = {"Performance Hood"};
    p.covers = {"Hood"};
    p.swaps = {"Hood Scoop"};
    p.bolts = {{1, 2, 3}, {-1, 2, 3}};
    p.universal = true;
    p.id_hint = 183;
    gh::LibPart back;
    std::string err;
    CHECK(gh::lib_part_from_json(gh::lib_part_to_json(p), back, err));
    CHECK(back.name == "Big Scoop" && back.fits == gh::Fits::both && !back.uniform && back.size.x == 30);
    CHECK(back.needs == p.needs && back.blocked_by == p.blocked_by && back.covers == p.covers && back.swaps == p.swaps);
    CHECK(back.bolts.size() == 2 && back.bolts[1][0] == -1 && back.id_hint == 183 && back.universal);
    CHECK(gh::lib_mesh_name(back) == "$scoop");
    // the player's library: saved under custom/partlib/<id>, listed after the official parts, mesh read back
    const std::string custom = temp_custom("gh_partlib_custom");
    gh::ImportedModel m;
    m.game_units = true;
    gh::ImportMaterial mat;
    mat.name = "red";
    mat.color[0] = 1;
    m.materials.push_back(mat);
    gh::ImportMesh im;
    im.name = "x";
    im.material = 0;
    for (gh::Vec3 v : {gh::Vec3{-10, 0, -5}, gh::Vec3{10, 0, -5}, gh::Vec3{0, 4, 5}}) {
        gh::Vertex vx{};
        vx.pos[0] = v.x; vx.pos[1] = v.y; vx.pos[2] = v.z; vx.normal[1] = 1;
        im.verts.push_back(vx);
    }
    m.meshes.push_back(im);
    p.id = gh::free_lib_id(custom, p.name);
    CHECK(p.id == "big_scoop");
    CHECK(gh::save_lib_part(custom, p, m, err));
    CHECK(gh::free_lib_id(custom, "Big Scoop") == "big_scoop_2");
    gh::AssetPack cp;
    CHECK(cp.open(custom));
    const std::string dir = lib_pack_dir();
    gh::AssetPack pack;
    if (!dir.empty()) CHECK(pack.open(dir));
    const auto lib = gh::list_library(pack, &cp);
    const gh::LibPart* mine = lib_find(lib, "big_scoop");
    CHECK(mine && !mine->official && mine->folder == "partlib/big_scoop/");
    gh::Model mm;
    CHECK(mine && gh::load_lib_mesh(cp, *mine, mm, err) && mm.vertices.size() == 3 && mm.parts[0].node == "$big_scoop");
    if (mine) CHECK(std::fabs(mm.min.x + 10) < 0.01f && std::fabs(mm.max.y - 4) < 0.01f);  // part space kept
    if (dir.empty()) return;
    // the official library: the 5 kits' part types, one each
    int official = 0;
    for (const auto& q : lib) official += q.official;
    CHECK(official >= 40 && lib.front().official && !lib.back().official);
    for (const char* id : {"radiator", "battery", "headers", "fuzzy_dice", "cb_antenna", "tow_hitch", "lift_kit"}) {
        const gh::LibPart* q = lib_find(lib, id);
        CHECK(q && q->official);
        if (q) { gh::Model qm; CHECK(gh::load_lib_mesh(pack, *q, qm, err) && !qm.vertices.empty()); }
    }
    CHECK(lib_find(lib, "fuzzy_dice")->universal && lib_find(lib, "fuzzy_dice")->id_hint == 180);
    CHECK(lib_find(lib, "performance_radiator")->swaps == std::vector<std::string>{"Radiator"});
}

TEST(partlib_mount_snap) {
    gh::ScopedNoSideSwap raw_names;  // compares against the kit data's own names
    gh::MountSpot s;
    s.pos = {10, 20, 30};
    s.size = {20, 10, 40};
    gh::LibPart p;
    p.size = {10, 10, 10};
    p.uniform = false;
    gh::Vec3 k = gh::fit_scale(p, s);
    CHECK(k.x == 2 && k.y == 1 && k.z == 4);
    gh::Vec3 w = gh::fit_point(s, k, {1, 1, 1});
    CHECK(std::fabs(w.x - 12) < 1e-4f && std::fabs(w.y - 21) < 1e-4f && std::fabs(w.z - 34) < 1e-4f);
    p.uniform = true;
    k = gh::fit_scale(p, s);
    CHECK(std::fabs(k.x - 2) < 1e-4f && k.x == k.y && k.y == k.z);  // geometric mean of 2, 1, 4
    // turned a quarter about y, mirrored
    s.rot = {0, 90, 0};
    w = gh::fit_point(s, {1, 1, 1}, {1, 0, 0});
    CHECK(std::fabs(w.x - 10) < 1e-4f && std::fabs(w.z - 29) < 1e-4f);
    s.rot = {0, 0, 0};
    s.mirror = true;
    w = gh::fit_point(s, {1, 1, 1}, {0, 0, 5});
    CHECK(std::fabs(w.z - 25) < 1e-4f);
    gh::Vec3 n = gh::fit_normal(s, {1, 1, 1}, {0, 0, 1});
    CHECK(std::fabs(n.z + 1) < 1e-4f);
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    gh::VehicleMounts mu;
    CHECK(gh::load_mounts(pack, nullptr, "Mustang", mu) && mu.kind == "car");
    for (const char* sp : {"radiator", "battery", "wheel_fl", "wheel_br", "mirror", "hitch", "hood_top", "trunk_lid", "roof"})
        CHECK(mu.spot(sp) != nullptr);
    // a car without mounts.json gets a guess from its model and parts
    gh::CarDef def;
    gh::Model model;
    std::string err;
    CHECK(gh::load_cardef(pack, "Mustang", def, err, false) && gh::load_original_model(pack, "cars/Mustang/Mustang.gltf", model, err));
    nlohmann::json recipe = *pack.load_json("parts/library/spots.json");
    const gh::VehicleMounts g = gh::guess_mounts(model, def, recipe);
    CHECK(g.spot("wheel_fl") && g.spot("radiator") && g.spot("hood_top") && g.spot("hitch"));
    if (g.spot("wheel_fl") && g.spot("wheel_fr")) CHECK(g.spot("wheel_fl")->pos.z < g.spot("wheel_fr")->pos.z);
    if (g.spot("radiator") && g.spot("engine")) CHECK(g.spot("radiator")->pos.x < g.spot("engine")->pos.x);  // ahead of the block
}

TEST(partlib_fit_reproduces_kit_part) {
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    const auto lib = gh::list_library(pack, nullptr);
    std::string err;
    gh::CarDef plain;  // the Mustang as shipped, without its kit
    CHECK(gh::load_cardef(pack, "Mustang", plain, err, false));
    gh::KitDoc kit;
    CHECK(gh::load_shipped_kit(pack, "Mustang", kit));
    gh::VehicleMounts mu;
    CHECK(gh::load_mounts(pack, nullptr, "Mustang", mu));
    gh::Model kitmodel;
    CHECK(gh::load_original_model(pack, "parts/cars/Mustang/parts.gltf", kitmodel, err));
    auto kit_box = [&](const std::string& node, gh::Vec3& lo, gh::Vec3& hi) {
        lo = {1e30f, 1e30f, 1e30f}; hi = {-1e30f, -1e30f, -1e30f};
        for (const auto& dp : kitmodel.parts)
            if (dp.node == node)
                for (uint32_t i = dp.first; i < dp.first + dp.count; ++i) {
                    const auto& v = kitmodel.vertices[i];
                    lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
                    hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
                }
    };
    for (const char* id : {"fuzzy_dice", "radiator", "cb_antenna", "headers", "tow_hitch"}) {
        const gh::LibPart* lp = lib_find(lib, id);
        CHECK(lp != nullptr);
        if (!lp) continue;
        gh::Model mesh;
        CHECK(gh::load_lib_mesh(pack, *lp, mesh, err));
        const gh::FitResult r = gh::fit_part(*lp, mesh, plain, mu);
        CHECK(r.ok);
        if (!r.ok) { std::printf("  %s: %s\n", id, r.why.c_str()); continue; }
        // the shipped kit part of the same name
        const gh::PartDef* k = nullptr;
        for (const auto& q : kit.parts) if (q.name == lp->name) k = &q;
        CHECK(k != nullptr);
        if (!k) continue;
        CHECK(r.part.id == k->id);  // same id (kit hint or universal accessory number)
        CHECK(r.part.custom == k->custom && r.part.region == k->region && r.part.cost_max == k->cost_max);
        CHECK(r.part.bolts.size() == k->bolts.size());
        for (size_t b = 0; b < std::min(r.part.bolts.size(), k->bolts.size()); ++b)
            for (int a = 0; a < 3; ++a) CHECK(std::fabs(r.part.bolts[b][size_t(a)] - k->bolts[b][size_t(a)]) < 0.05f);
        auto sorted = [](std::vector<int> v) { std::sort(v.begin(), v.end()); return v; };
        auto known = [&](std::vector<int> v) {  // rules naming other kit parts (Side Pipes) wait for those parts
            v.erase(std::remove_if(v.begin(), v.end(), [&](int i) { return !plain.part(i); }), v.end());
            return sorted(v);
        };
        CHECK(sorted(r.part.attach_dep) == known(k->attach_dep));
        CHECK(sorted(r.part.remove_dep) == known(k->remove_dep));
        gh::Vec3 hi, klo, khi;
        const gh::Vec3 lo = mesh_lo(r.meshes, &hi);
        kit_box(k->mesh, klo, khi);
        CHECK(length(lo - klo) < 0.05f && length(hi - khi) < 0.05f);
        // patches like the kit's: the official parts this one sits on wait for it
        for (const auto& pt : r.patches)
            for (int dep : pt.remove_dep) CHECK(dep == r.part.id);
    }
    // fitted to a kit car, the stock Radiator takes the kit Radiator's place (same id and node)
    gh::CarDef merged;
    CHECK(gh::load_merged_cardef(pack, nullptr, "Mustang", merged, err));
    gh::Model rm;
    const gh::LibPart* rad = lib_find(lib, "radiator");
    CHECK(rad && gh::load_lib_mesh(pack, *rad, rm, err));
    const gh::FitResult again = gh::fit_part(*rad, rm, merged, mu);
    CHECK(again.ok && again.replaces && again.part.id == 60 && again.part.mesh == "#radiator");
    // an official part of the same name stays: the Torino ships its own Fuzzy Dice
    gh::CarDef torino;
    gh::VehicleMounts tm;
    CHECK(gh::load_cardef(pack, "torino", torino, err, false) && gh::load_mounts(pack, nullptr, "torino", tm));
    gh::Model dm;
    CHECK(gh::load_lib_mesh(pack, *lib_find(lib, "fuzzy_dice"), dm, err));
    const gh::FitResult dice = gh::fit_part(*lib_find(lib, "fuzzy_dice"), dm, torino, tm);
    CHECK(!dice.ok && dice.why.find("already has") != std::string::npos);
}

TEST(partlib_fit_to_many_ids_and_rules) {
    gh::ScopedNoSideSwap raw_names;  // compares against the kit data's own names
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    const auto lib = gh::list_library(pack, nullptr);
    std::string err;
    // roles -> each car's own parts
    gh::CarDef mustang, torino, f150;
    CHECK(gh::load_cardef(pack, "Mustang", mustang, err, false) && gh::load_cardef(pack, "torino", torino, err, false) &&
          gh::load_cardef(pack, "f150", f150, err, false));
    CHECK(gh::find_role(mustang, "Engine Block") == 1 && gh::find_role(torino, "Engine Block") == 0);
    CHECK(gh::find_role(torino, "Left Exhaust") == 1003);                    // "Left Muffler"
    CHECK(gh::find_role(f150, "Trunk") >= 0);                                 // "Flatbed"
    CHECK(gh::find_role(torino, "Distributor|Engine Block") == 0);            // no distributor: the block
    CHECK(gh::find_role(mustang, "Distributor|Engine Block") == 12);
    CHECK(gh::find_role(mustang, "Front Seats") < 0);                         // the Mustang ships none
    CHECK(gh::find_role(torino, "Front Seats") == 113);
    // ids from the kit ranges; universal accessories keep their numbers
    CHECK(gh::alloc_kit_id(mustang, 1, false) == 60 && gh::alloc_kit_id(mustang, 3, false) == 1060);
    CHECK(gh::alloc_kit_id(mustang, 2, false, 181) == 160);                    // 180-189 only for universal parts
    CHECK(gh::alloc_kit_id(mustang, 2, true, 181) == 181 && gh::alloc_kit_id(mustang, 2, true) == 180);
    gh::CarDef full = mustang;
    for (int id = 60; id < 100; ++id) { gh::PartDef d; d.id = id; full.parts.push_back(d); }
    CHECK(gh::alloc_kit_id(full, 1, false) == -1);
    // one part to three cars: each gets its own ids for the same roles
    const gh::LibPart* fp = lib_find(lib, "fuel_pump");
    const gh::LibPart* perf = lib_find(lib, "performance_radiator");
    const gh::LibPart* lift = lib_find(lib, "lift_kit");
    CHECK(fp && perf && lift);
    if (!fp || !perf || !lift) return;
    gh::Model fpm, perfm, liftm;
    CHECK(gh::load_lib_mesh(pack, *fp, fpm, err) && gh::load_lib_mesh(pack, *perf, perfm, err) && gh::load_lib_mesh(pack, *lift, liftm, err));
    for (const char* car : {"Mustang", "torino", "escort"}) {
        gh::CarDef d;
        gh::VehicleMounts m;
        if (!pack.exists(std::string("cars/") + car + "/car.json")) continue;
        CHECK(gh::load_cardef(pack, car, d, err, false) && gh::load_mounts(pack, nullptr, car, m));
        const gh::FitResult r = gh::fit_part(*fp, fpm, d, m);
        CHECK(r.ok && gh::kit_part_id(r.part.id) && r.part.id >= 60 && r.part.id < 100);
        CHECK(r.ok && r.part.attach_dep.size() == 1 && r.part.attach_dep[0] == gh::find_role(d, "Engine Block"));
        // the block waits for the pump (covers)
        bool patched = false;
        for (const auto& pt : r.patches) patched |= pt.id == gh::find_role(d, "Engine Block") && pt.remove_dep == std::vector<int>{r.part.id};
        CHECK(patched);
    }
    // swaps: the performance radiator shares a swap bit with the stock radiator and counts as it
    gh::CarDef d = mustang;
    gh::VehicleMounts mm;
    CHECK(gh::load_mounts(pack, nullptr, "Mustang", mm));
    gh::Model rm;
    CHECK(gh::load_lib_mesh(pack, *lib_find(lib, "radiator"), rm, err));
    gh::FitResult rr = gh::fit_part(*lib_find(lib, "radiator"), rm, d, mm);
    CHECK(rr.ok);
    d.parts.push_back(rr.part);
    gh::FitResult pr = gh::fit_part(*perf, perfm, d, mm);
    CHECK(pr.ok && pr.part.stands_for == std::vector<int>{rr.part.id} && pr.part.mutex != 0);
    bool bit = false;
    for (const auto& pt : pr.patches) bit |= pt.id == rr.part.id && (pt.mutex & pr.part.mutex);
    CHECK(bit);
    // two swaps get two different bits (left and right shocks must not swap with each other)
    const gh::FitResult lk = gh::fit_part(*lift, liftm, mustang, mm);
    CHECK(lk.ok && lk.part.stands_for.size() == 2 && lk.patches.size() >= 2);
    if (lk.patches.size() >= 2) CHECK(lk.patches[0].mutex != lk.patches[1].mutex);
    // a spot the car doesn't have, a needed part it doesn't have
    gh::LibPart odd = *fp;
    odd.spot = "handlebars";
    CHECK(!gh::fit_part(odd, fpm, mustang, mm).ok);
    odd = *fp;
    odd.needs = {"Flux Capacitor"};
    const gh::FitResult nf = gh::fit_part(odd, fpm, mustang, mm);
    CHECK(!nf.ok && nf.why.find("Flux Capacitor") != std::string::npos);
}

TEST(partlib_kind_check) {
    CHECK(gh::fits_kind(gh::Fits::car, "car") && !gh::fits_kind(gh::Fits::car, "bike"));
    CHECK(gh::fits_kind(gh::Fits::bike, "bike") && !gh::fits_kind(gh::Fits::bike, "car"));
    CHECK(gh::fits_kind(gh::Fits::both, "car") && gh::fits_kind(gh::Fits::both, "bike"));
    gh::LibPart p;
    p.id = "grip";
    p.name = "Grips";
    p.spot = "handlebars";
    p.fits = gh::Fits::bike;
    gh::CarDef def;
    def.folder = "car";
    gh::VehicleMounts car, bike;
    car.kind = "car";
    bike.kind = "bike";
    gh::MountSpot s;
    s.name = "handlebars";
    car.spots.push_back(s);
    bike.spots.push_back(s);
    gh::Model m;
    const gh::FitResult on_car = gh::fit_part(p, m, def, car);
    CHECK(!on_car.ok && on_car.why.find("bike part") != std::string::npos);
    CHECK(gh::fit_part(p, m, def, bike).ok);
    p.fits = gh::Fits::car;
    CHECK(!gh::fit_part(p, m, def, bike).ok && gh::fit_part(p, m, def, car).ok);
    p.fits = gh::Fits::both;
    CHECK(gh::fit_part(p, m, def, bike).ok && gh::fit_part(p, m, def, car).ok);
    gh::VehicleMounts back;
    CHECK(gh::mounts_from_json(gh::mounts_to_json(bike), back) && back.kind == "bike" && back.spot("handlebars"));
}

TEST(partlib_overlay_merge) {
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    OverlayOff guard;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    const std::string custom_root = temp_custom("gh_overlay_custom");
    const auto lib = gh::list_library(pack, nullptr);
    std::string err;
    // fit the CB Antenna to a car without a kit and a Fuzzy Dice-like part to the Mustang
    gh::AssetPack custom;
    custom.open(custom_root);
    const gh::LibPart* cb = lib_find(lib, "cb_antenna");
    CHECK(cb != nullptr);
    if (!cb) return;
    std::vector<std::string> cars{"Mustang"};
    if (pack.exists("cars/escort/car.json")) cars.push_back("escort");
    auto reps = gh::fit_to_vehicles(*cb, pack, pack, custom, custom_root, cars);
    CHECK(reps.size() == cars.size());
    for (const auto& r : reps) { CHECK(r.ok); if (!r.ok) std::printf("  %s: %s\n", r.car.c_str(), r.why.c_str()); }
    // Mustang: the kit already has a CB Antenna (181): the overlay replaces it (same id), not a second one
    CHECK(reps[0].id == 181);
    CHECK(custom.open(custom_root));
    gh::KitDoc ov;
    CHECK(gh::load_overlay(custom, "Mustang", ov) && ov.parts.size() == 1 && ov.parts[0].id == 181);
    // the overlay holds only the player's parts (the other kit parts stay in the shipped kit)
    gh::PlayerOverlay po;
    CHECK(gh::open_overlay(custom_root, "Mustang", po, &err) && po.doc.parts.size() == 1 && !po.meshes.meshes.empty());
    // the player renames the kit radiator (an overlay entry with a shipped kit id replaces it) and takes the battery out
    gh::KitDoc kit;
    CHECK(gh::load_shipped_kit(pack, "Mustang", kit));
    gh::PartDef rad = *kit.part(60);
    rad.name = "Brass Radiator";
    rad.cost_max = 999;
    gh::overlay_put(po, rad, {});
    gh::overlay_remove(po, 61);
    gh::overlay_remove(po, 1);  // official parts can't be removed
    CHECK(po.doc.removed == std::vector<int>{61});
    CHECK(gh::save_overlay(custom_root, po, err));
    custom.open(custom_root);
    // Original: nothing of it
    gh::CarDef off;
    CHECK(gh::load_cardef(pack, "Mustang", off, err) && off.parts.size() == 42);
    gh::set_overlay_pack(&custom);
    CHECK(gh::load_cardef(pack, "Mustang", off, err) && off.parts.size() == 42);   // kit switch still off
    gh::set_parts_kit(true);
    gh::CarDef on, kit_only;
    CHECK(gh::load_cardef(pack, "Mustang", on, err));
    gh::set_overlay_pack(nullptr);
    CHECK(gh::load_cardef(pack, "Mustang", kit_only, err));
    gh::set_overlay_pack(&custom);
    CHECK(on.part(60) && on.part(60)->name == "Brass Radiator" && on.part(60)->cost_max == 999);
    CHECK(!on.part(61) && kit_only.part(61));
    CHECK(on.parts.size() == kit_only.parts.size() - 1);
    for (size_t i = 0; i < 42; ++i) CHECK(on.parts[i].id == off.parts[i].id && !on.parts[i].kit);   // official untouched
    for (const auto& d : on.parts) {
        for (int dep : d.attach_dep) CHECK(on.part(dep) != nullptr);
        for (int dep : d.remove_dep) CHECK(on.part(dep) != nullptr);
    }
    // meshes: the overlay's antenna replaces the kit's node, the removed battery's mesh is gone
    gh::Model model;
    CHECK(gh::load_model(pack, "cars/Mustang/Mustang.gltf", model, err));
    int antennas = 0, batteries = 0;
    for (const auto& dp : model.parts) { antennas += dp.node == "$cbantenna"; batteries += dp.node == "#battery"; }
    CHECK(antennas >= 1 && batteries == 0);
    for (const auto& dp : model.parts) if (dp.node == "$cbantenna") CHECK(dp.open_state);   // aftermarket: hidden until fitted
    // the car without a kit takes it too
    if (cars.size() > 1) {
        gh::CarDef es;
        CHECK(gh::load_cardef(pack, "escort", es, err));
        const gh::PartDef* a = es.part(reps[1].id);
        CHECK(a && a->name == "CB Antenna" && a->kit && a->custom && a->attach_dep.size() == 1);
        gh::Model em;
        CHECK(gh::load_model(pack, "cars/escort/escort.gltf", em, err));
        bool has = false;
        for (const auto& dp : em.parts) has |= a && dp.node == a->mesh;
        CHECK(has);
    }
    // put back: restore the battery and drop the overlay antenna -> just the shipped kit again
    CHECK(gh::open_overlay(custom_root, "Mustang", po, &err));
    gh::overlay_restore(po, 61);
    gh::overlay_remove(po, 181);
    gh::overlay_remove(po, 60);
    CHECK(po.doc.parts.empty() && po.doc.removed.empty());
    CHECK(gh::save_overlay(custom_root, po, err));
    custom.open(custom_root);
    gh::CarDef again;
    CHECK(gh::load_cardef(pack, "Mustang", again, err) && again.parts.size() == kit_only.parts.size());
    CHECK(again.part(60)->name == "Radiator");
}

TEST(partlib_model_creator_part_mode) {
    gh::ModelCreator mc;
    mc.spot_sizes["hood_top"] = {24, 8, 20};
    mc.spot_sizes["roof"] = {100, 6, 60};
    mc.new_part();
    CHECK(mc.part_mode && mc.part_setup && mc.doc.pieces.size() == 1 && mc.part.spot == "hood_top");
    CHECK(mc.part.size.x == 24 && mc.doc.pieces[0].size.x <= 24);             // the box fills the spot's size box
    mc.set_spot("roof");
    CHECK(mc.part.spot == "roof" && mc.part.size.x == 100);
    mc.add(gh::Shape::round);                                                  // new shapes go in the box, at its middle
    const gh::MPiece& r = mc.doc.pieces.back();
    CHECK(r.pos.x == 0 && r.pos.y == 0 && r.size.y <= 6 * 0.6f + 0.01f);
    CHECK(!mc.part_setup);                                                     // the new piece is shown
    CHECK(mc.add_part_bolt({1, 2, 3}) && mc.part.bolts.size() == 1);
    mc.remove_part_bolt(0);
    CHECK(mc.part.bolts.empty());
    mc.add_part_bolt({0, 3, 0});
    mc.set_model_name("Roof Pod");
    mc.part.needs = {"Cab Roof"};
    const std::string custom = temp_custom("gh_partmode_custom");
    std::string err;
    CHECK(mc.save_to_library(custom, err) && !mc.dirty());
    CHECK(mc.part.id == "roof_pod" && mc.part.folder == "partlib/roof_pod/" && mc.part.model.is_object());
    gh::AssetPack cp;
    CHECK(cp.open(custom));
    gh::AssetPack none;
    const auto lib = gh::list_library(none, &cp);
    CHECK(lib.size() == 1 && lib[0].name == "Roof Pod" && lib[0].needs == mc.part.needs && lib[0].bolts.size() == 1);
    // opened again: the shapes come back as shapes
    gh::ModelDoc d;
    CHECK(lib.size() == 1 && gh::model_from_json(lib[0].model, d, err) && d.pieces.size() == 2 && d.pieces[1].shape == gh::Shape::round);
    // an official part opened is saved as your own copy, never over the official one
    gh::LibPart off = lib[0];
    off.official = true;
    off.id = "roof_pod";
    mc.start_part(off, d);
    CHECK(mc.save_to_library(custom, err) && mc.part.id == "roof_pod_2" && !mc.part.official);
    mc.leave_part_mode();
    CHECK(!mc.part_mode && mc.doc.pieces.size() == 6);                        // the starter car again
}

TEST(partlib_model_creator_tire_maker) {
    gh::ModelCreator mc;
    mc.spot_sizes["hood_top"] = {24, 8, 20};
    mc.new_part();
    const std::string dir = lib_pack_dir();
    gh::AssetPack pack;
    const bool have_pack = !dir.empty() && pack.open(dir);
    if (have_pack)
        for (const auto& lp : gh::list_library(pack, nullptr))
            if (lp.official && lp.id.ends_with("_tyre_whitewall")) mc.tire_templates.push_back(lp);
    // TOOLS rows of a part: the wheel / stance / class setup
    auto has_row = [&](const std::string& id) {
        for (const auto& r : mc.tool_rows()) if (r.id == id) return true;
        return false;
    };
    CHECK(has_row("part_tire") && has_row("part_sizes") && has_row("part_stance") && has_row("part_classes") && !has_row("part_stripe"));
    CHECK(mc.run_tool("part_stance") == "relist" && mc.part.stance_step == "slammed");
    CHECK(mc.run_tool("part_stance") == "relist" && mc.part.stance_step == "lowered");
    mc.part.stance_step.clear();
    mc.class_names = {"muscle", "pickup"};
    CHECK(mc.run_tool("part_classes") == "relist_top" && mc.tools_classes && mc.tool_rows().size() == 4);
    CHECK(mc.run_tool("cls:muscle") == "relist" && mc.part.classes == std::vector<std::string>{"muscle"});
    CHECK(mc.run_tool("cls:*") == "relist" && mc.part.classes.empty());
    mc.list_tools();
    CHECK(!mc.tools_classes);
    // the tire maker: a red-line street tire
    CHECK(mc.run_tool("part_tire").empty() && mc.active_tool == "tire" && mc.tool_opts.size() == 3);
    mc.tool_opts[0].value = 2;  // mud
    mc.tool_opts[2].value = 4;  // 1 + "redline"
    CHECK(mc.apply_tool() && mc.active_tool.empty());
    CHECK(mc.part.tire.is_object() && mc.part.sizes && mc.part.stripe == "redline" && mc.part.region == 3 && mc.part.spot == "wheel_fl");
    CHECK(mc.doc.name == "Red-line Tire" && mc.doc.pieces.size() >= 2 && mc.doc.pieces[0].shape == gh::Shape::mesh);
    CHECK(has_row("part_stripe"));
    const std::string custom = temp_custom("gh_tiremaker_custom");
    std::string err;
    CHECK(mc.save_to_library(custom, err) && !mc.dirty());
    CHECK(mc.part.tire_set == "red_line_tire" && mc.part.id == "red_line_tire_fl");
    gh::AssetPack cp;
    CHECK(cp.open(custom));
    gh::AssetPack none;
    const auto lib = gh::list_library(none, &cp);
    CHECK(lib.size() == 4);
    const gh::LibPart* fl = lib_find(lib, "red_line_tire_fl");
    const gh::LibPart* br = lib_find(lib, "red_line_tire_br");
    CHECK(fl && br);
    if (!fl || !br) return;
    CHECK(fl->name == "Front Left Red-line Tire" && fl->spot == "wheel_fl" && fl->mesh == "^fltyre_red_line_tire");
    CHECK(br->name == "Back Right Red-line Tire" && br->spot == "wheel_br" && br->mesh == "^brtyre_red_line_tire");
    CHECK(fl->sizes && fl->stripe == "redline" && fl->tire.is_object() && fl->tire_set == "red_line_tire" && !fl->uniform);
    // the two sides face out: the left tire's rings on its left (-z), the right's on its right
    gh::Model ml, mr;
    CHECK(gh::load_lib_mesh(cp, *fl, ml, err) && gh::load_lib_mesh(cp, *br, mr, err));
    auto ring_z = [](const gh::Model& m) {  // the middle of the colored rings (every draw part after the rubber)
        float z = 0; int n = 0;
        for (size_t k = 1; k < m.parts.size(); ++k)
            for (uint32_t i = m.parts[k].first; i < m.parts[k].first + m.parts[k].count; ++i) { z += m.vertices[i].pos[2]; ++n; }
        return n ? z / float(n) : 0.0f;
    };
    CHECK(ml.parts.size() >= 2 && ring_z(ml) < 0 && ring_z(mr) > 0);
    // opened again: the tire maker's tire (not shapes), and saving again keeps the same four parts
    gh::ModelDoc d;
    d.name = fl->name;
    mc.start_part(*fl, d);
    CHECK(mc.doc.name == "Red-line Tire" && mc.part.tire_set == "red_line_tire" && !mc.doc.pieces.empty());
    CHECK(mc.save_to_library(custom, err));
    cp.open(custom);
    CHECK(gh::list_library(none, &cp).size() == 4);
    if (!have_pack) return;
    CHECK(fl->needs == lib_find(mc.tire_templates, "front_left_tyre_whitewall")->needs);
    CHECK(fl->blocked_by == std::vector<std::string>{"Front Left Whitewall Tire"});
    // fitted to the Mustang: a tire to the game (sizes, its stripe), at the front left wheel
    gh::CarDef merged;
    gh::VehicleMounts mu;
    CHECK(gh::load_merged_cardef(pack, nullptr, "Mustang", merged, err) && gh::load_mounts(pack, nullptr, "Mustang", mu));
    const gh::FitResult r = gh::fit_part(*fl, ml, merged, mu);
    if (!r.ok) std::printf("  tire fit: %s\n", r.why.c_str());
    CHECK(r.ok && r.part.sizes && r.part.stripe == "redline" && r.part.mesh == "^fltyre_red_line_tire" && r.part.region == gh::Region::running_gear);
}
