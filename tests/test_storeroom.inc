// Enhanced StoreRoom (src/storeroom.h): buying and steps, space in quarter spots (tires, big parts, low shelves),
// putting, taking, repair, scrap, sell pile, keep-safe, clean-up, leftovers, notes, save round trip.
#include "storeroom.h"
#include "flips.h"

namespace {
gh::CarDef storeroom_car() {
    gh::CarDef d;
    d.id = 9;
    d.folder = "Test";
    const char* names[] = {"Carburetor", "Front Left Tire", "Engine Block", "Hood", "Frame", "Fancy Header"};
    for (int i = 0; i < 6; ++i) {
        gh::PartDef p;
        p.id = 200 + i;
        p.name = names[i];
        p.cost_min = 10;
        p.cost_max = 100;
        if (i == 5) { p.custom = true; p.cost_max = 1500; }  // keep?
        d.parts.push_back(p);
    }
    return d;
}
gh::OwnedPart storeroom_part(int id, int cond = 2) {
    gh::OwnedPart p;
    p.id = id; p.car_id = 9; p.condition = cond;
    return p;
}
}  // namespace

TEST(storeroom_buy_space_moves_and_save) {
    namespace st = gh::storeroom;
    const gh::CarDef car = storeroom_car();
    const st::DefFor def = [&](int id) -> const gh::CarDef* { return id == car.id ? &car : nullptr; };
    gh::Mechanic m;
    m.name = "Fett";
    m.cash = 300;
    // not for sale before a few jobs; then the corner rack costs $400
    CHECK(!st::open(m) && !st::for_sale(m) && st::spots(m) == 0);
    CHECK(!st::put(def, m, storeroom_part(200), "bin").empty());
    m.random_done = st::kUnlockJobs;
    CHECK(st::for_sale(m) && st::next_step(m)->cost == 400 && st::next_step(m)->spots == 8);
    CHECK(st::buy_next(m) == "You don't have the cash!" && !st::open(m));
    m.cash = 20000;
    CHECK(st::buy_next(m).empty() && st::open(m) && st::spots(m) == 8 && std::fabs(m.cash - 19600) < 0.01f);
    // sizes: tire a quarter, block/hood two spots, frame three, plain part one; Car Editor size wins
    CHECK(st::size_q(car.parts[0]) == 4 && st::size_q(car.parts[1]) == 1 && st::size_q(car.parts[2]) == 8 &&
          st::size_q(car.parts[3]) == 8 && st::size_q(car.parts[4]) == 12);
    gh::PartDef sized = car.parts[0];
    sized.store_size = 3;
    CHECK(st::size_q(sized) == 12);
    // four tires take one spot
    for (int k = 0; k < 4; ++k) CHECK(st::put(def, m, storeroom_part(201), "trade").empty());
    CHECK(st::used_spots(def, m) == 1);
    // low shelves: half of 8 spots = 16 quarters; a block (8) fits, a frame (12) then doesn't
    CHECK(st::low_q(m) == 16);
    CHECK(st::put(def, m, storeroom_part(202), "bin").empty());
    CHECK(st::put(def, m, storeroom_part(204), "bin").find("low shelf") != std::string::npos);
    m.store_low = 4;
    CHECK(st::put(def, m, storeroom_part(204), "bin").empty());
    CHECK(st::used_spots(def, m) == 6);
    // fill up: 2 spots left, then full
    CHECK(st::put(def, m, storeroom_part(200), "bin").empty() && st::put(def, m, storeroom_part(205, 3), "catalog").empty());
    CHECK(st::put(def, m, storeroom_part(200), "bin") == "The StoreRoom shelves are full.");
    // steps grow the room
    CHECK(st::buy_next(m).empty() && st::spots(m) == 24 && st::next_step(m)->spots == 48);
    // take back into the model's bin
    const size_t before = m.bank(9).bin.size();
    gh::OwnedPart back = st::take(m, 0);
    CHECK(back.id == 201 && m.bank(9).bin.size() == before + 1);
    // repair and scrap on the shelf
    const size_t carb = m.store.size() - 2;
    CHECK(m.store[carb].part.id == 200 && st::repair_price(def, m, carb) > 0);
    CHECK(st::repair(def, m, carb).empty() && m.store[carb].part.condition == 3 && st::repair_price(def, m, carb) == 0);
    const float cash = m.cash;
    const size_t n = m.store.size();
    CHECK(st::scrap(def, m, 0) > 0 && m.cash > cash && m.store.size() == n - 1);
    // sell pile
    CHECK(st::to_sell_pile(m, 0) && m.sell_pile.size() == 1 && m.store.size() == n - 2);
    // keep-safe: the pricey aftermarket header (keep?) and pinned parts survive a clean-up
    CHECK(st::kept(def, m, m.store.size() - 1));
    for (auto& s : m.store) s.part.condition = std::min(s.part.condition, 1);
    m.store[0].keep = true;
    float paid = 0;
    const int gone = st::clean_up(def, m, 1, &paid);
    CHECK(gone > 0 && paid > 0 && m.store.size() == 2 && m.store[0].keep && m.store[1].part.id == 205);
    // parts for a model the player owns are skipped too
    gh::OwnedCar own; own.car_id = 9; m.cars.push_back(own);
    CHECK(st::put(def, m, storeroom_part(200, 0), "bin").empty() && st::fits_mine(m, m.store.back().part));
    CHECK(st::clean_up(def, m, 1) == 0);
    // leftovers move in only when the last car of the model is gone
    m.bank(9).bin = {storeroom_part(200), storeroom_part(203)};
    CHECK(st::move_leftovers(def, m, 9) == 0);
    m.cars.clear();
    CHECK(st::move_leftovers(def, m, 9) == 2 && m.bank(9).bin.empty() && m.store.back().from == "leftover");
    // projects and notes
    CHECK(!st::projects(m).empty() && st::projects(m)[0].car_id == 9);
    st::add_note(m, "Hank", "got a 302 block if you trade", "Engine Block");
    st::add_note(m, "Hank", "got a 302 block if you trade", "Engine Block");
    CHECK(m.store_notes.size() == 1 && m.store_notes[0].state == 0);
    m.random_done += st::kNoteJobs;
    st::fade_notes(m);
    CHECK(m.store_notes[0].state == 3);
    CHECK(st::age_text(m, m.store.back()) == std::to_string(st::kNoteJobs) + " jobs ago");
    // save round trip
    m.store_racks = {{1, 2, 0}, {5, 3, 1}};
    auto j = m.to_json();
    auto b = gh::Mechanic::from_json(j);
    CHECK(b && b->store_level == 2 && b->store_low == 4 && b->store.size() == m.store.size() &&
          b->store[0].keep && b->store.back().from == "leftover" && b->store_racks.size() == 2 &&
          b->store_racks[1][2] == 1 && b->store_notes.size() == 1 && b->store_notes[0].state == 3);
    // a save without a StoreRoom writes no store keys; Sandbox has the full shed
    gh::Mechanic fresh;
    CHECK(!fresh.to_json().contains("store") && !fresh.to_json().contains("store_level"));
    fresh.sandbox = true;
    CHECK(st::spots(fresh) == 160 && !st::next_step(fresh));
}

