// Vehicle types as data (src/kinds.*): car and bike built in, more from the pack's kinds/ folder.
#include "kinds.h"
#include "audio.h"
#include "cardef.h"
#include "partlib.h"
#include "modeler.h"
#include "jobgen.h"
#include "bikestand.h"
#include "career.h"
#include "achievements.h"
#include "mechanic.h"

namespace {
gh::KindProfile atv_profile() {
    gh::KindProfile k;
    std::string err;
    gh::kind_profile_from_json({{"id", "atv"}, {"label", "ATV"}, {"noun", "quad"}, {"share", 0.1}, {"tires", "atv"},
                                {"labor", {1.5, 1.5, 1.5, 1.5, 1.5}}, {"size", "small"}, {"length", 130}},
                               k, err);
    return k;
}
}  // namespace

TEST(kinds_builtin_match_old_values) {
    gh::reset_kind_profiles();
    const auto& car = gh::kind_profile("car");
    const auto& bike = gh::kind_profile("bike");
    CHECK(car.id == "car" && car.lean == 0 && car.share == 0 && car.labor[4] == 1.0f);
    CHECK(bike.base == gh::VehicleKind::bike && bike.lean == 0.14f && bike.share == 0.25f);
    CHECK(bike.labor[0] == 1.0f && bike.labor[4] == 1.0f);  // economy I2: labor pays by part and bolt for every type
    CHECK(bike.parts[0] == gh::kBikeParts[0] && bike.bolts[1] == gh::kBikeBolts[1]);
    CHECK(gh::bike_labour(4) == 1.0f);
    CHECK(gh::kind_profile("nonsense").id == "car");
    CHECK(gh::kind_profile("").id == "car");
    CHECK(gh::vehicle_kind_from("bike") == gh::VehicleKind::bike);
    CHECK(gh::vehicle_kind_from("zeppelin") == gh::VehicleKind::car);
}

TEST(kinds_pack_files_match_builtin) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);
    for (const char* id : {"car", "bike"}) {
        const gh::KindProfile k = gh::kind_profile(id);  // a copy: reset_kind_profiles drops the loaded ones
        gh::reset_kind_profiles();
        nlohmann::json built = gh::kind_profile_to_json(gh::kind_profile(id));
        gh::load_kind_profiles(p);
        nlohmann::json loaded = gh::kind_profile_to_json(k);
        loaded.erase("standard");   // the standard parts list is pack data only (data/kinds "standard", kitcheck)
        CHECK(loaded == built);
    }
    gh::reset_kind_profiles();
}

