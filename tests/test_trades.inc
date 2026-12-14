// Enhanced trades (src/trades.h): fair value, part plus cash, any vehicle, regulars, shifty, the bin.
#include "trades.h"

namespace {
gh::CarDef trades_car(int id, const char* name) {
    gh::CarDef d;
    d.id = id;
    d.name = name;
    const float prices[] = {60, 150, 400, 1200, 6000};  // a whole engine last
    for (int i = 0; i < 5; ++i) {
        gh::PartDef p;
        p.id = i;
        p.name = "Part " + std::to_string(i);
        p.cost_min = prices[i] * 0.2f;
        p.cost_max = prices[i];
        d.parts.push_back(p);
    }
    gh::PartDef up;  // aftermarket: not a stock trade
    up.id = 9;
    up.name = "Hood Scoop";
    up.custom = true;
    up.cost_max = 300;
    d.parts.push_back(up);
    return d;
}
}  // namespace

TEST(trades_fair_value_and_rules) {
    namespace tr = gh::trades;
    const gh::CarDef a = trades_car(4, "1967 Mustang"), b = trades_car(750, "Mack Superliner");
    const std::vector<tr::Candidate> pool = {{4, &a, true}, {750, &b, false}};
    std::mt19937 gen(9);
    std::uniform_real_distribution<float> u(0.0f, 0.9999f);
    auto rnd = [&] { return u(gen); };
    int offers = 0, owned = 0, with_cash = 0, shifty_lower = 0, big_engine_small_job = 0;
    for (int i = 0; i < 2000; ++i) {
        const float fee = i % 2 ? 300.0f : 3000.0f;
        auto o = tr::make(pool, fee, tr::Regard::normal, i % 4 == 0, rnd);
        if (!o) continue;
        ++offers;
        owned += o->owned;
        with_cash += o->cash > 0;
        CHECK(o->part_id != 9);                                  // stock parts only (K1)
        CHECK(o->worth * 0.85f <= fee + 1 && o->worth * 0.85f >= fee * 0.25f - 1);  // worth about the cash it replaces
        CHECK(o->cash >= 0 && o->cash < fee && std::fmod(o->cash, 5.0f) == 0);
        CHECK(o->cond >= 1 && o->cond <= 3 && o->cond <= o->told_cond && o->told_cond - o->cond <= 1);
        if (o->cond < o->told_cond) { ++shifty_lower; CHECK(i % 4 == 0); }  // only shifty customers oversell (X4)
        if (o->part_id == 4 && fee < 1000) ++big_engine_small_job;
        CHECK(!tr::value_text(*o).empty() && tr::value_text(*o).find(o->part) != std::string::npos);
    }
    CHECK(offers > 1500 && owned > offers / 2 && with_cash > offers / 2 && shifty_lower > 10);
    CHECK(big_engine_small_job == 0);  // a whole engine only as the pay for a big job
    CHECK(!tr::make(pool, 20, tr::Regard::normal, false, rnd));  // tiny jobs: cash only
    // a regular who likes you gives a better trade: less cash given up for the same part
    float better = 0, worse = 0;
    int nb = 0, nw = 0;
    for (int i = 0; i < 500; ++i) {
        if (auto o = tr::make(pool, 1000, tr::Regard::better, false, rnd)) { better += (o->fee - o->cash) / o->worth; ++nb; }
        if (auto o = tr::make(pool, 1000, tr::Regard::worse, false, rnd)) { worse += (o->fee - o->cash) / o->worth; ++nw; }
    }
    CHECK(nb > 0 && nw > 0 && better / float(nb) < worse / float(nw));
    // taking it: the cash and the part in its model's bin, also for a model the player doesn't have; a full bin says no
    gh::Mechanic m;
    m.cash = 0;
    auto o = tr::make(pool, 3000, tr::Regard::normal, false, rnd);
    CHECK(o.has_value());
    if (o) {
        CHECK(tr::take(m, *o) && m.cash == o->cash && m.bank(o->car_id).bin.size() == 1);
        CHECK(m.bank(o->car_id).bin[0].id == o->part_id && m.bank(o->car_id).bin[0].condition == o->cond);
        m.bank(o->car_id).bin.resize(tr::kBinRoom);
        CHECK(!tr::bin_has_room(m, o->car_id) && !tr::take(m, *o));
    }
}
