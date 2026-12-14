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
        // full sizes: x 40, y 20, z 10 around the center (the wheel's hub sticks out a little in z)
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
    mc.grow(2, -1000); // never below kMinPieceSize
    CHECK(mc.doc.pieces[6].pos.x == 5 && std::abs(mc.doc.pieces[6].rot.y + 160) < 0.01f && mc.doc.pieces[6].size.z == gh::kMinPieceSize);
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
    CHECK(drawn.parts.size() == doc.pieces.size() + 4 + 1);  // wheels have a tire and a hub; plus the ground grid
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

TEST(modeler_finishes_ready_parts_extrude_blueprints) {
    CHECK(gh::finish_image(0).rgba.empty());
    for (int f = 1; f < gh::kFinishes; ++f) CHECK(gh::finish_image(f).width == 64 && gh::finish_image(f).rgba.size() == 64 * 64 * 4);
    CHECK(gh::kFinishes == 15 && std::string(gh::finish_name(10)) == "Wood" && std::string(gh::finish_name(14)) == "Rust");
    CHECK(std::string(gh::finish_name(9)) == "Rubber");  // shipped bikes store 5-9: they never move
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    const size_t before = mc.doc.pieces.size();
    int wheels = -1;
    for (int i = 0; i < int(gh::ready_parts().size()); ++i)
        if (gh::ready_parts()[size_t(i)].name == "Four Wheels") wheels = i;
    CHECK(wheels >= 0);
    mc.add_ready(wheels);  // the starter already has these four: the new ones get numbers
    CHECK(mc.doc.pieces.size() == before + 4 && mc.doc.pieces.back().name == "Right Rear Wheel 2");
    mc.add_ready(0);       // the engine has an engine block, a starter and a spinning fan
    int block = 0, starter = 0, spin = 0;
    for (const auto& p : mc.doc.pieces) { block += p.special == 1; starter += p.special == 2; spin += p.special == 3; }
    CHECK(block == 1 && starter == 1 && spin == 1);
    // extrude: the - face stays
    mc.add(gh::Shape::box);
    const float lo = mc.doc.pieces.back().pos.x - mc.doc.pieces.back().size.x / 2;
    mc.grow(0, 20, true);
    CHECK(std::abs(mc.doc.pieces.back().pos.x - mc.doc.pieces.back().size.x / 2 - lo) < 0.01f);
    mc.set_finish(1);
    mc.set_special(4);
    CHECK(mc.doc.pieces.back().finish == 1 && mc.doc.pieces.back().special == 4);
    mc.set_blueprint("mustang side.png");
    mc.set_blueprint("Mustang TOP.jpg");
    CHECK(mc.doc.blueprint_side == "mustang side.png" && mc.doc.blueprint_top == "Mustang TOP.jpg");
    gh::Image side;
    side.width = 4; side.height = 2; side.rgba.assign(32, 200);
    gh::Model m = gh::build_model(mc.doc, true, &side, nullptr);
    int bp = 0, textured = 0;
    for (const auto& dp : m.parts) { bp += dp.node == "~blueprint"; textured += dp.texture >= 0; }
    CHECK(bp == 1 && textured > 4 && m.textures.size() >= 3);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err) && back.blueprint_top == "Mustang TOP.jpg" &&
          back.pieces.back().finish == 1 && back.pieces.back().special == 4);
    nlohmann::json evil = gh::model_to_json(mc.doc);
    evil["blueprint_side"] = "../../etc/passwd";
    evil["car"] = "..";
    CHECK(gh::model_from_json(evil, back, err) && back.blueprint_side.empty() && back.car_folder.empty());
    mc.set_blueprint("");
    CHECK(mc.doc.blueprint_side.empty() && mc.doc.blueprint_top.empty());
}

TEST(modeler_remaking_a_car_keeps_the_editor_setup) {
    const auto dir = std::filesystem::temp_directory_path() / "gh_modeler_remake";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    const std::string root = gh::u8str(dir);
    gh::ModelDoc doc = gh::starter_model();
    doc.name = "Remake";
    std::string err;
    CHECK(gh::write_model_car(doc, root, "remake", 1003, err));
    // Set it up in the car editor: rename the car and the body, price it, a bolt, a rule.
    gh::AssetPack pack;
    pack.open(root);
    gh::AssetPack none;
    gh::CarEditor ed;
    ed.refresh(none, pack);
    CHECK(ed.cars().size() == 1 && ed.cars()[0].custom);
    if (ed.cars().empty()) return;
    CHECK(ed.open(pack, ed.cars()[0], err));
    ed.set_car_name("Hot Box");
    int body = -1, roof = -1;
    for (int i = 0; i < int(ed.def().parts.size()); ++i) {
        if (ed.def().parts[size_t(i)].mesh == "$Body") body = i;
        if (ed.def().parts[size_t(i)].mesh == "$Roof") roof = i;
    }
    CHECK(body >= 0 && roof >= 0);
    ed.set_part_name(body, "Shell");
    ed.set_cost(body, 500, 900);
    ed.add_bolt(body, {1, 2, 3});
    ed.toggle(roof, gh::CarEditor::Relation::needs_first, body);
    CHECK(ed.save(root, err));
    const int body_id = ed.def().parts[size_t(body)].id;
    // Change the model: drop a wheel, add a box, then make the car again in the same folder.
    doc.pieces.erase(doc.pieces.begin() + 5);
    doc.pieces.push_back(gh::new_piece(gh::Shape::box, doc));
    CHECK(gh::write_model_car(doc, root, "remake", 2000, err));
    pack.open(root);
    gh::CarDef def;
    CHECK(gh::load_cardef(pack, "remake", def, err));
    CHECK(def.id == 1003 && def.name == "Hot Box" && def.parts.size() == doc.pieces.size());
    const gh::PartDef* b = def.part(body_id);
    CHECK(b && b->name == "Shell" && b->cost_min == 500 && b->cost_max == 900 && b->bolts.size() == 1 && b->mesh == "$Body");
    std::set<int> ids;
    const gh::PartDef* r = nullptr;
    for (const auto& p : def.parts) { ids.insert(p.id); if (p.mesh == "$Roof") r = &p; }
    CHECK(ids.size() == def.parts.size());  // no clashes
    CHECK(r && r->attach_dep.size() == 1 && r->attach_dep[0] == body_id);
}

TEST(modeler_picker_scrolls) {
    gh::ModelCreator mc;
    for (int i = 0; i < 40; ++i) mc.picker_files.push_back("model" + std::to_string(i));
    mc.picker_open = true;
    const auto& p = gh::ModelCreator::kPicker;
    const float x = float(p.x + 20), y = float(p.y + gh::ModelCreator::kHeaderH + 4 + 2);
    CHECK(mc.picker_at(x, y) == 0);
    mc.picker_scroll_by(5);
    CHECK(mc.picker_at(x, y) == 5);
    mc.picker_scroll_by(1000);  // stops with the last row at the bottom
    CHECK(mc.picker_scroll == 40 - mc.picker_rows());
    CHECK(mc.picker_at(x, y + float((mc.picker_rows() - 1) * gh::ModelCreator::kRowH)) == 39);
    mc.picker_scroll_by(-1000);
    CHECK(mc.picker_scroll == 0);
}

TEST(modeler_link_sides_snap_numbers) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    CHECK(mc.doc.link_sides && mc.snap);
    // Left Front Wheel (2) and Right Front Wheel (3) are a pair: changes copy over, mirrored.
    CHECK(mc.partner_of(2) == 3 && mc.partner_of(0) == -1);
    mc.select(2);
    mc.move(2, 5);
    mc.turn(1, 15);
    mc.grow(0, 10);
    const auto& l = mc.doc.pieces[2];
    const auto& r = mc.doc.pieces[3];
    CHECK(r.pos.z == -l.pos.z && r.rot.y == -l.rot.y && r.size.x == l.size.x && r.pos.x == l.pos.x);
    CHECK(mc.undo() && mc.undo() && mc.undo());  // each change was one step, both sides together
    CHECK(mc.doc.pieces[3].pos.z == -62 && mc.doc.pieces[2].pos.z == 62);
    mc.set_name("Left Front Tire");  // the other side is renamed too
    CHECK(mc.doc.pieces[3].name == "Right Front Tire");
    mc.remove();  // both go
    CHECK(mc.doc.pieces.size() == 4);
    mc.undo();
    mc.doc.link_sides = false;
    mc.select(2);
    mc.move(2, 5);
    CHECK(mc.doc.pieces[3].pos.z == -62);
    // Snap: a box moved to within 3 units of the body's front face lines up with it.
    mc.reset(gh::starter_model());  // body: x -150..150
    mc.add(gh::Shape::box);         // 60 long, at x 0
    mc.set_value(0, 0, 150 + 30 + 2);   // 2 units off the front face
    mc.set_value(0, 1, mc.doc.pieces[0].pos.y);
    mc.move(0, -1, true);
    CHECK(std::abs(mc.doc.pieces.back().pos.x - 180) < 0.01f);  // its back face sits on the body's front face
    mc.move(0, 5, true);   // moving away leaves it
    CHECK(std::abs(mc.doc.pieces.back().pos.x - 185) < 0.01f);
    mc.snap = false;
    mc.move(0, -4, true);
    CHECK(std::abs(mc.doc.pieces.back().pos.x - 181) < 0.01f);
    // Typing a number: click the value, type, Enter.
    const int x = gh::ModelCreator::kInfo.x + 6, y = gh::ModelCreator::kInfo.y + 5;
    CHECK(mc.click(float(x + 54 + 112 + 40), float(y + 4 * 19 + 5)));  // Size Y
    CHECK(mc.typing());
    mc.type("42.5");
    mc.key(SDLK_RETURN, false);
    CHECK(mc.doc.pieces.back().size.y == 42.5f);
    mc.set_value(2, 0, -9);  // sizes stay at least kMinPieceSize
    CHECK(mc.doc.pieces.back().size.x == gh::kMinPieceSize);
    CHECK(gh::feet_inches(315) == "16'2\"" && gh::feet_inches(0) == "0'0\"");
    // the switch is saved with the model
    mc.doc.link_sides = false;
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err) && !back.link_sides);
}

TEST(modeler_rounded_edges_and_smooth) {
    gh::MPiece p;
    p.shape = gh::Shape::box;
    p.pos = {10, 0, 0};
    p.size = {80, 30, 50};
    p.edge = 8;
    auto tris = gh::piece_triangles(p);
    CHECK(tris.size() == 1 && tris[0].size() % 3 == 0 && tris[0].size() > 36);
    gh::Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
    bool outward = true, unit = true;
    for (size_t k = 0; k < tris[0].size(); ++k) {
        const auto& v = tris[0][k];
        lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
        hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
        gh::Vec3 n{v.normal[0], v.normal[1], v.normal[2]};
        if (std::abs(gh::dot(n, n) - 1) > 0.01f) unit = false;
        if (gh::dot(n, gh::Vec3{v.pos[0], v.pos[1], v.pos[2]} - p.pos) < -0.01f) outward = false;
    }
    CHECK(outward && unit);
    CHECK(std::abs((hi.x - lo.x) - 80) < 0.01f && std::abs((hi.y - lo.y) - 30) < 0.01f && std::abs((hi.z - lo.z) - 50) < 0.01f);
    // a corner is cut off: no point near the box's sharp corner
    bool corner = false;
    for (const auto& v : tris[0]) corner |= v.pos[0] > 49.9f && v.pos[1] > 14.9f && v.pos[2] > 24.9f;
    CHECK(!corner);
    // Smooth: a round's side gets one normal per position instead of flat facets.
    gh::MPiece r;
    r.shape = gh::Shape::round;
    r.size = {30, 40, 30};
    auto flat = gh::piece_triangles(r);
    r.smooth = true;
    auto soft = gh::piece_triangles(r);
    CHECK(flat[0].size() == soft[0].size());
    int changed = 0;
    for (size_t k = 0; k < flat[0].size(); ++k) changed += std::abs(flat[0][k].normal[0] - soft[0][k].normal[0]) > 0.01f;
    CHECK(changed > 0);
    // caps stay flat (the bend to the side is a sharp crease)
    bool caps_flat = true;
    for (const auto& v : soft[0]) if (std::abs(v.pos[1] - 20) < 0.01f && std::abs(v.pos[0]) < 0.01f && std::abs(v.pos[2]) < 0.01f) caps_flat &= v.normal[1] > 0.99f;
    CHECK(caps_flat);
    // the creator: edge is kept under half the smallest side, both settings are saved
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.select(0);  // body 300 x 40 x 130
    mc.set_edge(100);
    CHECK(mc.doc.pieces[0].edge == 20);
    mc.set_smooth(true);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err) && back.pieces[0].edge == 20 && back.pieces[0].smooth);
}

TEST(modeler_outline_and_cutouts) {
    auto area = [](const std::vector<std::array<float, 2>>& v) {
        float a = 0;
        for (size_t i = 0; i < v.size(); ++i) a += v[i][0] * v[(i + 1) % v.size()][1] - v[(i + 1) % v.size()][0] * v[i][1];
        return a / 2;
    };
    gh::MPiece p;
    p.shape = gh::Shape::outline;
    p.points = {{-50, 15}, {50, 15}, {50, -15}, {-50, -15}};  // drawn clockwise: turned round
    gh::fit_outline_size(p);
    p.size.z = 10;
    CHECK(p.size.x == 100 && p.size.y == 30);
    CHECK(std::abs(area(gh::outline_shape(p)) - 3000) < 0.5f);
    // a wheel arch: half a circle of radius 10 out of the bottom edge
    p.cuts = {{0, -15, 10}};
    auto cut = gh::outline_shape(p);
    CHECK(std::abs(area(cut) - (3000 - 3.14159f * 100 / 2)) < 6);
    bool up = false;
    for (const auto& q : cut) up |= std::abs(q[0]) < 1 && q[1] > -6;  // the arch reaches up to y -5
    CHECK(up);
    // a closed solid: front and back caps plus sides, all facing out
    auto tris = gh::piece_triangles(p);
    CHECK(tris.size() == 1 && tris[0].size() % 3 == 0);
    float lo_y = 1e9f, hi_z = -1e9f;
    for (const auto& v : tris[0]) { lo_y = std::min(lo_y, v.pos[1]); hi_z = std::max(hi_z, v.pos[2]); }
    CHECK(std::abs(lo_y + 15) < 0.01f && std::abs(hi_z - 5) < 0.01f);
    float vol = 0;  // signed volume from the triangles: positive when they face out
    for (size_t k = 0; k + 2 < tris[0].size(); k += 3) {
        gh::Vec3 a{tris[0][k].pos[0], tris[0][k].pos[1], tris[0][k].pos[2]}, b{tris[0][k + 1].pos[0], tris[0][k + 1].pos[1], tris[0][k + 1].pos[2]},
            c{tris[0][k + 2].pos[0], tris[0][k + 2].pos[1], tris[0][k + 2].pos[2]};
        vol += gh::dot(a, gh::cross(b, c)) / 6;
    }
    CHECK(std::abs(vol - area(cut) * 10) < 1);
    // a concave drawing (an L) still fills only its own area
    gh::MPiece l = p;
    l.cuts.clear();
    l.points = {{0, 0}, {40, 0}, {40, 10}, {10, 10}, {10, 40}, {0, 40}};
    float lv = 0;
    auto lt = gh::piece_triangles(l);
    for (size_t k = 0; k + 2 < lt[0].size(); k += 3) {
        gh::Vec3 a{lt[0][k].pos[0], lt[0][k].pos[1], lt[0][k].pos[2]}, b{lt[0][k + 1].pos[0], lt[0][k + 1].pos[1], lt[0][k + 1].pos[2]},
            c{lt[0][k + 2].pos[0], lt[0][k + 2].pos[1], lt[0][k + 2].pos[2]};
        lv += gh::dot(a, gh::cross(b, c)) / 6;
    }
    CHECK(std::abs(lv - 700 * 10) < 1);
    // smooth rounds the corners off (more points, a little less area)
    l.smooth = true;
    auto sm = gh::outline_shape(l);
    CHECK(sm.size() > 6 && area(sm) < 700 && area(sm) > 600);
    // stretching scales the drawing; the creator adds one and saves it
    gh::stretch_outline(p, 0, 200);
    CHECK(p.size.x == 200 && p.points[1][0] == 100 && p.cuts[0][0] == 0 && p.cuts[0][2] == 10);
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.add(gh::Shape::outline);
    CHECK(mc.doc.pieces.back().shape == gh::Shape::outline && mc.doc.pieces.back().points.size() == 5);
    mc.grow(1, 10);
    CHECK(std::abs(mc.doc.pieces.back().size.y - 40) < 0.01f);
    mc.doc.pieces.back().cuts = {{0, -20, 12}};
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err));
    CHECK(back.pieces.back().shape == gh::Shape::outline && back.pieces.back().points.size() == 5 && back.pieces.back().cuts.size() == 1);
}