TEST(kinds_trailer_hitch_moves_decals) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);
    const gh::KindProfile& t = gh::kind_profile("trailer");
    CHECK(t.id == "trailer" && !t.engine && t.hitch && t.share == 0);
    // the trailer starter: a hitch, wheels on the ground, no engine asked for
    gh::ModelDoc d = gh::starter_for_kind(p, "trailer");
    CHECK(d.kind == "trailer");
    bool hitch = false;
    for (const auto& pc : d.pieces) hitch |= pc.hitch;
    CHECK(hitch);
    for (const auto& is : gh::check_model(d)) {
        CHECK(is.text.find("engine block") == std::string::npos && is.text.find("starter") == std::string::npos);
        CHECK(is.text.find("No hitch") == std::string::npos && is.text.find("No wheels") == std::string::npos);
    }
    for (auto& pc : d.pieces) pc.hitch = false;
    bool warned = false;
    for (const auto& is : gh::check_model(d)) warned |= is.text.find("No hitch") != std::string::npos;
    CHECK(warned);
    // moving parts: a hood lifts at the front, a door swings out to its own side
    gh::ModelDoc car = gh::starter_model();
    car.pieces[1].moves = 1;  // the roof as a "hood"
    car.pieces[1].part = "Hood";
    auto mv = gh::node_moves(car);
    CHECK(mv.size() == 1 && mv[0].node == gh::piece_node(car.pieces[1]));
    const gh::Vec3 front{car.pieces[1].pos.x + car.pieces[1].size.x / 2, car.pieces[1].pos.y + car.pieces[1].size.y / 2, 0};
    CHECK(gh::node_move_matrix(mv[0], 1).point(front).y > front.y + 20);
    CHECK(std::abs(gh::node_move_matrix(mv[0], 0).point(front).y - front.y) < 0.01f);
    gh::MPiece door = gh::new_piece(gh::Shape::box, car);
    door.size = {80, 40, 4};
    door.pos = {20, 0, 66};
    door.moves = 2;
    car.pieces.push_back(door);
    for (const auto& m : gh::node_moves(car))
        if (m.node == gh::piece_node(door)) {
            const gh::Vec3 back{door.pos.x - 40, door.pos.y, door.pos.z};
            CHECK(gh::node_move_matrix(m, 1).point(back).z > back.z + 20);  // out to the left (+z)
        }
    // they reach car.json, with the hitch, decal spots and engine; a remake that drops them drops them there too
    car.pieces[0].decal = true;
    car.pieces[0].hitch = true;
    car.engine = "v8";
    const auto dir = std::filesystem::temp_directory_path() / "gh_kinds_extra";
    std::filesystem::remove_all(dir);
    std::string err;
    CHECK(gh::write_model_car(car, gh::u8str(dir), "movers", 1500, err));
    gh::AssetPack made;
    made.open(gh::u8str(dir));
    gh::CarDef def;
    CHECK(gh::load_cardef(made, "movers", def, err));
    CHECK(def.moves.size() == 2 && def.has_hitch && def.decal_spots.size() == 1);
    CHECK(gh::decal_spot_ok(def, def.decal_spots[0]) && !gh::decal_spot_ok(def, "$nothing"));
    for (auto& pc : car.pieces) { pc.moves = 0; pc.decal = false; pc.hitch = false; }
    CHECK(gh::write_model_car(car, gh::u8str(dir), "movers", 1500, err));
    gh::AssetPack made2;
    made2.open(gh::u8str(dir));
    gh::CarDef def2;
    CHECK(gh::load_cardef(made2, "movers", def2, err));
    CHECK(def2.moves.empty() && !def2.has_hitch && def2.decal_spots.empty());
    CHECK(gh::decal_spot_ok(def2, "$anything"));  // none marked: anywhere
    std::filesystem::remove_all(dir);
    // the json of moves rejects junk
    CHECK(gh::node_moves_from_json(nlohmann::json::parse(R"([{"node":"$a","angle":1},{"angle":2},5])")).size() == 1);
    // engine choice is undoable
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.set_engine("v8");
    CHECK(mc.doc.engine == "v8" && mc.undo() && mc.doc.engine.empty());
    gh::reset_kind_profiles();
}

TEST(kinds_json_round_trip_and_errors) {
    gh::KindProfile k = atv_profile();
    CHECK(k.id == "atv" && k.noun == "quad" && k.base == gh::VehicleKind::car && k.size == gh::SizeClass::small);
    gh::KindProfile back;
    std::string err;
    CHECK(gh::kind_profile_from_json(gh::kind_profile_to_json(k), back, err));
    CHECK(gh::kind_profile_to_json(back) == gh::kind_profile_to_json(k));
    CHECK(!gh::kind_profile_from_json({{"label", "x"}}, back, err));      // no id
    CHECK(!gh::kind_profile_from_json({{"id", "a b"}}, back, err));       // bad id
    CHECK(!gh::kind_profile_from_json(nlohmann::json::array(), back, err));
    // nonsense values are clamped, not trusted
    CHECK(gh::kind_profile_from_json({{"id", "x"}, {"share", 7}, {"length", -5}}, back, err));
    CHECK(back.share == 1.0f && back.length >= 20);
}

TEST(kinds_tab_names) {
    // E1: a type renames the workshop tabs; the pictures come from tools/skins/make_kind_tabs.py
    gh::KindProfile k;
    std::string err;
    CHECK(gh::kind_profile_from_json({{"id", "x"}, {"tabs", {{"engine", "UTILITY"}, {"gear", "RUNNING GEAR"}}}}, k, err));
    CHECK(k.tabs[0] == "UTILITY" && k.tabs[1].empty() && k.tabs[2] == "RUNNING GEAR");
    gh::KindProfile back;
    CHECK(gh::kind_profile_from_json(gh::kind_profile_to_json(k), back, err) && back.tabs == k.tabs);
    CHECK(!gh::kind_profile_to_json(gh::kind_profile("car")).contains("tabs"));  // the car keeps the original words
    CHECK(gh::kind_tab_picture("gear", "Running Gear", true) == "gfx/Gfx24/tabs/gear_running_gear_dn.png");
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);
    CHECK(gh::kind_profile("camper").tabs[0] == "UTILITY" && gh::kind_profile("trailer").tabs[0] == "UTILITY");
    CHECK(gh::kind_profile("rv").tabs[0].empty());  // an RV has an engine
    static const char* slots[3] = {"engine", "body", "gear"};
    for (const char* id : {"camper", "trailer", "rv", "rig", "atv", "kart", "bike", "car"})
        for (int i = 0; i < 3; ++i)
            if (const std::string& w = gh::kind_profile(id).tabs[size_t(i)]; !w.empty())
                for (bool down : {false, true}) {
                    const std::string pic = gh::kind_tab_picture(slots[i], w, down);
                    CHECK(p.exists(pic));
                    for (const char* style : {"steel", "garage", "comic"})
                        CHECK(p.exists(std::string("skins/") + style + "/" + pic));
                }
    gh::reset_kind_profiles();
}

