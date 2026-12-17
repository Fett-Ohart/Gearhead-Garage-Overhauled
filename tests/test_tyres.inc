// Tires and rims (Enhanced): the library's tire and rim parts (tools/parts/make_wheels.py, rules in wheels.py), fitted
// into the 5 kits by the library fitting; they swap with the car's own wheel per position, a tire needs a rim, the
// rim needs the brake. Uses lib_pack_dir() / lib_find() from test_partlib.inc.

namespace {

const char* const kWheelPos[4] = {"Front Left", "Front Right", "Back Left", "Back Right"};
const char* const kTyres[5] = {"Whitewall Tire", "Raised Letter Tire", "All-Terrain Tire", "Drag Slick Tire", "Low-Profile Tire"};
const char* const kRims[5] = {"Steel Hubcap Rim", "Chrome 5-Spoke", "Wire Rim", "Slotted Mag Rim", "Alloy Rim"};

bool wheel_range(int id) { return id >= 1100 && id < 1140; }

int part_named(const gh::CarDef& d, const std::string& name) {
    for (const auto& p : d.parts) if (p.name == name) return p.id;
    return -1;
}

}  // namespace

TEST(tyres_library_entries) {
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    const auto lib = gh::list_library(pack, nullptr);
    int tires = 0, rims = 0;
    std::set<int> hints;
    std::string err;
    for (const auto& p : lib) {
        const bool tire = p.id.find("_tyre_") != std::string::npos, rim = p.id.find("_rim_") != std::string::npos;
        if (!tire && !rim) continue;
        tires += tire;
        rims += rim;
        CHECK(p.official && p.fits == gh::Fits::car && p.region == 3 && p.aftermarket && !p.universal);
        CHECK(p.spot.rfind("wheel_", 0) == 0 && !p.uniform);   // fitted per axis to the car's wheel
        CHECK(wheel_range(p.id_hint) && hints.insert(p.id_hint).second);
        CHECK(p.cost_min > 0 && p.cost_max > p.cost_min);
        if (rim) {
            CHECK(p.bolts.size() == 5);                       // lug nuts on the rim
            CHECK(!p.swaps.empty() && p.swaps[0].ends_with(" Wheel") && p.needs.size() == 1 && p.needs[0].ends_with(" Brake"));
        } else {
            CHECK(p.bolts.empty());                           // the tire sits on the rim
            CHECK(p.needs.size() == 1 && p.needs[0].ends_with(" Steel Hubcap Rim") && p.covers.size() == 5);
        }
        gh::Model m;
        CHECK(gh::load_lib_mesh(pack, p, m, err) && !m.vertices.empty());
        bool rubber = false, chrome_or_metal = false;
        for (const auto& dp : m.parts) { rubber |= dp.rubber; chrome_or_metal |= !dp.rubber; }
        CHECK(tire ? rubber : chrome_or_metal);               // matte rubber tires, metal rims
        CHECK(m.vertices.size() / 3 <= 2000);                 // a tire + a rim stay near 3k triangles
    }
    CHECK(tires == 20 && rims == 20);
    // prices: chrome and wire cost more than the plain steel rim, slicks more than whitewalls
    auto price = [&](const char* id) { const gh::LibPart* p = lib_find(lib, id); return p ? p->cost_max : 0.f; };
    CHECK(price("front_left_rim_chrome5") > price("front_left_rim_steel") && price("front_left_rim_wire") > price("front_left_rim_mag"));
    CHECK(price("back_right_tyre_slick") > price("back_right_tyre_whitewall"));
    // the right side's parts face the other way: outer face at +z
    gh::Model l, r;
    CHECK(gh::load_lib_mesh(pack, *lib_find(lib, "front_left_rim_chrome5"), l, err) &&
          gh::load_lib_mesh(pack, *lib_find(lib, "front_right_rim_chrome5"), r, err));
    CHECK(l.min.z < -9.5f && r.max.z > 9.5f && std::fabs(l.min.z + r.max.z) < 0.01f);
}