TEST(modeler_shell) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.add(gh::Shape::shell);
    gh::MPiece p = mc.doc.pieces.back();
    CHECK(p.shape == gh::Shape::shell && p.sections.size() == 4 && p.smooth);
    auto signed_volume = [](const std::vector<gh::Vertex>& t) {
        float vol = 0;
        for (size_t k = 0; k + 2 < t.size(); k += 3) {
            gh::Vec3 a{t[k].pos[0], t[k].pos[1], t[k].pos[2]}, b{t[k + 1].pos[0], t[k + 1].pos[1], t[k + 1].pos[2]},
                c{t[k + 2].pos[0], t[k + 2].pos[1], t[k + 2].pos[2]};
            vol += gh::dot(a, gh::cross(b, c)) / 6;
        }
        return vol;
    };
    // a plain box-like shell: two equal square sections 100 apart, sharp corners -> close to a 100 x 40 x 60 box
    gh::MPiece b;
    b.shape = gh::Shape::shell;
    b.sections = {{-50, -20, 20, 30, 30, 0}, {50, -20, 20, 30, 30, 0}};
    gh::fit_shell_size(b);
    CHECK(b.size.x == 100 && b.size.y == 40 && b.size.z == 60);
    auto t = gh::piece_triangles(b);
    CHECK(t.size() == 1 && std::abs(signed_volume(t[0]) - 100 * 40 * 60) < 50);  // closed and facing out
    for (const auto& v : t[0]) CHECK(std::isfinite(v.normal[0]) && std::isfinite(v.normal[1]) && std::isfinite(v.normal[2]));
    // rounded corners take a little off; smooth adds blended sections between them
    b.sections[0][5] = b.sections[1][5] = 1;
    float rounded = signed_volume(gh::piece_triangles(b)[0]);
    CHECK(rounded < 100 * 40 * 60 && rounded > 100 * 40 * 60 * 0.8f);
    auto built = gh::shell_sections(p);
    CHECK(built.size() == (p.sections.size() - 1) * 4 + 1);
    CHECK(signed_volume(gh::piece_triangles(p)[0]) > 0);
    // more sections, fewer, stretching, saving
    mc.add_section();
    CHECK(mc.doc.pieces.back().sections.size() == 5);
    mc.remove_section();
    mc.remove_section();
    mc.remove_section();
    mc.remove_section();  // two always stay
    CHECK(mc.doc.pieces.back().sections.size() == 2);
    mc.undo(); mc.undo(); mc.undo();
    mc.set_value(2, 0, 420);
    CHECK(std::abs(mc.doc.pieces.back().size.x - 420) < 0.01f);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err));
    CHECK(back.pieces.back().shape == gh::Shape::shell && back.pieces.back().sections.size() == mc.doc.pieces.back().sections.size());
}

TEST(modeler_point_editing) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.select(0);
    using K = gh::ModelCreator::HandleKind;
    auto points = [&] {
        size_t n = 0;
        for (const auto& h : mc.handles()) n += gh::ModelCreator::gizmo(h.kind) ? 0 : 1;
        return n;
    };
    CHECK(points() == 0 && mc.handles().size() == 6);  // boxes: only the drag handles (3 move, 3 size)
    mc.add(gh::Shape::outline);   // 5 points
    mc.add_cut();
    auto hs = mc.handles();
    CHECK(points() == 5 + 2 && hs.size() == 7 + 6 && hs[0].kind == K::point && hs[5].kind == K::cut_centre && hs[6].kind == K::cut_radius);
    // a drag is one undo step however many moves it has
    const auto before = mc.doc.pieces.back().points[1];
    mc.begin_drag();
    mc.drag_handle(1, 3, 0);
    mc.drag_handle(1, 2, 4);
    mc.end_drag();
    CHECK(mc.doc.pieces.back().points[1][0] == before[0] + 5 && mc.doc.pieces.back().points[1][1] == before[1] + 4);
    CHECK(mc.undo());
    CHECK(mc.doc.pieces.back().points[1] == before);
    // keys move the active handle; Insert adds a point after it, Delete takes it away
    mc.active_handle = 0;
    mc.key(SDLK_RIGHT, false);
    CHECK(mc.doc.pieces.back().points[0][0] == -40);
    mc.key(SDLK_INSERT, false);
    CHECK(mc.doc.pieces.back().points.size() == 6 && mc.active_handle == 1);
    mc.key(SDLK_DELETE, false);
    CHECK(mc.doc.pieces.back().points.size() == 5 && mc.doc.pieces.size() == 7);  // the piece itself stays
    mc.active_handle = 6;  // the cut's radius
    mc.key(SDLK_RIGHT, true);
    CHECK(mc.doc.pieces.back().cuts[0][2] == 13);
    mc.key(SDLK_DELETE, false);
    CHECK(mc.doc.pieces.back().cuts.empty());
    // shells: 4 handles a section; the side handle changes the width
    mc.add(gh::Shape::shell);
    CHECK(mc.active_handle == -1 && points() == 4 * 4);
    const float w = mc.doc.pieces.back().sections[0][4];
    mc.drag_handle(2, 6, 0, true);  // section 0, top side
    CHECK(mc.doc.pieces.back().sections[0][4] == w + 6);
    mc.drag_handle(0, 0, -1000, true);  // the top never goes under the bottom
    CHECK(mc.doc.pieces.back().sections[0][2] > mc.doc.pieces.back().sections[0][1]);
}

TEST(modeler_multi_select_and_drag_handles) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.doc.link_sides = false;
    mc.select(0);
    mc.toggle_also(1);
    mc.toggle_also(2);
    CHECK(mc.group().size() == 3 && mc.in_group(2) && !mc.in_group(3));
    const float x0 = mc.doc.pieces[0].pos.x, x1 = mc.doc.pieces[1].pos.x, x3 = mc.doc.pieces[3].pos.x;
    mc.move(0, 10);
    CHECK(mc.doc.pieces[0].pos.x == x0 + 10 && mc.doc.pieces[1].pos.x == x1 + 10 && mc.doc.pieces[3].pos.x == x3);
    CHECK(mc.undo() && mc.doc.pieces[1].pos.x == x1 && mc.doc.pieces[0].pos.x == x0);  // one undo for all
    CHECK(mc.also.empty());  // undo starts the pick over
    mc.select(0);
    mc.toggle_also(1);
    mc.set_finish(10);
    CHECK(mc.doc.pieces[0].finish == 10 && mc.doc.pieces[1].finish == 10);
    float red[3] = {1, 0, 0};
    mc.set_color(red);
    CHECK(mc.doc.pieces[1].color[0] == 1 && mc.doc.pieces[1].color[1] == 0);
    size_t n = mc.doc.pieces.size();
    mc.duplicate();
    CHECK(mc.doc.pieces.size() == n + 2 && mc.selected == int(n) && mc.also.size() == 1);  // the copies are the pick
    mc.remove();
    CHECK(mc.doc.pieces.size() == n && mc.selected == -1);
    // Ctrl+click on the main one hands over to the next
    mc.select(0);
    mc.toggle_also(3);
    mc.toggle_also(0);
    CHECK(mc.selected == 3 && mc.also.empty());
    // a plain pick clears the group
    mc.toggle_also(4);
    mc.select(5);
    CHECK(mc.also.empty());
    // drag handles: move arrows take the group along; size pulls one face
    mc.select(0);
    mc.toggle_also(1);
    using K = gh::ModelCreator::HandleKind;
    auto hs = mc.handles();
    int mv = -1, sz = -1;
    for (int i = 0; i < int(hs.size()); ++i) {
        if (hs[size_t(i)].kind == K::move && hs[size_t(i)].index == 1) mv = i;
        if (hs[size_t(i)].kind == K::size && hs[size_t(i)].index == 0) sz = i;
    }
    CHECK(mv >= 0 && sz >= 0);
    const float y0 = mc.doc.pieces[0].pos.y, y1 = mc.doc.pieces[1].pos.y;
    mc.begin_drag();
    mc.drag_handle(mv, 4, 0);
    mc.drag_handle(mv, 2, 0);
    CHECK(mc.doc.pieces[0].pos.y == y0 + 6 && mc.doc.pieces[1].pos.y == y1 + 6);
    CHECK(mc.undo() && mc.doc.pieces[0].pos.y == y0);
    mc.select(0);
    const float w = mc.doc.pieces[0].size.x, cx = mc.doc.pieces[0].pos.x;
    mc.begin_drag();
    mc.drag_handle(sz, 10, 0);
    CHECK(std::abs(mc.doc.pieces[0].size.x - (w + 10)) < 0.01f && std::abs(mc.doc.pieces[0].pos.x - (cx + 5)) < 0.01f);
    CHECK(mc.undo() && mc.doc.pieces[0].size.x == w);
}

TEST(modeler_grouped_parts) {
    const auto dir = std::filesystem::temp_directory_path() / "gh_modeler_group";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.doc.name = "Group Test";
    mc.add(gh::Shape::box);
    mc.set_name("Hood Scoop");
    mc.set_part("Hood");
    mc.add(gh::Shape::box);
    mc.set_name("Hood Panel");
    mc.set_part("Hood");
    CHECK(gh::piece_node(mc.doc.pieces[6]) == "$Hood" && gh::piece_node(mc.doc.pieces[7]) == "$Hood");
    // the Left/Right partner gets the other side's part name
    mc.select(2);
    mc.set_part("Left Front Corner");
    CHECK(mc.doc.pieces[3].part == "Right Front Corner");
    gh::ImportedModel im = gh::to_imported(mc.doc);
    gh::SpecFile spec = gh::spec_from_model(im, mc.doc.name);
    CHECK(spec.parts.size() == mc.doc.pieces.size() - 1);  // two pieces, one part
    std::string err;
    CHECK(gh::write_model_car(mc.doc, gh::u8str(dir), "group_test", 1000, err));
    gh::AssetPack pack;
    pack.open(gh::u8str(dir));
    gh::CarDef def;
    CHECK(gh::load_cardef(pack, "group_test", def, err));
    int hoods = 0;
    for (const auto& p : def.parts) hoods += p.name == "Hood";
    CHECK(hoods == 1 && def.parts.size() == mc.doc.pieces.size() - 1);
    gh::ModelDoc back;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err) && back.pieces[6].part == "Hood");
    std::filesystem::remove_all(dir);
}

TEST(modeler_own_ready_parts) {
    const auto dir = std::filesystem::temp_directory_path() / "gh_modeler_parts";
    std::filesystem::remove_all(dir);
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.parts_dir = gh::u8str(dir);
    CHECK(mc.own_parts().empty());
    mc.select(2);  // Left Front Wheel, linked: the right one comes along
    CHECK(mc.save_part());
    CHECK(mc.own_parts().size() == 1 && mc.own_parts()[0] == "left_front_wheel");
    std::ifstream f(dir / "left_front_wheel.json");
    nlohmann::json j = nlohmann::json::parse(f, nullptr, false);
    gh::ModelDoc d;
    std::string err;
    CHECK(gh::model_from_json(j, d, err) && d.pieces.size() == 2);
    mc.add_pieces(d.pieces);
    CHECK(mc.doc.pieces.size() == 8 && mc.doc.pieces[6].name == "Left Front Wheel 2" && mc.doc.pieces[6].pos.z == 62);
    CHECK(mc.undo() && mc.doc.pieces.size() == 6);
    std::filesystem::remove_all(dir);
}

TEST(modeler_detail_kit) {
    std::set<std::string> kit;
    for (const auto& rp : gh::ready_parts()) {
        kit.insert(rp.name);
        std::set<std::string> names;
        for (const auto& p : rp.pieces) {
            CHECK(names.insert(p.name).second);  // names are free inside each ready part
            for (const auto& t : gh::piece_triangles(p)) CHECK(!t.empty());
        }
    }
    for (const char* n : {"Door Handles", "Side Mirrors", "Wipers", "Exhaust Tips", "Badge", "Fog Lights", "Hood Scoop", "Roof Rack",
                          "Mud Flaps", "Antenna", "Light Bar", "Spoked Wheel"})
        CHECK(kit.count(n) == 1);
    // the spokes are part of their wheel
    gh::ModelCreator mc;
    mc.reset(gh::ModelDoc{});
    for (int i = 0; i < int(gh::ready_parts().size()); ++i)
        if (gh::ready_parts()[size_t(i)].name == "Spoked Wheel") mc.add_ready(i);
    CHECK(mc.doc.pieces.size() == 6);
    for (const auto& p : mc.doc.pieces) CHECK(gh::piece_node(p) == "^Left Front Wheel");
    // the whole kit fits in one model and the picker scrolls to the end of the list
    mc.reset(gh::starter_model());
    for (int i = 0; i < int(gh::ready_parts().size()); ++i) mc.add_ready(i);
    CHECK(mc.doc.pieces.size() < gh::kMaxPieces);  // every ready part of every type at once still fits
}

