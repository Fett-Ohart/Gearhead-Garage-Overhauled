// Winter tires and block heaters (Fett 2026-12-14: on everything that should have them, fitting right, with bolts
// in sensible spots): every shipped vehicle is checked, and a few of each kind are drawn.
#include "autoparts.h"
#include "upgrades.h"
#include "auction.h"

namespace {
float nearest(const gh::Model& m, const std::string& node, const float* p) {
    float best = 1e30f;
    for (const auto& d : m.parts)
        if (d.node == node)
            for (uint32_t k = d.first; k < d.first + d.count && k < m.vertices.size(); ++k) {
                const float* v = m.vertices[k].pos;
                const float dx = v[0] - p[0], dy = v[1] - p[1], dz = v[2] - p[2];
                best = std::min(best, dx * dx + dy * dy + dz * dz);
            }
    return std::sqrt(best);
}
// distance from p to the node's surface (its triangles)
float nearest_surface(const gh::Model& m, const std::string& node, const float* pp) {
    using gh::Vec3;
    const Vec3 p{pp[0], pp[1], pp[2]};
    float best = 1e30f;
    for (const auto& d : m.parts) {
        if (d.node != node) continue;
        for (uint32_t k = d.first; k + 2 < d.first + d.count && k + 2 < m.vertices.size(); k += 3) {
            const Vec3 a{m.vertices[k].pos[0], m.vertices[k].pos[1], m.vertices[k].pos[2]};
            const Vec3 b{m.vertices[k + 1].pos[0], m.vertices[k + 1].pos[1], m.vertices[k + 1].pos[2]};
            const Vec3 c{m.vertices[k + 2].pos[0], m.vertices[k + 2].pos[1], m.vertices[k + 2].pos[2]};
            // closest point on triangle (Ericson)
            const Vec3 ab = b - a, ac = c - a, ap = p - a;
            const float d1 = dot(ab, ap), d2 = dot(ac, ap);
            Vec3 q;
            if (d1 <= 0 && d2 <= 0) q = a;
            else {
                const Vec3 bp = p - b;
                const float d3 = dot(ab, bp), d4 = dot(ac, bp);
                const Vec3 cp = p - c;
                const float d5 = dot(ab, cp), d6 = dot(ac, cp);
                const float vc = d1 * d4 - d3 * d2, vb = d5 * d2 - d1 * d6, va = d3 * d6 - d5 * d4;
                if (d3 >= 0 && d4 <= d3) q = b;
                else if (d6 >= 0 && d5 <= d6) q = c;
                else if (vc <= 0 && d1 >= 0 && d3 <= 0) q = a + ab * (d1 / (d1 - d3));
                else if (vb <= 0 && d2 >= 0 && d6 <= 0) q = a + ac * (d2 / (d2 - d6));
                else if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) q = b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
                else {
                    const float den = 1.0f / (va + vb + vc);
                    q = a + ab * (vb * den) + ac * (vc * den);
                }
            }
            best = std::min(best, gh::length(p - q));
        }
    }
    return best;
}
}  // namespace

