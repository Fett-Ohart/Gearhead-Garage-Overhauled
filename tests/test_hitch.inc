// Enhanced hitching (H1, src/hitch.h): who can tow what, the pair in the lot, the save round trip.
#include "hitch.h"

namespace {
gh::CarDef hitch_def(const std::string& kind, const std::string& folder, const std::string& cls = "") {
    gh::CarDef d;
    d.kind_id = kind;
    d.folder = folder;
    d.cls = cls;
    return d;
}
}  // namespace

TEST(hitch_who_can_tow_what) {
    const gh::CarDef pickup = hitch_def("car", "F350", "work");
    const gh::CarDef coupe = hitch_def("car", "Mustang", "sports");
    const gh::CarDef rig = hitch_def("rig", "peterbilt_379");
    const gh::CarDef rv = hitch_def("rv", "winnebago_brave");
    const gh::CarDef teardrop = hitch_def("camper", "teardrop_1947");
    const gh::CarDef airstream = hitch_def("camper", "airstream_sovereign");
    const gh::CarDef fifth = hitch_def("camper", "fifth_wheel");
    const gh::CarDef truck_camper = hitch_def("camper", "truck_camper");
    const gh::CarDef van = hitch_def("semi_trailer", "wabash_dry_van");
    CHECK(gh::can_pull(pickup) && gh::can_pull(rig) && gh::can_pull(rv) && !gh::can_pull(coupe));
    CHECK(gh::is_towable(teardrop) && gh::is_towable(van) && !gh::is_towable(truck_camper) && !gh::is_towable(pickup));
    CHECK(gh::can_tow(pickup, airstream).ok && gh::can_tow(pickup, fifth).ok && gh::can_tow(pickup, teardrop).ok);
    CHECK(!gh::can_tow(coupe, teardrop).ok);
    CHECK(gh::can_tow(rv, teardrop).ok && !gh::can_tow(rv, airstream).ok && !gh::can_tow(rv, fifth).ok);
    CHECK(gh::can_tow(rig, van).ok && !gh::can_tow(rig, teardrop).ok && !gh::can_tow(pickup, van).ok);
    CHECK(!gh::can_tow(pickup, truck_camper).ok && !gh::can_tow(pickup, truck_camper).why.empty());
    CHECK(gh::is_yard_vehicle(rig) && gh::is_yard_vehicle(van) && !gh::is_yard_vehicle(rv) && !gh::is_yard_vehicle(teardrop));
    CHECK(gh::fits_line(van) == "Fits: any semi tractor" && gh::fits_line(fifth) == "Fits: pickups" &&
          gh::fits_line(pickup).empty());
}

TEST(hitch_pair_parks_as_one_and_saves) {
    gh::Mechanic m;
    m.name = "Fett";
    for (int i = 0; i < 3; ++i) {
        gh::OwnedCar c;
        c.car_id = 800 + i;
        c.career_num = i + 1;
        m.cars.push_back(c);
    }
    CHECK(m.lot_cars().size() == 3);
    CHECK(gh::hitch(m, m.cars[0], m.cars[1]));
    CHECK(m.lot_cars().size() == 2);  // the camper rides with the truck
    CHECK(gh::towed_behind(m, m.cars[0]) == &m.cars[1] && gh::towing(m, m.cars[1]) == &m.cars[0]);
    CHECK(!gh::hitch(m, m.cars[0], m.cars[0]));
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->cars.size() == 3 && back->cars[1].towed_by == 1 && back->lot_cars().size() == 2);
    // the truck goes into the workshop: the camper is left parked on its own
    m.cars[0].in_workshop = true;
    CHECK(gh::towed_behind(m, m.cars[0]) == nullptr && m.lot_cars().size() == 2);
    m.cars[0].in_workshop = false;
    gh::unhitch(m, m.cars[1]);
    CHECK(m.cars[1].towed_by == 0 && m.lot_cars().size() == 3);
    // a customer's car never hitches
    m.cars[2].job_car = true;
    CHECK(!gh::hitch(m, m.cars[0], m.cars[2]));
}