TEST(kinds_with_noun) {
    gh::KindProfile k = atv_profile();
    CHECK(gh::with_noun("Fix the whole car please.", k) == "Fix the whole quad please.");
    CHECK(gh::with_noun("my cart and the cars", k) == "my cart and the cars");  // whole words only
    CHECK(gh::with_noun("Fix the whole car.", gh::kind_profile("car")) == "Fix the whole car.");
    CHECK(gh::with_noun("Your car is ready", k) == "Your car is ready");  // capitalized: left alone
}

TEST(kinds_pick_vehicle_shares) {
    gh::reset_kind_profiles();
    // an ATV type taking 10% next to bikes' 25%
    std::string err;
    gh::KindProfile atv = atv_profile();
    // load it the way a pack would (via a temporary pack folder)
    namespace fs = std::filesystem;
    fs::path dir = fs::temp_directory_path() / "gh_kinds_test";
    fs::remove_all(dir);
    fs::create_directories(dir / "kinds");
    { std::ofstream(dir / "kinds" / "index.json") << R"(["atv"])"; }
    { std::ofstream(dir / "kinds" / "atv.json") << gh::kind_profile_to_json(atv).dump(); }
    { std::ofstream(dir / "MANIFEST.txt") << std::string(64, '0') << "  kinds/index.json\n" << std::string(64, '0') << "  kinds/atv.json\n"; }
    gh::AssetPack p;
    CHECK(p.open(dir.string()));
    gh::load_kind_profiles(p);
    CHECK(gh::kind_profile("atv").label == "ATV");
    std::vector<gh::CarInfo> infos;
    for (int i = 0; i < 10; ++i) infos.push_back({"c" + std::to_string(i), "", i, 0, gh::VehicleKind::car});
    for (int i = 0; i < 10; ++i) infos.push_back({"b" + std::to_string(i), "", 500 + i, 0, gh::VehicleKind::bike});
    for (int i = 0; i < 3; ++i) infos.push_back({"a" + std::to_string(i), "", 1000 + i, 0, gh::VehicleKind::car, "atv"});
    std::vector<const gh::CarInfo*> pool;
    for (const auto& c : infos) pool.push_back(&c);
    uint32_t seed = 7;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
    int bikes = 0, atvs = 0, cars = 0;
    for (int i = 0; i < 10000; ++i) {
        const std::string k = gh::kind_key(*gh::pick_vehicle(pool, rnd(), rnd()));
        bikes += k == "bike"; atvs += k == "atv"; cars += k == "car";
    }
    CHECK(bikes > 2200 && bikes < 2800);
    CHECK(atvs > 750 && atvs < 1250);
    CHECK(cars > 6200 && cars < 6800);
    // labor from the type
    CHECK(gh::kind_profile("atv").labor[2] == 1.5f);
    // a starter for it: the car starter set to its type
    gh::ModelDoc d = gh::starter_for_kind(p, "atv");
    CHECK(d.kind == "atv" && !d.pieces.empty() && d.name == "My ATV");
    nlohmann::json j = gh::model_to_json(d);
    CHECK(j.value("kind", std::string()) == "atv");
    gh::ModelDoc back;
    CHECK(gh::model_from_json(j, back, err) && back.kind == "atv");
    gh::reset_kind_profiles();
    CHECK(gh::model_from_json(j, back, err) && back.kind == "car");  // type not installed: reads as a car
    fs::remove_all(dir);
}

