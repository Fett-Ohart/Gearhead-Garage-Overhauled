// Enhanced StoreRoom (src/storeroom.h): buying and steps, space in quarter spots (tires, big parts, low shelves),
// putting, taking, repair, scrap, sell pile, keep-safe, clean-up, leftovers, notes, save round trip.
#include "storeroom.h"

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
