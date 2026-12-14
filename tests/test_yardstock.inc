// Enhanced JunkYard stock (src/yardstock.h): a mixed yard, restocks, new tags, taking parts, save round trip.
#include "yardstock.h"

TEST(yardstock_mixed_yard_restock_and_save) {
    namespace ys = gh::yardstock;
    std::vector<gh::CarDef> defs(3);
    std::vector<gh::CarInfo> infos(3);
    for (int c = 0; c < 3; ++c) {
        defs[c].id = 10 + c;
        infos[c].id = 10 + c;
        infos[c].name = "Car " + std::to_string(c);
        for (int i = 0; i < 20; ++i) {
            gh::PartDef p;
            p.id = i;
            p.name = "P" + std::to_string(i);
            p.cost_min = 10;
            p.cost_max = 100;
            p.custom = i == 19;
            defs[c].parts.push_back(p);
        }
    }
    std::vector<const gh::CarInfo*> pool;
    for (const auto& i : infos) pool.push_back(&i);
    const gh::sellpile::DefFor def = [&](int id) -> const gh::CarDef* {
        for (const auto& d : defs) if (d.id == id) return &d;
        return nullptr;
    };
    uint32_t seed = 12345;
    const ys::Rnd rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1u << 24); };
    gh::Mechanic m;
    m.name = "Fett";
    CHECK(ys::restock(m, pool, def, rnd) == ys::kStartWrecks && int(m.wrecks.size()) == ys::kStartWrecks);
    std::set<int> models, slots;
    size_t parts = 0;
    for (const auto& w : m.wrecks) {
        models.insert(w.car_id);
        slots.insert(w.slot);
        parts += w.parts.size();
        for (const auto& p : w.parts) CHECK(p.id != 19 && p.condition <= 2 && p.car_id == w.car_id);
        CHECK(w.parts.size() < 20);
    }
    CHECK(models.size() > 1 && slots.size() == m.wrecks.size());  // a mix, one wreck per slot
    CHECK(parts > 0 && ys::new_count(m) == 0);
    CHECK(ys::restock(m, pool, def, rnd) == 0);  // no jobs yet
    m.yard_jobs = ys::kRestockJobs;
    const int came = ys::restock(m, pool, def, rnd);
    CHECK(came >= 2 && came <= 4 && m.yard_stamp == 1 && m.yard_jobs == 0 && ys::new_count(m) == came);
    CHECK(int(m.wrecks.size()) <= ys::kSlots);
    m.yard_seen = m.yard_stamp;
    CHECK(ys::new_count(m) == 0);
    // taking parts
    const auto mine = ys::wrecks_of(m, 10);
    if (!mine.empty() && !m.wrecks[mine[0]].parts.empty()) {
        const size_t before = m.wrecks[mine[0]].parts.size();
        const gh::OwnedPart p = ys::take(m, mine[0], 0);
        CHECK(p.id >= 0 && m.wrecks[mine[0]].parts.size() == before - 1);
    }
    CHECK(ys::take(m, 999, 0).id == -1);
    // full rows: nothing more comes in
    while (ys::free_slot(m) >= 0) ys::bring_in(m, pool, def, 1, rnd);
    CHECK(int(m.wrecks.size()) == ys::kSlots && ys::bring_in(m, pool, def, 3, rnd) == 0);
    // wanted models lean the pick (kWantedOdds) without taking over
    {
        gh::Mechanic w;
        std::vector<const gh::CarInfo*> others = {&infos[1], &infos[2]};
        ys::bring_in(w, others, def, ys::kSlots, rnd, {10});
        const int mine = int(std::count_if(w.wrecks.begin(), w.wrecks.end(), [](const gh::YardWreck& x) { return x.car_id == 10; }));
        CHECK(mine >= 1 && mine < ys::kSlots / 2);
    }
    // J6 yard days and J7 rare finds
    CHECK(ys::roll_day(0.9f, 0.1f) == ys::YardDay::none && ys::roll_day(0.1f, 0.0f) == ys::YardDay::half_price &&
          ys::roll_day(0.1f, 0.99f) == ys::YardDay::barn);
    CHECK(ys::day_rate(ys::YardDay::half_price, 3) == 0.5f && ys::day_rate(ys::YardDay::body, 2) < 1.0f &&
          ys::day_rate(ys::YardDay::body, 1) == 1.0f && ys::day_rate(ys::YardDay::none, 1) == 1.0f);
    CHECK(std::string(ys::day_name(ys::YardDay::none)).empty() && std::string(ys::day_name(ys::YardDay::engine)) == "Engine Day");
    {
        gh::CarDef rd = defs[0];
        rd.parts[19].cost_max = 2000;  // a pricey aftermarket part
        gh::YardWreck w = ys::make_wreck(rd, rnd);
        CHECK(ys::add_rare_part(w, rd, rnd) && w.rare && w.parts.back().id == 19 && w.parts.back().condition >= 1);
        CHECK(gh::sellpile::keep_flag(rd.parts[19]));        // rare finds are always keep? parts
        CHECK(!ys::add_rare_part(w, rd, rnd));               // only one of it
        gh::YardWreck plain = ys::make_wreck(defs[1], rnd);
        CHECK(!ys::add_rare_part(plain, defs[1], rnd));      // nothing pricey on that model
    }
    // save round trip
    m.yard_jobs = 2;
    m.yard_day = 4;
    auto ob = gh::Mechanic::from_json(m.to_json());
    CHECK(ob.has_value());
    if (!ob) return;
    const gh::Mechanic& back = *ob;
    CHECK(back.wrecks.size() == m.wrecks.size() && back.yard_jobs == 2 && back.yard_stamp == 1 && back.yard_seen == 1 && back.yard_day == 4);
    CHECK(back.wrecks[3].car_id == m.wrecks[3].car_id && back.wrecks[3].slot == m.wrecks[3].slot &&
          back.wrecks[3].parts.size() == m.wrecks[3].parts.size());
}