TEST(kinds_parts_and_tyres_never_cross) {
    gh::reset_kind_profiles();
    gh::LibPart tire;
    tire.name = "Whitewall Tire";
    tire.spot = "wheel_lf";
    tire.fits = gh::Fits::car;
    gh::LibPart scoop;
    scoop.name = "Hood Scoop";
    scoop.spot = "hood_top";
    gh::LibPart steering;
    steering.name = "Steering Wheel";
    steering.spot = "dash";
    std::string why;
    CHECK(gh::part_fits_kind(tire, "car"));
    CHECK(!gh::part_fits_kind(tire, "bike", &why) && !why.empty());
    CHECK(gh::wheel_part(tire) && !gh::wheel_part(scoop) && !gh::wheel_part(steering));
    // pretend an ATV type is installed: car parts go on, car tires don't
    namespace fs = std::filesystem;
    fs::path dir = fs::temp_directory_path() / "gh_kinds_test2";
    fs::remove_all(dir);
    fs::create_directories(dir / "kinds");
    { std::ofstream(dir / "kinds" / "index.json") << R"(["atv"])"; }
    { std::ofstream(dir / "kinds" / "atv.json") << gh::kind_profile_to_json(atv_profile()).dump(); }
    { std::ofstream(dir / "MANIFEST.txt") << std::string(64, '0') << "  kinds/index.json\n" << std::string(64, '0') << "  kinds/atv.json\n"; }
    gh::AssetPack p;
    CHECK(p.open(dir.string()));
    gh::load_kind_profiles(p);
    CHECK(gh::part_fits_kind(scoop, "atv"));
    CHECK(gh::part_fits_kind(steering, "atv"));
    CHECK(!gh::part_fits_kind(tire, "atv", &why) && why.find("quad") != std::string::npos);
    gh::LibPart only_atv = scoop;
    only_atv.kinds = {"atv"};
    only_atv.id = "atv_scoop";
    CHECK(gh::part_fits_kind(only_atv, "atv") && !gh::part_fits_kind(only_atv, "car"));
    // kinds survive the library file
    gh::LibPart back;
    CHECK(gh::lib_part_from_json(gh::lib_part_to_json(only_atv), back, why) && back.kinds == only_atv.kinds);
    gh::reset_kind_profiles();
    fs::remove_all(dir);
}

TEST(kinds_offroad_types_and_starters) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);
    const gh::KindProfile atv = gh::kind_profile("atv");
    const gh::KindProfile kart = gh::kind_profile("kart");
    CHECK(atv.id == "atv" && atv.base == gh::VehicleKind::car && atv.lean == 0 && atv.tires == "atv");
    CHECK(atv.id_first == 650 && atv.id_last == 699 && atv.size == gh::SizeClass::small);
    CHECK(atv.starters.size() == 2 && atv.starters[1].first == "Side-by-side");
    CHECK(kart.id == "kart" && kart.tires == "kart" && kart.id_first == 700 && kart.starters.size() == 1);
    CHECK(gh::kind_profile("bike").starters.size() == 1);
    // ids never overlap: car 0-499, bike 500-599, trailer 600-649, ATV 650-699, kart 700-749
    std::vector<std::pair<int, int>> r;
    for (const auto& k : gh::kind_profiles()) r.push_back({k.id_first, k.id_last});
    std::sort(r.begin(), r.end());
    for (size_t i = 1; i < r.size(); ++i) CHECK(r[i].first > r[i - 1].second);
    // round trip keeps the starters
    gh::KindProfile back;
    std::string err;
    CHECK(gh::kind_profile_from_json(gh::kind_profile_to_json(atv), back, err) && back.starters == atv.starters);
    // each starter row opens its own model, named after the starter, of that type
    for (size_t n = 0; n < atv.starters.size(); ++n) {
        const gh::ModelDoc d = gh::starter_for_kind(p, "atv#" + std::to_string(n));
        CHECK(d.kind == "atv" && d.name == "My " + atv.starters[n].first && !d.pieces.empty());
    }
    const gh::ModelDoc k0 = gh::starter_for_kind(p, "kart#0");
    CHECK(k0.kind == "kart" && !k0.pieces.empty());
    const gh::ModelDoc mb = gh::starter_for_kind(p, "bike#0");
    CHECK(mb.kind == "bike" && mb.name == "My Minibike" && !mb.pieces.empty());
    // a bad row number falls back to the type's plain starter
    CHECK(gh::starter_for_kind(p, "kart#9").kind == "kart");
    // ATV and kart tires never fit cars, bikes or each other
    gh::LibPart tire;
    tire.name = "Front Tire";
    tire.kinds = {"atv"};
    CHECK(gh::part_fits_kind(tire, "atv", nullptr) && !gh::part_fits_kind(tire, "kart", nullptr) &&
          !gh::part_fits_kind(tire, "car", nullptr) && !gh::part_fits_kind(tire, "bike", nullptr));
    gh::LibPart car_tyre;
    car_tyre.name = "Tire";
    CHECK(!gh::part_fits_kind(car_tyre, "atv", nullptr) && !gh::part_fits_kind(car_tyre, "kart", nullptr));
    // customer text: "the whole machine", "your kart"
    CHECK(gh::with_noun("Fix the whole car.", atv) == "Fix the whole machine.");
    CHECK(gh::with_noun("Is your car ready?", kart) == "Is your kart ready?");
    gh::reset_kind_profiles();
}

