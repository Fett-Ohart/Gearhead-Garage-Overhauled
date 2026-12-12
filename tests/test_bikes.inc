// Motorcycles (Enhanced): car.json "kind", bike save ids, and parts never crossing between models or kinds.
#include "cardef.h"
#include "mechanic.h"

TEST(vehicle_kind_defaults_to_car) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto cars = gh::list_cars(p);
    CHECK(!cars.empty());
    for (const auto& ci : cars) {
        gh::CarDef d;
        std::string err;
        if (!gh::load_cardef(p, ci.folder, d, err)) continue;
        if (d.kind == gh::VehicleKind::car) {
            CHECK(ci.kind == gh::VehicleKind::car);
            CHECK(!gh::shipped_bike_id(d.id));  // 500-599 are kept for shipped bikes
        } else {
            CHECK(ci.kind == gh::VehicleKind::bike);
            CHECK(gh::shipped_bike_id(d.id) || d.id >= 1000);
        }
    }
}

TEST(vehicle_kind_from_json) {
    auto doc = [](const char* kind) {
        nlohmann::json j = {{"name", "Test"}, {"id", 500},
                            {"parts", {{{"record", {{{"tag", 300}, {"value", 1}}, {{"tag", 301}, {"value", "Front Tyre"}}}}}}}};
        if (kind) j["kind"] = kind;
        return j;
    };
    gh::CarDef d;
    std::string err;
    CHECK(gh::cardef_from_json(doc(nullptr), "t", d, err) && d.kind == gh::VehicleKind::car);
    CHECK(gh::cardef_from_json(doc("bike"), "t", d, err) && d.kind == gh::VehicleKind::bike);
    CHECK(gh::cardef_from_json(doc("boat"), "t", d, err) && d.kind == gh::VehicleKind::car);  // unknown: car
    CHECK(std::string(gh::vehicle_kind_name(gh::VehicleKind::bike)) == "bike");
    CHECK(gh::vehicle_kind_from("car") == gh::VehicleKind::car);
}

TEST(bike_parts_stay_with_their_model) {
    // Spare parts are kept per model (PBANK_): a bike's tyre goes in the bike's bank, never a car's, even when
    // the part numbers are the same.
    gh::Mechanic m;
    gh::OwnedPart tyre;
    tyre.id = 1002;
    tyre.car_id = 500;
    m.bank(500).bin.push_back(tyre);
    gh::OwnedPart wheel;
    wheel.id = 1002;
    wheel.car_id = 1;
    m.bank(1).bin.push_back(wheel);
    CHECK(m.bank(500).bin.size() == 1 && m.bank(500).bin[0].car_id == 500);
    CHECK(m.bank(1).bin.size() == 1 && m.bank(1).bin[0].car_id == 1);
    CHECK(&m.bank(500) != &m.bank(1));
}