TEST(modeler_remodel_official_car) {
    gh::AssetPack pack;
    if (!pack.open(assets_dir()) || !pack.exists("cars/Mustang/Mustang.gltf")) { std::puts("skip: no assets"); return; }
    gh::Model orig;
    std::string err;
    CHECK(gh::load_original_model(pack, "cars/Mustang/Mustang.gltf", orig, err));
    gh::ModelDoc doc;
    CHECK(gh::model_from_car(pack, "Mustang", doc, err, false));
    CHECK(doc.source_car == "Mustang" && doc.images && doc.images->size() == doc.texture_files.size() && !doc.texture_files.empty());
    // one piece per draw part, every node kept exactly (tab signs and & included), same triangles in the same places
    CHECK(doc.pieces.size() == orig.parts.size());
    std::set<std::string> nodes_before, nodes_doc;
    for (const auto& p : orig.parts) nodes_before.insert(p.node);
    for (const auto& p : doc.pieces) nodes_doc.insert(gh::piece_node(p));
    CHECK(nodes_before == nodes_doc && nodes_doc.count("$ldoor&") && nodes_doc.count("model"));
    CHECK(gh::model_triangles(doc) == orig.vertices.size() / 3 - [&] {  // spare pieces count, hidden ones don't
        size_t n = 0;
        for (const auto& p : doc.pieces) n += p.hidden ? p.mesh.size() / 3 : 0;
        return n;
    }());
    const gh::ImportedModel im = gh::to_imported(doc);
    size_t corners = 0;
    for (const auto& m : im.meshes) corners += m.verts.size();
    CHECK(corners == orig.vertices.size());
    {   // the hood comes out where it was
        const gh::MPiece* hood = nullptr;
        for (const auto& p : doc.pieces) if (gh::piece_node(p) == "$hood") hood = &p;
        CHECK(hood != nullptr);
        if (hood) {
            const auto t = gh::piece_triangles(*hood)[0];
            const gh::DrawPart* dp = nullptr;
            for (const auto& p : orig.parts) if (p.node == "$hood") dp = &p;
            CHECK(dp && t.size() == dp->count);
            float worst = 0;
            for (size_t i = 0; dp && i < t.size(); ++i)
                for (int k = 0; k < 3; ++k) worst = std::max(worst, std::abs(t[i].pos[k] - orig.vertices[dp->first + i].pos[k]));
            CHECK(worst < 0.01f);
        }
    }
    // the file keeps it all
    gh::ModelDoc back;
    CHECK(gh::model_from_json(gh::model_to_json(doc), back, err));
    CHECK(back.pieces.size() == doc.pieces.size() && back.source_car == "Mustang" && back.texture_files == doc.texture_files);
    CHECK(back.pieces[3].mesh.size() == doc.pieces[3].mesh.size() && gh::piece_node(back.pieces[3]) == gh::piece_node(doc.pieces[3]));
    gh::load_model_images(pack, back, false);
    CHECK(back.images && back.images->size() == doc.images->size() && !(*back.images)[0].rgba.empty());

    gh::ModelCreator mc;
    mc.reset(doc);
    int hood = -1;
    for (int i = 0; i < int(mc.doc.pieces.size()); ++i) if (gh::piece_node(mc.doc.pieces[size_t(i)]) == "$hood") hood = i;
    CHECK(hood >= 0);
    if (hood < 0) return;
    // Detail: 4 triangles each step, the rim stays put (closed seams), the inside bends out
    mc.select(hood);
    const size_t before = gh::model_triangles(mc.doc);
    const size_t hood_tris = mc.doc.pieces[size_t(hood)].mesh.size() / 3;
    mc.set_detail(2);
    CHECK(gh::model_triangles(mc.doc) == before + hood_tris * 15);
    {
        auto rim = [](const std::vector<gh::Vertex>& v) {
            std::map<std::pair<std::array<int, 3>, std::array<int, 3>>, int> uses;
            auto k = [](const gh::Vertex& x) { return std::array<int, 3>{int(std::lround(x.pos[0] * 16)), int(std::lround(x.pos[1] * 16)), int(std::lround(x.pos[2] * 16))}; };
            for (size_t t = 0; t + 2 < v.size(); t += 3)
                for (int e = 0; e < 3; ++e) {
                    auto a = k(v[t + size_t(e)]), b = k(v[t + size_t((e + 1) % 3)]);
                    if (b < a) std::swap(a, b);
                    ++uses[{a, b}];
                }
            gh::Vec3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
            for (const auto& x : v) {
                lo = {std::min(lo.x, x.pos[0]), std::min(lo.y, x.pos[1]), std::min(lo.z, x.pos[2])};
                hi = {std::max(hi.x, x.pos[0]), std::max(hi.y, x.pos[1]), std::max(hi.z, x.pos[2])};
            }
            return std::pair{lo, hi};
        };
        const auto a = rim(gh::piece_triangles(doc.pieces[size_t(hood)])[0]);
        const auto b = rim(gh::piece_triangles(mc.doc.pieces[size_t(hood)])[0]);
        CHECK(gh::length(a.first - b.first) < 1.5f && gh::length(a.second - b.second) < 1.5f);  // same outline
    }
    // A new shell given the hood's part joins it: same node, wears its picture, the original is left out
    mc.add(gh::Shape::shell);
    const int shell = mc.selected;
    mc.set_part("hood");
    CHECK(gh::piece_node(mc.doc.pieces[size_t(shell)]) == "$hood" && mc.doc.pieces[size_t(hood)].hidden);
    const gh::ImportedModel im2 = gh::to_imported(mc.doc);
    int hood_meshes = 0;
    for (const auto& m : im2.meshes)
        if (m.name == "$hood") {
            ++hood_meshes;
            const auto& mat = im2.materials[size_t(m.material)];
            CHECK(mat.paint == mc.doc.pieces[size_t(hood)].paint);
            for (const auto& v : m.verts) CHECK(std::isfinite(v.uv[0]) && std::isfinite(v.uv[1]));
        }
    CHECK(hood_meshes >= 1);
    CHECK(im2.pivots.count("$hood") == 1);
    // keep it again
    mc.select(hood);
    mc.set_hidden(false);
    CHECK(!mc.doc.pieces[size_t(hood)].hidden);
    // original pieces keep their part and can't be saved as ready parts
    mc.set_part("hood");
    CHECK(gh::piece_node(mc.doc.pieces[size_t(hood)]) == "$hood");

    // Written as the Enhanced model: loads in place of the official one only while remodels are on
    const auto dir = std::filesystem::temp_directory_path() / "gh_remodel";
    std::filesystem::remove_all(dir);
    size_t tris = 0;
    CHECK(gh::write_remodel(mc.doc, pack, gh::u8str(dir), err, &tris));
    CHECK(tris == gh::model_triangles(mc.doc));
    gh::AssetPack custom;
    custom.open(gh::u8str(dir));
    CHECK(custom.exists("hd/cars/Mustang/Mustang.gltf") && custom.exists("hd/cars/Mustang/car.json"));
    gh::Model shown;
    CHECK(gh::load_model(pack, "cars/Mustang/Mustang.gltf", shown, err) && shown.vertices.size() == orig.vertices.size());
    gh::set_remodel_pack(&custom);
    CHECK(gh::load_model(pack, "cars/Mustang/Mustang.gltf", shown, err));
    CHECK(shown.vertices.size() / 3 == tris);
    std::set<std::string> nodes_after;
    bool open_hidden = false;
    for (const auto& p : shown.parts) { nodes_after.insert(p.node); open_hidden |= p.open_state; }
    CHECK(nodes_after == nodes_before && open_hidden);
    int images = 0;
    for (const auto& t : shown.textures) images += !t.rgba.empty();
    CHECK(images == int(doc.texture_files.size()));  // each picture written once
    gh::set_remodel_pack(nullptr);
    CHECK(gh::load_model(pack, "cars/Mustang/Mustang.gltf", shown, err) && shown.vertices.size() == orig.vertices.size());
    std::filesystem::remove_all(dir);
}

TEST(modeler_price_and_bolt_suggestions) {
    CHECK((gh::part_words("Left Front Wheels") == std::vector<std::string>{"wheel"}));
    CHECK((gh::part_words("Front Right Fender") == std::vector<std::string>{"fender"}));
    gh::AssetPack pack;
    if (!pack.open(assets_dir()) || !pack.exists("cars/Mustang/car.json")) { std::puts("skip: no assets"); return; }
    const gh::OfficialStats st = gh::official_stats(pack);
    CHECK(st.cars == 13 && st.min_bolts > 0 && st.max_bolts >= st.median_bolts && st.median_bolts >= st.min_bolts);
    const auto wheel = gh::suggest_part(st, "Left Front Wheel", 3);
    CHECK(wheel.matched && wheel.bolts >= 3 && wheel.cost_max >= wheel.cost_min && wheel.cost_max > 0);
    const auto hood = gh::suggest_part(st, "Hood", 2);
    CHECK(hood.matched && hood.cost_max > 0);
    const auto odd = gh::suggest_part(st, "Flux Capacitor", 1);
    CHECK(!odd.matched && odd.cost_max > 0);  // the engine tab's usual part
    // bolts sit on the outward face: a door on the left side gets them on its left face, a wheel a ring
    const gh::Vec3 carlo{-160, -41, -60}, carhi{160, 40, 60};
    for (const auto& b : gh::suggest_bolts(4, {-20, -10, 50}, {40, 20, 58}, carlo, carhi, 2, false)) CHECK(std::abs(b.z - 58.5f) < 0.01f);
    const auto ring = gh::suggest_bolts(5, {-100, -41, 50}, {-52, 7, 60}, carlo, carhi, 3, true);
    CHECK(ring.size() == 5);
    for (const auto& b : ring) CHECK(std::abs(b.z - 60.5f) < 0.01f && std::abs(std::hypot(b.x + 76, b.y + 17) - 48 * 0.18f) < 0.01f);
    for (const auto& b : gh::suggest_bolts(3, {-10, 0, -10}, {10, 10, 10}, carlo, carhi, 1, false)) CHECK(std::abs(b.y - 10.5f) < 0.01f);
    // MAKE CAR with the suggestions: every part priced and bolted, the report compares with the official cars
    const auto dir = std::filesystem::temp_directory_path() / "gh_suggest";
    std::filesystem::remove_all(dir);
    std::string err, report;
    CHECK(gh::write_model_car(gh::starter_model(), gh::u8str(dir), "sug", 1004, err, &st, &report));
    CHECK(report.find("bolts") != std::string::npos && report.find("official cars") != std::string::npos);
    gh::AssetPack made;
    made.open(gh::u8str(dir));
    gh::CarDef def;
    CHECK(gh::load_cardef(made, "sug", def, err));
    int bolted = 0;
    for (const auto& p : def.parts) { CHECK(p.cost_max > 0); bolted += !p.bolts.empty(); }
    CHECK(bolted >= 4);  // the wheels at least (many official parts have no bolts of their own)
    std::filesystem::remove_all(dir);
}

TEST(modeler_part_rules) {
    // rules and rounding steps in the model file survive a round trip
    gh::ModelDoc doc = gh::starter_model();
    doc.pieces[0].edge = 3;
    doc.pieces[0].steps = 1;
    gh::MPiece scoop = doc.pieces[1];
    scoop.name = "Hood Scoop";
    doc.pieces.push_back(scoop);
    gh::PartRule roof;
    roof.mutex = 1;
    roof.bolts = {{0, 10, 0}};
    roof.has_bolts = true;
    roof.cost_min = 20; roof.cost_max = 200;
    roof.remove = {"Body"};
    gh::PartRule up;
    up.custom = true;
    up.mutex = 1;
    up.has_bolts = true;  // none
    up.attach = {"Body", "Nothing Like It"};
    doc.rules["Roof"] = roof;
    doc.rules["Hood Scoop"] = up;
    doc.engine = "v8_modern";
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(doc), back, err));
    CHECK(back.engine == "v8_modern");
    CHECK(back.pieces[0].steps == 1 && back.rules.size() == 2 && back.rules["Hood Scoop"].custom && back.rules["Roof"].bolts.size() == 1);
    CHECK(back.rules["Roof"].cost_max == 200 && back.rules["Roof"].remove == std::vector<std::string>{"Body"});
    // fewer steps, fewer triangles
    gh::MPiece a = doc.pieces[0];
    a.steps = 4;
    CHECK(gh::piece_triangles(doc.pieces[0])[0].size() < gh::piece_triangles(a)[0].size());
    // MAKE CAR uses them: aftermarket flag, mutex, price, bolts, dependencies by name (unknown names dropped)
    const auto dir = std::filesystem::temp_directory_path() / "gh_rules";
    std::filesystem::remove_all(dir);
    CHECK(gh::write_model_car(back, gh::u8str(dir), "rules", 1005, err));
    gh::AssetPack made;
    made.open(gh::u8str(dir));
    gh::CarDef def;
    CHECK(gh::load_cardef(made, "rules", def, err));
    CHECK(def.engine == "v8_modern");  // the model's engine type goes on to the car (its sounds)
    const gh::PartDef *r = nullptr, *h = nullptr, *b = nullptr;
    for (const auto& p : def.parts) {
        if (p.name == "Roof") r = &p;
        if (p.name == "Hood Scoop") h = &p;
        if (p.name == "Body") b = &p;
    }
    CHECK(r && h && b);
    if (r && h && b) {
        CHECK(!r->custom && r->mutex == 1 && r->cost_min == 20 && r->bolts.size() == 1 && r->remove_dep == std::vector<int>{b->id});
        CHECK(h->custom && h->mutex == 1 && h->bolts.empty() && h->attach_dep == std::vector<int>{b->id});
    }
    std::filesystem::remove_all(dir);
}

TEST(modeler_make_car_faces_like_the_official_cars) {
    // The starter car is built facing +x; MAKE CAR turns it half round (front -x, like the official cars), its
    // bolts with it. A model already facing -x is left as it is.
    gh::ModelDoc doc = gh::starter_model();
    CHECK(gh::model_faces_plus_x(doc));
    gh::PartRule roof;
    roof.bolts = {{10, 20, 5}};
    roof.has_bolts = true;
    doc.rules["Roof"] = roof;
    const auto dir = std::filesystem::temp_directory_path() / "gh_facing";
    std::filesystem::remove_all(dir);
    std::string err;
    CHECK(gh::write_model_car(doc, gh::u8str(dir), "facing", 1006, err));
    gh::AssetPack made;
    made.open(gh::u8str(dir));
    gh::CarDef def;
    CHECK(gh::load_cardef(made, "facing", def, err));
    for (const auto& p : def.parts)
        if (p.name == "Roof") {
            CHECK(p.bolts.size() == 1);
            if (p.bolts.size() == 1) CHECK(std::abs(p.bolts[0][0] + 10) < 0.01f && std::abs(p.bolts[0][2] + 5) < 0.01f);
        }
    {  // car.json "wheels" turn with the meshes: every road wheel point is the model's wheel turned half round
        auto j = made.load_json("cars/facing/car.json");
        CHECK(j && j->contains("wheels") && (*j)["wheels"].size() == gh::wheel_points(doc).size());
        if (j && j->contains("wheels"))
            for (const auto& w : (*j)["wheels"]) {
                bool found = false;
                for (const auto& wp : gh::wheel_points(doc))
                    found |= w["node"] == wp.node && std::abs(w["at"][0].get<float>() + wp.at[0]) < 0.01f &&
                             std::abs(w["at"][2].get<float>() + wp.at[2]) < 0.01f;
                CHECK(found);
            }
    }
    gh::ModelDoc back = doc;
    for (auto& p : back.pieces) p.pos.x = -p.pos.x;
    CHECK(!gh::model_faces_plus_x(back));
    gh::ModelDoc bare = doc;  // no front / rear wheel names: the Model Creator's way
    for (auto& p : bare.pieces) if (p.shape == gh::Shape::wheel) p.name = "Wheel " + std::to_string(&p - &bare.pieces[0]);
    CHECK(gh::model_faces_plus_x(bare));
    std::filesystem::remove_all(dir);
}