TEST(kinds_kart_stand_and_offroad_lines) {
    const gh::Model st = gh::make_kart_stand({-50, -41.15f, -30}, {50, -10, 30}, -41.15f);
    CHECK(!st.vertices.empty() && std::fabs(st.max.y - (-41.15f + gh::kKartStandLift)) < 0.01f && st.min.y >= -41.16f);
    CHECK(st.max.x < 50 && st.min.x > -50);  // under the kart, not sticking out past it
    auto r = [] { return 0.2f; };
    CHECK(gh::offroad_upgrade_line("Winch", "machine", r).find("stuck") != std::string::npos);
    CHECK(gh::offroad_upgrade_line("Snow Plow", "machine", r).find("Winter") != std::string::npos);
    CHECK(gh::offroad_upgrade_line("Racing Slicks", "kart", r).find("race") != std::string::npos);
    CHECK(gh::offroad_upgrade_line("Fuzzy Dice", "kart", r).find("Fuzzy Dice") != std::string::npos);
}

TEST(kinds_offroad_lineup_shipped) {
    gh::AssetPack p;
    if (!p.open(assets_dir()) || !p.exists("cars/honda_rancher_420/car.json")) { std::puts("skip: no off-road pack"); return; }
    gh::load_kind_profiles(p);
    int atv = 0, kart = 0, mini = 0, buggy = 0, official = 0;
    for (const auto& ci : gh::list_cars(p)) {
        const bool off = gh::offroad_vehicle(ci);
        if (!off) {
            if (gh::original_vehicle(ci)) { ++official; CHECK(!gh::enhanced_only(ci)); }  // the 13 shipped originals (Santa is 1225)
            continue;
        }
        CHECK(gh::enhanced_only(ci));  // every off-road machine is Enhanced only (buggies by their flag)
        const std::string k = gh::kind_key(ci);
        atv += k == "atv"; kart += k == "kart"; mini += k == "bike"; buggy += k == "car";
        gh::CarDef d;
        std::string err;
        CHECK(gh::load_cardef(p, ci.folder, d, err));
        if (k == "car") CHECK(d.enhanced && ci.enhanced && gh::buggy_id(d.id));
        std::set<std::string> names;
        int stock = 0, custom = 0;
        for (const auto& pd : d.parts) {
            CHECK(names.insert(pd.name).second);  // one part, one name (a part split over two modes would show twice)
            CHECK(pd.cost_max >= pd.cost_min && pd.cost_min > 0);
            (pd.custom ? custom : stock) += 1;
        }
        CHECK(custom >= 6);  // the plan's upgrades
        CHECK(stock >= 20 && stock <= 75);
        auto j = p.load_json("cars/" + ci.folder + "/car.json");
        CHECK(j && !j->value("engine", std::string()).empty());
    }
    CHECK(atv == 13 && kart == 5 && mini == 5 && buggy == 5 && official == 13);
    // Chapter 4 and its special customers load with them
    std::vector<gh::Job> jobs;
    std::string err;
    CHECK(gh::load_story(p, gh::list_cars(p), jobs, err));
    int ch4 = 0, specials = 0;
    for (const auto& jb : jobs) {
        ch4 += gh::chapter4_job(jb.id);
        specials += jb.special && jb.id >= 250 && jb.id <= 254;
    }
    CHECK(ch4 == 12 && specials == 5);
    gh::reset_kind_profiles();
}

TEST(decals_open_to_every_vehicle_type) {
    // Fett's rule: a decal made for one type goes on every other type where it fits. The catalog takes no vehicle,
    // so every decal is offered for every vehicle; each shipped type must have somewhere to put one.
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);
    const auto all = gh::load_decals(p);
    const auto sale = gh::decals_on_sale(all, {}, true);
    int offroad = 0;
    for (const auto& d : all) offroad += d.section == "offroad" && d.unlock.empty();
    CHECK(offroad >= 58);
    CHECK(sale.size() > 300);
    for (const char* folder : {"Mustang", "honda_cb750", "honda_rancher_420", "polaris_rzr_800", "manco_dingo", "honda_z50_monkey", "meyers_manx"}) {
        gh::CarDef d; std::string err;
        if (!gh::load_cardef(p, folder, d, err)) { CHECK(false); continue; }
        bool spot = false;
        for (const auto& pt : d.parts) spot = spot || gh::decal_spot_ok(d, pt.mesh);
        if (!spot) SDL_Log("no decal spot on %s", folder);
        CHECK(spot);
    }
    gh::reset_kind_profiles();
}