// The walk-in room (storescene.h): spots match each shelving step, big parts take a low shelf pair, tires stack
// four high by the door, no two parts share a spot, and every placed part stands inside the room.
#include "storescene.h"
#include "camera.h"
#include <cmath>
#include <map>
TEST(storeroom_walkin_layout_and_places) {
    static const int kSpots[] = {8, 24, 48, 96, 160};
    for (int lvl = 1; lvl <= 5; ++lvl) {
        const gh::StoreLayout lay = gh::store_layout(lvl);
        int shelf = 0, tires = 0;
        for (const auto& s : lay.spots) {
            (s.tire ? tires : shelf) += 1;
            CHECK(s.at.x > -lay.width / 2 && s.at.x < lay.width / 2 && s.at.z > 0 && s.at.z < lay.depth);
        }
        CHECK(shelf == kSpots[lvl - 1]);
        CHECK(tires >= 4);
        const gh::Model room = gh::make_store_room(lay);
        CHECK(!room.vertices.empty() && room.max.z <= lay.depth + 30 && room.min.x >= -lay.width / 2 - 30);
        // a full room: shelves of small parts, a few big ones and a set of tires
        std::vector<int> q;
        std::vector<bool> tire;
        for (int i = 0; i < 4; ++i) { q.push_back(1); tire.push_back(true); }
        q.push_back(8); tire.push_back(false);
        for (int i = 0; i < kSpots[lvl - 1] - 3; ++i) { q.push_back(4); tire.push_back(false); }
        std::vector<int> stack;
        const std::vector<int> at = gh::store_assign(lay, q, tire, &stack);
        CHECK(at.size() == q.size());
        std::map<int, int> per;
        for (size_t i = 0; i < at.size(); ++i) {
            CHECK(at[i] >= 0);
            if (at[i] < 0) continue;
            ++per[at[i]];
            if (tire[i]) CHECK(lay.spots[size_t(at[i])].tire && stack[i] < gh::kTireStack);
            if (q[i] > 4) CHECK(lay.spots[size_t(at[i])].low);
        }
        for (const auto& [s, n] : per) CHECK(n == 1 || lay.spots[size_t(s)].tire);
        // a hood (wide, flat) stands on edge inside its spot; a part is never grown
        const gh::ShelfSpot& s0 = lay.spots[2];
        const gh::Mat4 hood = gh::store_part_place(s0, {-70, 0, -60}, {70, 8, 60});
        const gh::Vec3 a = hood.point({-70, 0, -60}), b = hood.point({70, 8, 60});
        CHECK(std::min(a.y, b.y) >= s0.at.y - 0.5f && std::max(a.y, b.y) <= s0.at.y + s0.h + 0.5f);
        const gh::Mat4 small = gh::store_part_place(s0, {0, 0, 0}, {10, 10, 10});
        CHECK(std::fabs(gh::length(small.point({10, 0, 0}) - small.point({0, 0, 0})) - 10) < 0.01f);
        // the camera looks at a spot from inside the room
        gh::Vec3 t;
        float yaw = 0, pitch = 0, dist = 0;
        gh::store_view(lay, s0, t, yaw, pitch, dist);
        gh::Camera c;
        c.target = t; c.yaw = yaw; c.pitch = pitch; c.distance = dist;
        const gh::Vec3 e = c.eye();
        CHECK(e.x > -lay.width / 2 && e.x < lay.width / 2 && e.z > 0 && e.z < lay.depth && e.y > 0 && e.y < lay.height);
    }
}