TEST(modeler_trims) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    const size_t all = mc.doc.pieces.size();
    mc.add_trim();  // "Trim 1", shown, its name typed next
    CHECK(mc.doc.trims.size() == 1 && mc.doc.trim == 0 && mc.typing());
    mc.type("Regular");
    mc.commit_typing();
    CHECK(mc.doc.trims[0] == "Regular");
    // a police version: the regular one plus a light bar
    mc.add_trim();
    mc.type("Police");
    mc.commit_typing();
    CHECK(mc.doc.trim == 1 && mc.doc.trims[1] == "Police");
    mc.add(gh::Shape::box);
    mc.set_name("Light Bar");
    mc.select(int(mc.doc.pieces.size()) - 1);
    mc.doc.trim = 0;  // in the regular one it doesn't belong
    mc.set_in_trim(false);
    CHECK(!gh::in_trim(mc.doc.pieces.back(), mc.doc, 0) && gh::in_trim(mc.doc.pieces.back(), mc.doc, 1));
    CHECK(gh::doc_for_trim(mc.doc, 0).pieces.size() == all && gh::doc_for_trim(mc.doc, 1).pieces.size() == all + 1);
    CHECK(gh::doc_for_trim(mc.doc, 1).name == mc.doc.name + " Police");
    // the regular one shows without it
    const gh::Model shown = gh::build_model(mc.doc, false);
    bool bar = false;
    for (const auto& p : shown.parts) bar |= p.node == "$Light Bar";
    CHECK(!bar);
    // renaming a trim follows into the pieces; the file keeps it all
    mc.doc.trim = 1;
    mc.rename_trim("Cop");
    CHECK(mc.doc.pieces.back().only == std::vector<std::string>{"Cop"});
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err));
    CHECK(back.trims == mc.doc.trims && back.pieces.back().only == mc.doc.pieces.back().only && back.trim_cars.size() == 2);
    // each trim makes its own car
    const auto dir = std::filesystem::temp_directory_path() / "gh_trims";
    std::filesystem::remove_all(dir);
    for (int t = 0; t < 2; ++t) {
        gh::ModelDoc d = gh::doc_for_trim(mc.doc, t);
        CHECK(gh::write_model_car(d, gh::u8str(dir), t ? "cop" : "regular", 1010 + t, err));
    }
    gh::AssetPack made;
    made.open(gh::u8str(dir));
    gh::CarDef reg, cop;
    CHECK(gh::load_cardef(made, "regular", reg, err) && gh::load_cardef(made, "cop", cop, err));
    CHECK(cop.parts.size() == reg.parts.size() + 1);
    std::filesystem::remove_all(dir);
    // taking the trim away puts the piece in every trim that's left; next_trim cycles back to every piece
    mc.remove_trim();
    CHECK(mc.doc.trims.size() == 1 && mc.doc.pieces.back().only.empty() && mc.doc.trim == -1);
    mc.next_trim();
    CHECK(mc.doc.trim == 0);
    mc.next_trim();
    CHECK(mc.doc.trim == -1);
    CHECK(mc.undo() && mc.doc.trims.size() == 2);
}

namespace {
// A small 24-bit .bmp file's bytes (stb reads it like a PNG), w x h, every pixel (r, g, b).
std::string test_bmp(int w, int h, uint8_t r, uint8_t g, uint8_t b) {
    const int row = (w * 3 + 3) / 4 * 4, size = 54 + row * h;
    std::string f(size_t(size), '\0');
    auto put32 = [&](int at, uint32_t v) { for (int k = 0; k < 4; ++k) f[size_t(at + k)] = char(v >> (8 * k) & 0xff); };
    f[0] = 'B'; f[1] = 'M';
    put32(2, uint32_t(size)); put32(10, 54); put32(14, 40); put32(18, uint32_t(w)); put32(22, uint32_t(h));
    f[26] = 1; f[28] = 24;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            const size_t o = size_t(54 + y * row + x * 3);
            f[o] = char(b); f[o + 1] = char(g); f[o + 2] = char(r);
        }
    return f;
}
}  // namespace

TEST(modeler_pictures_on_pieces) {
    // base64 both ways (all lengths), and the built-in set
    for (const std::string& s : std::vector<std::string>{"", "a", "ab", "abc", "abcd", std::string("\0\xff\x10\x80", 4)})
        CHECK(gh::base64_decode(gh::base64_encode(s)) == s);
    CHECK(gh::base64_encode("Man") == "TWFu" && gh::base64_encode("Ma") == "TWE=");
    CHECK(gh::builtin_picture_names().size() >= 10);
    for (const auto& n : gh::builtin_picture_names()) {
        const gh::Image* im = gh::builtin_picture(n);
        CHECK(im && im->width == 128 && im->height == 128 && im->rgba.size() == 128u * 128u * 4u);
    }
    CHECK(!gh::builtin_picture("Nothing Like It"));
    gh::Image dec;
    CHECK(gh::decode_picture(test_bmp(3, 2, 200, 10, 20), dec) && dec.width == 3 && dec.height == 2 && dec.rgba[0] == 200);
    CHECK(!gh::decode_picture("not a picture", dec));

    // uv: a plate facing +x reads the right way round from the front, and from the back on a plate facing -x
    gh::MPiece plate;
    plate.shape = gh::Shape::box;
    plate.pos = {100, 0, 0};
    plate.size = {1, 10, 20};
    plate.uv = int(gh::PictureUV::front);
    auto tris = gh::piece_triangles(plate);
    CHECK(tris.size() == 1);
    gh::picture_uvs(plate, tris[0]);
    bool front_seen = false;
    for (size_t t = 0; t + 2 < tris[0].size(); t += 3) {
        const auto& v = tris[0];
        if (v[t].normal[0] < 0.9f) continue;  // the +x face
        front_seen = true;
        for (size_t k = t; k < t + 3; ++k) {
            CHECK(v[k].uv[0] >= -0.001f && v[k].uv[0] <= 1.001f && v[k].uv[1] >= -0.001f && v[k].uv[1] <= 1.001f);
            if (v[k].pos[2] > 9) CHECK(v[k].uv[0] < 0.01f);   // +z is on the left seen from +x
            if (v[k].pos[1] > 4) CHECK(v[k].uv[1] < 0.01f);   // the top row of the picture at the top
        }
    }
    CHECK(front_seen);
    plate.rot = {0, 180, 0};  // turned round: still upright and the right way round from the back
    tris = gh::piece_triangles(plate);
    gh::picture_uvs(plate, tris[0]);
    for (size_t t = 0; t + 2 < tris[0].size(); t += 3)
        if (tris[0][t].normal[0] < -0.9f)
            for (size_t k = t; k < t + 3; ++k)
                if (tris[0][k].pos[2] < -9) CHECK(tris[0][k].uv[0] < 0.01f);  // seen from -x, -z is on the left
    // an outline drawn from above and stood up (turned 90 about x) still shows it upright from the front
    gh::MPiece stood;
    stood.shape = gh::Shape::outline;
    stood.points = {{-1, -10}, {1, -10}, {1, 10}, {-1, 10}};  // x along, y across before turning
    stood.size = {2, 20, 8};
    stood.rot = {90, 0, 0};
    stood.uv = int(gh::PictureUV::front);
    auto st = gh::piece_triangles(stood);
    gh::picture_uvs(stood, st[0]);
    for (size_t t = 0; t + 2 < st[0].size(); t += 3)
        if (st[0][t].normal[0] > 0.9f)
            for (size_t k = t; k < t + 3; ++k) {
                if (st[0][k].pos[1] > 3.9f) CHECK(st[0][k].uv[1] < 0.01f);
                if (st[0][k].pos[2] > 9.9f) CHECK(st[0][k].uv[0] < 0.01f);
            }
    // fit: each face gets the whole picture
    plate.rot = {0, 0, 0};
    plate.uv = int(gh::PictureUV::fit);
    tris = gh::piece_triangles(plate);
    gh::picture_uvs(plate, tris[0]);
    float umin = 9, umax = -9;
    for (const auto& v : tris[0]) if (v.normal[2] > 0.9f) { umin = std::min(umin, v.uv[0]); umax = std::max(umax, v.uv[0]); }
    CHECK(umin < 0.01f && umax > 0.99f);

    // in the model file: embedded and beside the file
    const auto dir = std::filesystem::temp_directory_path() / "gh_modeler_pictures";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    gh::ModelDoc doc = gh::starter_model();
    doc.name = "Picture Car";
    gh::PiecePicture emb;
    emb.name = "grille";
    emb.png = test_bmp(4, 4, 250, 0, 0);
    CHECK(gh::decode_picture(emb.png, emb.image));
    doc.pictures.push_back(emb);
    gh::PiecePicture side;
    side.name = "plate";
    side.file = "plate.bmp";
    doc.pictures.push_back(side);
    { std::ofstream(dir / "plate.bmp", std::ios::binary) << test_bmp(8, 4, 0, 0, 240); }
    gh::MPiece g = gh::new_piece(gh::Shape::box, doc);
    g.name = "Grille";
    g.picture = "grille";
    g.uv = int(gh::PictureUV::front);
    g.paint = true;  // a picture wins over paint
    g.color[0] = g.color[1] = g.color[2] = 1;
    doc.pieces.push_back(g);
    gh::MPiece pl = gh::new_piece(gh::Shape::box, doc);
    pl.name = "Plate";
    pl.picture = "plate";
    pl.pos.y += 20;
    doc.pieces.push_back(pl);
    gh::MPiece hub = gh::new_piece(gh::Shape::wheel, doc);
    hub.name = "Spare Wheel";
    hub.picture = std::string(gh::kBuiltInPicture) + "Hubcap";
    hub.pos.y += 40;
    doc.pieces.push_back(hub);
    const nlohmann::json j = gh::model_to_json(doc);
    CHECK(j["pictures"].size() == 2 && j["pictures"][0].contains("png") && j["pictures"][1]["file"] == "plate.bmp");
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(j, back, err));
    CHECK(back.pictures.size() == 2 && back.pictures[0].image.width == 4 && back.pictures[1].image.width == 0);
    CHECK(back.pieces[back.pieces.size() - 3].picture == "grille" && back.pieces[back.pieces.size() - 3].uv == 1);
    CHECK(!gh::piece_picture(back, back.pieces[back.pieces.size() - 2]));  // not read yet
    CHECK(gh::resolve_piece_pictures(back, gh::u8str(dir)));
    CHECK(gh::piece_picture(back, back.pieces[back.pieces.size() - 2])->width == 8);
    CHECK(gh::piece_picture(back, back.pieces.back()) == gh::builtin_picture("Hubcap"));
    {   // a file name with a path in it is refused; a missing file is reported
        nlohmann::json bad = j;
        bad["pictures"][1]["file"] = "../x.bmp";
        gh::ModelDoc b2;
        CHECK(gh::model_from_json(bad, b2, err) && b2.pictures.size() == 1);
        bad["pictures"][1]["file"] = "gone.bmp";
        CHECK(gh::model_from_json(bad, b2, err) && !gh::resolve_piece_pictures(b2, gh::u8str(dir)));
        bad["pictures"][0]["png"] = "bm90IGEgcGljdHVyZQ==";  // not a picture: left out
        CHECK(gh::model_from_json(bad, b2, err) && b2.pictures.size() == 1);
    }
    // drawn: each picture once as a texture, on its piece
    const gh::Model drawn = gh::build_model(back, false);
    int grille_tex = -1, hub_tex = -1;
    for (const auto& p : drawn.parts) {
        if (p.node == gh::piece_node(back.pieces[back.pieces.size() - 3])) { grille_tex = p.texture; CHECK(!p.paint); }
        if (p.node == gh::piece_node(back.pieces.back()) && p.texture >= 0 && drawn.textures[size_t(p.texture)].width == 128) hub_tex = p.texture;
    }
    CHECK(grille_tex >= 0 && drawn.textures[size_t(grille_tex)].width == 4 && hub_tex >= 0);
    // MAKE CAR writes the pictures into the car's textures
    CHECK(gh::write_model_car(back, gh::u8str(dir), "picture_car", 1020, err));
    gh::AssetPack made;
    made.open(gh::u8str(dir));
    gh::Model m;
    CHECK(gh::load_model(made, "cars/picture_car/picture_car.gltf", m, err));
    bool red = false, blue = false;
    for (const auto& p : m.parts) {
        if (p.texture < 0 || p.texture >= int(m.textures.size())) continue;
        const auto& t = m.textures[size_t(p.texture)];
        if (t.width == 4 && t.rgba[0] == 250) { red = true; CHECK(!p.paint); }
        if (t.width == 8 && t.rgba[2] == 240) blue = true;
    }
    CHECK(red && blue);

    // the piece panel: PIC lists the uv modes, None, the model's, the built-in set and files in pictures_dir
    std::filesystem::create_directories(dir / "pics");
    { std::ofstream(dir / "pics" / "badge.bmp", std::ios::binary) << test_bmp(2, 2, 10, 200, 10); }
    gh::ModelCreator mc;
    mc.reset(back);
    mc.pictures_dir = gh::u8str(dir / "pics");
    mc.select(0);
    mc.list_pictures();
    CHECK(mc.picker_open && mc.pick == gh::ModelCreator::Pick::pictures);
    auto row = [&](const std::string& s) {
        auto it = std::find(mc.picker_files.begin(), mc.picker_files.end(), s);
        return it == mc.picker_files.end() ? -1 : int(it - mc.picker_files.begin());
    };
    CHECK(row("Lay: Side") >= 0 && row("No picture") >= 0 && row("Model: grille") >= 0 && row("Built-in: Headlight") >= 0 &&
          row("File: badge.bmp") >= 0);
    CHECK(mc.pick_row(row("Lay: Side")) && mc.picker_open && mc.doc.pieces[0].uv == int(gh::PictureUV::side));
    CHECK(mc.pick_row(row("Built-in: Headlight")) && !mc.picker_open);
    CHECK(mc.doc.pieces[0].picture == "Built-in: Headlight" && !mc.doc.pieces[0].paint && mc.doc.pieces[0].color[0] == 1.0f);
    mc.list_pictures();
    CHECK(mc.pick_row(row("File: badge.bmp")));
    CHECK(mc.doc.pieces[0].picture == "badge" && mc.doc.pictures.size() == 3 && !mc.doc.pictures.back().png.empty());
    mc.list_pictures();
    CHECK(mc.pick_row(row("File: badge.bmp")) && mc.doc.pictures.size() == 3);  // the same file isn't added twice
    mc.list_pictures();
    CHECK(mc.pick_row(row("No picture")) && mc.doc.pieces[0].picture.empty());
    CHECK(mc.undo() && mc.doc.pieces[0].picture == "badge");
    mc.pick = gh::ModelCreator::Pick::models;
    CHECK(!mc.pick_row(0));  // other lists are the caller's
    std::filesystem::remove_all(dir);
}

TEST(modeler_outline_rounded_rim) {
    // a door panel on the left (z > 0): its outer face's rim turns down in a quarter round, the inner face stays flat
    gh::MPiece p;
    p.shape = gh::Shape::outline;
    p.points = {{-40, -20}, {40, -20}, {40, 20}, {-40, 20}};
    p.pos = {0, 0, 60};
    p.size = {80, 40, 10};
    p.cuts = {{-40, -20, 12}};  // an arch cut-out at a corner
    p.smooth = true;
    const auto flat = gh::piece_triangles(p);
    p.edge = 3;
    const auto round = gh::piece_triangles(p);
    CHECK(round.size() == 1 && round[0].size() > flat[0].size() && round[0].size() % 3 == 0);
    // closed: every edge used twice (positions rounded)
    std::map<std::array<long, 6>, int> edges;
    auto key = [](const gh::Vertex& v) { return std::array<long, 3>{std::lround(v.pos[0] * 100), std::lround(v.pos[1] * 100), std::lround(v.pos[2] * 100)}; };
    for (size_t t = 0; t + 2 < round[0].size(); t += 3)
        for (int k = 0; k < 3; ++k) {
            auto a = key(round[0][t + size_t(k)]), b = key(round[0][t + size_t((k + 1) % 3)]);
            if (b < a) std::swap(a, b);
            ++edges[{a[0], a[1], a[2], b[0], b[1], b[2]}];
        }
    int open = 0;
    for (const auto& [e, n] : edges) open += n != 2;
    CHECK(open == 0);
    float zmax = -1e9f, zmin = 1e9f, xmax_top = -1e9f, xmax_bottom = -1e9f;
    for (const auto& v : round[0]) { zmax = std::max(zmax, v.pos[2]); zmin = std::min(zmin, v.pos[2]); }
    for (const auto& v : round[0]) {
        if (v.pos[2] > zmax - 0.01f) xmax_top = std::max(xmax_top, v.pos[0]);
        if (v.pos[2] < zmin + 0.01f) xmax_bottom = std::max(xmax_bottom, v.pos[0]);
    }
    CHECK(std::abs(zmax - 65) < 0.01f && std::abs(zmin - 55) < 0.01f);
    CHECK(std::abs(xmax_top - 37) < 0.05f && std::abs(xmax_bottom - 40) < 0.05f);  // outer face 3 in, inner face full
    // on the right (z < 0) the -z face is the outer one
    p.pos.z = -60;
    float xr = -1e9f;
    const auto right = gh::piece_triangles(p);
    for (const auto& v : right[0]) if (v.pos[2] < -64.99f) xr = std::max(xr, v.pos[0]);
    CHECK(std::abs(xr - 37) < 0.05f);
    // too tight for the round: the radius shrinks (still closed, never twisted), a sliver falls back to flat
    gh::MPiece s = p;
    s.points = {{-5, -0.5f}, {5, -0.5f}, {5, 0.5f}, {-5, 0.5f}};
    s.cuts.clear();
    s.size = {10, 1, 10};
    CHECK(!gh::piece_triangles(s)[0].empty());
}

