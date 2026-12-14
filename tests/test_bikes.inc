// Motorcycles (Enhanced): car.json "kind", bike save ids, and parts never crossing between models or kinds.
#include "cardef.h"
#include "mechanic.h"
#include "painttex.h"
#include "model.h"
#include "decals.h"
#include "jobgen.h"
#include "career.h"

TEST(vehicle_kind_defaults_to_car) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    auto cars = gh::list_cars(p);
    CHECK(!cars.empty());
    for (const auto& ci : cars) {
        gh::CarDef d;
        std::string err;
        if (!gh::load_cardef(p, ci.folder, d, err)) continue;
        if (d.kind == gh::VehicleKind::car) {
            CHECK(ci.kind == gh::VehicleKind::car);
            CHECK(!gh::shipped_bike_id(d.id));  // 500-599 are kept for shipped bikes
        } else {
            CHECK(ci.kind == gh::VehicleKind::bike);
            CHECK(gh::shipped_bike_id(d.id) || d.id >= 1000);
        }
    }
}

TEST(vehicle_kind_from_json) {
    auto doc = [](const char* kind) {
        nlohmann::json j = {{"name", "Test"}, {"id", 500},
                            {"parts", {{{"record", {{{"tag", 300}, {"value", 1}}, {{"tag", 301}, {"value", "Front Tire"}}}}}}}};
        if (kind) j["kind"] = kind;
        return j;
    };
    gh::CarDef d;
    std::string err;
    CHECK(gh::cardef_from_json(doc(nullptr), "t", d, err) && d.kind == gh::VehicleKind::car);
    CHECK(gh::cardef_from_json(doc("bike"), "t", d, err) && d.kind == gh::VehicleKind::bike);
    CHECK(gh::cardef_from_json(doc("boat"), "t", d, err) && d.kind == gh::VehicleKind::car);  // unknown: car
    CHECK(std::string(gh::vehicle_kind_name(gh::VehicleKind::bike)) == "bike");
    CHECK(gh::vehicle_kind_from("car") == gh::VehicleKind::car);
}

TEST(bike_parts_stay_with_their_model) {
    // Spare parts are kept per model (PBANK_): a bike's tire goes in the bike's bank, never a car's, even when
    // the part numbers are the same.
    gh::Mechanic m;
    gh::OwnedPart tire;
    tire.id = 1002;
    tire.car_id = 500;
    m.bank(500).bin.push_back(tire);
    gh::OwnedPart wheel;
    wheel.id = 1002;
    wheel.car_id = 1;
    m.bank(1).bin.push_back(wheel);
    CHECK(m.bank(500).bin.size() == 1 && m.bank(500).bin[0].car_id == 500);
    CHECK(m.bank(1).bin.size() == 1 && m.bank(1).bin[0].car_id == 1);
    CHECK(&m.bank(500) != &m.bank(1));
}

TEST(bike_kit_tube_and_spoked_wheel) {
    gh::ModelDoc d;
    gh::MPiece t = gh::new_piece(gh::Shape::tube, d);
    CHECK(t.path.size() >= 2);
    auto tris = gh::piece_triangles(t);
    size_t n = 0;
    for (const auto& l : tris) n += l.size();
    CHECK(n > 0 && n % 3 == 0);
    gh::MPiece w = gh::new_piece(gh::Shape::wheel, d);
    size_t solid = 0, spoked = 0;
    for (const auto& l : gh::piece_triangles(w)) solid += l.size();
    w.spokes = 36;
    for (const auto& l : gh::piece_triangles(w)) spoked += l.size();
    CHECK(spoked > solid);  // a round tire, rim and laced spokes
    // a 4 mm cable is allowed
    t.thick = gh::kMinPieceSize;
    n = 0;
    for (const auto& l : gh::piece_triangles(t)) n += l.size();
    CHECK(n > 0);
}

TEST(bike_kit_saves_and_loads) {
    gh::ModelDoc d = gh::starter_bike();
    CHECK(d.kind == "bike");
    CHECK(d.pieces.size() > 60 && d.pieces.size() <= 400);
    bool tube = false, spoked = false;
    for (const auto& p : d.pieces) { tube |= p.shape == gh::Shape::tube; spoked |= p.spokes > 0; }
    CHECK(tube && spoked);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(d), back, err));
    CHECK(back.kind == "bike");
    CHECK(back.pieces.size() == d.pieces.size());
    for (size_t i = 0; i < d.pieces.size() && i < back.pieces.size(); ++i) {
        CHECK(back.pieces[i].path.size() == d.pieces[i].path.size());
        CHECK(back.pieces[i].spokes == d.pieces[i].spokes);
        CHECK(std::abs(back.pieces[i].thick - d.pieces[i].thick) < 1e-3f);
    }
    // stands on the ground: the lowest point of the wheels is the ground
    float lo = 1e9f;
    for (const auto& p : d.pieces)
        if (p.shape == gh::Shape::wheel && p.spokes > 0) lo = std::min(lo, p.pos.y - p.size.y / 2);
    CHECK(std::abs(lo - gh::kGroundY) < 0.5f);
}