TEST(storeroom_floor_plan_racks_and_shop_plans_row) {
    // the usual places all fit at every level; a moved rack stays where the player put it when the room grows
    for (int lvl = 1; lvl <= 5; ++lvl) {
        const gh::StoreLayout lay = gh::store_layout(lvl);
        CHECK(int(lay.racks.size()) == lay.bays);
        for (size_t i = 0; i < lay.racks.size(); ++i) CHECK(gh::store_rack_ok(lay, lay.racks, i));
    }
    gh::StoreLayout l2 = gh::store_layout(2);
    std::vector<std::array<int, 3>> mine = l2.racks;
    mine[0] = {0, 30, 1};  // across the room's middle, turned to face +x
    CHECK(gh::store_rack_ok(l2, mine, 0));
    const gh::StoreLayout l3 = gh::store_layout(3, mine);
    CHECK(l3.racks.size() == size_t(l3.bays) && l3.racks[0] == mine[0]);
    for (size_t i = 0; i < l3.racks.size(); ++i) CHECK(gh::store_rack_ok(l3, l3.racks, i));
    // a rack in the doorway or on top of another one is refused, and fitting moves it somewhere free
    std::vector<std::array<int, 3>> bad = l2.racks;
    bad[0] = {0, 2, 0};
    CHECK(!gh::store_rack_ok(l2, bad, 0));
    bad[0] = bad[1];
    CHECK(!gh::store_rack_ok(l2, bad, 0));
    const auto fixed = gh::store_fit_racks(l2, bad);
    for (size_t i = 0; i < fixed.size(); ++i) CHECK(gh::store_rack_ok(l2, fixed, i));
    // the same spots either way
    CHECK(gh::store_layout(3, mine).spots.size() == gh::store_layout(3).spots.size());
    // Shop Plans lists the next shelving step once the StoreRoom is for sale, and buying it opens/grows the room
    namespace st = gh::storeroom;
    gh::Mechanic m;
    m.cash = 20000;
    CHECK(!gh::plans::find(gh::plans::steps(m), "storeroom"));
    m.random_done = st::kUnlockJobs;
    const auto all = gh::plans::steps(m);
    CHECK(gh::plans::find(all, "storeroom") && gh::plans::find(all, "storeroom")->cost == 400);
    CHECK(gh::plans::buy(m, "storeroom") && st::open(m) && int(m.cash) == 19600);
    while (st::next_step(m)) CHECK(gh::plans::buy(m, "storeroom"));
    CHECK(gh::plans::has(m, "storeroom") && !gh::plans::buy(m, "storeroom"));
}