TEST(offroad_factory_colours) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::CarDef d; std::string err;
    CHECK(gh::load_cardef(p, "kawasaki_brute_force_750", d, err));
    CHECK(!d.factory_colors.empty() && d.factory_colors[0] == 21);
    int factory = 0;
    for (int i = 0; i < 400; ++i) {
        const size_t c = gh::pick_arrival_paint(d.factory_colors, 27, float(i % 100) / 100.0f, float(i % 37) / 37.0f);
        CHECK(c < 27);
        factory += std::find(d.factory_colors.begin(), d.factory_colors.end(), int(c)) != d.factory_colors.end();
    }
    CHECK(factory >= 280 && factory < 400);  // 3 in 4 factory, the rest any color
    CHECK(gh::pick_arrival_paint({}, 27, 0.1f, 0.5f) == gh::pick_paint(27, 0.5f));
}

TEST(rig_sounds_and_catalog_upgrades_installed) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    for (const char* stem : {"air_brake", "air_dryer", "air_horn", "screen_door", "jack_crank", "propane"})
        CHECK(!gh::sound_takes(p, "rig", stem).empty());
    // every semi, camper and RV ships catalog upgrades that score, and inside upgrades count for comfort
    struct Want { const char* folder; const char* part; bool inside; };
    for (const Want& w : {Want{"peterbilt_379", "Chrome Front Bumper", false}, Want{"peterbilt_379", "Air-Ride Seats", true},
                          Want{"airstream_bambi", "Wood Cabinets", true}, Want{"gas_class_a", "Satellite Dish", false}}) {
        gh::CarDef d;
        std::string err;
        if (!gh::load_cardef(p, w.folder, d, err)) { CHECK(false); continue; }
        const gh::PartDef* up = nullptr;
        for (const auto& pd : d.parts) if (pd.name == w.part) up = &pd;
        CHECK(up && up->custom && up->has_perf);
        if (up && !d.interior.empty()) CHECK(d.is_interior(up->mesh) == w.inside);
    }
}

TEST(rig_and_camper_customer_words) {
    gh::JobRandom lo = [] { return 0.1f; }, hi = [] { return 0.9f; };
    CHECK(gh::kind_words("My car is a mess. Cars, carpet and scar stay.", "rig", lo) == "My truck is a mess. Cars, carpet and scar stay.");
    CHECK(gh::kind_words("Car trouble.", "camper", hi) == "Trailer trouble.");
    CHECK(gh::kind_words("the car", "rv", lo) == "the RV" && gh::kind_words("the car", "car", lo) == "the car");
    CHECK(gh::kind_words("Fix my car.", "tractor", lo) == "Fix my tractor." && gh::kind_words("Car trouble.", "tractor", hi) == "Machine trouble.");
    CHECK(gh::kind_words("Fix my car.", "semi_trailer", hi) == "Fix my trailer.");
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::CommentBook book;
    CHECK(gh::load_comments(p, book));
    for (const char* g : {"rig", "camper", "trailer"}) {
        CHECK(book.kind_symptom.count(g) && book.kind_symptom[g].count("Engine") && book.kind_symptom[g].count("RGear"));
        CHECK(book.kind_cause.count(g) && !book.kind_cause[g].empty());
    }
}

TEST(standard_parts_check) {
    nlohmann::json j = {{"id", "testkind"}, {"standard", {{"min_upgrades", 2},
        {"stock", {{"Radiator", "radiator"}, {"Battery", "battery", "battery"}, {"Brakes", "brake|rotor"}}},
        {"upgrades", {{"Exhaust upgrade", "header|side pipe", "headers"}}}}}};
    gh::KindProfile k;
    std::string why;
    CHECK(gh::kind_profile_from_json(j, k, why));
    CHECK(k.standard.min_upgrades == 2 && k.standard.stock.size() == 3 && k.standard.upgrades.size() == 1);
    CHECK(k.standard.stock[1].lib == "battery");
    gh::KindProfile back;
    CHECK(gh::kind_profile_from_json(gh::kind_profile_to_json(k), back, why) && back.standard.stock.size() == 3);
    // a stock row needs a stock part; an upgrade row an aftermarket one; distinct upgrades lose their side words
    std::vector<std::pair<std::string, bool>> parts = {{"Performance Radiator", true}, {"Front Left Brake", false},
                                                        {"Left Side Pipe", true}, {"Right Side Pipe", true}};
    gh::StandardResult r = gh::check_standard(k.standard, parts);
    CHECK(r.missing_stock.size() == 2);  // radiator (only an aftermarket one) and battery
    CHECK(r.missing_upgrades.empty());
    CHECK(r.upgrades == 2 && r.min_upgrades == 2);  // performance radiator + side pipe
    CHECK(!r.ok() && gh::standard_summary(r).find("Radiator, Battery") != std::string::npos);
    r = gh::check_standard(k.standard, parts, {{"Radiator", "air-cooled"}, {"Battery", "kick start"}});
    CHECK(r.ok() && gh::standard_summary(r).empty());
    CHECK(gh::check_standard(k.standard, {{"x", false}}, {}).missing_stock.size() == 3);
    gh::StandardKit bad;
    bad.stock.push_back({"Odd", "(unclosed", ""});
    CHECK(gh::check_standard(bad, {{"An (Unclosed Thing", false}}).missing_stock.empty());  // a bad pattern: plain match
}

