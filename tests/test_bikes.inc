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

TEST(bike_kit_tube_and_spoked_wheel) {
    gh::ModelDoc d;
    gh::MPiece t = gh::new_piece(gh::Shape::tube, d);
    CHECK(t.path.size() >= 2);
    auto tris = gh::piece_triangles(t);
    size_t n = 0;
    for (const auto& l : tris) n += l.size();
    CHECK(n > 0 && n % 3 == 0);
    gh::MPiece w = gh::new_piece(gh::Shape::wheel, d);
    size_t solid = 0, spoked = 0;
    for (const auto& l : gh::piece_triangles(w)) solid += l.size();
    w.spokes = 36;
    for (const auto& l : gh::piece_triangles(w)) spoked += l.size();
    CHECK(spoked > solid);  // a round tyre, rim and laced spokes
    // a 4 mm cable is allowed
    t.thick = gh::kMinPieceSize;
    n = 0;
    for (const auto& l : gh::piece_triangles(t)) n += l.size();
    CHECK(n > 0);
}

TEST(bike_kit_saves_and_loads) {
    gh::ModelDoc d = gh::starter_bike();
    CHECK(d.kind == "bike");
    CHECK(d.pieces.size() > 60 && d.pieces.size() <= 400);
    bool tube = false, spoked = false;
    for (const auto& p : d.pieces) { tube |= p.shape == gh::Shape::tube; spoked |= p.spokes > 0; }
    CHECK(tube && spoked);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(d), back, err));
    CHECK(back.kind == "bike");
    CHECK(back.pieces.size() == d.pieces.size());
    for (size_t i = 0; i < d.pieces.size() && i < back.pieces.size(); ++i) {
        CHECK(back.pieces[i].path.size() == d.pieces[i].path.size());
        CHECK(back.pieces[i].spokes == d.pieces[i].spokes);
        CHECK(std::abs(back.pieces[i].thick - d.pieces[i].thick) < 1e-3f);
    }
    // stands on the ground: the lowest point of the wheels is the ground
    float lo = 1e9f;
    for (const auto& p : d.pieces)
        if (p.shape == gh::Shape::wheel && p.spokes > 0) lo = std::min(lo, p.pos.y - p.size.y / 2);
    CHECK(std::abs(lo - gh::kGroundY) < 0.5f);
}

TEST(bike_ready_parts_listed_by_kind) {
    int bikes = 0, cars = 0;
    for (const auto& rp : gh::ready_parts()) (rp.bike ? bikes : cars)++;
    CHECK(bikes == int(gh::bike_ready_parts().size()));
    CHECK(bikes >= 15 && cars >= 15);
    gh::ModelCreator mc;
    mc.reset(gh::starter_bike());
    mc.list_ready();
    CHECK(!mc.ready_shown.empty());
    for (int i : mc.ready_shown) CHECK(gh::ready_parts()[size_t(i)].bike);
    mc.reset(gh::starter_model());
    mc.list_ready();
    for (int i : mc.ready_shown) CHECK(!gh::ready_parts()[size_t(i)].bike);
}

TEST(bike_part_prices_and_bolts) {
    auto tyre = gh::suggest_bike_part("Front Tyre", 3);
    CHECK(tyre.matched && tyre.cost_max > tyre.cost_min);
    auto wheel = gh::suggest_bike_part("Front Wheel", 3);
    CHECK(wheel.matched && wheel.bolts >= 1);
    auto primary = gh::suggest_bike_part("Primary Cover", 1);
    CHECK(primary.matched && primary.bolts > wheel.bolts);  // covers have many small screws
    auto odd = gh::suggest_bike_part("Thingamajig", 2);
    CHECK(!odd.matched);
}

TEST(bike_tyre_split_and_engine_saved) {
    gh::ModelDoc d = gh::starter_bike();
    d.engine = "vtwin";
    gh::MPiece w = gh::new_piece(gh::Shape::wheel, d);
    w.spokes = 36;
    size_t both = 0, tyre = 0, rim = 0;
    for (const auto& l : gh::piece_triangles(w)) both += l.size();
    w.tyre = 1;
    for (const auto& l : gh::piece_triangles(w)) tyre += l.size();
    w.tyre = 2;
    for (const auto& l : gh::piece_triangles(w)) rim += l.size();
    CHECK(tyre > 0 && rim > 0 && tyre + rim == both);
    w.spokes = 5;  // cast
    size_t cast = 0;
    for (const auto& l : gh::piece_triangles(w)) cast += l.size();
    CHECK(cast > 0 && cast != rim);
    d.pieces.push_back(w);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(d), back, err));
    CHECK(back.engine == "vtwin" && back.pieces.back().tyre == 2 && back.pieces.back().spokes == 5);
}

TEST(shipped_bikes) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    int bikes = 0;
    for (const auto& ci : gh::list_cars(p)) {
        if (ci.kind != gh::VehicleKind::bike || !gh::shipped_bike_id(ci.id)) continue;
        ++bikes;
        gh::CarDef d;
        std::string err;
        CHECK(gh::load_cardef(p, ci.folder, d, err));
        CHECK(d.kind == gh::VehicleKind::bike && d.id == ci.id);
        int stock_bolts = 0, stock = 0, custom = 0;
        bool front_tyre = false, rear_tyre = false;
        for (const auto& pd : d.parts) {
            CHECK(pd.cost_max >= pd.cost_min && pd.cost_min > 0);
            if (pd.custom) { ++custom; continue; }
            ++stock;
            stock_bolts += int(pd.bolts.size());
            front_tyre |= pd.name == "Front Tyre";
            rear_tyre |= pd.name == "Rear Tyre";
        }
        CHECK(front_tyre && rear_tyre);  // bike tyres are their own parts
        CHECK(stock >= gh::kBikeParts[0] && stock <= gh::kBikeParts[1] + 5);
        CHECK(stock_bolts >= gh::kBikeBolts[0] && stock_bolts <= gh::kBikeBolts[1]);
        CHECK(custom >= 6);  // the approved upgrades
        auto j = p.load_json("cars/" + ci.folder + "/car.json");
        CHECK(j && !j->value("engine", std::string()).empty());
    }
    CHECK(bikes == 0 || bikes >= 4);
}