#include "storeshed.h"

TEST(storeroom_shed_on_the_lot_grows) {
    CHECK(gh::make_storeroom_shed(0, false).vertices.empty());
    float last = 0;
    for (int lvl = 1; lvl <= 5; ++lvl) {
        float x0, z0, x1, z1;
        gh::storeroom_shed_box(lvl, x0, z0, x1, z1);
        CHECK(x1 <= -868 && z1 <= 3830 && z0 > 3245 && z1 - z0 > last);  // outside the fence line, beside the garage
        last = z1 - z0;
        const gh::Model day = gh::make_storeroom_shed(lvl, false), night = gh::make_storeroom_shed(lvl, true);
        CHECK(!day.vertices.empty() && day.max.x <= -860 && day.min.z >= z0 - 30 && day.max.z <= z1 + 30);
        bool door = false, glow_day = false, glow_night = false;
        for (const auto& p : day.parts) {
            door = door || p.node == (lvl >= 5 ? "shed:rollup" : "shed:door");
            glow_day = glow_day || p.glow;
        }
        for (const auto& p : night.parts) glow_night = glow_night || (p.glow && p.node.rfind("shed:glass", 0) == 0);
        CHECK(door && !glow_day && glow_night);
    }
}

TEST(storeroom_job_request_says_spares_are_stored) {
    namespace st = gh::storeroom;
    const gh::CarDef car = storeroom_car();
    gh::Mechanic m;
    gh::Job j;
    j.car_id = 9;
    CHECK(st::job_note(m, j, &car).empty());  // no StoreRoom yet
    m.store_level = 1;
    CHECK(st::job_note(m, j, &car).empty());  // nothing on the shelves
    gh::StoredPart s;
    s.part = storeroom_part(200);
    m.store.push_back(s);
    CHECK(st::job_note(m, j, &car) == "You have a spare part for this one in your StoreRoom.");
    s.part = storeroom_part(205);
    m.store.push_back(s);
    CHECK(st::job_note(m, j, &car) == "You have 2 spare parts for this one in your StoreRoom.");
    gh::Job::Extra e;
    e.kind = gh::Job::Extra::upgrade;
    e.a = 205;
    j.extras.push_back(e);
    CHECK(st::job_note(m, j, &car) == "A spare Fancy Header for this one is in your StoreRoom.");
    j.car_id = 10;
    CHECK(st::job_note(m, j, &car).empty());
}

TEST(storeroom_restart_takes_back_parts_stored_during_the_job) {
    namespace st = gh::storeroom;
    gh::Mechanic m;
    m.store_level = 2;
    gh::StoredPart a, b;
    a.part = storeroom_part(200);
    b.part = storeroom_part(201);
    b.job = 7;
    m.store = {a, b};
    CHECK(st::restart_job(m, 7) == 1 && m.store.size() == 1 && m.store[0].part.id == 200);
    m.store.push_back(b);
    const auto j = m.to_json();
    const auto back = gh::Mechanic::from_json(j);
    CHECK(back && back->store.size() == 2 && back->store[1].job == 7);
    st::job_ended(m);
    CHECK(st::restart_job(m, 7) == 0 && m.store.size() == 2);
}

// A job's part repaired or scrapped on the shelf counts toward that job's spending (budget, RESTART refund);
// another part doesn't.
TEST(storeroom_job_part_repair_and_scrap_count_as_job_spending) {
    namespace st = gh::storeroom;
    const gh::CarDef car = storeroom_car();
    const st::DefFor def = [&](int id) -> const gh::CarDef* { return id == car.id ? &car : nullptr; };
    gh::Mechanic m;
    m.store_level = 2;
    m.cash = 1000;
    m.job = 7;
    gh::StoredPart mine, other;
    mine.part = storeroom_part(200, 1);
    mine.job = 7;
    other.part = storeroom_part(201, 1);
    m.store = {mine, other};
    const float p0 = st::repair_price(def, m, 0), p1 = st::repair_price(def, m, 1);
    CHECK(p0 > 0 && p1 > 0);
    CHECK(st::repair(def, m, 0).empty() && std::fabs(m.job_spent - p0) < 0.01f);
    CHECK(st::repair(def, m, 1).empty() && std::fabs(m.job_spent - p0) < 0.01f);  // not the job's
    const float pay = st::scrap(def, m, 0);
    CHECK(pay > 0 && std::fabs(m.job_spent - (p0 - pay)) < 0.01f);
}