TEST(modeler_outline_crown) {
    gh::MPiece p;
    p.shape = gh::Shape::outline;
    p.points = {{-40, -20}, {40, -20}, {40, 20}, {-40, 20}};
    p.pos = {0, 0, 60};
    p.size = {80, 40, 10};
    p.crown = 20;
    const auto t = gh::piece_triangles(p);
    bool up = false, down = false, inner_flat = true;
    for (const auto& v : t[0]) {
        if (v.pos[2] > 64.9f && v.pos[1] > 19.9f) up = up || (v.normal[1] > 0.3f && v.normal[2] > 0.8f);
        if (v.pos[2] > 64.9f && v.pos[1] < -19.9f) down = down || v.normal[1] < -0.3f;
        if (v.pos[2] < 55.1f && v.normal[2] < -0.5f) inner_flat = inner_flat && std::abs(v.normal[1]) < 1e-4f;  // the inside face
    }
    CHECK(up && down && inner_flat);
    gh::ModelDoc d;
    d.pieces.push_back(p);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(d), back, err) && std::abs(back.pieces[0].crown - 20) < 1e-4f);
}

TEST(modeler_crease_angle) {
    // two faces folded 40 degrees along a shared edge (a roof meeting a sloped back): the usual 50-degree crease blends
    // them (one normal along the fold), crease 30 keeps each face its own (a hard line); saved and loaded
    gh::MPiece p;
    p.shape = gh::Shape::mesh;
    const float c = std::cos(40 * 3.14159265f / 180), s = std::sin(40 * 3.14159265f / 180);
    auto V = [](float x, float y, float z) { gh::Vertex v{}; v.pos[0] = x; v.pos[1] = y; v.pos[2] = z; v.normal[1] = 1; return v; };
    p.mesh = {V(-10, 0, -10), V(0, 0, 10), V(0, 0, -10), V(-10, 0, -10), V(-10, 0, 10), V(0, 0, 10),  // flat, x < 0
              V(0, 0, -10), V(10 * c, -10 * s, 10), V(10 * c, -10 * s, -10), V(0, 0, -10), V(0, 0, 10), V(10 * c, -10 * s, 10)};
    p.size = p.base = {10 + 10 * c, 10 * s, 20};  // the mesh at its own size
    p.smooth = true;
    auto normals_on_fold = [](const gh::MPiece& q) {  // different normals at one end of the fold
        std::vector<std::array<float, 3>> seen;
        const auto tris = gh::piece_triangles(q);
        for (const auto& v : tris[0]) {
            if (std::abs(v.pos[0]) > 1e-3f || v.pos[2] < 9.99f) continue;  // the fold's corner at z = 10
            bool known = false;
            for (const auto& n : seen) known = known || std::abs(n[0] - v.normal[0]) + std::abs(n[1] - v.normal[1]) < 1e-3f;
            if (!known) seen.push_back({v.normal[0], v.normal[1], v.normal[2]});
        }
        return seen.size();
    };
    CHECK(normals_on_fold(p) == 1);  // blended
    p.crease = 30;
    CHECK(normals_on_fold(p) == 2);  // a hard line
    gh::ModelDoc d;
    d.pieces.push_back(p);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(d), back, err) && std::abs(back.pieces[0].crease - 30) < 1e-4f);
    d.pieces[0].crease = 0;
    CHECK(gh::model_to_json(d).dump().find("crease") == std::string::npos);
}

TEST(modeler_shoulder_line) {
    // a side panel on the left: faces looking out (+z) above the shoulder line (y = 2 + 0.1 x) lean up, those under it
    // and the inside face stay as they were; saved and loaded
    gh::MPiece p;
    p.shape = gh::Shape::outline;
    p.points = {{-40, -20}, {40, -20}, {40, 20}, {-40, 20}};
    p.pos = {0, 0, 60};
    p.size = {80, 40, 4};
    p.shoulder = 15;
    p.shoulder_y = 2;
    p.shoulder_slope = 0.1f;
    const auto t = gh::piece_triangles(p);
    bool up = false, flat_below = true, inside = true;
    for (const auto& v : t[0]) {
        if (v.normal[2] > 0.5f && v.pos[1] > 2 + 0.1f * v.pos[0] + 1e-3f) up = up || std::abs(v.normal[1] - std::sin(15 * 3.14159265f / 180)) < 1e-3f;
        if (v.normal[2] > 0.5f && v.pos[1] < 2 + 0.1f * v.pos[0] - 1e-3f) flat_below = flat_below && std::abs(v.normal[1]) < 1e-5f;
        if (v.normal[2] < -0.5f) inside = inside && std::abs(v.normal[1]) < 1e-5f;
    }
    CHECK(up && flat_below && inside);
    // the line is cut into the face: corners on it, and no outward triangle has corners on both sides of it
    bool on_line = false, crossing = false;
    for (size_t i = 0; i + 2 < t[0].size(); i += 3) {
        int a = 0, b = 0;
        for (size_t k = 0; k < 3; ++k) {
            const auto& v = t[0][i + k];
            const float dl = v.pos[1] - (2 + 0.1f * v.pos[0]);
            if (v.normal[2] > 0.5f && std::abs(dl) < 1e-3f) on_line = true;
            a += dl > 1e-3f; b += dl < -1e-3f;
        }
        if (t[0][i].normal[2] > 0.5f && a > 0 && b > 0) crossing = true;
    }
    CHECK(on_line && !crossing);
    gh::ModelDoc d;
    d.pieces.push_back(p);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(d), back, err) && std::abs(back.pieces[0].shoulder - 15) < 1e-4f &&
          std::abs(back.pieces[0].shoulder_y - 2) < 1e-4f && std::abs(back.pieces[0].shoulder_slope - 0.1f) < 1e-5f);
}

TEST(modeler_outline_bulge_and_bow) {
    // a side panel on the left (+z): its outer face bows out across its height and along its length, the inner
    // face keeps its rim; no cracks (every edge of the bent piece is shared by two triangles)
    gh::MPiece p;
    p.shape = gh::Shape::outline;
    p.points = {{-40, -20}, {40, -20}, {40, 20}, {-40, 20}};
    p.cuts = {{0, -20, 12}};
    p.pos = {0, 0, 60};
    p.size = {80, 40, 10};
    p.edge = 2;
    p.bulge = 3;
    p.bow = 1.5;
    p.bow_x = {-120, 120};
    const auto t = gh::piece_triangles(p);
    CHECK(t.size() == 1 && !t[0].empty());
    if (t.size() != 1) return;
    float mid = -1e9f, top = -1e9f, end_mid = -1e9f;
    for (const auto& v : t[0]) {
        if (std::abs(v.pos[1] - 8) < 3 && std::abs(v.pos[0] - 25) < 6) mid = std::max(mid, v.pos[2]);
        if (v.pos[1] > 19.5f && std::abs(v.pos[0] - 25) < 6) top = std::max(top, v.pos[2]);
        if (std::abs(v.pos[1] - 8) < 3 && v.pos[0] > 39.5f) end_mid = std::max(end_mid, v.pos[2]);
    }
    CHECK(mid > 65.0f + 2.0f);  // bowed out by about bulge + bow near the middle
    CHECK(top < mid - 1.0f);    // the top edge tucks in
    CHECK(end_mid > 65.0f);     // the end is still bowed (the bow's range is longer than the piece)
    std::map<std::array<long, 6>, int> edges;
    auto key = [](const gh::Vertex& a, const gh::Vertex& b) {
        std::array<long, 3> x{std::lround(a.pos[0] * 100), std::lround(a.pos[1] * 100), std::lround(a.pos[2] * 100)};
        std::array<long, 3> y{std::lround(b.pos[0] * 100), std::lround(b.pos[1] * 100), std::lround(b.pos[2] * 100)};
        if (y < x) std::swap(x, y);
        return std::array<long, 6>{x[0], x[1], x[2], y[0], y[1], y[2]};
    };
    for (size_t i = 0; i + 2 < t[0].size(); i += 3)
        for (int k = 0; k < 3; ++k) {
            const auto& a = t[0][i + k];
            const auto& b = t[0][i + (k + 1) % 3];
            if (std::abs(a.pos[0] - b.pos[0]) + std::abs(a.pos[1] - b.pos[1]) + std::abs(a.pos[2] - b.pos[2]) < 1e-3f) continue;
            edges[key(a, b)]++;
        }
    int open = 0;
    for (const auto& [e, n] : edges) open += n % 2;
    CHECK(open == 0);
    // the right side (-z) bows toward -z
    gh::MPiece r = p;
    r.pos.z = -60;
    float rz = 1e9f;
    const auto rt = gh::piece_triangles(r);
    CHECK(rt.size() == 1);
    if (rt.size() == 1)
        for (const auto& v : rt[0])
        if (std::abs(v.pos[1] - 8) < 3 && std::abs(v.pos[0] - 25) < 6) rz = std::min(rz, v.pos[2]);
    CHECK(rz < -67.0f);
    // shells: bulge bows the sides out, bow the top up
    gh::MPiece sh;
    sh.shape = gh::Shape::shell;
    sh.sections = {{-30, -10, 10, 20, 20, 0.2f}, {30, -10, 10, 20, 20, 0.2f}};
    sh.bulge = 2;
    sh.bow = 1.5;
    float side = 0, roof = 0;
    const auto st = gh::piece_triangles(sh);
    CHECK(st.size() == 1);
    if (st.size() == 1)
        for (const auto& v : st[0]) { side = std::max(side, v.pos[2]); roof = std::max(roof, v.pos[1]); }
    CHECK(side > 21.5f && roof > 11.2f);
    gh::ModelDoc d;
    d.pieces = {p, sh};
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(d), back, err) && back.pieces.size() == 2);
    CHECK(std::abs(back.pieces[0].bulge - 3) < 1e-4f && std::abs(back.pieces[0].bow - 1.5f) < 1e-4f &&
          std::abs(back.pieces[0].bow_x[1] - 120) < 1e-4f && std::abs(back.pieces[1].bow - 1.5f) < 1e-4f);
}

TEST(modeler_curved_panels_shade_as_one_surface) {
    // 12.35: two smooth leaning side panels on one curved side (the same car-space bulge / bow ranges, a door gap
    // between them): the outward face's normals are the curved surface's own, so across the gap they match, and
    // the face is cut into even triangles (no ear-clipped slivers) at a sane count
    auto panel = [](float x0, float x1) {
        gh::MPiece p;
        p.shape = gh::Shape::outline;
        p.smooth = true;
        p.crease = 40;
        const float cx = (x0 + x1) / 2, h = (x1 - x0) / 2;
        p.points = {{-h, -24}, {h, -24}, {h, 20}, {h - 6, 24}, {-h + 6, 24}, {-h, 20}};
        if (x0 > 0) p.cuts = {{0, -24, 18}};  // the front one has a wheel arch
        p.pos = {cx, 0, 50};
        p.size = {x1 - x0, 48, 12};
        p.rot = {-3, 0, 0};
        p.bulge = 1.8f;
        p.bulge_y = {-38, 24};
        p.bow = 1.3f;
        p.bow_x = {-370 - cx, 170 - cx};
        return p;
    };
    const gh::MPiece fender = panel(66, 134), door = panel(-14, 65.5f);
    const auto tf = gh::piece_triangles(fender), td = gh::piece_triangles(door);
    CHECK(tf.size() == 1 && td.size() == 1);
    if (tf.size() != 1 || td.size() != 1) return;
    auto outward = [](const std::vector<gh::Vertex>& v, float x, float y) {  // the face corner nearest (x, y)
        float best = 1e9f;
        gh::Vec3 n{0, 0, 0};
        for (const auto& c : v) {
            if (c.normal[2] < 0.8f) continue;
            const float d = std::hypot(c.pos[0] - x, c.pos[1] - y);
            if (d < best) { best = d; n = {c.normal[0], c.normal[1], c.normal[2]}; }
        }
        return n;
    };
    float worst = 1;
    for (float y : {-15.0f, -5.0f, 5.0f, 15.0f}) {
        const gh::Vec3 a = outward(tf[0], 66, y), b = outward(td[0], 65.5f, y);
        worst = std::min(worst, a.x * b.x + a.y * b.y + a.z * b.z);
    }
    CHECK(worst > 0.9995f);  // within about 2 degrees across the seam
    // even triangles on the outward face: no sliver much thinner than its longest edge
    int faces = 0, slivers = 0;
    for (size_t i = 0; i + 2 < tf[0].size(); i += 3) {
        if (tf[0][i].normal[2] < 0.8f || tf[0][i + 1].normal[2] < 0.8f || tf[0][i + 2].normal[2] < 0.8f) continue;
        const gh::Vec3 a{tf[0][i].pos[0], tf[0][i].pos[1], tf[0][i].pos[2]}, b{tf[0][i + 1].pos[0], tf[0][i + 1].pos[1], tf[0][i + 1].pos[2]},
                       c{tf[0][i + 2].pos[0], tf[0][i + 2].pos[1], tf[0][i + 2].pos[2]};
        const gh::Vec3 n = gh::cross(b - a, c - a);
        const float area = std::sqrt(gh::dot(n, n)) / 2;
        const float lmax = std::max({gh::length(b - a), gh::length(c - b), gh::length(a - c)});
        ++faces;
        if (area < 0.05f * lmax * lmax) ++slivers;
    }
    CHECK(faces > 40 && faces < 1200);
    CHECK(slivers * 20 < faces);
}