TEST(yardstock_restock_days_twice_a_week) {
    int n = 0;
    for (int d = 1; d <= 28; ++d) n += gh::yardstock::restock_day(d) ? 1 : 0;
    CHECK(n == 7);  // two a week, less day 1
    CHECK(!gh::yardstock::restock_day(1));  // a new career starts with a full yard
    CHECK(gh::yardstock::restock_day(8));
}

TEST(yardstock_pull_it_yourself) {
    using namespace gh::yardstock;
    CHECK(pull_price(100) == 55);
    CHECK(pull_price(0.5f) == 1);
    gh::YardWreck w;
    w.parts.push_back({});
    w.parts[0].id = 7;
    float roll = 0.0f;  // every bolt seized
    Rnd r = [&] { return roll; };
    Pull p = start_pull(w, 0, 4, 55, r);
    CHECK(p.on() && p.bolts == 4 && p.seized == 0xfu && !p.done());
    roll = 0.5f;  // no snaps: each seized bolt takes kSeizedTurns turns
    for (int b = 0; b < 4; ++b) {
        for (int t = 1; t < kSeizedTurns; ++t) CHECK(turn_bolt(p, b, r) == Turn::stuck);
        CHECK(turn_bolt(p, b, r) == Turn::out);
        CHECK(turn_bolt(p, b, r) == Turn::none);
    }
    CHECK(p.done() && !p.snapped);
    roll = 0.0f;  // a snap comes off at once, only one a pull
    Pull q = start_pull(w, 0, 2, 55, r);
    CHECK(turn_bolt(q, 0, r) == Turn::snapped);
    CHECK(turn_bolt(q, 1, r) == Turn::stuck);
    CHECK(q.snapped && !q.done());
    roll = 0.99f;
    Pull e = start_pull(w, 0, 3, 55, r);
    CHECK(e.seized == 0 && turn_bolt(e, 2, r) == Turn::out);
    CHECK(!start_pull(w, 0, 0, 55, r).on() && !start_pull(w, 3, 2, 55, r).on());
}
