// Class accessories (Enhanced): the library parts made for whole classes of vehicles (tools/parts/accessories.py,
// ids 1200-1299): every one loads, its bolts sit on its mesh, it fits the vehicles of its classes and never one of
// another class, and the slot rules keep two of a slot (two hood scoops, a bull bar and a grille guard) from going
// on together (src/partlib.cpp classes, slots, body spots, fit_class_accessories).

namespace {

bool acc_part(const gh::LibPart& p) { return p.id.rfind("acc_", 0) == 0; }

// distance from b to the nearest triangle (bolt heads sit on the part's surface)
float tri_dist(const float* a, const float* b_, const float* c, const std::array<float, 3>& q) {
    auto sub = [](const float* x, const float* y) { return gh::Vec3{x[0] - y[0], x[1] - y[1], x[2] - y[2]}; };
    const float p[3] = {q[0], q[1], q[2]};
    const gh::Vec3 ab = sub(b_, a), ac = sub(c, a), ap = sub(p, a);
    auto dot = [](gh::Vec3 u, gh::Vec3 v) { return u.x * v.x + u.y * v.y + u.z * v.z; };
    const float d1 = dot(ab, ap), d2 = dot(ac, ap);
    gh::Vec3 best;
    const float d00 = dot(ab, ab), d01 = dot(ab, ac), d11 = dot(ac, ac);
    const float den = d00 * d11 - d01 * d01;
    float v = den > 1e-12f ? (d11 * d1 - d01 * d2) / den : 0, w = den > 1e-12f ? (d00 * d2 - d01 * d1) / den : 0;
    if (v >= 0 && w >= 0 && v + w <= 1) {
        best = {ab.x * v + ac.x * w, ab.y * v + ac.y * w, ab.z * v + ac.z * w};
    } else {  // nearest point on an edge
        auto seg = [&](gh::Vec3 o, gh::Vec3 e) {
            const float t = std::clamp(dot({ap.x - o.x, ap.y - o.y, ap.z - o.z}, e) / std::max(dot(e, e), 1e-12f), 0.0f, 1.0f);
            return gh::Vec3{o.x + e.x * t, o.y + e.y * t, o.z + e.z * t};
        };
        const gh::Vec3 c1 = seg({0, 0, 0}, ab), c2 = seg({0, 0, 0}, ac), c3 = seg(ab, {ac.x - ab.x, ac.y - ab.y, ac.z - ab.z});
        auto d = [&](gh::Vec3 x) { return dot({ap.x - x.x, ap.y - x.y, ap.z - x.z}, {ap.x - x.x, ap.y - x.y, ap.z - x.z}); };
        best = d(c1) < d(c2) ? c1 : c2;
        if (d(c3) < d(best)) best = c3;
    }
    const gh::Vec3 r{ap.x - best.x, ap.y - best.y, ap.z - best.z};
    return std::sqrt(dot(r, r));
}

float nearest_surface(const gh::Model& m, const std::array<float, 3>& b) {
    float best = 1e30f;
    for (size_t i = 0; i + 2 < m.vertices.size(); i += 3)
        best = std::min(best, tri_dist(m.vertices[i].pos, m.vertices[i + 1].pos, m.vertices[i + 2].pos, b));
    return best;
}

float nearest_surface(const gh::ImportedModel& m, const std::array<float, 3>& b) {
    float best = 1e30f;
    for (const auto& im : m.meshes)
        for (size_t i = 0; i + 2 < im.verts.size(); i += 3)
            best = std::min(best, tri_dist(im.verts[i].pos, im.verts[i + 1].pos, im.verts[i + 2].pos, b));
    return best;
}

bool has_class(const std::vector<std::string>& cls, const char* c) { return std::find(cls.begin(), cls.end(), c) != cls.end(); }

}  // namespace

TEST(accessories_library_entries) {
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    const auto lib = gh::list_library(pack, nullptr);
    std::set<int> hints;
    std::set<std::string> slots;
    int n = 0, bikes = 0;
    std::string err;
    for (const auto& p : lib) {
        if (!acc_part(p)) { CHECK(p.classes.empty()); continue; }  // only the class accessories carry classes
        ++n;
        bikes += p.fits == gh::Fits::bike;
        CHECK(p.official && p.aftermarket && !p.universal && !p.classes.empty());
        CHECK(p.id_hint >= 1200 && p.id_hint < 1300 && gh::kit_part_id(p.id_hint) && hints.insert(p.id_hint).second);
        CHECK(p.cost_min > 0 && p.cost_max > p.cost_min && p.cost_max <= 1500);
        CHECK(!p.bolts.empty() && p.bolts.size() <= 16);
        if (!p.slot.empty()) slots.insert(p.slot);
        gh::Model m;
        CHECK(gh::load_lib_mesh(pack, p, m, err) && !m.vertices.empty());
        CHECK(m.vertices.size() / 3 <= 8000);
        for (const auto& b : p.bolts) {
            const float d = nearest_surface(m, b);
            if (d > 0.5f) std::printf("  %s: a bolt %.1f units off its mesh\n", p.id.c_str(), d);
            CHECK(d <= 0.5f);                                   // each bolt is a bolt head on the part
        }
        // saved and read back: the new fields survive
        gh::LibPart back;
        CHECK(gh::lib_part_from_json(gh::lib_part_to_json(p), back, err) && back.classes == p.classes && back.slot == p.slot &&
              back.clashes == p.clashes && back.slot_with == p.slot_with && back.conform == p.conform && back.anchor == p.anchor);
    }
    CHECK(n >= 70 && bikes >= 3);
    CHECK(slots.count("hood_scoop") && slots.count("front_bar") && slots.count("roof") && slots.count("bed_top"));
    // the class table ships with them
    const auto table = pack.load_json("parts/library/classes.json");
    CHECK(table && table->contains("vehicles") && (*table)["vehicles"].contains("Mustang"));
}

