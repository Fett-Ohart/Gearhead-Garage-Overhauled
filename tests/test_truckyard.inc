#include "truckyard.h"
#include "hitch.h"
#include "mechanic.h"

TEST(truckyard_stalls_scenery_and_cameras) {
    using namespace gh::truckyard;
    // a 400-long tractor, front at model -x: in row A its front reaches the nose line, facing +x
    const gh::Vec3 mn{-200, 0, -80}, mx{200, 250, 80};
    gh::Mat4 a = stall_place(0, 2, mn, mx, 0);
    gh::Vec3 front = a.point({-200, 0, 0}), back = a.point({200, 0, 0});
    CHECK(std::fabs(front.x - kNoseA) < 0.5f && back.x < front.x && std::fabs(front.z - stall_z(2)) < 0.5f);
    CHECK(std::fabs(front.y - kGround) < 0.5f);
    gh::Mat4 b = stall_place(1, 3, mn, mx, 0);
    front = b.point({-200, 0, 0}); back = b.point({200, 0, 0});
    CHECK(std::fabs(front.x - kNoseB) < 0.5f && back.x > front.x);
    // a trailer behind it starts just past the tractor's back
    gh::Mat4 t = behind_place(0, 2, 400, {-500, 0, -78}, {500, 260, 78}, 0, 10);
    CHECK(std::fabs(t.point({-500, 0, 0}).x - (kNoseA - 410)) < 0.5f);
    // player bays stay empty of scenery; the rest is the same every time
    int rigs = 0, sale = 0;
    for (int row = 0; row < 2; ++row)
        for (int k = 0; k < kStalls; ++k) {
            const Scenery s = scenery_at(row, k, 4);
            if (row == 0 && k < 4) CHECK(s.kind == 0);
            CHECK(s.kind == scenery_at(row, k, 4).kind && s.paint == scenery_at(row, k, 4).paint);
            rigs += s.kind ? 1 : 0;
            sale += s.for_sale ? 1 : 0;
        }
    CHECK(rigs >= 8 && sale >= 1);  // a busy yard, with a used rig or two for sale
    // the overview matches the approved mockup's eye, and pulls back once all 10 bays are built
    gh::Camera o = overview(4);
    gh::Vec3 e = o.eye();
    CHECK(std::fabs(e.x - 1150) < 1 && std::fabs(e.y - 620) < 1 && std::fabs(e.z + 700) < 1);
    CHECK(overview(10).distance > o.distance * 1.2f);
    gh::Camera bv = bay_view(3);
    CHECK(std::fabs(glide(o, bv, 1).distance - bv.distance) < 0.01f && std::fabs(glide(o, bv, 0).distance - o.distance) < 0.01f);
    // the dressing builds, with the gold bays
    gh::Model m = make_dressing(6);
    bool bays = false;
    for (const auto& p : m.parts) bays = bays || p.node == "truckyard:bays";
    CHECK(bays && m.textures.size() == 8 && !m.vertices.empty());
    // the save keeps the bays built
    gh::Mechanic mech;
    mech.name = "T";
    mech.truck_bays = 8;
    mech.ty_sold = {{12, 30}};
    auto back2 = gh::Mechanic::from_json(mech.to_json());
    CHECK(back2 && back2->truck_bays == 8 && back2->ty_sold.size() == 1 && back2->ty_sold[0].first == 12 && back2->ty_sold[0].second == 30);
    // a bought used rig's stall stands empty, with no FOR SALE board; a used rig costs a bit under its worth
    for (int row = 0; row < 2; ++row)
        for (int k = 0; k < kStalls; ++k)
            if (scenery_at(row, k, 4).kind) CHECK(scenery_at(row, k, 4, {stall_id(row, k)}).kind == 0);
    CHECK(used_price(10000) == 9000 && used_price(20) == 100);
}

TEST(truckyard_bays_take_rigs_off_the_car_lot) {
    gh::set_yard_car_ids({774, 900});  // a tractor and a trailer
    gh::Mechanic m;
    m.truck_bays = 4;
    auto add = [&](int id, int num) { gh::OwnedCar c; c.car_id = id; c.career_num = num; m.cars.push_back(c); };
    add(1, 1);    // a car: on the lot
    add(774, 2);  // a rig: in bay 1
    add(900, 3);  // a trailer hitched to it: rides behind, no bay of its own
    add(774, 4);  // a second rig: bay 2
    m.cars[2].towed_by = 2;
    CHECK(m.lot_cars().size() == 1 && m.lot_cars()[0]->car_id == 1);
    auto bays = gh::truckyard::bay_cars(m);
    CHECK(bays.size() == 2 && bays[0]->career_num == 2 && bays[1]->career_num == 4);
    CHECK(gh::truckyard::free_bays(m) == 2);
    m.cars[1].in_workshop = true;  // the rig goes in: its trailer stands in a bay of its own
    bays = gh::truckyard::bay_cars(m);
    CHECK(bays.size() == 2 && bays[0]->career_num == 3 && gh::truckyard::free_bays(m) == 2);
    m.truck_bays = 1;  // more vehicles than bays: only the bays' worth show
    CHECK(gh::truckyard::bay_cars(m).size() == 1 && gh::truckyard::free_bays(m) == 0);
    gh::set_yard_car_ids({});
}