TEST(modeler_axles_redo_and_repeat) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    auto ax = mc.axles();
    CHECK(ax.size() == 2);
    for (const auto& a : ax) CHECK(a.size() == 2);
    // the four road wheels become car.json "wheels"
    CHECK(gh::wheel_points(mc.doc).size() == 4);
    CHECK(gh::wheel_points_json(mc.doc).size() == 4);
    int w = ax.back().front();
    mc.select(w);
    CHECK(mc.axle_of(w) == 1);
    size_t n = mc.doc.pieces.size();
    CHECK(mc.add_axle());
    CHECK(mc.axles().size() == 3 && mc.doc.pieces.size() == n + 2);
    CHECK(gh::wheel_points(mc.doc).size() == 6);
    mc.select(mc.axles().back().front());
    CHECK(mc.toggle_duals());
    CHECK(mc.doc.pieces.size() == n + 4);
    CHECK(mc.axles().size() == 3);  // twins stay on the same axle
    CHECK(mc.toggle_duals() && mc.doc.pieces.size() == n + 2);
    mc.select(mc.axles().back().front());
    CHECK(mc.remove_axle() && mc.axles().size() == 2 && mc.doc.pieces.size() == n);
    // one axle always stays
    mc.select(mc.axles().front().front());
    CHECK(mc.remove_axle() && mc.axles().size() == 1);
    mc.select(mc.axles().front().front());
    CHECK(!mc.remove_axle());
    // undo / redo
    CHECK(mc.undo() && mc.axles().size() == 2);
    CHECK(mc.can_redo() && mc.redo() && mc.axles().size() == 1);
    CHECK(!mc.redo());
    CHECK(mc.undo());
    mc.add(gh::Shape::box);
    CHECK(!mc.can_redo());  // a new change clears redo
    // repeat in a row: 3 copies, one undo
    size_t before = mc.doc.pieces.size();
    float x0 = mc.doc.pieces[mc.selected].pos.x, sx = mc.doc.pieces[mc.selected].size.x;
    CHECK(mc.repeat_row(3, 5, 0));
    CHECK(mc.doc.pieces.size() == before + 3);
    CHECK(std::abs(mc.doc.pieces.back().pos.x - (x0 + 3 * (sx + 5))) < 0.1f);
    CHECK(mc.undo() && mc.doc.pieces.size() == before);
    // around a circle: 6 in all
    CHECK(mc.repeat_ring(6, 30, 1) && mc.doc.pieces.size() == before + 5);
    CHECK(mc.undo());
    // the tool panel does the same
    mc.run_tool("repeat_row");
    if (!mc.active_tool.empty()) {
        CHECK(!mc.tool_opts.empty());
        CHECK(mc.apply_tool() && mc.doc.pieces.size() > before);
        CHECK(mc.active_tool.empty());
    }
    auto rows = mc.tool_rows();
    CHECK(!rows.empty());
    for (const auto& r : rows) CHECK(!r.label.empty());
}

TEST(modeler_spin_taper_bend_and_measure) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.add(gh::Shape::spin);
    const auto& sp = mc.doc.pieces[mc.selected];
    CHECK(sp.shape == gh::Shape::spin && sp.points.size() >= 3);
    auto tri = gh::piece_triangles(sp);
    CHECK(!tri.empty() && tri[0].size() >= size_t(3 * sp.sides));
    // round: as wide as deep
    float zmax = 0, xmax = 0;
    for (const auto& v : tri[0]) { zmax = std::max(zmax, std::abs(v.pos[2] - sp.pos.z)); xmax = std::max(xmax, std::abs(v.pos[0] - sp.pos.x)); }
    CHECK(std::abs(zmax - xmax) < 1.0f);
    // the file keeps it
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err));
    CHECK(back.pieces.back().shape == gh::Shape::spin && back.pieces.back().points == sp.points);
    // taper: the front end narrower; bend keeps it whole
    mc.add(gh::Shape::box);
    mc.grow(0, 100);
    CHECK(mc.set_shape_bend(0.5f, 0.5f, 0));
    const auto& bx = mc.doc.pieces[mc.selected];
    auto t2 = gh::piece_triangles(bx);
    float yfront = 0, yback = 0;
    for (const auto& v : t2[0]) {
        if (v.pos[0] > bx.pos.x + bx.size.x / 2 - 0.5f) yfront = std::max(yfront, std::abs(v.pos[1] - bx.pos.y));
        if (v.pos[0] < bx.pos.x - bx.size.x / 2 + 0.5f) yback = std::max(yback, std::abs(v.pos[1] - bx.pos.y));
    }
    CHECK(yfront < yback * 0.6f && yfront > 0);
    CHECK(mc.set_shape_bend(1, 1, 40));
    auto t3 = gh::piece_triangles(mc.doc.pieces[mc.selected]);
    CHECK(t3[0].size() > t2[0].size());  // bent pieces are cut finer
    for (const auto& v : t3[0]) CHECK(std::isfinite(v.pos[0]) && std::isfinite(v.pos[1]) && std::isfinite(v.pos[2]));
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err));
    CHECK(back.pieces.back().bend == 40);
    // measure between the body and a wheel
    std::string m = mc.measure(0, 1);
    CHECK(!m.empty() && m.find("apart") != std::string::npos);
}

TEST(modeler_check_and_backups) {
    gh::ModelDoc d = gh::starter_model();
    auto issues = gh::check_model(d);
    for (const auto& i : issues) CHECK(!i.text.empty());
    // a piece under the ground is found
    gh::MPiece low = gh::new_piece(gh::Shape::box, d);
    low.pos.y = gh::kGroundY - 60;
    d.pieces.push_back(low);
    auto after = gh::check_model(d);
    bool found = false;
    for (const auto& i : after) if (i.piece == int(d.pieces.size()) - 1) found = true;
    CHECK(found);
    // backups: newest 5 kept
    const auto dir = std::filesystem::temp_directory_path() / "gh_backups";
    std::filesystem::remove_all(dir);
    std::filesystem::create_directories(dir);
    CHECK(!gh::backup_model_file(gh::u8str(dir), "van"));  // nothing to back up yet
    for (int i = 0; i < 7; ++i) {
        { std::ofstream f(dir / "van.json"); f << "{\"n\":" << i << "}"; }
        CHECK(gh::backup_model_file(gh::u8str(dir), "van"));
    }
    auto b = gh::model_backups(gh::u8str(dir), "van");
    CHECK(b.size() == 5);
    {
        std::ifstream f(dir / "backups" / "van" / b.front());
        std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        CHECK(text == "{\"n\":6}");  // newest first, even when saved in the same second
    }
    CHECK(gh::model_backups(gh::u8str(dir), "other").empty());
    CHECK(gh::backup_label("20261212-165132.json") == "12 Dec 2026, 4:51 PM");
    std::filesystem::remove_all(dir);
}

TEST(modeler_props) {
    gh::ModelDoc d = gh::starter_prop();
    CHECK(d.prop && d.place == "lot" && d.pieces.size() == 3);
    for (const auto& p : d.pieces) CHECK(p.pos.y - p.size.y / 2 >= gh::kGroundY - 0.01f);  // stands on the ground
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(d), back, err));
    CHECK(back.prop && back.place == "lot" && back.spot == 0);
    gh::ModelCreator mc;
    mc.reset(d);
    bool listed = false;
    for (const auto& r : mc.all_tool_rows()) listed |= r.id == "prop_place";
    CHECK(listed);
    mc.run_tool("prop_spot");
    CHECK(mc.doc.spot == 1 && mc.dirty());
    mc.run_tool("prop_place");
    CHECK(mc.doc.place == "lot2" && mc.doc.spot == 0);  // C2: by the second row, then the hall
    mc.run_tool("prop_place");
    CHECK(mc.doc.place == "stage" && mc.doc.spot == 0);
    mc.run_tool("prop_place");
    CHECK(mc.doc.place == "hall" && gh::prop_spots("hall") == gh::kHallPropSpots);
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err) && back.place == "hall");
    mc.run_tool("prop_place");
    CHECK(mc.doc.place == "workshop" && gh::prop_spots("workshop") == gh::kBayPropSpots);  // D2: the workshop bay
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err) && back.place == "workshop");
    {   // the bay spots stand inside the room, by the walls, off the car
        const gh::Vec3 lo{-150, -40, -70}, hi{170, 40, 60};
        for (int i = 0; i < gh::kBayPropSpots; ++i) {
            float face = 0;
            const char* wall = "";
            const gh::Vec3 at = gh::bay_prop_spot(i, lo, hi, -46, face, wall);
            CHECK(at.y == -46 && (at.z < lo.z - 40 || at.z > hi.z + 40 || at.x > hi.x + 40));
            CHECK(std::string(wall) == (i == 0 ? "left" : i == 1 ? "right" : "back"));
        }
    }
    mc.run_tool("prop_place");
    CHECK(mc.doc.place.empty());
    mc.run_tool("prop_place");
    CHECK(mc.doc.place == "lot");
    mc.run_tool("prop_turn");
    CHECK(mc.doc.turn == 90);
    CHECK(mc.undo() && mc.doc.turn == 0);
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err) && back.place == "lot");
    // a vehicle model has no prop tools and no "prop" in its file
    mc.reset(gh::starter_model());
    for (const auto& r : mc.all_tool_rows()) CHECK(r.id.rfind("prop_", 0) != 0);
    CHECK(!gh::model_to_json(mc.doc).contains("prop"));
    // spots: on the ground, apart from each other
    std::vector<gh::Vec3> seen;
    for (int i = 0; i < gh::kLotPropSpots; ++i) {
        float f = 0;
        gh::Vec3 a = gh::lot_prop_spot(i, f);
        for (const auto& b : seen) CHECK(std::abs(a.x - b.x) + std::abs(a.z - b.z) > 100);
        seen.push_back(a);
    }
    seen.clear();
    for (int i = 0; i < gh::kStagePropSpots; ++i) {
        float f = 0;
        gh::Vec3 a = gh::stage_prop_spot(i, {0, 10, -400}, 150, f);
        CHECK(a.y == 10 && std::hypot(a.x, a.z + 400) > 150);  // off the turntable
        seen.push_back(a);
    }
}

TEST(modeler_part6_cars_thread_tools) {
    auto ready = [](const std::string& name) {
        for (int i = 0; i < int(gh::ready_parts().size()); ++i) if (gh::ready_parts()[size_t(i)].name == name) return i;
        return -1;
    };
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    // New shapes: pontoon fenders and wrap-round bumpers
    for (const char* n : {"Pontoon Fenders", "Wrap-round Bumpers"}) {
        const int r = ready(n);
        CHECK(r >= 0);
        const size_t before = mc.doc.pieces.size();
        mc.add_ready(r);
        CHECK(mc.doc.pieces.size() > before);
        for (size_t k = before; k < mc.doc.pieces.size(); ++k) {
            const auto t = gh::piece_triangles(mc.doc.pieces[k]);
            CHECK(!t.empty() && !t[0].empty());
            for (const auto& v : t[0]) CHECK(std::isfinite(v.pos[0]) && std::isfinite(v.pos[1]));
        }
    }
    // Fastback: the roof's top falls toward the back
    mc.select(1);
    CHECK(mc.set_shape_bend(1, 1, 0, 1.0f));
    {
        const auto& r = mc.doc.pieces[1];
        const auto t = gh::piece_triangles(r);
        float yf = -1e9f, yb = -1e9f;
        for (const auto& v : t[0]) {
            if (v.pos[0] > r.pos.x + r.size.x / 2 - 1) yf = std::max(yf, v.pos[1]);
            if (v.pos[0] < r.pos.x - r.size.x / 2 + 1) yb = std::max(yb, v.pos[1]);
        }
        CHECK(yb < yf - r.size.y * 0.8f);
    }
    // Roof color
    mc.set_roof(true);
    CHECK(mc.doc.pieces[1].roof);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err));
    CHECK(back.pieces[1].roof && back.pieces[1].fastback == 1.0f);
    // Brakes behind each road wheel, each taken off after its wheel
    CHECK(mc.add_brakes() == 4);
    CHECK(mc.add_brakes() == 0);
    CHECK(mc.doc.rules.count("Left Front Brake") && mc.doc.rules["Left Front Brake"].remove == std::vector<std::string>{"Left Front Wheel"});
    // Chrome shell over the front bumper: an upgrade that swaps with it
    int bumper = -1;
    for (int i = 0; i < int(mc.doc.pieces.size()); ++i) if (mc.doc.pieces[size_t(i)].name == "Front Bumper") bumper = i;
    CHECK(bumper >= 0);
    mc.select(bumper);
    CHECK(mc.chrome_shell());
    CHECK(mc.doc.pieces.back().name == "Front Bumper Chrome");
    CHECK(mc.doc.rules["Front Bumper Chrome"].custom && (mc.doc.rules["Front Bumper Chrome"].mutex & mc.doc.rules["Front Bumper"].mutex) != 0);
    // Lamp on the body: a headlight buried in the nose comes out onto its face
    const int hl = ready("Headlights");
    CHECK(hl >= 0);
    mc.add_ready(hl);
    int lamp = -1;
    for (int i = 0; i < int(mc.doc.pieces.size()); ++i) if (mc.doc.pieces[size_t(i)].name == "Left Headlight") lamp = i;
    CHECK(lamp >= 0);
    mc.doc.pieces[size_t(lamp)].pos.x = 110;  // the body's nose is at x 150
    mc.select(lamp);
    CHECK(mc.sit_on_body());
    const float lx = mc.doc.pieces[size_t(lamp)].pos.x;
    CHECK(lx > 149 && lx < 157);
    if (const char* dump = std::getenv("GH_DUMP_PART6")) { std::ofstream o(dump); o << gh::model_to_json(mc.doc).dump(1); }
    // Made: roof list, brake rules, chrome upgrade
    const auto dir = std::filesystem::temp_directory_path() / "gh_part6";
    std::filesystem::remove_all(dir);
    std::string report;
    CHECK(gh::write_model_car(mc.doc, gh::u8str(dir), "six", 1006, err, nullptr, &report));
    gh::AssetPack made;
    made.open(gh::u8str(dir));
    gh::CarDef def;
    CHECK(gh::load_cardef(made, "six", def, err));
    CHECK(def.roof == std::vector<std::string>{"$Roof"});
    const gh::PartDef *brake = nullptr, *wheel = nullptr, *chrome = nullptr, *orig = nullptr;
    for (const auto& p : def.parts) {
        if (p.name == "Left Front Brake") brake = &p;
        if (p.name == "Left Front Wheel") wheel = &p;
        if (p.name == "Front Bumper Chrome") chrome = &p;
        if (p.name == "Front Bumper") orig = &p;
    }
    CHECK(brake && wheel && chrome && orig);
    if (brake && wheel) CHECK(std::find(brake->remove_dep.begin(), brake->remove_dep.end(), wheel->id) != brake->remove_dep.end());
    if (chrome && orig) CHECK(chrome->custom && !orig->custom && (chrome->mutex & orig->mutex) != 0);
    // Remake: the Car Editor's bolts are kept and said so; Remake fresh drops them
    {
        nlohmann::json j;
        { std::ifstream f(dir / "cars" / "six" / "car.json"); j = nlohmann::json::parse(f); }
        for (auto& p : j["parts"]) {
            bool hit = false;
            for (auto& f : p["record"]) if (f["tag"] == 304 && f["value"] == "$Front Bumper") hit = true;
            if (hit) p["record"].push_back({{"tag", 313}, {"value", {{"floats", {1.5, 2.5, 3.5}}}}});
        }
        std::ofstream o(dir / "cars" / "six" / "car.json");
        o << j.dump();
    }
    auto bumper_bolts = [&]() {
        gh::AssetPack pk;
        pk.open(gh::u8str(dir));
        gh::CarDef d;
        std::string e;
        gh::load_cardef(pk, "six", d, e);
        for (const auto& p : d.parts) if (p.name == "Front Bumper") return p.bolts;
        return std::vector<std::array<float, 3>>{};
    };
    report.clear();
    CHECK(gh::write_model_car(mc.doc, gh::u8str(dir), "six", 1006, err, nullptr, &report));
    auto kept = bumper_bolts();
    CHECK(std::find(kept.begin(), kept.end(), std::array<float, 3>{1.5f, 2.5f, 3.5f}) != kept.end());
    CHECK(report.find("Kept the Car Editor's bolts") != std::string::npos);
    CHECK(gh::write_model_car(mc.doc, gh::u8str(dir), "six", 1006, err, nullptr, &report, nullptr, true));
    auto fresh = bumper_bolts();
    CHECK(std::find(fresh.begin(), fresh.end(), std::array<float, 3>{1.5f, 2.5f, 3.5f}) == fresh.end());
    std::filesystem::remove_all(dir);
}