TEST(accessories_classes_and_fit) {
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    gh::AssetPack pack;
    CHECK(pack.open(dir));
    const auto lib = gh::list_library(pack, nullptr);
    std::string err;
    gh::CarDef mustang, f150;
    CHECK(gh::load_merged_cardef(pack, nullptr, "Mustang", mustang, err) && gh::load_merged_cardef(pack, nullptr, "f150", f150, err));
    const auto mc = gh::vehicle_classes(pack, mustang), fc = gh::vehicle_classes(pack, f150);
    CHECK(has_class(mc, "muscle") && has_class(mc, "classic") && has_class(mc, "car") && !has_class(mc, "pickup"));
    CHECK(has_class(fc, "pickup") && !has_class(fc, "muscle"));
    const gh::LibPart* shaker = lib_find(lib, "acc_shaker_scoop");
    const gh::LibPart* tonneau = lib_find(lib, "acc_tonneau");
    const gh::LibPart* lamps = lib_find(lib, "acc_bike_lamps");
    CHECK(shaker && tonneau && lamps);
    if (!shaker || !tonneau || !lamps) return;
    CHECK(gh::part_fits_classes(*shaker, mc) && !gh::part_fits_classes(*shaker, fc));
    CHECK(gh::part_fits_classes(*tonneau, fc) && !gh::part_fits_classes(*tonneau, mc));
    // a vehicle's "not" list: the Indycar takes none of them
    gh::CarDef indy;
    indy.folder = "Indycar";
    indy.cls = "race";
    const auto ic = gh::vehicle_classes(pack, indy);
    CHECK(has_class(ic, "race"));
    for (const auto& p : lib) if (acc_part(p)) CHECK(!gh::part_fits_classes(p, ic));

    gh::VehicleMounts mm, fm;
    CHECK(gh::load_mounts(pack, nullptr, "Mustang", mm, true) && gh::load_mounts(pack, nullptr, "f150", fm, true));
    CHECK(mm.body && mm.spot("hood_center") && mm.spot("chin") && mm.spot("rockers") && mm.spot("deck_rear"));
    CHECK(fm.spot("bed_box") && fm.spot("bed_front") && fm.spot("front_bar"));
    // wrong class: refused by fit_part too
    gh::Model sm, tm;
    CHECK(gh::load_lib_mesh(pack, *shaker, sm, err) && gh::load_lib_mesh(pack, *tonneau, tm, err));
    CHECK(!gh::fit_part(*tonneau, tm, mustang, mm, &lib).ok && !gh::fit_part(*shaker, sm, f150, fm, &lib).ok);
    const gh::FitResult sr = gh::fit_part(*shaker, sm, mustang, mm, &lib);
    CHECK(sr.ok && sr.part.id == 1200 && sr.part.bolts.size() == shaker->bolts.size());
    // the shaker sits on the hood (conformed to its top), not in the air or inside the engine
    if (sr.ok) {
        float lo = 1e30f;
        for (const auto& im : sr.meshes.meshes) for (const auto& v : im.verts) lo = std::min(lo, v.pos[1]);
        const gh::MountSpot* hc = mm.spot("hood_center");
        CHECK(std::fabs(lo - (hc->pos.y - hc->size.y * 0.5f)) < 6.0f);
    }

    // every class accessory that suits each car, fitted one after another
    for (auto* car : {&mustang, &f150}) {
        gh::VehicleMounts& m = car == &mustang ? mm : fm;
        const gh::ClassFit cf = gh::fit_class_accessories(pack, lib, *car, m);
        CHECK(cf.fitted.size() >= 20);
        std::map<std::string, std::vector<const gh::FitResult*>> by_slot;
        for (const auto& fr : cf.fitted) {
            const gh::LibPart* lp = nullptr;
            for (const auto& p : lib) if (p.official && p.name == fr.part.name && acc_part(p)) lp = &p;
            CHECK(lp && gh::part_fits_classes(*lp, m.classes));
            CHECK(fr.part.id >= 1200 && fr.part.id < 1300 && !car->part(fr.part.id));
            for (const auto& b : fr.part.bolts) {
                const float dist = nearest_surface(fr.meshes, b);
                if (dist > 1.5f) std::printf("  %s %s: a fitted bolt %.1f units off its mesh\n", car->folder.c_str(), fr.part.name.c_str(), dist);
                CHECK(dist <= 1.5f);                             // still on the part once fitted and bent
            }
            if (lp && !lp->slot.empty()) by_slot[lp->slot].push_back(&fr);
        }
        // the same slot: they share a swap bit, so only one goes on (a pickup's tonneau, bed rack and toolbox...)
        auto final_mutex = [&](const gh::FitResult* fr) {
            uint32_t mx = fr->part.mutex;
            for (const auto& o : cf.fitted)
                for (const auto& pt : o.patches) if (pt.id == fr->part.id) mx |= pt.mutex;
            return mx;
        };
        for (const auto& [slot, v] : by_slot)
            for (size_t i = 0; i < v.size(); ++i)
                for (size_t j = i + 1; j < v.size(); ++j) {
                    if (!(final_mutex(v[i]) & final_mutex(v[j])))
                        std::printf("  %s: %s and %s (slot %s) can go on together\n", car->folder.c_str(), v[i]->part.name.c_str(),
                                    v[j]->part.name.c_str(), slot.c_str());
                    CHECK(final_mutex(v[i]) & final_mutex(v[j]));
                }
    }
    // the pickup: the tonneau and the fifth-wheel hitch clash (bed_hitch clashes bed_top); the Mustang: two scoops
    const gh::ClassFit ff = gh::fit_class_accessories(pack, lib, f150, fm);
    const gh::FitResult *ton = nullptr, *fifth = nullptr;
    for (const auto& fr : ff.fitted) {
        if (fr.part.name == "Tonneau Cover") ton = &fr;
        if (fr.part.name == "Fifth-Wheel Hitch") fifth = &fr;
    }
    CHECK(ton && fifth);
    if (ton && fifth) {
        uint32_t tm_ = ton->part.mutex;
        for (const auto& o : ff.fitted) for (const auto& pt : o.patches) if (pt.id == ton->part.id) tm_ |= pt.mutex;
        CHECK(tm_ & fifth->part.mutex);
    }
    // a hood scoop shares its bit with the car's own scoop / hood options (slot_with "Hood Scoop")
    const gh::ClassFit mf = gh::fit_class_accessories(pack, lib, mustang, mm);
    int scoops = 0;
    uint32_t common = ~0u;
    for (const auto& fr : mf.fitted)
        if (fr.part.name.find("Scoop") != std::string::npos || fr.part.name == "NACA Duct") { ++scoops; common &= fr.part.mutex; }
    CHECK(scoops >= 3 && common != 0);
}