TEST(bike_ready_parts_listed_by_kind) {
    int bikes = 0, cars = 0;
    for (const auto& rp : gh::ready_parts()) (rp.bike ? bikes : cars)++;
    CHECK(bikes == int(gh::bike_ready_parts().size()));
    CHECK(bikes >= 15 && cars >= 15);
    gh::ModelCreator mc;
    mc.reset(gh::starter_bike());
    mc.list_ready();
    CHECK(!mc.ready_shown.empty());
    for (int i : mc.ready_shown) CHECK(gh::ready_parts()[size_t(i)].bike);
    mc.reset(gh::starter_model());
    mc.list_ready();
    for (int i : mc.ready_shown) CHECK(!gh::ready_parts()[size_t(i)].bike);
}

TEST(bike_part_prices_and_bolts) {
    auto tire = gh::suggest_bike_part("Front Tire", 3);
    CHECK(tire.matched && tire.cost_max > tire.cost_min);
    auto wheel = gh::suggest_bike_part("Front Wheel", 3);
    CHECK(wheel.matched && wheel.bolts >= 1);
    auto primary = gh::suggest_bike_part("Primary Cover", 1);
    CHECK(primary.matched && primary.bolts > wheel.bolts);  // covers have many small screws
    auto odd = gh::suggest_bike_part("Thingamajig", 2);
    CHECK(!odd.matched);
}

TEST(bike_tyre_split_and_engine_saved) {
    gh::ModelDoc d = gh::starter_bike();
    d.engine = "vtwin";
    gh::MPiece w = gh::new_piece(gh::Shape::wheel, d);
    w.spokes = 36;
    size_t both = 0, tire = 0, rim = 0;
    for (const auto& l : gh::piece_triangles(w)) both += l.size();
    w.tire = 1;
    for (const auto& l : gh::piece_triangles(w)) tire += l.size();
    w.tire = 2;
    for (const auto& l : gh::piece_triangles(w)) rim += l.size();
    CHECK(tire > 0 && rim > 0 && tire + rim == both);
    w.spokes = 5;  // cast
    size_t cast = 0;
    for (const auto& l : gh::piece_triangles(w)) cast += l.size();
    CHECK(cast > 0 && cast != rim);
    d.pieces.push_back(w);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(d), back, err));
    CHECK(back.engine == "vtwin" && back.pieces.back().tire == 2 && back.pieces.back().spokes == 5);
}

TEST(shipped_bikes) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    int bikes = 0;
    for (const auto& ci : gh::list_cars(p)) {
        if (ci.kind != gh::VehicleKind::bike || !gh::shipped_bike_id(ci.id)) continue;
        ++bikes;
        gh::CarDef d;
        std::string err;
        CHECK(gh::load_cardef(p, ci.folder, d, err));
        CHECK(d.kind == gh::VehicleKind::bike && d.id == ci.id);
        int stock_bolts = 0, stock = 0, custom = 0;
        bool front_tyre = false, rear_tyre = false;
        for (const auto& pd : d.parts) {
            CHECK(pd.cost_max >= pd.cost_min && pd.cost_min > 0);
            if (pd.custom) { ++custom; continue; }
            ++stock;
            stock_bolts += int(pd.bolts.size());
            front_tyre |= pd.name == "Front Tire";
            rear_tyre |= pd.name == "Rear Tire" || pd.name == "Left Rear Tire";  // a trike has two
        }
        CHECK(front_tyre && rear_tyre);  // bike tires are their own parts
        for (size_t a = 0; a < d.parts.size(); ++a)  // stock parts never swap with each other, or one of them is left off
            for (size_t b = a + 1; b < d.parts.size(); ++b)
                if (!d.parts[a].custom && !d.parts[b].custom) CHECK((d.parts[a].mutex & d.parts[b].mutex) == 0);
        if (gh::minibike_id(ci.id)) {  // minibikes: a lawnmower engine, two wheels and a seat
            CHECK(stock >= 20 && stock <= 34);
            CHECK(stock_bolts >= 40 && stock_bolts <= 80);
        } else {
            CHECK(stock >= gh::kBikeParts[0] && stock <= gh::kBikeParts[1] + 5);
            CHECK(stock_bolts >= gh::kBikeBolts[0] && stock_bolts <= gh::kBikeBolts[1] + (stock > 50 ? 20 : 0));  // dressers and police bikes run long
        }
        CHECK(custom >= 6);  // the approved upgrades
        auto j = p.load_json("cars/" + ci.folder + "/car.json");
        CHECK(j && !j->value("engine", std::string()).empty());
    }
    CHECK(bikes == 0 || bikes >= 4);
}

