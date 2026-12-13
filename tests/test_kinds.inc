// Vehicle types as data (src/kinds.*): car and bike built in, more from the pack's kinds/ folder.
#include "kinds.h"
#include "partlib.h"
#include "modeler.h"
#include "jobgen.h"

namespace {
gh::KindProfile atv_profile() {
    gh::KindProfile k;
    std::string err;
    gh::kind_profile_from_json({{"id", "atv"}, {"label", "ATV"}, {"noun", "quad"}, {"share", 0.1}, {"tyres", "atv"},
                                {"labour", {1.5, 1.5, 1.5, 1.5, 1.5}}, {"size", "small"}, {"length", 130}},
                               k, err);
    return k;
}
}  // namespace

TEST(kinds_builtin_match_old_values) {
    gh::reset_kind_profiles();
    const auto& car = gh::kind_profile("car");
    const auto& bike = gh::kind_profile("bike");
    CHECK(car.id == "car" && car.lean == 0 && car.share == 0 && car.labour[4] == 1.0f);
    CHECK(bike.base == gh::VehicleKind::bike && bike.lean == 0.14f && bike.share == 0.25f);
    CHECK(bike.labour[0] == 1.9f && bike.labour[3] == 2.0f && bike.labour[4] == 2.8f);
    CHECK(bike.parts[0] == gh::kBikeParts[0] && bike.bolts[1] == gh::kBikeBolts[1]);
    CHECK(gh::bike_labour(4) == 2.8f);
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
        const auto& k = gh::kind_profile(id);
        gh::reset_kind_profiles();
        nlohmann::json built = gh::kind_profile_to_json(gh::kind_profile(id));
        gh::load_kind_profiles(p);
        CHECK(gh::kind_profile_to_json(k) == built);
    }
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

TEST(kinds_with_noun) {
    gh::KindProfile k = atv_profile();
    CHECK(gh::with_noun("Fix the whole car please.", k) == "Fix the whole quad please.");
    CHECK(gh::with_noun("my cart and the cars", k) == "my cart and the cars");  // whole words only
    CHECK(gh::with_noun("Fix the whole car.", gh::kind_profile("car")) == "Fix the whole car.");
    CHECK(gh::with_noun("Your car is ready", k) == "Your car is ready");  // capitalised: left alone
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
    // labour from the type
    CHECK(gh::kind_profile("atv").labour[2] == 1.5f);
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
    gh::LibPart tyre;
    tyre.name = "Whitewall Tyre";
    tyre.spot = "wheel_lf";
    tyre.fits = gh::Fits::car;
    gh::LibPart scoop;
    scoop.name = "Hood Scoop";
    scoop.spot = "hood_top";
    gh::LibPart steering;
    steering.name = "Steering Wheel";
    steering.spot = "dash";
    std::string why;
    CHECK(gh::part_fits_kind(tyre, "car"));
    CHECK(!gh::part_fits_kind(tyre, "bike", &why) && !why.empty());
    CHECK(gh::wheel_part(tyre) && !gh::wheel_part(scoop) && !gh::wheel_part(steering));
    // pretend an ATV type is installed: car parts go on, car tyres don't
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
    CHECK(!gh::part_fits_kind(tyre, "atv", &why) && why.find("quad") != std::string::npos);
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