TEST(accessories_fleet) {
    // the shipped vehicles (full pack only): every car, truck and rig of a class gets some, bikes get bike parts only
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    gh::AssetPack lp, vp;
    CHECK(lp.open(dir));
    if (!vp.open(assets_dir()) || !vp.exists("cars/ford_f150_2004/car.json")) return;
    const auto lib = gh::list_library(lp, nullptr);
    std::string err;
    struct Want { const char* car; int min; const char* must; const char* never; };
    for (const Want& w : {Want{"ford_f150_2004", 25, "Tonneau Cover", "Shaker Scoop"}, Want{"honda_civic", 15, "Front Lip", "Bull Bar"},
                          Want{"chevrolet_tahoe_2007", 20, "Rooftop Tent", "Tonneau Cover"}, Want{"jeep_wrangler", 20, "Snorkel", "GT Wing"},
                          Want{"ford_e150_van", 8, "Grille Guard", "Racing Bucket Seats"},
                          Want{"peterbilt_379", 4, "Grille Guard", "Rooftop Tent"},
                          Want{"hd_electra_glide", 2, "Driving Lamps", "Bull Bar"}}) {
        if (!vp.exists(std::string("cars/") + w.car + "/car.json")) continue;
        gh::CarDef d;
        gh::VehicleMounts m;
        CHECK(gh::load_merged_cardef(vp, nullptr, w.car, d, err));
        CHECK(gh::load_mounts(vp, nullptr, w.car, m, true));
        m.classes = gh::vehicle_classes(lp, d);  // the repository's class table (the pack may be older)
        // a pack built with them has them in each kit already; an older pack: fit them here
        std::vector<std::string> names;
        for (const auto& q : d.parts) if (q.id >= 1200 && q.id < 1300) names.push_back(q.name);
        if (names.empty())
            for (const auto& fr : gh::fit_class_accessories(lp, lib, d, m).fitted) names.push_back(fr.part.name);
        const bool must = std::find(names.begin(), names.end(), w.must) != names.end();
        const bool never = std::find(names.begin(), names.end(), w.never) != names.end();
        if ((int)names.size() < w.min || !must || never)
            std::printf("  %s: %zu accessories (want %d, %s yes, %s no)\n", w.car, names.size(), w.min, w.must, w.never);
        CHECK((int)names.size() >= w.min && must && !never);
    }
}