TEST(bike_tank_two_tone_and_frame_saved) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    if (!p.exists("cars/hd_super_glide/hd_super_glide.gltf")) return;  // a pack without the shipped bikes
    gh::Model m;
    std::string err;
    CHECK(gh::load_model(p, "cars/hd_super_glide/hd_super_glide.gltf", m, err, false));
    auto count = [](const gh::PaintTex& t, uint8_t r) {
        int n = 0;
        for (size_t i = 0; i + 3 < t.img.rgba.size(); i += 4) n += t.img.rgba[i] == r && t.img.rgba[i + 1] == 0;
        return n;
    };
    int last = -1;
    for (auto st : {gh::PaintTex::TankStyle::stripe, gh::PaintTex::TankStyle::scallops, gh::PaintTex::TankStyle::top}) {
        gh::PaintTex t;
        t.fill({1, 1, 1});
        CHECK(t.fill_tank(m, {1, 0, 0}, st));
        const int red = count(t, 255);
        CHECK(red > 20 && red < gh::PaintTex::kSize * gh::PaintTex::kSize / 5);  // the tank only, not every panel
        CHECK(red != last);
        last = red;
    }
    gh::Mechanic mech;
    mech.name = "Frame";
    gh::OwnedCar c;
    c.car_id = 500;
    c.frame = 7;
    c.finish = 4;  // metalflake
    mech.cars.push_back(c);
    auto back = gh::Mechanic::from_json(mech.to_json());
    CHECK(back && back->cars.size() == 1 && back->cars[0].frame == 7 && back->cars[0].finish == 4);
    gh::OwnedCar plain;
    mech.cars = {plain};
    back = gh::Mechanic::from_json(mech.to_json());
    CHECK(back && back->cars[0].frame == -1);
}

TEST(made_vehicle_paint_patches_do_not_overlap) {
    // Every painted piece of a made vehicle gets its own patches of the paint texture, so a stripe, a spray or a
    // decal on one piece never shows up on another.
    const gh::ImportedModel im = gh::to_imported(gh::starter_bike());
    struct Box { float x0 = 2, y0 = 2, x1 = -1, y1 = -1; };
    std::vector<Box> boxes;
    for (const auto& m : im.meshes) {
        if (m.material < 0 || !im.materials[size_t(m.material)].paint) continue;
        Box b;
        for (const auto& v : m.verts) {
            b.x0 = std::min(b.x0, v.uv[0]); b.x1 = std::max(b.x1, v.uv[0]);
            b.y0 = std::min(b.y0, v.uv[1]); b.y1 = std::max(b.y1, v.uv[1]);
        }
        CHECK(b.x0 >= 0 && b.y0 >= 0 && b.x1 <= 1 && b.y1 <= 1);
        boxes.push_back(b);
    }
    CHECK(boxes.size() >= 3);
    // Patches are packed in rows, so a piece's whole box can overlap another's; check triangle centers instead:
    // no two painted pieces may own the same texel.
    std::vector<int> owner(256 * 256, -1);
    int clash = 0, idx = 0;
    for (const auto& m : im.meshes) {
        if (m.material < 0 || !im.materials[size_t(m.material)].paint) continue;
        for (size_t i = 0; i + 2 < m.verts.size(); i += 3) {
            const float u = (m.verts[i].uv[0] + m.verts[i + 1].uv[0] + m.verts[i + 2].uv[0]) / 3;
            const float v = (m.verts[i].uv[1] + m.verts[i + 1].uv[1] + m.verts[i + 2].uv[1]) / 3;
            int& o = owner[size_t(std::clamp(int(v * 256), 0, 255) * 256 + std::clamp(int(u * 256), 0, 255))];
            if (o >= 0 && o != idx) ++clash;
            o = idx;
        }
        ++idx;
    }
    CHECK(clash == 0);
}