// Chapter 5 "Big Rigs": every job on a semi, camper or RV, it waits for Chapter 3, its specials wait for the opening,
// and opening it is kept in the save.
TEST(chapter_five_big_rigs) {
    gh::AssetPack p;
    if (!p.open(assets_dir()) || !p.exists("story/chapter5.json") || !p.exists("cars/peterbilt_351/car.json")) return;
    const auto cars = gh::list_cars(p);
    std::vector<gh::Job> story;
    std::string err;
    CHECK(gh::load_story(p, cars, story, err));
    int ch5 = 0, specials = 0;
    for (const auto& j : story) {
        if (!gh::chapter5_job(j.id) && !gh::chapter5_special(j.id)) continue;
        ch5 += gh::chapter5_job(j.id);
        specials += gh::chapter5_special(j.id) && j.special;
        const gh::CarInfo* ci = gh::find_car(cars, j.car_id);
        CHECK(ci && gh::shipped_rig_id(ci->id));
        if (!j.reward_vehicle.empty()) CHECK(j.reward_vehicle == "peterbilt_351");
    }
    CHECK(ch5 == gh::kChapter5Last - gh::kChapter5First + 1);
    CHECK(specials == 5);
    gh::Mechanic m;
    m.skill = 4;
    for (const auto& j : story) if (j.id < gh::kChapter3First && !j.special) m.set_job_done(j.id);
    const gh::Job* next = gh::story_next(story, m, cars, true, false);
    CHECK(next && !gh::chapter5_job(next->id));  // Chapter 3 first
    for (const auto& j : story) if (j.id < gh::kChapter5First && !j.special) m.set_job_done(j.id);
    int gate = -1;
    CHECK(!gh::story_next(story, m, cars, true, false, &gate) && gate == gh::kHeavyBayGate);  // shop growth G4: a Heavy Bay first
    m.unlocks.push_back("equip:heavy_bay");
    next = gh::story_next(story, m, cars, true, false);
    CHECK(next && next->id == gh::kChapter5First);
    CHECK(!gh::story_next(story, m, cars, false, false));  // Original: no Chapter 5
    // its special customers only come once the chapter is open
    for (const auto& j : story) if (j.special && !gh::chapter5_special(j.id)) m.set_job_done(j.id);
    CHECK(gh::pick_special(story, m, cars, 0.5f) == nullptr);
    m.chapter5_opened = true;
    const gh::Job* sp = gh::pick_special(story, m, cars, 0.5f);
    CHECK(sp && gh::chapter5_special(sp->id));
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->chapter5_opened);
    // its badges
    CHECK(!gh::badge_earned(m, "king_of_the_road"));
    m.set_job_done(gh::kChapter5First);
    gh::BadgeFacts f;
    gh::award_badges(m, f, "x");
    CHECK(gh::badge_earned(m, "breaker_one_nine") && !gh::badge_earned(m, "king_of_the_road"));
    for (int id = gh::kChapter5First; id <= gh::kChapter5Last; ++id) m.set_job_done(id);
    gh::award_badges(m, f, "x");
    CHECK(gh::badge_earned(m, "king_of_the_road") && gh::badge_earned(m, "best_of_show"));
}

