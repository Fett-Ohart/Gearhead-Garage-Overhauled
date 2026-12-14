// Tire sizes, stance kits and whitewalls (Enhanced, src/stance.* and src/autoparts.*): stance steps by class, the
// simple fit rule, the auto parts every class vehicle gets (stance kits 1140-1144, tire types and big rims
// 1150-1188), and the whitewall stripe color. Uses kit_pack_dir() and KitOff from test_kit.inc.
#include "autoparts.h"
#include "carlook.h"
#include "stance.h"
#include "painttaste.h"
#include "upgrades.h"
#include "tyregen.h"

namespace {
gh::CarDef stance_car(const char* cls, const char* kind_id = "car") {
    gh::CarDef d;
    d.kind = gh::VehicleKind::car;
    d.kind_id = kind_id;
    d.cls = cls;
    return d;
}
}  // namespace

TEST(stance_steps_by_class) {
    CHECK(gh::stance_class_label(stance_car("work")) == "Truck");
    CHECK(gh::stance_class_label(stance_car("muscle")) == "Muscle Car");
    CHECK(gh::stance_class_label(stance_car("race")).empty());
    CHECK(gh::stance_class_label(stance_car("holiday")).empty());
    CHECK(gh::stance_class_label(stance_car("family", "rig")).empty());
    CHECK(gh::stance_class_label(stance_car("", "atv")) == "Off-Road");
    const auto truck = gh::stance_steps_for(stance_car("work"));
    CHECK(truck.size() == 4 && truck.back() == "biglift");
    const auto muscle = gh::stance_steps_for(stance_car("muscle"));
    CHECK(std::find(muscle.begin(), muscle.end(), "rake") != muscle.end());
    CHECK(std::find(muscle.begin(), muscle.end(), "biglift") == muscle.end());
    gh::CarDef own = stance_car("sport");
    own.stance_steps = {"lowered", "nonsense", "lifted"};
    const auto o = gh::stance_steps_for(own);
    CHECK(o.size() == 2 && o[0] == "lowered" && o[1] == "lifted");
}

TEST(stance_fit_rule_and_labels) {
    gh::CarDef car = stance_car("muscle");
    CHECK(gh::tyre_fit_problem(car, "", 0).empty());
    CHECK(gh::tyre_fit_problem(car, "", 1).empty());
    CHECK(!gh::tyre_fit_problem(car, "", 2).empty());          // Huge tires need a lift
    CHECK(gh::tyre_fit_problem(car, "lifted", 2).empty());
    CHECK(!gh::tyre_fit_problem(car, "slammed", 1).empty());   // slammed: Stock only
    CHECK(gh::tyre_fit_problem(car, "slammed", 0).empty());
    gh::CarDef truck = stance_car("work");
    CHECK(gh::tyre_fit_problem(truck, "", 2).empty());         // trucks have the arch room
    CHECK(gh::tyre_label(0, false).empty() && gh::tyre_label(2, true) == "Huge Wide" && gh::tyre_label(0, true) == "Wide");
    CHECK(gh::tyre_price_factor(0, false) == 1.0f && gh::tyre_price_factor(2, false) > gh::tyre_price_factor(1, false));
    for (const auto& s : {std::string("Huge"), std::string("Big"), std::string("Stock")})
        CHECK(std::string(gh::tyre_size_label(s == "Huge" ? 2 : s == "Big" ? 1 : 0)) == s);
}