TEST(bike_decals_have_their_own_bookmark) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    const auto all = gh::load_decals(p);
    int bike = 0, rewards = 0;
    for (const auto& d : all) {
        if (d.section == "bikes") { ++bike; CHECK(d.added && d.unlock.empty()); }
        if (d.unlock.rfind("decal:reward_", 0) == 0) { ++rewards; CHECK(d.section == "unlocked"); }
    }
    if (bike == 0) return;  // an older pack without the bike decals
    CHECK(bike >= 36);
    CHECK(rewards == 9 + (p.exists("story/chapter4.json") ? 5 : 0) + (p.exists("story/farm.json") ? 3 : 0));  // Chapter 3 (4), bike specials (5), Chapter 4 (5), farm (3)
    CHECK(gh::decal_section_index("bikes") == int(gh::decal_sections().size()) - 2);  // just before Unlocked
    CHECK(gh::decal_section_index("offroad") == gh::decal_section_index("rigs") - 1);  // (Farm,) Off-road, Rigs, Bike, Unlocked
}

TEST(bike_sticker_stays_on_its_panel) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    if (!p.exists("cars/hd_super_glide/hd_super_glide.gltf")) return;
    gh::Model m;
    std::string err;
    CHECK(gh::load_model(p, "cars/hd_super_glide/hd_super_glide.gltf", m, err, false));
    const gh::DrawPart* tank = nullptr;
    for (const auto& d : m.parts) if (d.paint && d.node.find("Tank") != std::string::npos) tank = &d;
    CHECK(tank != nullptr);
    if (!tank) return;
    // A bike tank has 3-4x the texels per unit of a car door: stickers are drawn at 0.6 size there.
    CHECK(gh::PaintTex::texels_per_unit(m, *tank) > 1.0f);
    gh::PaintTex t;
    t.fill({1, 1, 1});
    const auto mask = t.part_mask(m, tank->node);
    const auto fender = t.part_mask(m, "$Front Fender");
    int covered = 0;
    for (auto b : mask) covered += b;
    CHECK(covered > 100);
    // the middle of the tank's first triangle, then a sticker far bigger than the tank
    const gh::Vertex* v = &m.vertices[tank->first];
    const float u = (v[0].uv[0] + v[1].uv[0] + v[2].uv[0]) / 3, w = (v[0].uv[1] + v[1].uv[1] + v[2].uv[1]) / 3;
    gh::Image big;
    big.width = big.height = 256;
    big.rgba.assign(size_t(256) * 256 * 4, 255);
    int on = 0, off = 0, on_fender = 0;
    gh::PaintTex t2;
    t2.fill({0, 0, 0});
    const gh::Rgb red{1, 0, 0};
    t2.stamp(u, w, big, 1.0f, 0, false, false, &red, &mask);
    for (size_t i = 0; i < mask.size(); ++i) {
        const bool hit = t2.img.rgba[i * 4] > 128;
        if (hit && mask[i]) ++on;
        if (hit && !mask[i]) ++off;
        if (hit && i < fender.size() && fender[i] && !mask[i]) ++on_fender;
    }
    CHECK(on > 100);
    CHECK(off == 0);
    CHECK(on_fender == 0);
}

TEST(bike_jobs_use_bike_words) {
    auto never = [] { return 0.9f; };
    CHECK(gh::bike_words("My car was in a slight fender bender.", never) == "My bike was in a slight spill.");
    CHECK(gh::bike_words("Car trouble. The previous driver drove it hard.", never) == "Bike trouble. The previous rider rode it hard.");
    CHECK(gh::bike_words("scary cars, a carb and a vehicle", never) == "scary bikes, a carb and a motorcycle");
    CHECK(gh::bike_words("my car", [] { return 0.1f; }) == "my motorcycle");
    CHECK(gh::bike_face("biker-h.jpg") && gh::bike_face("Fonz-h.jpg") && !gh::bike_face("granny-h.jpg"));

    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    gh::CommentBook book;
    CHECK(gh::load_comments(p, book));
    gh::CarDef def;
    std::string err;
    if (!gh::load_cardef(p, "hd_super_glide", def, err)) return;  // a pack without the shipped bikes
    CHECK(!book.bike_symptom.empty() && !book.bike_cause.empty());
    uint32_t seed = 7;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
    int jobs = 0, bike_people = 0;
    for (int i = 0; i < 200; ++i) {
        auto job = gh::make_random_job(book, def, rnd, {2, true, true, true, true});
        if (!job) continue;
        ++jobs;
        for (const auto& ph : job->phases) {
            const std::string& t = ph.text;
            for (size_t k = t.find("car"); k != std::string::npos; k = t.find("car", k + 1)) {
                const bool start = k == 0 || !std::isalpha(static_cast<unsigned char>(t[k - 1]));
                const bool end = k + 3 >= t.size() || !std::isalpha(static_cast<unsigned char>(t[k + 3]));
                CHECK(!(start && end));  // never "car" on a bike job
            }
        }
        if (job->images.size() > 1 && gh::bike_face(job->images[1].substr(job->images[1].rfind('/') + 1))) ++bike_people;
    }
    CHECK(jobs > 150);
    CHECK(bike_people > jobs / 2);  // most bike jobs come from bike people
}