TEST(winter_parts_on_every_vehicle) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    const auto cars = gh::list_cars(p);
    if (cars.size() < 100) return;  // a pack without the shipped vehicles
    KitOff off;
    gh::set_parts_kit(true);
    gh::load_kind_profiles(p);  // rigs, RVs, tractors are their own kinds (as the game loads them)
    struct KindsBack { ~KindsBack() { gh::reset_kind_profiles(); } } kinds_back;
    int heaters = 0, tire_sets = 0, wheel_sets = 0, missing = 0, in_view = 0;
    std::map<std::string, int> by_kind;
    for (const auto& ci : cars) {
        gh::CarDef def;
        std::string err;
        if (!gh::load_cardef(p, ci.folder, def, err)) continue;
        const gh::PartDef* block = gh::engine_block(def);
        const gh::PartDef* bh = def.part(gh::kBlockHeaterId);
        if (block && gh::block_heater_kind(def, &p)) {
            if (!bh) { std::printf("  no block heater: %s\n", ci.folder.c_str()); ++missing; continue; }
            ++heaters;
            ++by_kind[def.kind_id];
            if (gh::block_heater_in_view(p, def)) ++in_view; else std::printf("  heater hidden: %s\n", ci.folder.c_str());
            CHECK(bh->custom && bh->region == gh::Region::engine && bh->attach_dep == std::vector<int>{block->id});
            CHECK(bh->bolts.size() == 2 && bh->mutex == 0 && bh->cost_max > bh->cost_min);
            CHECK(std::find(block->remove_dep.begin(), block->remove_dep.end(), gh::kBlockHeaterId) != block->remove_dep.end());
            gh::Auto stock(def);
            stock.fill_stock(3);
            CHECK(bool(stock.can_attach(gh::kBlockHeaterId)));  // a bolt-on to the stock vehicle
            if (!stock.can_attach(gh::kBlockHeaterId)) std::printf("  heater won't go on: %s\n", ci.folder.c_str());
            CHECK(stock.attach(gh::kBlockHeaterId, 3) && !stock.can_remove(block->id));  // the heater comes out first
        } else {
            CHECK(!bh);  // bikes, karts, ATVs, race cars, the buggies' air-cooled engines: none
        }
        // winter tires at every kit wheel of a road car, truck, van or SUV
        if (def.part(1105) && !gh::stance_class_label(def, &p).empty() && def.kind_id == "car") {
            std::vector<int> want;
            for (int pos = 0; pos < 4; ++pos) {
                const gh::PartDef* ww = def.part(1105 + 10 * pos);
                const gh::PartDef* wt = def.part(1150 + 10 * pos + gh::kWinterTyreK);
                if (!ww) continue;
                CHECK(wt && wt->name.find("Winter Tire") != std::string::npos && wt->sizes && wt->mutex == ww->mutex);
                if (!wt) { std::printf("  no winter tire: %s %d\n", ci.folder.c_str(), pos); continue; }
                CHECK(wt->attach_dep == ww->attach_dep && wt->bolts.size() == ww->bolts.size());
                for (int d : ww->attach_dep) want.push_back(d);
                want.push_back(wt->id);
            }
            gh::Auto stock(def);
            stock.fill_stock(3);
            const bool route = gh::upgrade_route(stock, want).has_value();
            CHECK(route);  // the kit rims and winter tires go on in place of the stock wheels
            if (!route) std::printf("  winter set won't fit: %s\n", ci.folder.c_str());
            ++tire_sets;
        }
        if (def.kind_id == "rig" || def.kind_id == "rv") {
            std::vector<int> want;
            for (const auto& q : def.parts)
                if (q.custom && q.name.find(" Winter Wheel") != std::string::npos) {
                    const gh::PartDef* w = def.part(q.stands_for.at(0));
                    CHECK(w && !w->custom && w->bolts.size() == q.bolts.size() && w->mutex != 0 && w->mutex == q.mutex);
                    want.push_back(q.id);
                }
            CHECK(want.size() >= 2);
            if (want.size() < 2) std::printf("  no winter wheels: %s\n", ci.folder.c_str());
            gh::Auto stock(def);
            stock.fill_stock(3);
            CHECK(gh::upgrade_route(stock, want).has_value());
            ++wheel_sets;
        }
    }
    std::printf("  block heaters on %d vehicles (car %d, rig %d, rv %d, tractor %d), winter tires on %d, winter wheels on %d\n", heaters,
                by_kind["car"], by_kind["rig"], by_kind["rv"], by_kind["tractor"], tire_sets, wheel_sets);
    std::printf("  heaters in plain view on the Engine tab: %d of %d\n", in_view, heaters);
    CHECK(missing == 0 && heaters >= 150 && tire_sets >= 90 && wheel_sets >= 30 && in_view * 10 >= heaters * 9);
    // drawn: the heater sits on its block, its bolts on its head; the winter tires and wheels have meshes
    for (const char* folder : {"Mustang", "escort", "F350", "pontiac_sunfire_2003", "autocar_a64", "airstream_motorhome", "bigvalley_4440_1978"}) {
        gh::CarDef def;
        std::string err;
        gh::Model m;
        if (!gh::load_cardef(p, folder, def, err) || !gh::load_model(p, std::string("cars/") + folder + "/" + folder + ".gltf", m, err)) {
            CHECK(false);
            continue;
        }
        const gh::PartDef* bh = def.part(gh::kBlockHeaterId);
        const gh::PartDef* block = gh::engine_block(def);
        CHECK(bh && block);
        if (!bh || !block) continue;
        float touch = 1e30f;
        for (const auto& d : m.parts)
            if (d.node == bh->mesh)
                for (uint32_t k = d.first; k < d.first + d.count; ++k) touch = std::min(touch, nearest_surface(m, block->mesh, m.vertices[k].pos));
        CHECK(touch < 0.5f);
        for (const auto& b : bh->bolts) CHECK(nearest(m, bh->mesh, b.data()) < 1.2f);
        int winter_meshes = 0;
        for (const auto& q : def.parts)
            if (q.custom && q.name.find("Winter") != std::string::npos)
                for (const auto& d : m.parts) if (d.node == q.mesh && d.count > 0) { ++winter_meshes; break; }
        CHECK(def.kind_id == "tractor" ? winter_meshes == 0 : winter_meshes >= 2);  // tractors keep their lug tires
        std::printf("  %s: heater touches the block (%.2f), %d winter meshes\n", folder, touch, winter_meshes);
    }
}

