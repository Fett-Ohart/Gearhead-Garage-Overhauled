#include "holidaydeco.h"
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

#include "showroom.h"
#include "shopplans.h"

TEST(showroom_platforms_take_cars_off_the_lot) {
    namespace sr = gh::showroom;
    gh::set_yard_car_ids({774});
    gh::Mechanic m;
    auto add = [&](int id, int num) { gh::OwnedCar c; c.car_id = id; c.career_num = num; m.cars.push_back(c); };
    for (int i = 1; i <= 7; ++i) add(1, i);
    add(774, 8);  // a rig: Truck Yard only
    CHECK(!gh::plans::showroom(m));
    CHECK(sr::free_platform(m) == 0);
    CHECK(sr::put_on(m, m.cars[0]) && sr::put_on(m, m.cars[1]));
    CHECK(!sr::put_on(m, m.cars[0]));  // already on show
    CHECK(!sr::put_on(m, m.cars[7]));  // semis stay in the Truck Yard
    CHECK(m.lot_cars().size() == 5);   // the two on show left the lot
    auto on = sr::on_show(m);
    CHECK(on.size() == 2 && on[0].first == 0 && on[0].second->career_num == 1 && on[1].first == 1);
    m.cars[3].towed_by = 3;  // hitched: stays in the lot
    CHECK(!sr::put_on(m, m.cars[3]) && !sr::put_on(m, m.cars[2]));
    m.cars[3].towed_by = 0;
    for (int i = 2; i < 5; ++i) CHECK(sr::put_on(m, m.cars[size_t(i)]));
    CHECK(sr::free_platform(m) == -1 && !sr::put_on(m, m.cars[5]));  // five platforms
    sr::take_off(m, 1);  // platform 0 frees up; the rest keep theirs
    CHECK(sr::free_platform(m) == 0 && sr::is_on_show(m, 2) && !sr::is_on_show(m, 1));
    CHECK(sr::put_on(m, m.cars[5]) && m.show_cars[0] == 6);
    m.cars[1].in_workshop = true;  // into the Workshop: off show
    CHECK(sr::on_show(m).size() == 4 && !sr::is_on_show(m, 2));
    m.cars.erase(m.cars.begin() + 4);  // sold: off show
    CHECK(sr::on_show(m).size() == 3);
    // saved and loaded
    const auto j = m.to_json();
    const auto back = gh::Mechanic::from_json(j);
    CHECK(back && back->show_cars == m.show_cars);
    // the Shop Plans step opens it
    m.unlocks.push_back("equip:showroom");
    CHECK(gh::plans::showroom(m));
    // a car on a platform stands centered on it, on its top, and turns about its center
    const gh::Vec3 mn{-200, 10, -80}, mx{200, 150, 80};
    for (float ang : {0.0f, 1.0f, 2.5f}) {
        const gh::Mat4 p = sr::platform_place(2, mn, mx, 10, ang);
        const gh::Vec3 c = p.point({0, 10, 0}), at = sr::platform_at(2);
        CHECK(std::fabs(c.x - at.x) < 0.5f && std::fabs(c.z - at.z) < 0.5f && std::fabs(c.y - sr::kTop) < 0.5f);
    }
    CHECK(std::fabs(sr::turn_at(0, sr::kTurnSecs) - sr::turn_at(0, 0)) < 0.01f);
    // platforms keep clear of each other
    for (int a = 0; a < sr::kPlatforms; ++a)
        for (int b = a + 1; b < sr::kPlatforms; ++b) CHECK(gh::length(sr::platform_at(a) - sr::platform_at(b)) > 2 * sr::kRadius + 60);
    std::vector<bool> filled(5, true);
    const gh::Model room = sr::make_dressing(filled);
    CHECK(!room.parts.empty() && room.textures.size() == 6);
    gh::set_yard_car_ids({});
}

// Every place's holiday dressing is clean data for the GPU: finite points, normals and uvs, each part's vertex range
// inside the model, whole triangles, real textures (the Truck Yard crashed a Vulkan driver once holiday props were on)
static void check_dressing_clean(const gh::Model& m, const std::string& what) {
    bool finite = true, ranges = true, tris = true, texs = true, empty_tex = false;
    for (const auto& v : m.vertices)
        for (float f : {v.pos[0], v.pos[1], v.pos[2], v.normal[0], v.normal[1], v.normal[2], v.uv[0], v.uv[1]})
            if (!std::isfinite(f) || std::fabs(f) > 1e7f) finite = false;
    for (const auto& p : m.parts) {
        if (uint64_t(p.first) + p.count > m.vertices.size()) ranges = false;
        if (p.count % 3) tris = false;
        if (p.texture >= int(m.textures.size())) texs = false;
    }
    for (const auto& t : m.textures) if (t.width <= 0 || t.height <= 0 || t.rgba.size() < size_t(t.width) * size_t(t.height) * 4) empty_tex = true;
    if (!finite || !ranges || !tris || !texs || empty_tex)
        std::printf("  %s: finite %d ranges %d tris %d textures %d empty texture %d\n", what.c_str(), finite, ranges, tris, texs, empty_tex);
    CHECK(finite && ranges && tris && texs && !empty_tex);
}

TEST(truckyard_holiday_dressing_is_clean_gpu_data) {
    for (const auto& h : gh::holidaydeco::holidays()) {
        check_dressing_clean(gh::truckyard::make_dressing(4, {}, h), "truckyard " + h);
        check_dressing_clean(gh::truckyard::make_dressing(10, {1, 3}, h), "truckyard 10 bays " + h);
    }
    check_dressing_clean(gh::truckyard::make_dressing(4, {}, ""), "truckyard plain");
}