TEST(about_one_in_four_jobs_is_a_bike) {
    std::vector<gh::CarInfo> infos;
    for (int i = 0; i < 14; ++i) infos.push_back({"c" + std::to_string(i), "", i, 0, gh::VehicleKind::car});
    for (int i = 0; i < 40; ++i) infos.push_back({"b" + std::to_string(i), "", 500 + i, 0, gh::VehicleKind::bike});
    std::vector<const gh::CarInfo*> pool;
    for (const auto& c : infos) pool.push_back(&c);
    uint32_t seed = 3;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
    int bikes = 0;
    for (int i = 0; i < 4000; ++i) bikes += gh::pick_vehicle(pool, rnd(), rnd())->kind == gh::VehicleKind::bike;
    CHECK(bikes > 850 && bikes < 1150);
    pool.resize(14);  // cars only
    CHECK(gh::pick_vehicle(pool, 0.0f, 0.5f)->kind == gh::VehicleKind::car);
    CHECK(gh::pick_vehicle({}, 0.5f, 0.5f) == nullptr);
    auto r = [] { return 0.2f; };
    CHECK(gh::bike_upgrade_line("Drag Pipes", r).find("hear me coming") != std::string::npos);
    CHECK(gh::bike_upgrade_line("Clip-ons", r).find("track day") != std::string::npos);
    CHECK(gh::bike_upgrade_line("Solo Seat", r).find("bobber") != std::string::npos);
}

TEST(three_wheelers_stand_upright) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    for (const auto& ci : gh::list_cars(p)) {
        if (ci.kind != gh::VehicleKind::bike) continue;
        gh::CarDef d;
        std::string err;
        CHECK(gh::load_cardef(p, ci.folder, d, err));
        int wheels = 0;
        for (const auto& pd : d.parts) wheels += pd.name.find("Wheel") != std::string::npos && pd.name.find("Tire") == std::string::npos &&
                                                 !pd.custom && pd.name.find("Steering") == std::string::npos;
        CHECK(d.upright == (wheels >= 3));  // two wheels lean on the kickstand, three stand on their own
    }
}

// Chapter 3 "Two Wheels": every job is on a bike, it opens only after Chapter 2, and its rewards all exist.
TEST(chapter_three_two_wheels) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    const auto cars = gh::list_cars(p);
    std::vector<gh::Job> story;
    std::string err;
    CHECK(gh::load_story(p, cars, story, err));
    int ch3 = 0, specials = 0;
    std::set<std::string> unlocks;
    for (const auto& d : gh::load_decals(p)) if (!d.unlock.empty()) unlocks.insert(d.unlock);
    for (const auto& j : story) {
        const bool bike_story = gh::chapter3_job(j.id) || (j.special && j.id >= 220 && j.id < 230);
        if (!bike_story) continue;
        ch3 += gh::chapter3_job(j.id);
        specials += j.special;
        const gh::CarInfo* ci = gh::find_car(cars, j.car_id);
        CHECK(ci && ci->kind == gh::VehicleKind::bike);
        if (!j.reward_unlock.empty()) CHECK(unlocks.count(j.reward_unlock) == 1);
        if (!j.reward_paint.empty()) CHECK(gh::extra_paint_index(j.reward_paint) >= 0);
        if (!j.reward_vehicle.empty()) {
            bool found = false;
            for (const auto& c : cars) found |= c.folder == j.reward_vehicle && c.kind == gh::VehicleKind::bike;
            CHECK(found);
        }
    }
    if (!p.exists("story/chapter3.json")) return;  // an older pack
    CHECK(ch3 == gh::kChapter3Last - gh::kChapter3First + 1);
    CHECK(specials == 5);
    // Chapter 3 waits for every Chapter 2 job; then it comes up in order
    gh::Mechanic m;
    m.skill = 4;
    for (const auto& j : story) if (j.id < gh::kChapter2First) m.set_job_done(j.id);
    const gh::Job* next = gh::story_next(story, m, cars, true, false);
    CHECK(next && next->id == gh::kChapter2First);
    for (const auto& j : story) if (j.id < gh::kChapter3First && !j.special) m.set_job_done(j.id);
    next = gh::story_next(story, m, cars, true, false);
    CHECK(next && next->id == gh::kChapter3First);
    next = gh::story_next(story, m, cars, false, false);  // Original: no Chapter 3
    CHECK(!next);
    // the opening note is kept in the save
    m.chapter3_opened = true;
    auto back = gh::Mechanic::from_json(m.to_json());
    CHECK(back && back->chapter3_opened);
}