TEST(modeler_curve_sliders) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.add(gh::Shape::shell);
    const int s = mc.selected;
    CHECK(mc.doc.pieces[size_t(s)].shape == gh::Shape::shell);
    const auto flat = gh::piece_triangles(mc.doc.pieces[size_t(s)]);
    float zf = 0;
    for (const auto& v : flat[0]) zf = std::max(zf, std::abs(v.pos[2] - mc.doc.pieces[size_t(s)].pos.z));
    CHECK(mc.run_tool("shape").empty() && mc.tool_opts.size() == 6);
    mc.tool_opts[4].value = 6;
    mc.tool_opts[5].value = 3;
    CHECK(mc.apply_tool());
    CHECK(mc.doc.pieces[size_t(s)].bulge == 6 && mc.doc.pieces[size_t(s)].bow == 3);
    const auto bulged = gh::piece_triangles(mc.doc.pieces[size_t(s)]);
    float zb = 0;
    for (const auto& v : bulged[0]) zb = std::max(zb, std::abs(v.pos[2] - mc.doc.pieces[size_t(s)].pos.z));
    CHECK(zb > zf + 0.5f);
    CHECK(mc.undo() && mc.doc.pieces[size_t(s)].bulge == 0);
    mc.select(0);  // a box: no curve sliders, and set_curve refuses
    CHECK(mc.run_tool("shape").empty() && mc.tool_opts.size() == 4);
    mc.cancel_tool();
    CHECK(!mc.set_curve(5, 5));
}

TEST(modeler_paint_zones_and_stripe_guide) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    int body = -1;
    for (int i = 0; i < int(mc.doc.pieces.size()); ++i)
        if (mc.doc.pieces[size_t(i)].paint && body < 0) body = i;
    CHECK(body >= 0);
    mc.select(body);
    bool has_zone_row = false;
    for (const auto& r : mc.all_tool_rows()) has_zone_row |= r.id == "zone";
    CHECK(has_zone_row);
    CHECK(mc.run_tool("zone").empty());
    CHECK(mc.doc.pieces[size_t(body)].zone == "roof");
    mc.set_zone("lower");
    CHECK(mc.doc.pieces[size_t(body)].zone == "lower");
    CHECK(mc.undo() && mc.doc.pieces[size_t(body)].zone == "roof");
    mc.set_zone("upper");
    CHECK(!mc.doc.stripe_set);
    mc.stripe_guide(0);
    CHECK(mc.doc.stripe_set);
    mc.stripe_guide(1);
    const float sy = mc.doc.stripe_y, sz = mc.doc.stripe_z;
    // saved and loaded with the model
    const auto j = gh::model_to_json(mc.doc);
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(j, back, err));
    CHECK(back.stripe_set && back.stripe_y == sy && back.stripe_z == sz);
    CHECK(back.pieces[size_t(body)].zone == "upper");
    // made: car.json carries both (across flipped when the model is turned to face like the official cars)
    const auto dir = std::filesystem::temp_directory_path() / "gh_paintzones";
    std::filesystem::remove_all(dir);
    CHECK(gh::write_model_car(mc.doc, gh::u8str(dir), "zones", 1007, err));
    nlohmann::json cj;
    { std::ifstream f(dir / "cars" / "zones" / "car.json"); cj = nlohmann::json::parse(f); }
    CHECK(cj.contains("paint_zones") && cj["paint_zones"].is_object());
    bool upper = false;
    for (const auto& [k, v] : cj["paint_zones"].items()) upper |= v == "upper";
    CHECK(upper);
    CHECK(cj.contains("stripe_guide"));
    CHECK(std::abs(cj["stripe_guide"]["body_line_y"].get<float>() - sy) < 0.01f);
    CHECK(std::abs(std::abs(cj["stripe_guide"]["centre_z"].get<float>()) - std::abs(sz)) < 0.01f);
    // back to automatic: gone from the next MAKE CAR
    mc.stripe_guide(2);
    CHECK(!mc.doc.stripe_set);
    CHECK(gh::write_model_car(mc.doc, gh::u8str(dir), "zones", 1007, err));
    { std::ifstream f(dir / "cars" / "zones" / "car.json"); cj = nlohmann::json::parse(f); }
    CHECK(!cj.contains("stripe_guide"));
    std::filesystem::remove_all(dir);
}

TEST(modeler_with_wheel_flag) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    CHECK(mc.add_brakes() > 0);
    int brake = -1;
    for (int i = 0; i < int(mc.doc.pieces.size()); ++i)
        if (mc.doc.pieces[size_t(i)].name.find("Brake") != std::string::npos && brake < 0) brake = i;
    CHECK(brake >= 0 && mc.doc.pieces[size_t(brake)].with_wheel);  // brakes stay with the wheels by themselves
    mc.select(0);  // the body
    CHECK(!mc.doc.pieces[0].with_wheel);
    CHECK(mc.run_tool("with_wheel").empty() && mc.doc.pieces[0].with_wheel);
    CHECK(mc.undo() && !mc.doc.pieces[0].with_wheel);
    std::string err;
    gh::ModelDoc back;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err));
    CHECK(back.pieces[size_t(brake)].with_wheel);
    const auto dir = std::filesystem::temp_directory_path() / "gh_withwheel";
    std::filesystem::remove_all(dir);
    CHECK(gh::write_model_car(mc.doc, gh::u8str(dir), "ww", 1008, err));
    nlohmann::json cj;
    { std::ifstream f(dir / "cars" / "ww" / "car.json"); cj = nlohmann::json::parse(f); }
    CHECK(cj.contains("with_wheel") && cj["with_wheel"].is_array() && !cj["with_wheel"].empty());
    std::filesystem::remove_all(dir);
}

TEST(modeler_standard_parts_row) {
    nlohmann::json kinds_json = {{"id", "stdtest"}, {"standard", {{"min_upgrades", 0},
        {"stock", {{"Body", "body"}, {"Battery", "battery", "battery"}, {"Seat", "seat"}}}, {"upgrades", nlohmann::json::array()}}}};
    gh::KindProfile k;
    std::string why;
    CHECK(gh::kind_profile_from_json(kinds_json, k, why));
    gh::set_kind_profile_for_tests(k);
    gh::ModelCreator mc;
    gh::ModelDoc d = gh::starter_model();
    d.kind = "stdtest";
    mc.reset(d);
    gh::StandardResult r = gh::model_standard(mc.doc);
    CHECK(r.missing_stock.size() == 2);  // the starter has a Body, no battery, no seat
    bool row = false, warned = false;
    for (const auto& t : mc.all_tool_rows()) row |= t.id == "standard_parts";
    for (const auto& i : gh::check_model(mc.doc)) warned |= i.text.find("Missing standard part: Seat") != std::string::npos;
    CHECK(row && warned);
    CHECK(mc.run_tool("standard_parts").empty());
    CHECK(std::find(mc.doc.library.begin(), mc.doc.library.end(), "battery") != mc.doc.library.end());
    CHECK(gh::model_standard(mc.doc).missing_stock.size() == 1);  // only the seat: no library part fills it
    CHECK(mc.status.find("Seat") != std::string::npos);
    gh::reset_kind_profiles();
}

TEST(modeler_tools_in_groups_beside_the_model) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.select(0);
    const auto all = mc.all_tool_rows();
    const auto top = mc.tool_rows();
    CHECK(top.size() < all.size() && top.size() <= 8);
    size_t reached = 0;
    for (const auto& r : top) if (r.id.rfind("group:", 0) != 0) ++reached;  // Redo stays on the first page
    for (int g = 0; g < gh::ModelCreator::kToolGroups; ++g) {
        mc.list_tools();
        if (mc.run_tool("group:" + std::to_string(g)) != "relist_top") { CHECK(false); continue; }
        const auto rows = mc.tool_rows();
        CHECK(!rows.empty() && rows[0].id == "group_back");
        reached += rows.size() - 1;
    }
    CHECK(reached == all.size());  // every tool is in exactly one place
    CHECK(mc.tools_group == gh::ModelCreator::kToolGroups - 1 && mc.run_tool("group_back") == "relist_top" && mc.tools_group == -1);
    mc.list_tools();
    CHECK(mc.pick == gh::ModelCreator::Pick::tools && mc.picker_beside());
    const SDL_Rect r = mc.picker_rect();
    CHECK(r.x >= gh::ModelCreator::kView.x + gh::ModelCreator::kView.w / 2);  // the model's middle stays in sight
}

TEST(modeler_edges_corners_glass_band_and_triangle_budget) {
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.add(gh::Shape::shell);
    const int shell = mc.selected;
    CHECK(mc.set_corners(0, 0.5f, 1));
    const auto& secs = mc.doc.pieces[size_t(shell)].sections;
    float lo = 1e9f, hi = -1e9f, rlo = -1, rhi = -1;
    for (const auto& s : secs) {
        if (s[0] < lo) { lo = s[0]; rlo = s[5]; }
        if (s[0] > hi) { hi = s[0]; rhi = s[5]; }
    }
    CHECK(rhi < 0.01f && rlo > 0.99f);                      // sharp front (+x), round back
    CHECK(mc.set_edges(30, 6, 40, 0.1f));
    const gh::MPiece& sp = mc.doc.pieces[size_t(shell)];
    CHECK(sp.crease == 30 && sp.shoulder == 6 && sp.shoulder_y == 40 && sp.smooth);
    // a glass box gets a black band round its big sides, of its own part
    mc.add(gh::Shape::box);
    gh::MPiece& g = mc.doc.pieces[size_t(mc.selected)];
    g.finish = 4;
    g.size = {3, 30, 100};
    g.part = "Windshield";
    const size_t before = mc.doc.pieces.size();
    bool listed = false;
    for (const auto& r : mc.all_tool_rows()) listed |= r.id == "glass_band";
    CHECK(listed && mc.add_glass_band(2) && mc.doc.pieces.size() == before + 1);
    const gh::MPiece& b = mc.doc.pieces.back();
    CHECK(b.shape == gh::Shape::tube && b.part == "Windshield" && b.path.size() == 5 && b.size.x < 6 && b.size.z > 90);
    mc.select(0);
    CHECK(!mc.add_glass_band(2));                             // not glass
    // A4: a seam round a door panel, on its outer face (a right-side door: z below the middle)
    mc.add(gh::Shape::box);
    gh::MPiece& door = mc.doc.pieces[size_t(mc.selected)];
    door.size = {60, 40, 3};
    door.pos = {0, 30, -40};
    door.part = "Right Door";
    const int door_i = mc.selected;
    bool seam_row = false;
    for (const auto& r : mc.all_tool_rows()) seam_row |= r.id == "seam";
    CHECK(seam_row && mc.add_seam_line(0.6f));
    const gh::MPiece& sm = mc.doc.pieces.back();
    CHECK(sm.shape == gh::Shape::tube && sm.part == "Right Door" && sm.path.size() == 5 && !sm.paint);
    CHECK(std::fabs(sm.path[0][2] + 1.5f) < 0.01f);           // on the outer (right) face
    CHECK(sm.color[0] < 0.05f && sm.thick < 1);
    {   // A6: a raked nose drops the front top; the headlight on the nose follows it down and tips
        gh::ModelCreator rk;
        rk.reset(gh::starter_model());
        rk.add(gh::Shape::box);
        const int bi = rk.selected;
        rk.doc.pieces[size_t(bi)].size = {200, 40, 80};
        rk.doc.pieces[size_t(bi)].pos = {0, 0, 0};
        rk.add(gh::Shape::box);
        gh::MPiece& lamp = rk.doc.pieces[size_t(rk.selected)];
        lamp.name = "Left Headlight";
        lamp.size = {2, 6, 6};
        lamp.pos = {100, 15, 25};
        const int li = rk.selected;
        rk.select(bi);
        bool row = false;
        for (const auto& r : rk.all_tool_rows()) row |= r.id == "rake";
        CHECK(row && rk.set_rake(0.5f) && rk.doc.pieces[size_t(bi)].rake == 0.5f && gh::deformed(rk.doc.pieces[size_t(bi)]));
        CHECK(rk.doc.pieces[size_t(li)].pos.y < 15 - 3 && rk.doc.pieces[size_t(li)].rot.z < -1);
        CHECK(gh::rake_drop(rk.doc.pieces[size_t(bi)], -100, 20, 1) == 0);           // the back stays put
        CHECK(gh::rake_drop(rk.doc.pieces[size_t(bi)], 100, -20, 1) == 0);           // so does the bottom
        CHECK(rk.set_rake(0) && std::fabs(rk.doc.pieces[size_t(li)].pos.y - 15) < 0.01f && std::fabs(rk.doc.pieces[size_t(li)].rot.z) < 0.01f);
        rk.set_rake(0.3f);
        gh::ModelDoc back2;
        std::string e2;
        CHECK(gh::model_from_json(gh::model_to_json(rk.doc), back2, e2) && std::fabs(back2.pieces[size_t(bi)].rake - 0.3f) < 1e-4f);
    }
    mc.select(int(before) - 1);                                // glass gets a band, not a seam
    CHECK(mc.doc.pieces[size_t(mc.selected)].finish == 4 && !mc.add_seam_line(0.6f));
    mc.select(door_i);
    // the type's triangle budget: past it, the model check says so
    gh::ModelDoc big = mc.doc;
    gh::KindProfile k = gh::kind_profile("car");
    k.tri_budget = 1000;
    gh::set_kind_profile_for_tests(k);
    bool warned = false;
    for (const auto& i : gh::check_model(big)) warned |= i.text.rfind("Triangles:", 0) == 0;
    CHECK(warned && gh::model_triangles(big) > 1000);
    gh::reset_kind_profiles();
    warned = false;
    for (const auto& i : gh::check_model(big)) warned |= i.text.rfind("Triangles:", 0) == 0;
    CHECK(!warned);
}