TEST(tyres_kind_check) {
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    const auto lib = gh::list_library(pack, nullptr);
    const gh::LibPart* tire = lib_find(lib, "front_left_tyre_allterrain");
    CHECK(tire != nullptr);
    if (!tire) return;
    gh::CarDef def;
    def.folder = "bike";
    gh::VehicleMounts bike;
    bike.kind = "bike";
    gh::MountSpot s;
    s.size = {48, 48, 10};
    for (const char* n : {"wheel_fl", "wheel_f", "wheel_r"}) { s.name = n; bike.spots.push_back(s); }
    gh::Model m;
    const gh::FitResult r = gh::fit_part(*tire, m, def, bike);   // a car tire never fits a bike, even on a wheel spot
    CHECK(!r.ok && r.why.find("car part") != std::string::npos);
    gh::LibPart bt = *tire;                                       // a bike tire (later): front / rear spots, kind bike
    bt.fits = gh::Fits::bike;
    bt.spot = "wheel_f";
    bt.needs.clear();
    bt.covers.clear();
    CHECK(gh::fit_part(bt, m, def, bike).ok);
    gh::VehicleMounts car;
    CHECK(gh::load_mounts(pack, nullptr, "Mustang", car) && car.kind == "car");
    gh::CarDef mustang;
    std::string err;
    CHECK(gh::load_cardef(pack, "Mustang", mustang, err, false));
    bt.spot = "wheel_fl";
    const gh::FitResult on_car = gh::fit_part(bt, m, mustang, car);
    CHECK(!on_car.ok && on_car.why.find("bike part") != std::string::npos);
}

TEST(tyres_in_the_kits_swap_with_the_wheel) {
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    KitOff guard;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    std::string err;
    int cars = 0;
    for (const auto& car : kit_cars()) {
        if (!pack.exists("parts/cars/" + car + "/parts.json")) continue;   // the escort: kept without a kit in this pack
        gh::set_parts_kit(false);
        gh::CarDef off;
        CHECK(gh::load_cardef(pack, car, off, err));
        for (const auto& p : off.parts) CHECK(!wheel_range(p.id));           // Original: none of them
        gh::set_parts_kit(true);
        gh::CarDef d;
        CHECK(gh::load_cardef(pack, car, d, err));
        int n = 0;
        for (const auto& p : d.parts)
            if (wheel_range(p.id)) { ++n; CHECK(p.custom && p.kit && p.region == gh::Region::running_gear); }
        // every car with 4 wheels has all 40; the sleigh (skis) has none; the Indycar takes racing ones only (steel
        // rim spot, mag and alloy rims, slicks and low-profile tires: 20, full-parts pass)
        const bool wheels = part_named(off, "Front Left Wheel") >= 0;
        if (car == "Indycar") {
            CHECK(n == 20);
            CHECK(part_named(d, "Front Left Whitewall Tire") < 0 && part_named(d, "Front Left Drag Slick Tire") >= 0);
            ++cars;
            continue;
        }
        CHECK(n == (wheels ? 40 : 0));
        if (!wheels) { CHECK(car == "santa"); continue; }
        ++cars;
        // every position: the stock wheel / rims / tires
        for (int w = 0; w < 4; ++w) {
            const std::string pre = kWheelPos[w];
            const int wheel = part_named(d, pre + " Wheel"), brake = part_named(d, pre + " Brake");
            int rim[5], tire[5];
            for (int i = 0; i < 5; ++i) { rim[i] = part_named(d, pre + " " + kRims[i]); tire[i] = part_named(d, pre + " " + kTyres[i]); }
            CHECK(wheel >= 0 && brake >= 0);
            for (int i = 0; i < 5; ++i) CHECK(wheel_range(rim[i]) && wheel_range(tire[i]));
            if (wheel < 0 || brake < 0) continue;
            gh::Auto a(d);
            a.fill_stock(3);
            CHECK(a.is_fitted(wheel));
            for (int i = 0; i < 5; ++i) CHECK(a.can_attach(rim[i]).code == gh::FitCheck::conflict);   // the wheel is on
            CHECK(a.can_attach(tire[0]).code == gh::FitCheck::needs_parts);                           // no rim
            CHECK(a.remove(wheel));
            CHECK(a.remove(brake));
            CHECK(a.can_attach(rim[1]).code == gh::FitCheck::needs_parts);                            // the hub first
            CHECK(a.attach(brake, 3) && a.attach(rim[1], 3));
            CHECK(a.can_attach(wheel).code == gh::FitCheck::conflict);                                // rim or wheel
            CHECK(a.can_attach(rim[3]).code == gh::FitCheck::conflict);                               // one rim
            CHECK(!a.can_remove(brake));                                                              // behind the rim
            CHECK(a.attach(tire[3], 3));                                                              // any tire on any rim
            CHECK(a.can_attach(tire[0]).code == gh::FitCheck::conflict);                              // one tire
            CHECK(a.can_remove(rim[1]).code == gh::FitCheck::blocked);                                // tire off first
            CHECK(gh::car_complete(a, 0));                                                            // the pair stands for the wheel
            CHECK(a.remove(tire[3]) && a.remove(rim[1]));
            CHECK(a.attach(rim[0], 3) && a.attach(tire[4], 3));                                       // the anchor rim too
            CHECK(a.remove(tire[4]) && a.remove(rim[0]) && a.attach(wheel, 3));                       // and back to stock
            CHECK(gh::car_complete(a, 0));
        }
        // stock part and bolt counts unchanged: every one of them is aftermarket
        gh::Auto stock(d);
        stock.fill_stock(3);
        for (const auto& f : stock.fitted()) CHECK(!wheel_range(f.id));
        // random junk / customer cars never bring them
        std::mt19937 g{7};
        std::uniform_real_distribution<float> u(0, 1);
        gh::Auto r(d);
        r.random_fill(gh::skill_level(3), [&] { return u(g); });
        for (const auto& f : r.fitted()) CHECK(!wheel_range(f.id));
    }
    CHECK(cars >= 12);   // all official cars but the sleigh (the escort is checked in kit_pack_dir tests)
    // meshes: in the Enhanced model (hidden until fitted), none in the Original one
    gh::Model on, off;
    CHECK(gh::load_model(pack, "cars/Mustang/Mustang.gltf", on, err));
    gh::set_parts_kit(false);
    CHECK(gh::load_model(pack, "cars/Mustang/Mustang.gltf", off, err));
    int shown = 0, hidden = 0, in_off = 0;
    for (const auto& dp : on.parts)
        if (dp.node.find("tyre_") != std::string::npos || dp.node.find("rim_") != std::string::npos) (dp.open_state ? hidden : shown)++;
    for (const auto& dp : off.parts) in_off += dp.node.find("tyre_") != std::string::npos || dp.node.find("rim_") != std::string::npos;
    CHECK(hidden > 0 && shown == 0 && in_off == 0);
}