// The 8 bike badges: after badge 50 (Legend still means 1-50), each earned the way its goal says.
TEST(bike_badges) {
    const auto& list = gh::badges();
    int first = -1;
    for (size_t i = 0; i < list.size(); ++i) if (std::string(list[i].id) == "first_bike_job") first = int(i);
    CHECK(first > gh::kLegendNeeds);
    gh::Mechanic m;
    gh::BadgeFacts f;
    gh::award_badges(m, f, "x");
    CHECK(!gh::badge_earned(m, "first_bike_job") && !gh::badge_earned(m, "two_wheel_legend"));
    gh::AssetPack p;
    if (!p.open(assets_dir()) || !p.exists("cars/hd_super_glide/car.json")) return;
    gh::CarDef def;
    std::string err;
    CHECK(gh::load_cardef(p, "hd_super_glide", def, err));
    gh::Auto bike(def);
    bike.fill_stock(3);
    gh::Job j;
    gh::note_job_paid(m, j, &bike, 60, "hd_super_glide");
    CHECK(gh::stat(m, "bike_jobs") == 1 && gh::stat(m, "loud_pipes") == 0);
    for (const auto& pd : def.parts)  // drag pipes on: louder pipes
        if (pd.name == "Drag Pipes") {
            std::vector<gh::FittedPart> fit;
            for (const auto& fp : bike.fitted()) {
                const gh::PartDef* d = def.part(fp.id);
                if (d && !(d->mutex & pd.mutex)) fit.push_back(fp);
            }
            gh::FittedPart dp;
            dp.id = pd.id;
            dp.condition = 3;
            fit.push_back(dp);
            bike.set_fitted(fit);
        }
    gh::note_job_paid(m, j, &bike, 60, "hd_super_glide");
    CHECK(gh::stat(m, "loud_pipes") == 1);
    for (int i = 0; i < 5; ++i) { gh::OwnedCar c; c.car_id = 500 + i; m.cars.push_back(c); }
    m.set_job_done(208);
    m.set_job_done(210);
    for (int i = gh::kChapter3First; i <= gh::kChapter3Last; ++i) m.set_job_done(i);
    m.stats["kick_start"] = 1;
    gh::award_badges(m, f, "x");
    for (const char* id : {"first_bike_job", "loud_pipes", "two_wheel_collector", "track_day", "kick_start", "sidecar_sweethearts",
                           "two_wheel_legend", "bare_frame_bike"})
        CHECK(gh::badge_earned(m, id));
}

// Job extras on a bike (after the upgrades merge): bike upgrade asks still come (bolt-ons, in bike words), never a
// wheels or performance ask (kit rims and the scores are a car's), and every ask can be done.
TEST(bike_job_extras) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) return;
    gh::CommentBook book;
    CHECK(gh::load_comments(p, book));
    const auto decals = gh::load_decals(p);
    uint32_t seed = 11;
    auto rnd = [&] { seed = seed * 1664525u + 1013904223u; return float(seed >> 8) / float(1 << 24); };
    int bikes = 0, upgrades = 0;
    for (const auto& ci : gh::list_cars(p)) {
        if (ci.kind != gh::VehicleKind::bike || bikes >= 8) continue;
        ++bikes;
        gh::CarDef def;
        std::string err;
        CHECK(gh::load_cardef(p, ci.folder, def, err));
        for (int n = 0; n < 60; ++n) {
            auto j = gh::make_random_job(book, def, rnd, {4, true, true, true});
            if (!j) continue;
            gh::add_extras(*j, def, decals, 4, rnd);
            for (const auto& e : j->extras) {
                CHECK(e.kind != gh::Job::Extra::wheels && e.kind != gh::Job::Extra::perf);
                if (e.kind != gh::Job::Extra::upgrade) continue;
                ++upgrades;
                gh::Auto stock(def);
                stock.fill_stock(3);
                CHECK(def.part(e.a) && def.part(e.a)->custom && stock.can_attach(e.a));  // a bolt-on
            }
        }
    }
    if (bikes) CHECK(upgrades > 0);
}

