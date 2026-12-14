#include "truckyard.h"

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
    auto back2 = gh::Mechanic::from_json(mech.to_json());
    CHECK(back2 && back2->truck_bays == 8);
}