TEST(stance_auto_parts_on_kit_cars) {
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    {   // the class list the official cars use (talk/vehicles.txt)
        std::filesystem::create_directories(std::filesystem::path(dir) / "talk");
        std::ofstream(std::filesystem::path(dir) / "talk" / "vehicles.txt") << "; test\nMustang | 1967 | muscle\nf150 | 1979 | work\n";
    }
    KitOff off;
    gh::set_parts_kit(true);
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    gh::CarDef m;
    std::string err;
    CHECK(gh::load_cardef(pack, "Mustang", m, err));
    const gh::PartDef* rake = m.part(gh::kStanceKitId0 + 2);
    CHECK(rake && rake->name == "Muscle Car Rake Kit" && rake->custom && rake->stance_step == "rake");
    CHECK(!m.part(gh::kStanceKitId0 + 4));  // no Big Lift on a muscle car
    uint32_t others = 0, bit = 0;
    for (const auto& p : m.parts) {
        if (!p.stance_step.empty()) { CHECK(bit == 0 || p.mutex == bit); bit = p.mutex; }
        else others |= p.mutex;
    }
    CHECK(bit != 0 && (bit & others) == 0);  // one stance at a time, sharing nothing else
    CHECK(!m.part(1150));                     // mud tires: trucks and off-road only
    for (int pos = 0; pos < 4; ++pos) {
        const gh::PartDef* ww = m.part(1105 + 10 * pos);
        CHECK(ww && ww->sizes && ww->stripe == "wide");
        for (int k = 1; k <= 5; ++k) {
            const gh::PartDef* t = m.part(1150 + 10 * pos + k);
            CHECK(t && t->sizes && !t->stripe.empty() && t->stands_for.empty() && t->attach_dep == ww->attach_dep);
            CHECK(t && t->mutex == ww->mutex);
        }
        const gh::PartDef* rim = m.part(1100 + 10 * pos);
        CHECK(rim && std::find(rim->remove_dep.begin(), rim->remove_dep.end(), 1151 + 10 * pos) != rim->remove_dep.end());
        const gh::PartDef* big = m.part(1156 + 10 * pos);
        CHECK(big && big->name.find("Big Chrome Rim") != std::string::npos && big->mutex == rim->mutex);
    }
    CHECK(m.part(1105)->name.find("Whitewall") != std::string::npos);
    CHECK(m.part(1151)->name == m.part(1105)->name.substr(0, m.part(1105)->name.find("Whitewall")) + "Thin Whitewall Tire");
    gh::CarDef f;
    CHECK(gh::load_cardef(pack, "f150", f, err));
    CHECK(f.part(1150) && f.part(1150)->name.find("Mud Tire") != std::string::npos);
    CHECK(f.part(gh::kStanceKitId0 + 4) && f.part(gh::kStanceKitId0 + 4)->name == "Truck Big Lift Kit");
    for (const auto& p : f.parts) CHECK(p.name != "Lift Kit");  // the old shocks-only kit is "Lift Shocks" now
    // the meshes come with the model, hidden until fitted
    gh::Model model;
    CHECK(gh::load_model(pack, "cars/Mustang/Mustang.gltf", model, err));
    for (const char* node : {"^stance_rake", "^fltyre_thinwall", "^brtyre_portawall", "^flbigrim_chrome5"}) {
        bool found = false;
        for (const auto& d : model.parts)
            if (d.node == node) { found = true; CHECK(d.open_state && d.count > 0); }
        CHECK(found);
    }
    // Original: no auto parts at all
    gh::set_parts_kit(false);
    gh::CarDef orig;
    CHECK(gh::load_cardef(pack, "Mustang", orig, err));
    for (const auto& p : orig.parts) CHECK(!gh::auto_part_id(p.id));
}

TEST(stance_whitewall_stripe_color) {
    gh::Model m;
    gh::DrawPart rubber, ring, other;
    rubber.node = ring.node = "^fltyre_thinwall";
    rubber.color[0] = rubber.color[1] = rubber.color[2] = 0.08f;
    ring.color[0] = ring.color[1] = ring.color[2] = 0.93f;
    other.node = "^fltyre_redline";
    other.color[0] = 0.93f;
    m.parts = {rubber, ring, other};
    gh::CarDef def;
    gh::PartDef t;
    t.id = 1151; t.mesh = "^fltyre_thinwall"; t.stripe = "thin";
    gh::PartDef r;
    r.id = 1152; r.mesh = "^fltyre_redline"; r.stripe = "redline";
    def.parts = {t, r};
    gh::CarLook look;
    const std::vector<gh::Rgb> chart = {{1, 1, 1}, {0.2f, 0.3f, 0.9f}};
    CHECK(gh::build_part_looks(m, &def, look, {1, 0, 0}, chart).empty());  // white: nothing to change
    look.stripe = 1;
    const auto pl = gh::build_part_looks(m, &def, look, {1, 0, 0}, chart);
    CHECK(pl.size() == 3);
    CHECK(pl[0].mode == 0);                                  // the rubber stays black
    CHECK(pl[1].mode == 2 && pl[1].color[2] == 0.9f);        // the ring takes the color
    CHECK(pl[2].mode == 0);                                  // a red-line keeps its own red
}

