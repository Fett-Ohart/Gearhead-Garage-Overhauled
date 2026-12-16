#include "autocar.h"

#include <random>

namespace {
bool load_def(const char* folder, gh::CarDef& d) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) return false;
    std::string err;
    return gh::load_cardef(p, folder, d, err);
}
}  // namespace

TEST(cardef_mustang) {
    gh::CarDef d;
    CHECK(load_def("Mustang", d));
    CHECK(d.name == "1967 Ford Mustang");
    CHECK(d.parts.size() == 42);
    const gh::PartDef* block = d.part(1);
    CHECK(block && block->name == "V8 Block" && block->region == gh::Region::engine);
    const gh::PartDef* crank = d.part(4);
    CHECK(crank && crank->attach_dep.size() == 1 && crank->attach_dep[0] == 1);  // sits on the block
    CHECK(crank && crank->bolts.size() == 3);
    const gh::PartDef* phood = nullptr;
    for (const auto& p : d.parts) if (p.name == "Performance Hood") phood = &p;
    CHECK(phood && phood->custom && phood->mutex == 1);
}

TEST(autocar_attach_and_remove_order) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    // The crankshaft needs the block first.
    gh::FitCheck c = a.can_attach(4);
    CHECK(c.code == gh::FitCheck::needs_parts && c.parts.size() == 1 && c.parts[0] == 1);
    CHECK(a.attach(1, 3));
    CHECK(a.attach(4, 2));
    CHECK(a.can_attach(4).code == gh::FitCheck::already_fitted);
    // Now the block can't come off while the crank is on it.
    c = a.can_remove(1);
    CHECK(c.code == gh::FitCheck::blocked);
    CHECK(std::find(c.parts.begin(), c.parts.end(), 4) != c.parts.end());
    CHECK(a.remove(4));
    CHECK(a.remove(1));
    CHECK(a.fitted().empty());
    CHECK(a.can_remove(1).code == gh::FitCheck::not_fitted);
}

TEST(autocar_mutex) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    gh::Auto a(d);
    a.fill_stock();
    int hood = -1, phood = -1;
    for (const auto& p : d.parts) {
        if (p.name == "Hood") hood = p.id;
        if (p.name == "Performance Hood") phood = p.id;
    }
    CHECK(a.is_fitted(hood) && !a.is_fitted(phood));
    gh::FitCheck c = a.can_attach(phood);
    CHECK(c.code == gh::FitCheck::conflict && c.parts.size() == 1 && c.parts[0] == hood);
    // Every stock part ends up fitted, no custom part.
    for (const auto& p : d.parts) CHECK(a.is_fitted(p.id) == !p.custom);
    CHECK(a.hidden_nodes().size() == size_t(std::count_if(d.parts.begin(), d.parts.end(), [](const gh::PartDef& p) { return p.custom; })));
}

TEST(autocar_random_fill) {
    gh::CarDef d;
    if (!load_def("Mustang", d)) { CHECK(false); return; }
    std::mt19937 rng(7);
    auto rnd = [&]() { return std::uniform_real_distribution<float>(0.f, 0.9999f)(rng); };
    int stock = int(std::count_if(d.parts.begin(), d.parts.end(), [](const gh::PartDef& p) { return !p.custom; }));
    for (int s = 0; s < 5; ++s) {
        gh::Auto a(d);
        a.random_fill(gh::skill_level(s), rnd);
        const auto& lvl = gh::skill_level(s);
        int n = int(a.fitted().size());
        // At least the share asked for (dependencies can add a few more), never a custom part.
        CHECK(n >= int(float(stock) * lvl.fitted.lo) - 1);
        CHECK(n <= stock);
        for (const auto& f : a.fitted()) {
            CHECK(!d.part(f.id)->custom);
            CHECK(f.condition >= 0 && f.condition <= 3);
            // Everything a fitted part sits on is fitted too.
            for (int dep : d.part(f.id)->attach_dep) CHECK(a.is_fitted(dep) || a.conflict(dep));
        }
        if (s == 0) for (const auto& f : a.fitted()) CHECK(f.condition == 3);  // Learning: all perfect
    }
    CHECK(std::string(gh::skill_level(-3).name) == "Learning");
    CHECK(std::string(gh::skill_level(9).name) == "Mekada");
}

TEST(autocar_all_cars_stock) {
    // Every car in the pack loads and can be built as a stock car with no custom parts.
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::load_kind_profiles(p);  // as the game does: ATVs and karts read as their own types
    int cars = 0;
    for (const auto& folder : p.list("cars")) {
        gh::CarDef d; std::string err;
        if (!p.exists("cars/" + folder + "/car.json")) continue;
        bool ok = gh::load_cardef(p, folder, d, err);
        if (!ok) SDL_Log("cardef %s: %s", folder.c_str(), err.c_str());
        CHECK(ok);
        gh::Auto a(d);
        a.fill_stock();
        CHECK(!a.fitted().empty());
        if (d.kind_id == "car" && !d.enhanced && !gh::buggy_id(d.id) && !gh::shipped_new_car_id(d.id) && !gh::holiday_car_id(d.id) && !gh::shipped_rig_id(d.id) &&
            !(d.id >= 420 && d.id <= 449)) ++cars;  // (420-449: the rare vehicles' cars, tools/carmodels/ship_rare.py)  // the 14 official cars (bikes, 2000s cars, rigs, off-road load too)
    }
    CHECK(cars == 14);
    gh::reset_kind_profiles();
}

TEST(autocar_condition_percent_and_missing) {
    gh::CarDef d;
    CHECK(load_def("Mustang", d));
    gh::Auto car(d);
    CHECK(gh::condition_percent(car) == 0);
    car.fill_stock(3);
    CHECK(gh::condition_percent(car) == 100 && gh::missing_stock_parts(car) == 0);
    gh::Auto worn(d);
    worn.fill_stock(1);
    const int p = gh::condition_percent(worn);
    CHECK(p > 0 && p < 100 && gh::missing_stock_parts(worn) == 0);
    // take off a part nothing depends on: one missing, worth a bit less
    int removed = -1;
    for (const auto& f : car.fitted())
        if (car.can_remove(f.id).code == gh::FitCheck::ok) { removed = f.id; break; }
    CHECK(removed >= 0 && car.remove(removed));
    CHECK(gh::missing_stock_parts(car) == 1 && gh::condition_percent(car) < 100);
}