// Road Trip jobs: camper and RV customers often want it back by a time, in their own road trip words.
TEST(camper_road_trip_deadlines) {
    gh::AssetPack p;
    if (!p.open(assets_dir()) || !p.exists("cars/airstream_bambi/car.json")) return;
    gh::CommentBook book;
    CHECK(gh::load_comments(p, book));
    const auto decals = gh::load_decals(p);
    uint32_t seed = 5;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
    int trips = 0, jobs = 0;
    for (const char* folder : {"airstream_bambi", "winnebago_minnie_winnie"}) {
        gh::CarDef def;
        std::string err;
        CHECK(gh::load_cardef(p, folder, def, err));
        for (int n = 0; n < 40; ++n) {
            auto j = gh::make_random_job(book, def, rnd, {4, true, true, true});
            if (!j) continue;
            gh::add_extras(*j, def, decals, 4, rnd);
            ++jobs;
            for (const auto& e : j->extras) trips += e.kind == gh::Job::Extra::deadline;
            const std::string r = j->request();
            if (r.find("road trip") != std::string::npos || r.find("campground") != std::string::npos) CHECK(r.find("minutes") != std::string::npos);
        }
    }
    CHECK(jobs > 0 && trips * 5 >= jobs);  // about one job in three or more
}

TEST(kinds_tractor_type_and_starters) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);
    const gh::KindProfile t = gh::kind_profile("tractor");
    CHECK(t.id == "tractor" && t.base == gh::VehicleKind::car && t.lean == 0 && t.tires == "tractor" && t.engine);
    CHECK(t.id_first == 950 && t.id_last == 999 && t.size == gh::SizeClass::normal && t.share == 0.05f);
    CHECK(t.share_in(4) > 0.1f && t.share_in(10) > 0.1f && t.share_in(1) < 0.05f && t.share_in(0) == t.share);  // F2 seasons
    CHECK(t.starters.size() == 4 && t.starters[0].first == "Row-crop" && t.starters[3].first == "Puller");
    CHECK(!t.standard.empty() && t.standard.min_upgrades == 8);
    for (size_t n = 0; n < t.starters.size(); ++n) {
        const gh::ModelDoc d = gh::starter_for_kind(p, "tractor#" + std::to_string(n));
        CHECK(d.kind == "tractor" && d.name == "My " + t.starters[n].first && d.pieces.size() > 150);
    }
    // tractor tires never fit cars, and car tires never fit tractors
    gh::LibPart tire;
    tire.name = "Left Rear Tire";
    tire.kinds = {"tractor"};
    CHECK(gh::part_fits_kind(tire, "tractor", nullptr) && !gh::part_fits_kind(tire, "car", nullptr) &&
          !gh::part_fits_kind(tire, "atv", nullptr));
    gh::LibPart car_tyre;
    car_tyre.name = "Tire";
    CHECK(!gh::part_fits_kind(car_tyre, "tractor", nullptr));
    CHECK(gh::with_noun("Fix the whole car.", t) == "Fix the whole tractor.");
    gh::reset_kind_profiles();
}

TEST(kinds_share_by_month_moves_the_pick) {
    gh::KindProfile k;
    k.id = "tractor"; k.share = 0.05f;
    k.share_by_month = {0.02f, 0.02f, 0.12f, 0.125f, 0.12f, 0.06f, 0.05f, 0.06f, 0.12f, 0.125f, 0.08f, 0.03f};
    gh::set_kind_profile_for_tests(k);
    std::vector<gh::CarInfo> cars(2);
    cars[0].id = 1; cars[0].folder = "car";
    cars[1].id = 950; cars[1].folder = "tractor"; cars[1].kind_id = "tractor";
    std::vector<const gh::CarInfo*> pool = {&cars[0], &cars[1]};
    gh::set_pick_month(4);  // April: planting, 1 in 8
    CHECK(gh::pick_vehicle(pool, 0.10f, 0.5f)->id == 950);
    gh::set_pick_month(1);  // January: quiet
    CHECK(gh::pick_vehicle(pool, 0.10f, 0.5f)->id == 1 && gh::pick_vehicle(pool, 0.01f, 0.5f)->id == 950);
    gh::set_pick_month(0);  // unknown: the plain share
    CHECK(gh::pick_vehicle(pool, 0.04f, 0.5f)->id == 950 && gh::pick_vehicle(pool, 0.06f, 0.5f)->id == 1);
    gh::reset_kind_profiles();
}

TEST(kinds_campground_season) {  // semis big-ideas G1: campers and RVs busy in summer, few in winter; semis all year
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);
    for (const char* id : {"camper", "rv"}) {
        const gh::KindProfile& k = gh::kind_profile(id);
        CHECK(k.share_by_month.size() == 12 && k.share_in(7) > 3 * k.share_in(1) && k.share_in(12) < k.share);
    }
    CHECK(gh::kind_profile("rig").share_by_month.empty());
    gh::reset_kind_profiles();
}