// Model Creator: NEW offers a starter per bike type; each makes a working bike, and the three-wheelers stand on
// their own wheels (car.json "upright") with no kickstand.
TEST(bike_starters_by_type) {
    const auto& names = gh::bike_starter_names();
    CHECK(names.size() == 7 && names[0] == "Cruiser");
    const auto dir = std::filesystem::temp_directory_path() / "gh_bike_starters";
    std::filesystem::remove_all(dir);
    gh::AssetPack custom;
    for (int t = 0; t < int(names.size()); ++t) {
        const gh::ModelDoc d = gh::starter_bike(t);
        const bool three = names[size_t(t)] == "Sidecar Rig" || names[size_t(t)] == "Trike";
        CHECK(d.kind == "bike" && d.upright == three);
        CHECK(d.pieces.size() > 15 && d.pieces.size() <= 400);
        std::set<std::string> seen;
        int wheels = 0, kick = 0;
        float lo = 1e9f;
        for (const auto& p : d.pieces) {
            CHECK(seen.insert(p.name).second);  // piece names stay unique
            if (p.shape == gh::Shape::wheel && p.name.size() >= 5 && p.name.compare(p.name.size() - 5, 5, "Wheel") == 0) { ++wheels; lo = std::min(lo, p.pos.y - p.size.y / 2); }
            kick += p.name == "Kickstand";
        }
        CHECK(wheels == (three ? 3 : 2));
        CHECK(std::abs(lo - gh::kGroundY) < 0.5f);
        CHECK(kick == (names[size_t(t)] == "Trike" ? 0 : 1));
        const auto& types = gh::engine_types();
        CHECK(std::find(types.begin(), types.end(), d.engine) != types.end());
        gh::ModelDoc back;
        std::string err;
        CHECK(gh::model_from_json(gh::model_to_json(d), back, err) && back.upright == d.upright && back.engine == d.engine);
        const std::string folder = "starter_" + std::to_string(t);
        CHECK(gh::write_model_car(d, gh::u8str(dir), folder, 1000 + t, err));
        CHECK(custom.open(gh::u8str(dir)));
        gh::CarDef def;
        CHECK(gh::load_cardef(custom, folder, def, err));
        CHECK(def.kind == gh::VehicleKind::bike && def.upright == three);
        CHECK(def.parts.size() >= 12);
    }
    // a car never stands "upright", even if the flag was set
    gh::ModelDoc car = gh::starter_model();
    car.upright = true;
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(car), back, err) && !back.upright);
    std::filesystem::remove_all(dir);
}

// Adding a sidecar or a trike rear turns "Stands on its own" on; the switch turns it off again.
TEST(sidecar_part_stands_the_bike_up) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_bike(0));
    CHECK(!mc.doc.upright);
    int sidecar = -1;
    for (size_t i = 0; i < gh::ready_parts().size(); ++i)
        if (gh::ready_parts()[i].name.rfind("Sidecar", 0) == 0) sidecar = int(i);
    CHECK(sidecar >= 0 && gh::ready_parts()[size_t(sidecar)].bike);
    mc.add_ready(sidecar);
    CHECK(mc.doc.upright);
}

// Car Editor: an upgrade that swaps with several stock parts gives each stock part its own group, so the stock
// parts never swap with each other (the game would leave one off a stock car).
TEST(editor_stock_parts_keep_their_own_swap_group) {
    gh::AssetPack official;
    if (!official.open(assets_dir())) { CHECK(false); return; }
    const std::string root = gh::u8str(std::filesystem::temp_directory_path() / "gh_editor_swaps") + "/custom";
    std::filesystem::remove_all(gh::u8path(root).parent_path());
    gh::AssetPack custom;
    gh::CarEditor ed;
    ed.refresh(official, custom);
    gh::EditorCar mustang;
    for (const auto& c : ed.cars()) if (c.id == 4) mustang = c;
    std::string err, folder;
    CHECK(ed.open(official, mustang, err));
    CHECK(ed.save_copy(official, root, folder, err));
    CHECK(custom.open(root));
    ed.refresh(official, custom);
    gh::EditorCar mine;
    for (const auto& c : ed.cars()) if (c.custom) mine = c;
    CHECK(ed.open(custom, mine, err));
    int up = -1;
    std::vector<int> stock;
    for (int i = 0; i < int(ed.def().parts.size()); ++i) {
        const auto& p = ed.def().parts[size_t(i)];
        if (p.custom && up < 0) up = i;
        else if (!p.custom && p.mutex == 0 && stock.size() < 3) stock.push_back(i);
    }
    CHECK(up >= 0 && stock.size() == 3);
    if (up < 0 || stock.size() < 3) return;
    using R = gh::CarEditor::Relation;
    ed.toggle(up, R::swaps_with, stock[0]);
    ed.toggle(up, R::swaps_with, stock[1]);
    ed.toggle(stock[2], R::swaps_with, up);  // joined from the stock side too
    for (int s : stock) CHECK(ed.related(up, R::swaps_with, s) && ed.related(s, R::swaps_with, up));
    CHECK(!ed.related(stock[0], R::swaps_with, stock[1]));
    CHECK(!ed.related(stock[0], R::swaps_with, stock[2]));
    CHECK(!ed.related(stock[1], R::swaps_with, stock[2]));
    // every pair of stock parts on the car: none share a group
    for (size_t i = 0; i < ed.def().parts.size(); ++i)
        for (size_t j = i + 1; j < ed.def().parts.size(); ++j) {
            const auto& a = ed.def().parts[i];
            const auto& b = ed.def().parts[j];
            if (!a.custom && !b.custom && (a.mutex & b.mutex)) CHECK(std::string(a.name) + "/" + b.name == "");
        }
    std::filesystem::remove_all(gh::u8path(root).parent_path());
}