// Winter jobs (B4): in December to February customers ask for winter tires, block heaters and (semis, RVs) winter
// wheels, in their own winter words; every ask can be done (fitting its parts on the stock car meets it). Summer: rare.
TEST(winter_wishes_in_snow_months) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    if (!p.exists("cars/autocar_a64/car.json")) return;
    KitOff off;
    gh::set_parts_kit(true);
    gh::load_kind_profiles(p);
    struct Back { ~Back() { gh::reset_kind_profiles(); gh::set_pick_month(0); } } back;
    gh::CommentBook book;
    CHECK(gh::load_comments(p, book));
    const auto decals = gh::load_decals(p);
    uint32_t seed = 11;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
    auto count = [&](int month, int& tires, int& heaters, int& wheels, int& jobs) {
        gh::set_pick_month(month);
        tires = heaters = wheels = jobs = 0;
        for (const char* folder : {"Mustang", "F350", "pontiac_sunfire_2003", "escort", "autocar_a64", "airstream_motorhome", "bigvalley_4440_1978"}) {
            gh::CarDef def;
            std::string err;
            if (!gh::load_cardef(p, folder, def, err)) { CHECK(false); continue; }
            for (int n = 0; n < 40; ++n) {
                auto j = gh::make_random_job(book, def, rnd, {4, true, true, true});
                if (!j) continue;
                gh::add_extras(*j, def, decals, 4, rnd);
                ++jobs;
                for (const auto& e : j->extras) {
                    std::vector<int> fit;
                    if (e.kind == gh::Job::Extra::upgrade && e.a == gh::kBlockHeaterId) { ++heaters; fit = {e.a}; }
                    if (e.kind == gh::Job::Extra::wheels && !e.parts.empty()) {
                        const std::string nm = def.part(e.parts.back())->name;
                        if (nm.find("Winter Tire") != std::string::npos) { ++tires; fit = e.parts; }
                        if (nm.find("Winter Wheel") != std::string::npos) { ++wheels; fit = e.parts; }
                    }
                    if (fit.empty()) continue;
                    const auto up = gh::upgraded_car(def, fit);
                    CHECK(up.has_value());
                    if (up) for (int id : fit) CHECK(up->is_fitted(id));
                }
            }
        }
    };
    int t, h, w, jobs;
    count(1, t, h, w, jobs);
    std::printf("  January: %d jobs, %d winter tire asks, %d block heater asks, %d winter wheel asks\n", jobs, t, h, w);
    CHECK(jobs > 150 && t >= 10 && h >= 20 && w >= 3);
    int t7, h7, w7, j7;
    count(7, t7, h7, w7, j7);
    std::printf("  July: %d jobs, %d winter tire asks, %d block heater asks, %d winter wheel asks\n", j7, t7, h7, w7);
    CHECK(w7 == 0 && h7 * 3 < h && t7 * 3 < t);
}

// D4 holiday sales: Haunted Auction in Halloween week, Boxing Day Clearance, Black Friday (day after Thanksgiving)
TEST(holiday_sales_days) {
    CHECK(gh::holiday_sale_day(2026, 12, 26, 0.9f) == gh::SaleDay::clearance);
    CHECK(gh::holiday_sale_day(2026, 10, 31, 0.9f) == gh::SaleDay::haunted);
    CHECK(gh::holiday_sale_day(2026, 10, 27, 0.1f) == gh::SaleDay::haunted && gh::holiday_sale_day(2026, 10, 27, 0.9f) == gh::SaleDay::none);
    CHECK(gh::holiday_sale_day(2026, 10, 10, 0.0f) == gh::SaleDay::none && gh::holiday_sale_day(2026, 12, 25, 0.0f) == gh::SaleDay::none);
    CHECK(gh::black_friday(2026, 11, 27) && !gh::black_friday(2026, 11, 26) && gh::black_friday(2025, 11, 28) && gh::black_friday(2024, 11, 29));
    CHECK(!gh::black_friday(2026, 12, 27));
    CHECK(std::string(gh::sale_day_banner(gh::SaleDay::haunted)) == "HAUNTED AUCTION");
    CHECK(gh::sale_day_fits(gh::SaleDay::haunted, "coachman_hearse", "1959 Coachman Hearse") &&
          !gh::sale_day_fits(gh::SaleDay::haunted, "honda_civic", "2006 Honda Civic"));
    CHECK(gh::sale_day_fits(gh::SaleDay::clearance, "honda_civic", "2006 Honda Civic") && gh::sale_day_fits(gh::SaleDay::clearance, "x", "a bike", true));
}
