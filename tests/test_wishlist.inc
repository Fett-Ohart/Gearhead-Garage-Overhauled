// Enhanced parts wishlist (wishlist.h): star and unstar, the cap, finds in the yard, StoreRoom and on a car,
// each find told once, and the save round trip.
#include "wishlist.h"

TEST(wishlist_stars_finds_and_save) {
    namespace wl = gh::wishlist;
    gh::Mechanic m;
    CHECK(wl::toggle(m, 37, 160) == 1 && wl::has(m, 37, 160));
    CHECK(wl::toggle(m, 4, 60) == 1 && m.wishlist.size() == 2);
    CHECK(wl::toggle(m, 37, 160) == 0 && !wl::has(m, 37, 160) && m.wishlist.size() == 1);
    CHECK(wl::toggle(m, 37, 160) == 1);
    for (int i = 0; i < wl::kMax; ++i) wl::toggle(m, 500, 1000 + i);
    CHECK(int(m.wishlist.size()) == wl::kMax && wl::toggle(m, 600, 1) == -1);
    m.wishlist.resize(2);
    CHECK(wl::models(m).size() == 2);
    // the yard: a Bronco wreck with the starred part in fair shape, another with a scrap-only one
    gh::YardWreck w;
    w.car_id = 37; w.slot = 7; w.arrived = 3;
    gh::OwnedPart p; p.id = 160; p.car_id = 37; p.condition = 2;
    w.parts.push_back(p);
    gh::YardWreck w2 = w; w2.slot = 1; w2.parts[0].condition = 0;
    m.wrecks = {w, w2};
    auto f = wl::in_yard(m);
    CHECK(f.size() == 1 && f[0].where == 7 && f[0].condition == 2);
    CHECK(wl::place_text(f[0]) == "In the JunkYard, row 2");
    CHECK(wl::fresh(m, f).size() == 1);
    wl::mark_told(m, f[0]);
    CHECK(wl::fresh(m, wl::in_yard(m)).empty());
    m.wrecks[0].arrived = 9;  // a new wreck in that slot is a new find
    CHECK(wl::fresh(m, wl::in_yard(m)).size() == 1);
    // the StoreRoom and a car on the block
    gh::OwnedPart q; q.id = 60; q.car_id = 4; q.condition = 3;
    m.store.push_back({q, 0, "bin", false});
    CHECK(wl::in_store(m).size() == 1 && wl::in_store(m)[0].place == "store");
    CHECK(wl::on_car(m, 4, {{60, 1}, {61, 3}}, "lot1").size() == 1);
    CHECK(wl::on_car(m, 4, {{60, 0}}, "lot2").empty());
    // save round trip
    const nlohmann::json j = m.to_json();
    const auto bo = gh::Mechanic::from_json(j);
    CHECK(bo.has_value());
    if (!bo) return;
    const gh::Mechanic& back = *bo;
    const int bi = wl::find(back, 37, 160);
    CHECK(back.wishlist.size() == 2 && bi == 1 && !back.wishlist[1].told.empty() && wl::has(back, 4, 60));
}