TEST(storeroom_car_to_go_with_your_parts) {
    namespace st = gh::storeroom;
    const gh::CarDef car = storeroom_car();  // 5 stock parts, 1 custom
    const st::DefFor def = [&](int id) -> const gh::CarDef* { return id == car.id ? &car : nullptr; };
    gh::Mechanic m;
    m.store_level = 3;
    gh::StoredPart s;
    for (int id : {200, 201, 202}) { s.part = storeroom_part(id); m.store.push_back(s); }
    CHECK(st::match_model(def, m) == -1);  // 3 of 5: not yet
    s.part = storeroom_part(202);
    m.store.push_back(s);  // a second copy counts once
    CHECK(st::match_model(def, m) == -1);
    s.part = storeroom_part(203);
    m.store.push_back(s);  // 4 of 5
    CHECK(st::match_model(def, m) == 9);
    st::match_seen(m, 9);
    CHECK(st::match_model(def, m) == -1);  // once only
    CHECK(st::kMatchBoost <= 0.25f);
}

TEST(storeroom_bare_metal_rusts_rarely_and_once) {
    namespace st = gh::storeroom;
    const gh::CarDef car = storeroom_car();  // 203 Hood, 204 Frame: bare metal; 200 Carburetor not
    const st::DefFor def = [&](int id) -> const gh::CarDef* { return id == car.id ? &car : nullptr; };
    CHECK(st::bare_metal(*car.part(204)) && st::bare_metal(*car.part(203)) && !st::bare_metal(*car.part(200)));
    gh::Mechanic m;
    m.store_level = 3;
    gh::StoredPart s;
    for (int id : {200, 203, 204}) { s.part = storeroom_part(id, 3); m.store.push_back(s); }
    m.store[1].keep = true;  // keep-safe: never
    auto always = [] { return 0.0f; };
    CHECK(st::rust_shelf(def, m, always).empty());  // too fresh
    m.random_done = st::kRustJobs + 5;
    const auto got = st::rust_shelf(def, m, always);
    CHECK(got.size() == 1 && got[0] == 2 && m.store[2].part.condition == 2 && m.store[2].rusted);
    CHECK(st::rust_shelf(def, m, always).empty());  // once
    CHECK(st::kRustChance <= 0.05f);
}

TEST(storeroom_yard_sale_on_sale_day) {
    namespace st = gh::storeroom;
    const gh::CarDef car = storeroom_car();
    const st::DefFor def = [&](int id) -> const gh::CarDef* { return id == car.id ? &car : nullptr; };
    gh::Mechanic m;
    CHECK(st::sale_candidates(def, m) == 0);
    m.store_level = 3;
    gh::StoredPart s;
    for (int id : {200, 201, 202, 203, 204, 200, 201}) { s.part = storeroom_part(id); m.store.push_back(s); }
    m.store[0].keep = true;  // pinned: stays
    CHECK(st::sale_candidates(def, m) == 6);
    float paid = 0;
    const float cash = m.cash;
    int calls = 0;
    const int n = st::yard_sale(def, m, [&] { return float((calls++ * 37) % 100) / 100.0f; }, &paid);
    CHECK(n >= 2 && n <= st::kSaleMax && int(m.store.size()) == 7 - n && m.store[0].keep);
    CHECK(paid > 0 && std::fabs(m.cash - cash - paid) < 0.01f);
}