TEST(tyres_fit_like_the_kit) {
    gh::ScopedNoSideSwap raw_names;  // compares against the kit data's own names
    // The kit pipeline (tools/parts/fitlib.py) and the game's fit_part give the same parts.
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    const auto lib = gh::list_library(pack, nullptr);
    std::string err;
    int cars = 0;
    for (const auto& car : kit_cars()) {   // every kit car with wheels in this pack (all but the sleigh and the escort)
        if (!pack.exists("parts/cars/" + car + "/parts.json")) continue;
        gh::CarDef full;
        CHECK(gh::load_merged_cardef(pack, nullptr, car, full, err));
        if (part_named(full, "Front Left Wheel") < 0) continue;   // the sleigh
        if (car == "Indycar") continue;                            // racing tires only (checked above)
        ++cars;
        gh::CarDef d = full;  // the car with its kit, before the tires and rims went in
        d.parts.erase(std::remove_if(d.parts.begin(), d.parts.end(), [](const gh::PartDef& p) { return wheel_range(p.id); }), d.parts.end());
        for (auto& p : d.parts) {  // and the bits the tires were given
            uint32_t m = 0;
            for (const auto& q : full.parts) if (wheel_range(q.id) && q.name.ends_with("Tire")) m |= q.mutex;
            p.mutex &= ~m;
            p.remove_dep.erase(std::remove_if(p.remove_dep.begin(), p.remove_dep.end(), wheel_range), p.remove_dep.end());
        }
        gh::VehicleMounts mu;
        CHECK(gh::load_mounts(pack, nullptr, car, mu));
        for (int w = 0; w < 4; ++w)
            for (int k = 0; k < 10; ++k) {
                const std::string name = std::string(kWheelPos[w]) + " " + (k < 5 ? kRims[k] : kTyres[k - 5]);
                const gh::LibPart* lp = nullptr;
                for (const auto& q : lib) if (q.name == name) lp = &q;
                CHECK(lp != nullptr);
                if (!lp) continue;
                gh::Model mesh;
                CHECK(gh::load_lib_mesh(pack, *lp, mesh, err));
                const gh::FitResult r = gh::fit_part(*lp, mesh, d, mu);
                CHECK(r.ok);
                if (!r.ok) { std::printf("  %s %s: %s\n", car.c_str(), name.c_str(), r.why.c_str()); continue; }
                const gh::PartDef* kp = full.part(r.part.id);
                CHECK(kp && kp->name == name);
                if (!kp || kp->name != name) continue;
                // (the first tire of a position gets its swap bit from the next one: compared at the end)
                CHECK((r.part.mutex == kp->mutex || k == 5) && r.part.attach_dep == kp->attach_dep && r.part.stands_for == kp->stands_for);
                CHECK(r.part.mesh == kp->mesh && r.part.bolts.size() == kp->bolts.size() && r.part.cost_max == kp->cost_max);
                for (size_t b = 0; b < std::min(r.part.bolts.size(), kp->bolts.size()); ++b)
                    for (int a = 0; a < 3; ++a) CHECK(std::fabs(r.part.bolts[b][size_t(a)] - kp->bolts[b][size_t(a)]) < 0.05f);
                // as the pipeline did: the part and its patches go onto the car before the next one
                gh::PartDef np = r.part;
                d.parts.push_back(np);
                for (const auto& pt : r.patches)
                    for (auto& q : d.parts)
                        if (q.id == pt.id) {
                            q.mutex |= pt.mutex;
                            for (int x : pt.remove_dep) q.remove_dep.push_back(x);
                        }
            }
        // after all 40: the rims wait for the tires exactly like in the kit
        for (const auto& q : full.parts) {
            if (!wheel_range(q.id)) continue;
            const gh::PartDef* mine = d.part(q.id);
            CHECK(mine && mine->mutex == q.mutex);
            if (!mine) continue;
            auto a = mine->remove_dep, b = q.remove_dep;
            std::sort(a.begin(), a.end());
            std::sort(b.begin(), b.end());
            CHECK(a == b);
        }
    }
    CHECK(cars >= 11);   // all but the sleigh and the Indycar (racing tires only, checked above)
}

