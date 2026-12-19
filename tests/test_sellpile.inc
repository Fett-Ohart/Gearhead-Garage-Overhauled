// Enhanced sell pile (src/sellpile.h): save round trip, the cap, taking a part back, keep? parts, the price.
#include "sellpile.h"
#include "storeroom.h"

namespace {
gh::CarDef sellpile_car() {
    gh::CarDef d;
    d.id = 7;
    d.folder = "Test";
    for (int i = 0; i < 4; ++i) {
        gh::PartDef p;
        p.id = 100 + i;
        p.name = "Part " + std::to_string(i);
        p.cost_min = 10;
        p.cost_max = i == 2 ? 3000.0f : 100.0f;  // part 2 is pricey: keep?
        p.custom = i == 3;
        if (i == 3) p.cost_max = 1200;            // part 3 is a pricey aftermarket part: keep?
        d.parts.push_back(p);
    }
    return d;
}
}  // namespace

TEST(sellpile_save_cap_take_back_and_price) {
    namespace sp = gh::sellpile;
    const gh::CarDef car = sellpile_car();
    const sp::DefFor def = [&](int id) -> const gh::CarDef* { return id == car.id ? &car : nullptr; };
    gh::Mechanic m;
    m.name = "Fett";
    m.cash = 1000;
    auto& bin = m.bank(car.id).bin;
    for (int k = 0; k < 14; ++k) {
        gh::OwnedPart p;
        p.id = 100 + (k % 2);  // ordinary parts
        p.car_id = car.id;
        p.condition = 3;
        bin.push_back(p);
    }
    int added = 0;
    while (sp::add(m, car.id, 0)) ++added;
    CHECK(added == sp::kCap && int(m.sell_pile.size()) == sp::kCap && bin.size() == 2);
    CHECK(!sp::add(m, car.id, 0));  // full
    sp::take_back(m, 0);
    CHECK(int(m.sell_pile.size()) == sp::kCap - 1 && bin.size() == 3);
    CHECK(!sp::add(m, car.id, 99));  // no such bin part
    // keep? flags
    CHECK(!sp::keep_flag(car.parts[0]) && sp::keep_flag(car.parts[2]) && sp::keep_flag(car.parts[3]));
    gh::OwnedPart rare;
    rare.id = 102; rare.car_id = car.id; rare.condition = 3;
    bin.push_back(rare);
    CHECK(sp::add(m, car.id, bin.size() - 1));
    m.sell_pile.back().keep_ok = false;
    // save round trip keeps the pile and the keep_ok answers
    m.sell_pile[0].keep_ok = true;
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->sell_pile.size() == m.sell_pile.size() && back->sell_pile[0].keep_ok &&
          back->sell_pile.back().part.id == 102 && back->sell_pile.back().part.car_id == car.id);
    // price: the rare part only counts when included
    const float without = sp::offer(def, m, 0.7f, false), with = sp::offer(def, m, 0.7f, true);
    CHECK(with > without + 1000);
    CHECK(sp::pile_bonus(1) == 0 && sp::pile_bonus(sp::kCap) > 0.14f && sp::pile_bonus(sp::kCap) < 0.16f);
    const float one = sp::part_worth(def, m.sell_pile[1].part) * 0.7f;
    CHECK(std::fabs(without - one * float(sp::kCap - 1) * (1 + sp::pile_bonus(sp::kCap - 1))) < 0.5f);
    // selling without the keep? part leaves it on the pile
    const int sold = sp::sell_all(m, def, without, false);
    CHECK(sold == sp::kCap - 1 && m.sell_pile.size() == 1 && m.sell_pile[0].part.id == 102);
    CHECK(std::fabs(m.cash - (1000 + without)) < 0.01f);
    CHECK(sp::sell_all(m, def, 50, false) == 0 && std::fabs(m.cash - (1000 + without)) < 0.01f);  // nothing went
    // Pass 3: keep? parts could never be OK'd. The Yard Man now asks; yes OKs them (not a parked job's parts).
    CHECK(sp::offer(def, m, 0.7f, false) == 0);
    m.sell_pile.push_back(m.sell_pile[0]);
    m.sell_pile.back().job = 7;
    CHECK(sp::ok_keep_parts(m) == 1 && m.sell_pile[0].keep_ok && !m.sell_pile[1].keep_ok);
    CHECK(sp::offer(def, m, 0.7f, false) > 1000);
    m.sell_pile.pop_back();
    CHECK(sp::sell_all(m, def, 50, true) == 1 && m.sell_pile.empty());
}

TEST(sellpile_parts_crate_fits_the_turntable) {
    // the Parts Lot's crate stands on y = 0 inside the box main.cpp uses for its shadow (-90..90, 0..100, -60..60)
    for (int n : {1, 6, 12, 40}) {
        const gh::Model m = gh::make_parts_crate(nullptr, n);
        CHECK(!m.vertices.empty() && !m.textures.empty());
        CHECK(m.min.y >= -0.01f && m.max.y < 100 && m.min.x > -95 && m.max.x < 95 && m.min.z > -65 && m.max.z < 65);
    }
}

// Parts put on the pile during an open job wait for it: no whole-pile sale counts or sells them (the JunkYard
// counter once offered "$1 for 3 parts" and sold none), and they go once the job ends.
TEST(sellpile_open_job_parts_wait_for_the_job) {
    namespace sp = gh::sellpile;
    const gh::CarDef car = sellpile_car();
    const sp::DefFor def = [&](int id) -> const gh::CarDef* { return id == car.id ? &car : nullptr; };
    gh::Mechanic m;
    m.cash = 500;
    m.job = 4;
    for (int k = 0; k < 3; ++k) {
        gh::SellItem it;
        it.part.id = 100;
        it.part.car_id = car.id;
        it.part.condition = 3;
        it.job = 4;
        m.sell_pile.push_back(it);
    }
    int counted = 0;
    for (const auto& it : m.sell_pile) counted += sp::goes(def, it, false) + sp::goes(def, it, true);
    CHECK(counted == 0);
    CHECK(sp::offer(def, m, 0.65f, true) == 0);
    CHECK(sp::sell_all(m, def, 1, true) == 0 && m.sell_pile.size() == 3 && m.cash == 500);
    gh::storeroom::job_ended(m);
    CHECK(sp::goes(def, m.sell_pile[0], false));
    CHECK(sp::sell_all(m, def, 30, false) == 3 && m.sell_pile.empty());
}