// Style pass: the bike ready parts carry the car-style detail textures and the cars' light gray chrome.
TEST(bike_parts_match_the_car_style) {
    CHECK(gh::kFinishes >= 10 && std::string(gh::finish_name(5)) == "Metal" && std::string(gh::finish_name(9)) == "Rubber");
    for (int f = 5; f < gh::kFinishes; ++f) CHECK(gh::finish_image(f).width == 64 && gh::finish_image(f).rgba.size() == 64 * 64 * 4);
    std::set<int> used;
    for (const auto& rp : gh::bike_ready_parts())
        for (const auto& p : rp.pieces) {
            used.insert(p.finish);
            const float lo = std::min({p.color[0], p.color[1], p.color[2]});
            if (!p.paint && p.finish != 2 && p.finish != 4 && p.finish != 8) CHECK(!(lo >= 0.8f && lo < 0.94f));  // no white-hot chrome
            if (p.shape == gh::Shape::wheel && p.spokes > 8) CHECK(p.spokes <= 24);
        }
    for (int f : {5, 6, 7, 8, 9}) CHECK(used.count(f));
}

// Fett's approved bike starts: every bike engine type has start takes (and a no-start) in the pack, and the
// scooters use the scooter takes.
TEST(bike_engine_sounds_installed) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    const auto& types = gh::engine_types();
    for (const char* t : {"vtwin", "inline4", "twostroke", "ptwin", "scooter"}) {
        CHECK(std::find(types.begin(), types.end(), std::string(t)) != types.end());
        CHECK(p.exists(std::string("hd/sound/engine/") + t + "_start_a.wav"));
        CHECK(p.exists(std::string("hd/sound/engine/") + t + "_false_a.wav"));
    }
    for (const char* f : {"vespa_gts250", "honda_ruckus", "honda_super_cub"}) {
        gh::CarDef d;
        std::string err;
        CHECK(gh::load_cardef(p, f, d, err) && gh::engine_type(d) == "scooter");
    }
    CHECK(gh::starter_bike(4).engine == "scooter");
}

// Enhanced baseline (Fett): every shipped bike wears painted picture art like the Enhanced cars: a textured plate or
// lamp on all of them, the make's badge on the tank / body of nearly all (the bare Ruckus has no painted body).
TEST(shipped_bikes_wear_picture_art) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    {  // a pack whose bikes were built before the picture art (none pictured): nothing to check until it is rebuilt
        bool any = false;
        for (const auto& ci : gh::list_cars(p)) {
            if (ci.kind != gh::VehicleKind::bike || !gh::shipped_bike_id(ci.id) || any) continue;
            if (auto g = p.load_json("cars/" + ci.folder + "/" + ci.folder + ".gltf"))
                for (const auto& m : (*g)["materials"]) {
                    const std::string n = m.value("name", "");
                    any |= n.size() >= 8 && n.compare(n.size() - 8, 8, " picture") == 0;
                }
        }
        if (!any) { std::puts("  skip: the pack's bikes predate the picture art (rebuild with ship_bikes.py)"); return; }
    }
    int bikes = 0, badged = 0;
    for (const auto& ci : gh::list_cars(p)) {
        if (ci.kind != gh::VehicleKind::bike || !gh::shipped_bike_id(ci.id)) continue;
        const bool mini = gh::minibike_id(ci.id);  // minibikes: lamp art, no tank to badge (most)
        bikes += !mini;
        auto g = p.load_json("cars/" + ci.folder + "/" + ci.folder + ".gltf");
        CHECK(g.has_value());
        if (!g) continue;
        int pictured = 0;
        bool badge = false;
        for (const auto& m : (*g)["materials"]) {
            if (!m.contains("pbrMetallicRoughness") || !m["pbrMetallicRoughness"].contains("baseColorTexture")) continue;
            const std::string n = m.value("name", "");
            if (n.size() < 8 || n.compare(n.size() - 8, 8, " picture") != 0) continue;  // MAKE CAR names pictured pieces so
            ++pictured;
            badge |= n.find("Badge") != std::string::npos;
        }
        CHECK(pictured >= (mini ? 1 : 2));
        badged += badge && !mini;
    }
    CHECK(bikes >= 42);
    CHECK(badged >= bikes - 1);
}