TEST(tyres_wheel_spots_on_code_made_cars) {
    // The code-made cars call their wheels "Left Front Wheel" / "Right Rear Wheel": the spot guess still finds them,
    // so the library's tires and rims fit them too.
    gh::CarDef def;
    def.folder = "made";
    gh::Model m;
    const char* names[4] = {"Left Front Wheel", "Right Front Wheel", "Left Rear Wheel", "Right Rear Wheel"};
    const float xs[4] = {-90, -90, 100, 100}, zs[4] = {-55, 55, -55, 55};
    for (int i = 0; i < 4; ++i) {
        gh::PartDef p;
        p.id = 1000 + i;
        p.name = names[i];
        p.region = gh::Region::running_gear;
        p.mesh = std::string("^") + names[i];
        def.parts.push_back(p);
        gh::DrawPart dp;
        dp.node = p.mesh;
        dp.first = uint32_t(m.vertices.size());
        for (float dx : {-24.f, 24.f})
            for (float dz : {-8.f, 8.f}) {
                gh::Vertex v{};
                v.pos[0] = xs[i] + dx; v.pos[1] = -20 + dx; v.pos[2] = zs[i] + dz;
                m.vertices.push_back(v);
            }
        dp.count = 4;
        m.parts.push_back(dp);
    }
    const gh::VehicleMounts g = gh::guess_mounts(m, def, nlohmann::json::object());
    const gh::MountSpot* fl = g.spot("wheel_fl");
    const gh::MountSpot* br = g.spot("wheel_br");
    CHECK(fl && br && g.spot("wheel_fr") && g.spot("wheel_bl"));
    if (fl && br) {
        CHECK(std::fabs(fl->pos.x + 90) < 0.01f && std::fabs(fl->pos.z + 55) < 0.01f && std::fabs(fl->size.x - 48) < 0.01f);
        CHECK(std::fabs(br->pos.x - 100) < 0.01f && std::fabs(br->pos.z - 55) < 0.01f);
        CHECK(fl->rot.y == 0);
    }
    // built facing +x like the Model Creator's cars (front wheels at +x, left at +z): the spots turn half round, so a
    // left tire's outer face still faces out (+z there)
    for (auto& v : m.vertices) { v.pos[0] = -v.pos[0]; v.pos[2] = -v.pos[2]; }
    const gh::VehicleMounts t = gh::guess_mounts(m, def, nlohmann::json::object());
    const gh::MountSpot* tfl = t.spot("wheel_fl");
    CHECK(tfl && tfl->pos.x > 0 && tfl->pos.z > 0 && tfl->rot.y == 180);
    const std::string dir = lib_pack_dir();
    if (dir.empty() || !tfl) return;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    const auto lib = gh::list_library(pack, nullptr);
    const gh::LibPart* rim = lib_find(lib, "front_left_rim_wire");
    gh::Model rm;
    std::string err;
    CHECK(rim && gh::load_lib_mesh(pack, *rim, rm, err));
    gh::PartDef brake;
    brake.id = 1010;
    brake.name = "Left Front Brake";
    brake.region = gh::Region::running_gear;
    def.parts.push_back(brake);
    const gh::FitResult r = gh::fit_part(*rim, rm, def, t);
    CHECK(r.ok);
    if (r.ok) {
        gh::Vec3 hi;
        const gh::Vec3 lo = mesh_lo(r.meshes, &hi);
        CHECK(hi.z - tfl->pos.z > tfl->pos.z - lo.z);   // the face (and its lug nuts) on the outside
        for (const auto& b : r.part.bolts) CHECK(b[2] > tfl->pos.z);
    }
    // the model file keeps the list MAKE CAR fits
    gh::ModelDoc doc = gh::starter_model();
    doc.library = {"front_left_rim_wire", "front_left_tyre_whitewall"};
    gh::ModelDoc back;
    CHECK(gh::model_from_json(gh::model_to_json(doc), back, err) && back.library == doc.library);
}
