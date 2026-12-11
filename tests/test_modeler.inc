#include "modeler.h"

TEST(modeler_shapes_are_closed_and_placed) {
    for (gh::Shape s : {gh::Shape::box, gh::Shape::round, gh::Shape::wheel, gh::Shape::wedge, gh::Shape::ball}) {
        gh::MPiece p;
        p.shape = s;
        p.pos = {10, 20, 30};
        p.size = {40, 20, 10};
        auto tris = gh::piece_triangles(p);
        CHECK(!tris.empty());
        gh::Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        bool outward = true;
        for (const auto& t : tris) {
            CHECK(!t.empty() && t.size() % 3 == 0);
            for (const auto& v : t) {
                lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
                hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
            }
            if (s == gh::Shape::ball) continue;
            for (size_t k = 0; k + 2 < t.size(); k += 3) {  // flat faces point away from the middle
                gh::Vec3 c{(t[k].pos[0] + t[k + 1].pos[0] + t[k + 2].pos[0]) / 3, (t[k].pos[1] + t[k + 1].pos[1] + t[k + 2].pos[1]) / 3,
                           (t[k].pos[2] + t[k + 1].pos[2] + t[k + 2].pos[2]) / 3};
                gh::Vec3 n{t[k].normal[0], t[k].normal[1], t[k].normal[2]};
                if (gh::dot(n, c - p.pos) < -0.01f) outward = false;
            }
        }
        CHECK(outward);
        // full sizes: x 40, y 20, z 10 around the centre (the wheel's hub sticks out a little in z)
        CHECK(std::abs((hi.x - lo.x) - 40) < 0.5f && std::abs((hi.y - lo.y) - 20) < 0.5f);
        CHECK(std::abs((lo.x + hi.x) / 2 - 10) < 0.5f && std::abs((lo.y + hi.y) / 2 - 20) < 0.5f);
    }
    gh::MPiece r;
    r.size = {100, 10, 10};
    r.rot = {0, 90, 0};  // turned a quarter about y: the long side goes along z
    auto t = gh::piece_triangles(r);
    float zmax = 0, xmax = 0;
    for (const auto& v : t[0]) { zmax = std::max(zmax, std::abs(v.pos[2])); xmax = std::max(xmax, std::abs(v.pos[0])); }
    CHECK(std::abs(zmax - 50) < 0.1f && std::abs(xmax - 5) < 0.1f);
}

TEST(modeler_edits_undo_and_files) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    CHECK(mc.doc.pieces.size() == 6 && !mc.dirty());
    unsigned v0 = mc.version();
    mc.add(gh::Shape::box);
    CHECK(mc.doc.pieces.size() == 7 && mc.selected == 6 && mc.doc.pieces[6].name == "Box 1" && mc.dirty() && mc.version() != v0);
    mc.move(0, 5);
    mc.turn(1, 200);   // wraps to -160
    mc.grow(2, -1000); // never below 1
    CHECK(mc.doc.pieces[6].pos.x == 5 && std::abs(mc.doc.pieces[6].rot.y + 160) < 0.01f && mc.doc.pieces[6].size.z == 1);
    mc.set_region(1);
    CHECK(gh::piece_node(mc.doc.pieces[6]) == "#Box 1");
    mc.select(2);  // Left Front Wheel
    mc.mirror();
    CHECK(mc.doc.pieces.back().name == "Right Front Wheel 2" && mc.doc.pieces.back().pos.z == -mc.doc.pieces[2].pos.z);
    mc.duplicate();
    CHECK(mc.doc.pieces.size() == 9);
    mc.set_name("Body");  // taken: refused
    CHECK(mc.doc.pieces.back().name != "Body");
    mc.remove();
    mc.remove();
    CHECK(mc.doc.pieces.size() == 7);
    for (int i = 0; i < 8; ++i) CHECK(mc.undo());  // back to just after adding the box
    CHECK(mc.doc.pieces.size() == 7 && mc.doc.pieces[6].pos.x == 0);
    while (mc.undo()) {}
    CHECK(mc.doc.pieces.size() == 6);
    // typing a name
    mc.select(0);
    mc.click(float(gh::ModelCreator::kInfo.x + 6 + 50), float(gh::ModelCreator::kInfo.y + 5 + 19 + 5));
    CHECK(mc.typing());
    mc.type("Chassis");
    mc.key(SDLK_RETURN, false);
    CHECK(mc.doc.pieces[0].name == "Chassis" && !mc.typing());
    // keys move the piece
    float x = mc.doc.pieces[0].pos.x;
    mc.key(SDLK_RIGHT, false);
    mc.key(SDLK_LEFT, true);
    CHECK(mc.doc.pieces[0].pos.x == x + 4);

    // file round trip
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err));
    CHECK(back.pieces.size() == mc.doc.pieces.size() && back.pieces[0].name == "Chassis" && back.pieces[2].shape == gh::Shape::wheel &&
          back.pieces[2].region == 3 && back.pieces[0].paint);
    CHECK(!gh::model_from_json(nlohmann::json::parse("[1,2]"), back, err));
    nlohmann::json bad = {{"pieces", {{{"name", "A"}, {"size", {0, -5, "x"}}}, {{"name", "A"}}}}};
    CHECK(gh::model_from_json(bad, back, err) && back.pieces.size() == 2 && back.pieces[1].name == "A 2" && back.pieces[0].size.x >= 1);
}

TEST(modeler_makes_a_car) {
    const auto dir = std::filesystem::temp_directory_path() / "gh_modeler_test";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    gh::ModelDoc doc = gh::starter_model();
    doc.name = "Box Rod";
    gh::MPiece eng = gh::new_piece(gh::Shape::box, doc);
    eng.name = "Block";
    eng.region = 1;
    doc.pieces.push_back(eng);
    gh::Model drawn = gh::build_model(doc);
    CHECK(drawn.parts.size() == doc.pieces.size() + 4 + 1);  // wheels have a tyre and a hub; plus the ground grid
    CHECK(std::abs(drawn.min.y - gh::kGroundY) < 0.5f);
    gh::ImportedModel im = gh::to_imported(doc);
    gh::SpecFile spec = gh::spec_from_model(im, doc.name);
    CHECK(spec.parts.size() == doc.pieces.size());
    int engine = 0, gear = 0;
    for (const auto& p : spec.parts) { engine += p.region == 1; gear += p.region == 3; }
    CHECK(engine == 1 && gear == 4);
    std::string err;
    CHECK(gh::write_imported_car(im, spec, 1000, gh::u8str(dir), "box_rod", err));
    gh::AssetPack pack;
    pack.open(gh::u8str(dir));
    gh::CarDef def;
    CHECK(gh::load_cardef(pack, "box_rod", def, err));
    CHECK(def.parts.size() == doc.pieces.size() && def.id == 1000);
    gh::Model m;
    CHECK(gh::load_model(pack, "cars/box_rod/box_rod.gltf", m, err));
    bool paint = false;
    for (const auto& p : m.parts) paint |= p.paint;
    CHECK(paint && std::abs(m.min.y - gh::kGroundY) < 0.5f);
}