TEST(modeler_ready_parts_per_vehicle_type) {
    // G1: semis, campers, RVs, trailers, ATVs and karts list their own ready parts first; cars and bikes don't
    auto names = [](const std::string& kind) {
        std::vector<std::string> v;
        for (int i : gh::ready_parts_for(kind)) v.push_back(gh::ready_parts()[size_t(i)].name);
        return v;
    };
    auto has = [](const std::vector<std::string>& v, const char* n) { return std::find(v.begin(), v.end(), n) != v.end(); };
    gh::AssetPack p;
    if (p.open(assets_dir())) gh::load_kind_profiles(p);
    const auto rig = names("rig"), car = names("car"), bike = names("bike"), rv = names("rv"), trailer = names("trailer"), atv = names("atv");
    CHECK(!rig.empty() && rig[0] == "Fifth Wheel" && has(rig, "Exhaust Stacks") && has(rig, "Bumpers"));
    CHECK(!has(car, "Fifth Wheel") && !has(car, "Awning") && !has(bike, "Front Rack") && has(car, "Bumpers"));
    CHECK(has(rv, "Awning") && has(rv, "Leveling Jacks") && !has(rv, "Tongue and Coupler"));
    CHECK(has(trailer, "Tongue and Coupler") && has(trailer, "Trailer Fenders"));
    CHECK(has(atv, "Winch") && has(atv, "Front Rack"));
    // fit: an RV's awning lands along its side, wherever that is
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.doc.kind = "rv";
    for (auto& q : mc.doc.pieces) { q.pos.x *= 1.5f; q.pos.z *= 1.2f; if (q.shape != gh::Shape::wheel) { q.size.x *= 1.5f; q.size.z *= 1.2f; } }
    float hz = 0, hx = 0;
    for (const auto& q : mc.doc.pieces) { hz = std::max(hz, q.pos.z + q.size.z * 0.5f); hx = std::max(hx, q.pos.x + q.size.x * 0.5f); }
    for (int i : gh::ready_parts_for("rv"))
        if (gh::ready_parts()[size_t(i)].name == std::string("Awning")) mc.add_ready(i);
    const gh::MPiece& roll = mc.doc.pieces[mc.doc.pieces.size() - 3];
    CHECK(roll.name == "Awning Roll" && roll.part == "Awning" && std::fabs(roll.pos.z - hz) < 6 && roll.pos.y > gh::kGroundY + 40);
    (void)hx;
    // G2: truck wheels: steer pair, duals at the back (inner and outer), standing on the ground, hubs on the outer face
    CHECK(has(rig, "Truck Steer Wheels") && has(rig, "Truck Dual Drive Wheels") && has(trailer, "Trailer Wheels") && !has(car, "Trailer Wheels"));
    gh::ModelCreator tk;
    tk.reset(gh::starter_model());
    tk.doc.kind = "rig";
    const size_t n0 = tk.doc.pieces.size();
    for (int i : gh::ready_parts_for("rig"))
        if (gh::ready_parts()[size_t(i)].name == std::string("Truck Dual Drive Wheels")) tk.add_ready(i);
    int wheels = 0;
    for (size_t i = n0; i < tk.doc.pieces.size(); ++i) {
        const gh::MPiece& q = tk.doc.pieces[i];
        if (q.shape == gh::Shape::wheel) {
            ++wheels;
            CHECK(std::fabs(q.pos.y - q.size.y * 0.5f - gh::kGroundY) < 0.5f);
        }
        CHECK(q.edge == 0 && q.bend == 0);
        if (q.name == "Left Outer Drive Wheel Hub") CHECK(q.pos.z > tk.doc.pieces[n0].pos.z + 8);
    }
    CHECK(wheels == 4);
    // D3: the pre-war kit is in every car-type list; spokes sit just outside the tire's face
    for (const char* n : {"Wood Spoke Wheels", "Wire Wheels", "Running Boards", "Separate Fenders", "Crank Handle", "Brass Lamps",
                          "Brass Radiator Shell", "Bulb Horn", "Side-Mount Spare"})
        CHECK(has(car, n) && has(rig, n) && !has(bike, n));
    for (const auto& rp : gh::ready_parts())
        if (rp.name == "Wood Spoke Wheels")
            for (const auto& q : rp.pieces)
                if (q.name == "Left Front Wheel Spoke 1") CHECK(q.pos.z > 62 + 7 && q.part == "Left Front Wheel");
    gh::reset_kind_profiles();
}

TEST(modeler_standard_interior_and_cabin_check) {
    // M1: the standard INTERIOR tab set, measured from the windshield, seats, roof and doors; M3: cabin rows
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    auto ready = [&](const char* n) {
        for (size_t i = 0; i < gh::ready_parts().size(); ++i)
            if (gh::ready_parts()[i].name == std::string(n)) mc.add_ready(int(i));
    };
    auto rows = [&](const char* word) {
        int n = 0;
        for (const auto& is : gh::check_model(mc.doc)) n += is.text.find(word) != std::string::npos;
        return n;
    };
    CHECK(mc.add_standard_interior() == 0);  // nothing to measure from yet
    ready("Windshield");
    CHECK(rows("No dash") == 1);
    CHECK(rows("No seats") == 1);
    ready("Seats");
    ready("Steering Wheel");
    gh::MPiece door;
    door.name = "Left Door";
    door.pos = {10, gh::kGroundY + 50, 63};
    door.size = {80, 36, 4};
    door.paint = true;
    mc.doc.pieces.push_back(door);
    door.name = "Right Door";
    door.pos.z = -63;
    mc.doc.pieces.push_back(door);
    const size_t before = mc.doc.pieces.size();
    const int made = mc.add_standard_interior();
    if (made != 22) std::printf("  standard interior: %s\n", mc.status.c_str());
    CHECK(made == 22);
    std::set<std::string> parts;
    bool pictures = true, inside = true;
    for (size_t i = before; i < mc.doc.pieces.size(); ++i) {
        const auto& p = mc.doc.pieces[i];
        parts.insert(p.part);
        inside &= p.interior;
        if (!p.picture.empty()) pictures &= gh::piece_picture(mc.doc, p) != nullptr;
    }
    CHECK(inside && pictures);
    for (const auto& n : gh::standard_interior_parts()) CHECK(parts.count(n) == 1);
    for (const auto& p : mc.doc.pieces)
        if (p.name == "Left Seat" || p.name == "Steering Wheel") CHECK(p.interior);
    auto& R = mc.doc.rules;
    CHECK(R["Dash"].cost_min == 20 && R["Dash"].cost_max == 140 && !R["Dash"].custom && R["Dash"].bolts.size() >= 2);
    CHECK(R["Sport Gauges"].custom && (R["Gauges"].mutex & R["Sport Gauges"].mutex) != 0);
    CHECK((R["Stereo"].mutex & R["Custom Stereo"].mutex) != 0 && (R["Stereo"].mutex & R["Gauges"].mutex) == 0);
    CHECK((R["Sheepskin Seat Covers"].mutex & R["Saddle Blanket Seat Covers"].mutex) != 0);
    CHECK(R["Door Panels"].bolts.size() == 4);  // two per door
    CHECK(R["Floor Mats"].bolts.size() == 2 && !R["Floor Mats"].custom && R["Subwoofer Box"].custom && R["Hula Girl"].cost_max == 35);
    CHECK(R["Chain Steering Wheel"].custom && (R["Chain Steering Wheel"].mutex & R["Steering Wheel"].mutex) != 0);
    auto in = [](const std::vector<std::string>& v, const char* n) { return std::find(v.begin(), v.end(), n) != v.end(); };
    CHECK(in(R["Dash"].remove, "Gauges") && in(R["Gauges"].attach, "Dash") && in(R["Plush Carpet"].attach, "Carpet"));
    CHECK(in(R["Custom Floor Mats"].attach, "Floor Mats") && in(R["Dash"].remove, "Hula Girl") && in(R["Carpet"].remove, "Subwoofer Box"));
    CHECK(in(R["Left Door"].remove, "Door Panels") && in(R["Left Seat"].remove, "Tuck & Roll Seat Covers") && in(R["Sheepskin Seat Covers"].attach, "Right Seat Back"));
    // the headliner sits just under the roof's top (the starter's roof is a solid box from the belt up)
    for (const auto& p : mc.doc.pieces)
        if (p.name == "Headliner Panel") CHECK(p.pos.y > gh::kGroundY + 90 && p.pos.y < gh::kGroundY + 98);
    CHECK(rows("No dash") == 0);
    CHECK(mc.add_standard_interior() == 0);  // all there
    CHECK(mc.undo());
    CHECK(mc.doc.pieces.size() == before);
    // a seat poking out through a door and up through the roof
    for (auto& p : mc.doc.pieces)
        if (p.name == "Left Seat") p.size.z = 90;
    CHECK(rows("pokes out through") >= 1);
    for (auto& p : mc.doc.pieces)
        if (p.name == "Left Seat") { p.size.z = 34; p.size.y = 120; }
    CHECK(rows("pokes up through") >= 1);
    // bikes have no INTERIOR tab: no row, no check
    mc.doc.kind = "bike";
    bool row = false;
    for (const auto& r : mc.all_tool_rows()) row |= r.id == "std_interior";
    CHECK(!row);
}

TEST(modeler_person_maker) {
    // G6: a person built row by row, saved to the people folder, shown standing at the Model Creator's scale
    gh::PersonLook p = gh::new_own_person(42);
    CHECK(!gh::person_name(p).empty() && gh::person_in_crowd(p) && !gh::person_in_crew(p));
    auto row = [&](const char* id) {
        for (const auto& r : gh::person_rows(p)) if (r.id == id) return r.value;
        return std::string("?");
    };
    p.woman = false;
    CHECK(row("beard") != "?");
    CHECK(gh::person_step(p, "sex", 1));
    CHECK(p.woman && p.beard == "none" && row("beard") == "?");
    const std::string hat = p.hat;
    for (int k = 0; k < 10; ++k) CHECK(gh::person_step(p, "hat", 1));
    CHECK(p.hat == hat);  // ten hats round to the start
    CHECK(gh::person_step(p, "hat", 1) && gh::person_step(p, "hat", -1) && p.hat == hat);
    p.hat = "cap";
    CHECK(row("hat_color") != "?");
    const uint32_t top = p.top_colour;
    CHECK(gh::person_step(p, "top_color", 1) && p.top_colour != top);
    for (int k = 0; k < 4; ++k) CHECK(gh::person_step(p, "age", 1));
    CHECK(!p.teen && p.age == 1);
    gh::person_step(p, "age", 1);
    CHECK(p.age == 2);
    gh::person_step(p, "age", 1);
    CHECK(p.teen);
    CHECK(gh::person_step(p, "use", 1) && gh::person_in_crew(p) && !gh::person_in_crowd(p));
    CHECK(gh::person_step(p, "use", 1) && gh::person_in_crew(p) && gh::person_in_crowd(p));
    CHECK(gh::person_step(p, "use", 1) && !gh::person_in_crew(p) && gh::person_in_crowd(p));
    const std::string name = gh::person_name(p);
    CHECK(gh::person_step(p, "random", 1, 777) && gh::person_name(p) == name && gh::person_in_crowd(p));
    CHECK(!gh::person_step(p, "nonsense", 1));
    // standing on the ground, about a person's height in car units, facing the car's front (+x)
    const gh::Model m = gh::person_display_model(p);
    CHECK(!m.vertices.empty());
    CHECK(std::abs(m.min.y - gh::kGroundY) < 3);
    const float tall = m.max.y - m.min.y;
    CHECK(tall > 95 && tall < 145);
    CHECK(m.max.z - m.min.z > m.max.x - m.min.x);  // shoulders across z once turned
    // saved and read back, ids kept
    const std::string dir = (std::filesystem::temp_directory_path() / "gh_people_test").string();
    std::filesystem::remove_all(dir);
    std::string err;
    CHECK(gh::save_own_person(dir, "Hank", p, err));
    gh::PersonLook back;
    CHECK(gh::load_own_person(dir, "Hank", back, err));
    CHECK(back.id == "own_Hank" && gh::person_name(back) == name && back.top_colour == p.top_colour && back.teen == p.teen);
    CHECK(gh::own_people_files(dir) == std::vector<std::string>{"Hank"});
    CHECK(gh::own_crowd_people(dir).size() == 1);
    gh::person_step(back, "use", 1);  // crew only: not in the crowd
    CHECK(gh::save_own_person(dir, "Hank", back, err) && gh::own_crowd_people(dir).empty());
    std::filesystem::remove_all(dir);
    // the Model Creator's person mode: rows step on click, any model opened ends it
    gh::ModelCreator mc;
    mc.new_person(5);
    CHECK(mc.person_mode && !mc.dirty() && mc.doc.pieces.empty());
    const SDL_Rect pr = gh::ModelCreator::person_panel();
    const float y_hat = float(pr.y + gh::ModelCreator::kHeaderH + 2) + 1.5f * gh::ModelCreator::kPersonRowH;  // row 1: man or woman
    const bool was = mc.person.woman;
    CHECK(mc.person_row_at(float(pr.x + 20), y_hat) == 1);
    CHECK(mc.person_click(float(pr.x + 20), y_hat) && mc.person.woman != was && mc.dirty());
    CHECK(!mc.person_click(float(pr.x - 5), y_hat));
    mc.reset(gh::starter_model());
    CHECK(!mc.person_mode);
}

TEST(modeler_materials_lamps_glass_and_light_check) {
    // F1-F3: a piece's material, lamp and glass tint go into the made car's glTF (extras); F5 finds what the new light shows
    gh::ModelCreator mc;
    mc.reset(gh::starter_model());
    mc.select(0);
    mc.run_tool("material");
    CHECK(mc.doc.pieces[0].material == "plain");
    for (int k = 0; k < 2; ++k) mc.run_tool("material");
    CHECK(mc.doc.pieces[0].material == "chrome" && std::string(gh::material_label("chrome")) == "Chrome");
    mc.select(1);
    mc.run_tool("lamp");
    CHECK(mc.doc.pieces[1].lamp == "head" && mc.doc.pieces[1].material == "glow");
    for (int k = 0; k < 5; ++k) mc.run_tool("lamp");
    CHECK(mc.doc.pieces[1].lamp.empty() && mc.doc.pieces[1].material.empty());
    mc.run_tool("lamp");
    // saved and read back
    gh::ModelDoc back;
    std::string err;
    CHECK(gh::model_from_json(gh::model_to_json(mc.doc), back, err));
    CHECK(back.pieces[0].material == "chrome" && back.pieces[1].lamp == "head");
    // into the glTF as material extras
    const gh::ImportedModel im = gh::to_imported(mc.doc);
    bool chrome = false, head = false;
    for (const auto& m : im.materials) { chrome |= m.tag == "chrome"; head |= m.lamp == "head" && m.tag == "glow"; }
    CHECK(chrome && head);
    // F3: glass see-through, and the empty cabin row
    gh::MPiece g = gh::new_piece(gh::Shape::box, mc.doc);
    g.name = "Windshield";
    g.finish = 4;
    g.pos = {48, gh::kGroundY + 82, 0};
    g.size = {3, 30, 112};
    mc.doc.pieces.push_back(g);
    mc.select(int(mc.doc.pieces.size()) - 1);
    bool row = false;
    for (const auto& r : mc.all_tool_rows()) row |= r.id == "glass_clear";
    CHECK(row);
    CHECK(mc.set_glass_clear(1.0f));
    auto has = [&](const char* w) {
        for (const auto& is : gh::check_model(mc.doc)) if (is.text.find(w) != std::string::npos) return true;
        return false;
    };
    CHECK(has("empty cabin"));
    CHECK(mc.set_glass_clear(0.2f) && mc.doc.pieces.back().material == "glass");
    CHECK(!has("empty cabin"));
    // F5: none on the starters and ready parts the game ships
    auto light = [](const gh::ModelDoc& d) {
        std::string s;
        for (const auto& is : gh::light_issues(d)) s += is.text + "\n";
        return s;
    };
    gh::ModelCreator all;
    all.reset(gh::starter_model());
    for (int i : gh::ready_parts_for("car")) all.add_ready(i);
    const std::string car_issues = light(all.doc);
    if (!car_issues.empty()) std::printf("  light issues on ready parts:\n%s", car_issues.c_str());
    CHECK(car_issues.empty());
    for (int t = 0; t < int(gh::bike_starter_names().size()); ++t) CHECK(light(gh::starter_bike(t)).empty());
    // a box turned inside out, two boxes sharing a face
    gh::ModelDoc bad = gh::starter_model();
    gh::MPiece a = gh::new_piece(gh::Shape::box, bad), b = a;
    a.name = "Plate A"; a.pos = {0, 50, 0}; a.size = {20, 10, 20};
    b.name = "Plate B"; b.pos = {5, 50, 0}; b.size = {10, 10, 20};  // same top, bottom and sides on z
    bad.pieces.push_back(a);
    bad.pieces.push_back(b);
    const std::string li = light(bad);
    CHECK(li.find("inside out") == std::string::npos);  // box builders keep faces outward even for a flipped size
    CHECK(li.find("share a face") != std::string::npos);
}