TEST(stance_buyers_and_scores) {
    gh::OwnedCar c;
    CHECK(gh::paint_tastes(c, {}).empty());
    auto has = [&](gh::PaintTaste t) { const auto v = gh::paint_tastes(c, {}); return std::find(v.begin(), v.end(), t) != v.end(); };
    gh::OwnedPart lift;
    lift.id = 1143;
    c.parts = {lift};
    CHECK(has(gh::PaintTaste::lift_fan) && !has(gh::PaintTaste::low_fan));
    c.parts[0].id = 1140;
    CHECK(has(gh::PaintTaste::low_fan) && !has(gh::PaintTaste::lift_fan));
    c.parts[0].id = 1161;  // a thin whitewall
    CHECK(has(gh::PaintTaste::whitewall_fan));
    CHECK(std::string(gh::paint_taste_line(gh::PaintTaste::whitewall_fan)).find("Whitewalls") == 0);
    CHECK(gh::paint_taste_factor(gh::PaintTaste::lift_fan) > 1.0f);
    // scores: low handles better, a big lift handles worse and looks the part
    gh::PartDef low, big;
    low.custom = big.custom = true;
    low.stance_step = "lowered";
    big.stance_step = "biglift";
    CHECK(gh::perf_gain(low).handling > 0 && gh::perf_gain(big).handling < 0 && gh::perf_gain(big).looks >= gh::perf_gain(low).looks);
}

TEST(stance_tire_builder) {
    gh::TireSpec t = gh::stripe_spec("double");
    CHECK(t.rings.size() == 2 && t.tread == gh::TireTread::street);
    const auto pieces = gh::make_tire(t, {10, 20, 30}, 25, 18, 1);
    CHECK(pieces.size() == 3 && pieces[0].rubber && !pieces[1].rubber && !pieces[0].verts.empty());
    float lo = 1e9f, hi = -1e9f;
    for (const auto& v : pieces[0].verts) { lo = std::min(lo, v.pos[1]); hi = std::max(hi, v.pos[1]); }
    CHECK(std::fabs(lo - (20 - 25)) < 0.5f && std::fabs(hi - (20 + 25)) < 0.5f);  // the size it was asked
    for (const auto& v : pieces[1].verts) CHECK(v.pos[2] > 30);                    // rings on the outer face
    gh::TireSpec mud;
    mud.tread = gh::TireTread::mud;
    CHECK(gh::make_tire(mud, {0, 0, 0}, 25, 18, -1)[0].verts.size() > gh::make_tire({}, {0, 0, 0}, 25, 18, -1)[0].verts.size());
    gh::TireSpec back;
    std::string err;
    CHECK(gh::tire_spec_from_json(gh::tire_spec_to_json(gh::stripe_spec("redline", mud)), back, err));
    CHECK(back.tread == gh::TireTread::mud && back.rings.size() == 1 && back.rings[0].color[0] > 0.7f);
    CHECK(!gh::tire_spec_from_json({{"tread", "square"}}, back, err) && !err.empty());
    CHECK(!gh::tire_spec_from_json({{"rings", {{{"from", 0.9}, {"to", 0.8}}}}}, back, err));
    CHECK(gh::stripe_styles().size() == 6);
}

TEST(stance_kits_move_between_vehicles) {
    gh::CarDef a = stance_car("work"), b = stance_car("work"), c = stance_car("muscle");
    for (gh::CarDef* d : {&a, &b, &c}) {
        for (const auto& step : gh::stance_steps_for(*d)) {
            gh::PartDef p;
            p.id = gh::kStanceKitId0 + int(std::find(std::begin(gh::kStanceSteps), std::end(gh::kStanceSteps), step) - std::begin(gh::kStanceSteps));
            p.custom = true;
            p.stance_step = step;
            p.lib = "stance:" + step + ":" + gh::stance_class_label(*d);
            d->parts.push_back(p);
        }
    }
    CHECK(gh::moved_part_id(a, 1143, b) == 1143);   // truck lift to another truck
    CHECK(gh::moved_part_id(a, 1143, c) == -1);     // not onto a muscle car (another class)
    CHECK(gh::moved_part_id(a, 1144, c) == -1);
    CHECK(gh::moved_part_id(a, 999, b) == -1);
}

TEST(tire_maker_farm_treads) {
    // every tread round-trips, and the lugged farm treads add lugs beyond the plain carcass
    const gh::Vec3 c{0, 0, 0};
    gh::TireSpec plain;
    plain.tread = gh::TireTread::smooth;
    const size_t base = gh::make_tire(plain, c, 40, 20, 1)[0].verts.size();
    for (int i = 0; i < gh::kTireTreads; ++i) {
        gh::TireSpec t;
        t.tread = gh::TireTread(i);
        gh::TireSpec back;
        std::string err;
        CHECK(gh::tire_spec_from_json(gh::tire_spec_to_json(t), back, err) && back.tread == t.tread);
        CHECK(std::string(gh::tire_tread_name(t.tread)).size() > 2);
        const auto pcs = gh::make_tire(t, c, 40, 20, i % 2 ? 1.0f : -1.0f);
        if (i >= 2) CHECK(pcs[0].verts.size() > base);
    }
    CHECK(std::string(gh::tire_tread_name(gh::TireTread::bar)) == "Bar Lug");
}