TEST(storeroom_tips_phone_and_replies) {
    namespace st = gh::storeroom;
    const gh::CarDef car = storeroom_car();
    const st::DefFor def = [&](int id) -> const gh::CarDef* { return id == car.id ? &car : nullptr; };
    gh::Mechanic m;
    m.store_level = 2;
    m.cash = 1000;
    auto at = [](float v) { return [v] { return v; }; };
    const std::string t = st::add_tip(m, "Hank", 9, 202, "Engine Block", "Test", at(0.0f));
    CHECK(!t.empty() && t.find("Engine Block") != std::string::npos && m.store_notes.size() == 1 && m.store_notes[0].part_id == 202);
    CHECK(st::add_tip(m, "Hank", 9, 202, "Engine Block", "Test", at(0.5f)).empty());  // already noted
    CHECK(st::ask(m, 0) && m.store_notes[0].state == 1 && !st::ask(m, 0));
    CHECK(st::answer_notes(def, m, at(0.5f)).empty());  // not before the next job
    m.random_done += 1;
    CHECK(st::answer_notes(def, m, at(0.05f)).empty());  // no answer yet
    const auto got = st::answer_notes(def, m, at(0.5f));  // an offer
    CHECK(got.size() == 1 && m.store_notes[0].state == 4 && m.store_notes[0].price > 0 && m.store_notes[0].fresh);
    CHECK(m.store_notes[0].reply.find("$" + std::to_string(m.store_notes[0].price)) != std::string::npos);
    const float before = m.cash;
    CHECK(st::accept(def, m, 0).empty() && m.store_notes[0].state == 2 && m.store.size() == 1 && m.store[0].from == "tip");
    CHECK(std::fabs(before - m.cash - float(m.store_notes[0].price)) < 0.01f);
    // sold already / a gift
    st::add_tip(m, "Rita", 9, 203, "Hood", "Test", at(0.2f));
    st::ask(m, 1);
    m.random_done += 1;
    st::answer_notes(def, m, at(0.15f));
    CHECK(m.store_notes[1].state == 5 && !m.store_notes[1].reply.empty());
    st::add_tip(m, "Earl", 9, 200, "Carburetor", "Test", at(0.4f));
    st::ask(m, 2);
    m.random_done += 1;
    st::answer_notes(def, m, at(0.28f));
    CHECK(m.store_notes[2].state == 2 && m.store.size() == 2);
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->store_notes.size() == 3 && back->store_notes[0].part_id == 202 && back->store_notes[1].state == 5);
}

TEST(storeroom_crew_flip_uses_shelf_spares) {
    namespace st = gh::storeroom;
    const gh::CarDef car = storeroom_car();
    const st::DefFor def = [&](int id) -> const gh::CarDef* { return id == car.id ? &car : nullptr; };
    gh::Mechanic m;
    m.store_level = 2;
    m.cash = 5000;
    for (int id : {200, 201, 203, 205}) { gh::StoredPart s; s.part = storeroom_part(id); m.store.push_back(s); }
    m.store[1].keep = true;  // pinned Keep Safe: not for the flip
    m.store[2].job = 3;      // held for the job on the floor
    gh::OwnedPart other = storeroom_part(200); other.car_id = 77;
    m.store.push_back({other});  // another model
    // 200 is plain; 205 is the rare custom header (keep? flag)
    auto ok = st::flip_spares(def, m, 9);
    CHECK(ok.size() == 1 && ok[0] == 0);
    m.store[2].job = -1;
    ok = st::flip_spares(def, m, 9);
    CHECK(ok.size() == 2);
    m.crew = nlohmann::json::object();
    m.crew["flips"] = nlohmann::json::array({{{"staff", "crew_1"}, {"folder", "Test"}, {"name", "Test Car"}, {"worth", 1000.0}, {"parts", 0.0},
                                              {"need", 600.0}, {"state", 0}}});
    auto f = gh::flips::of(m, "crew_1");
    CHECK(f && gh::flips::parts_left(*f) > 100);
    const float left = gh::flips::parts_left(*f);
    int n = 0;
    const float used = st::use_for_flip(def, m, 9, left, &n);
    CHECK(n == 2 && used > 0 && used <= left && m.store.size() == 3);
    const float cash = m.cash;
    CHECK(std::fabs(gh::flips::use_spares(m, "crew_1", used) - used) < 0.01f && m.cash == cash);
    f = gh::flips::of(m, "crew_1");
    CHECK(f && std::fabs(gh::flips::parts_left(*f) - (left - used)) < 0.01f);
    CHECK(gh::flips::use_spares(m, "crew_1", 1e6f) <= left - used + 0.01f);  // capped
    CHECK(st::flip_spares(def, m, 9).empty());
}
