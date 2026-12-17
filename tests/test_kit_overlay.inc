// Player overlays for the parts kits (src/kit.*, Car Editor add-on parts): merge rules, taken-out parts, save / load
// round trip through the editor, the Original switch, own cars, old saves naming a taken-out part, and FIT CARS and
// the editor writing the same overlay without wiping each other's entries.
#include "autoparts.h"
#include "kit.h"

namespace {

nlohmann::json overlay_rec(int id, const char* name, const char* mesh, int region, double cost, int custom = 0) {
    return {{"record", {{{"tag", 300}, {"value", id}}, {{"tag", 301}, {"value", name}}, {{"tag", 302}, {"value", custom}},
                        {{"tag", 303}, {"value", region}}, {{"tag", 304}, {"value", mesh}}, {{"tag", 305}, {"value", cost / 10}},
                        {{"tag", 306}, {"value", cost}}}}};
}

int index_of(const gh::CarDef& d, int id) {
    for (size_t i = 0; i < d.parts.size(); ++i) if (d.parts[i].id == id) return int(i);
    return -1;
}

bool names_part(const gh::CarDef& d, int id) {
    for (const auto& p : d.parts) {
        for (int x : p.attach_dep) if (x == id) return true;
        for (int x : p.remove_dep) if (x == id) return true;
        for (int x : p.stands_for) if (x == id) return true;
    }
    return false;
}

// An overlay file as JSON -> KitDoc (the same reader the game uses).
gh::KitDoc overlay_doc(const nlohmann::json& parts, const std::vector<int>& removed, const nlohmann::json& patch) {
    gh::KitDoc d;
    std::string err;
    const nlohmann::json j = {{"car", "Mustang"}, {"parts", parts}, {"removed", removed}, {"patch", patch}};
    CHECK(gh::kit_from_json(j, "Mustang", d, err));
    return d;
}

bool save_doc(const std::string& root, const gh::KitDoc& d, std::string& err) {
    gh::PlayerOverlay o;
    o.doc = d;
    return gh::save_overlay(root, o, err);
}

std::string overlay_user_root(const char* name) {
    const auto root = std::filesystem::temp_directory_path() / name / "custom";
    std::error_code ec;
    std::filesystem::remove_all(root.parent_path(), ec);
    std::filesystem::create_directories(root, ec);
    return gh::u8str(root);
}

}  // namespace

TEST(kit_overlay_merge_rules) {
    gh::ScopedNoSideSwap raw_names;  // compares against the kit data's own names
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    OverlayOff guard;
    gh::AssetPack p;
    CHECK(p.open(dir));
    gh::set_parts_kit(true);
    gh::CarDef shipped;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", shipped, err));
    CHECK(shipped.part(170) && shipped.part(60) && shipped.part(109));
    const uint64_t carb_mutex = shipped.part(6)->mutex;
    CHECK(std::find(shipped.part(109)->remove_dep.begin(), shipped.part(109)->remove_dep.end(), 170) != shipped.part(109)->remove_dep.end());

    nlohmann::json parts = nlohmann::json::array();
    parts.push_back(overlay_rec(60, "Big Radiator", "#radiator", 1, 300));            // replaces the shipped kit part
    parts.back()["stands_for"] = {10};
    parts.push_back(overlay_rec(75, "Oil Cooler", "#radiator_2", 1, 90, 1));          // a new add-on
    parts.push_back(overlay_rec(6, "Not The Carb", "#x", 1, 1));                      // official: never replaced
    parts.push_back(overlay_rec(500, "Out Of Range", "#x", 1, 1));                    // not a kit id: skipped
    const gh::KitDoc ov = overlay_doc(parts, {170, 6, 4242},                          // official / unknown ids: ignored
                                      {{{"id", 6}, {"mutex", 1u << 30}, {"set", true}},  // "set": given outright
                                       {{"id", 60}, {"mutex", 8}}});                   // OR'd, like the kit's
    CHECK(ov.patches.size() == 2 && ov.patches[0].set && !ov.patches[1].set);
    CHECK(gh::kit_to_json(ov)["patch"][0].value("set", false));                       // written back as it was
    gh::CarDef d = shipped;
    gh::merge_overlay(d, ov);
    CHECK(d.part(60) && d.part(60)->name == "Big Radiator" && d.part(60)->cost_max == 300 && d.part(60)->kit);
    CHECK(d.part(60)->stands_for == std::vector<int>{10});
    CHECK(d.part(60)->mutex == 8);
    CHECK(d.part(75) && d.part(75)->kit && d.part(75)->custom && d.part(75)->region == gh::Region::engine);
    CHECK(d.part(6) && d.part(6)->name == shipped.part(6)->name && !d.part(6)->kit);
    CHECK(d.part(6)->mutex == (1u << 30) && carb_mutex != (1u << 30));
    CHECK(!d.part(500) && !d.part(170) && !names_part(d, 170));                      // taken out, with every rule naming it
    CHECK(d.parts.size() == shipped.parts.size());                                    // +1 new, -1 taken out
    for (size_t i = 0; i < 42; ++i) CHECK(d.parts[i].id == shipped.parts[i].id);     // official order kept
    // keep_removed (the Car Editor's view): the part stays, live_def-style dropping gives the game's car
    gh::CarDef e = shipped;
    gh::merge_overlay(e, ov, true);
    CHECK(e.part(170) && e.parts.size() == d.parts.size() + 1);
    gh::drop_kit_parts(e, {170});
    CHECK(e.parts.size() == d.parts.size());
    for (size_t i = 0; i < e.parts.size() && i < d.parts.size(); ++i) {
        CHECK(e.parts[i].id == d.parts[i].id && e.parts[i].name == d.parts[i].name && e.parts[i].mutex == d.parts[i].mutex);
        CHECK(e.parts[i].attach_dep == d.parts[i].attach_dep && e.parts[i].remove_dep == d.parts[i].remove_dep);
        CHECK(e.parts[i].bolts.size() == d.parts[i].bolts.size() && e.parts[i].cost_max == d.parts[i].cost_max);
    }
    // The Car Editor opening the car with this overlay sees the same car as the game.
    const std::string root = overlay_user_root("gh_overlay_rules");
    CHECK(save_doc(root, ov, err));
    gh::AssetPack user;
    CHECK(user.open(root));
    gh::set_overlay_pack(&user);
    gh::CarDef game;
    CHECK(gh::load_cardef(p, "Mustang", game, err) && game.parts.size() == d.parts.size());
    gh::CarEditor ed;
    CHECK(ed.open(p, {"Mustang", "1967 Ford Mustang", 4, false}, err));
    const gh::CarDef live = ed.live_def();
    CHECK(live.parts.size() == game.parts.size());
    for (const auto& g : game.parts) {
        const gh::PartDef* q = live.part(g.id);
        CHECK(q && q->name == g.name && q->mutex == g.mutex && q->attach_dep == g.attach_dep &&
              q->remove_dep == g.remove_dep && q->stands_for == g.stands_for && q->bolts.size() == g.bolts.size());
    }
    const int taken = index_of(ed.def(), 170);
    CHECK(taken >= 0 && ed.is_removed(taken) && ed.is_shipped(taken));
    // nothing changed: the overlay on disk stays as it is
    gh::PlayerOverlay po;
    CHECK(gh::open_overlay(root, "Mustang", po, &err));
    const nlohmann::json before = gh::kit_to_json(po.doc);
    ed.apply_changes(po, gh::Model{});
    CHECK(gh::kit_to_json(po.doc) == before);
    // A broken overlay file is just left out.
    gh::KitDoc bad;
    CHECK(!gh::kit_from_json(nlohmann::json::array(), "Mustang", bad, err));
}

TEST(kit_overlay_original_switch_and_game_load) {
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    OverlayOff guard;
    const std::string root = overlay_user_root("gh_overlay_switch");
    const gh::KitDoc ov = overlay_doc(nlohmann::json::array({overlay_rec(61, "Gel Battery", "#battery", 1, 150)}), {160},
                                      nlohmann::json::array());
    std::string err;
    CHECK(save_doc(root, ov, err));  // writes the MANIFEST too
    gh::AssetPack p, user;
    CHECK(p.open(dir) && user.open(root));
    gh::set_overlay_pack(&user);
    gh::KitDoc back;
    CHECK(gh::load_overlay(user, "Mustang", back) && back.parts.size() == 1 && back.removed == std::vector<int>{160});
    CHECK(!user.exists("parts/cars/Mustang/parts.gltf"));   // no meshes of its own
    gh::CarDef on, off, editor_view;
    gh::set_parts_kit(true);
    CHECK(gh::load_cardef(p, "Mustang", on, err));
    CHECK(on.part(61) && on.part(61)->name == "Gel Battery" && !on.part(160));
    CHECK(gh::load_cardef(p, "Mustang", editor_view, err, false) && editor_view.parts.size() == 42);  // car.json as is
    gh::Model m;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", m, err));
    auto has_node = [](const gh::Model& mm, const std::string& n) {
        return std::any_of(mm.parts.begin(), mm.parts.end(), [&](const gh::DrawPart& q) { return q.node == n; });
    };
    CHECK(!has_node(m, "$headlights") && has_node(m, "#battery"));   // the taken-out part's mesh is left out
    gh::set_parts_kit(false);                                          // Original: no kit, no overlay
    CHECK(gh::load_cardef(p, "Mustang", off, err));
    CHECK(off.parts.size() == 42 && !off.part(61) && !gh::has_kit(off));
    gh::Model mo;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", mo, err) && !has_node(mo, "#battery"));
    // the player's own cars (read from the user pack itself) never take an overlay
    gh::set_parts_kit(true);
    CHECK(!gh::takes_overlay(user, user) && gh::takes_overlay(p, user));
    gh::Model own_model;
    CHECK(!gh::add_overlay_meshes(user, user, "cars/Mustang/Mustang.gltf", own_model));
    // Reset: back to the shipped kit (the player's own mount spots in that folder stay)
    {
        std::ofstream mounts(gh::u8path(root) / "parts" / "cars" / "Mustang" / "mounts.json");
        mounts << "{\"car\": \"Mustang\", \"spots\": []}";
    }
    CHECK(gh::reset_overlay(root, "Mustang", err));
    CHECK(std::filesystem::exists(gh::u8path(root) / "parts" / "cars" / "Mustang" / "mounts.json"));
    CHECK(!std::filesystem::exists(gh::u8path(root) / "parts" / "cars" / "Mustang" / "parts.json"));
    std::filesystem::remove(gh::u8path(root) / "parts" / "cars" / "Mustang" / "mounts.json");
    CHECK(gh::reset_overlay(root, "Mustang", err));
    CHECK(user.open(root));
    gh::CarDef reset;
    CHECK(gh::load_cardef(p, "Mustang", reset, err));
    CHECK(reset.part(160) && reset.part(61)->name == "Battery");
    CHECK(!std::filesystem::exists(gh::u8path(root) / "parts" / "cars" / "Mustang"));
    gh::PlayerOverlay bad;
    bad.doc.car = "../x";
    CHECK(!gh::save_overlay(root, bad, err) && !gh::reset_overlay(root, "..", err));
}

TEST(kit_overlay_editor_round_trip) {
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    OverlayOff guard;
    const std::string root = overlay_user_root("gh_overlay_editor");
    gh::AssetPack p, user;
    CHECK(p.open(dir));
    user.open(root);  // nothing there yet
    gh::set_overlay_pack(&user);
    gh::set_parts_kit(true);
    const gh::EditorCar mustang{"Mustang", "1967 Ford Mustang", 4, false};
    auto load_editor_model = [&](gh::CarEditor& ed) {  // as the game does: taken-out parts' meshes kept
        gh::Model m;
        std::string err;
        gh::set_overlay_pack(nullptr);
        CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", m, err));
        gh::set_overlay_pack(&user);
        gh::add_overlay_meshes(p, user, "cars/Mustang/Mustang.gltf", m, false, true);
        ed.set_base_model(m);
    };
    gh::CarEditor ed;
    std::string err;
    CHECK(ed.open(p, mustang, err));
    load_editor_model(ed);
    CHECK(ed.addons() && !ed.editable());
    CHECK(ed.def().parts.size() > 42);
    const int official = index_of(ed.def(), 6), radiator = index_of(ed.def(), 60), scoop = index_of(ed.def(), 170),
              lights = index_of(ed.def(), 160);
    CHECK(official >= 0 && radiator >= 0 && scoop >= 0 && lights >= 0);
    if (official < 0 || radiator < 0 || scoop < 0 || lights < 0) return;
    CHECK(!ed.is_addon(official) && !ed.can_edit(official) && ed.is_addon(radiator) && ed.can_edit(radiator));
    CHECK(ed.is_shipped(radiator));
    // official parts stay read only
    const std::string carb = ed.def().parts[size_t(official)].name;
    ed.set_part_name(official, "Changed");
    CHECK(ed.def().parts[size_t(official)].name == carb && !ed.dirty());
    // an add-on part: name, price, tab, aftermarket, a bolt, rules
    ed.set_part_name(radiator, "Copper Radiator");
    ed.set_cost(radiator, 50, 400);
    const size_t bolts = ed.def().parts[size_t(radiator)].bolts.size();
    CHECK(ed.add_bolt(radiator, {-120, 10, 0}));
    CHECK(ed.move_bolt(radiator, 0, {-128, 0, 0}));
    const auto b0 = ed.def().parts[size_t(radiator)].bolts[0];
    CHECK(b0[0] == -128 && b0[1] == 0);
    ed.toggle(radiator, gh::CarEditor::Relation::swaps_with, official);  // the official carb takes a swap group
    const uint64_t carb_mutex = ed.def().parts[size_t(official)].mutex;
    CHECK(ed.related(radiator, gh::CarEditor::Relation::swaps_with, official));
    // move it 10 along x and size it: its bolts follow
    gh::Model before;
    ed.build_model(before);
    auto box = [](const gh::Model& m, const std::string& n, gh::Vec3& lo, gh::Vec3& hi) {
        lo = {1e30f, 1e30f, 1e30f};
        hi = {-1e30f, -1e30f, -1e30f};
        for (const auto& q : m.parts)
            if (q.node == n)
                for (uint32_t i = q.first; i < q.first + q.count; ++i) {
                    const float* v = m.vertices[i].pos;
                    lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
                    hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
                }
        return lo.x <= hi.x;
    };
    gh::Vec3 lo0, hi0, lo1, hi1;
    CHECK(box(before, "#radiator", lo0, hi0));
    const std::string key0 = ed.geometry_key();
    ed.nudge(radiator, 0, 0, 10);
    ed.nudge(radiator, 2, 1, 5);   // 5 units taller
    ed.nudge(radiator, 1, 1, 15);  // turned 15 degrees and back
    ed.nudge(radiator, 1, 1, -15);
    CHECK(ed.geometry_key() != key0);
    CHECK(ed.place(radiator).move[0] == 10 && ed.place(radiator).turn[1] == 0);
    const auto b1 = ed.def().parts[size_t(radiator)].bolts[0];
    CHECK(std::fabs(b1[0] - (b0[0] + 10)) < 0.01f);
    gh::Model moved;
    ed.build_model(moved);
    CHECK(box(moved, "#radiator", lo1, hi1));
    CHECK(std::fabs((lo1.x - lo0.x) - 10) < 0.01f && std::fabs((hi1.y - lo1.y) - (hi0.y - lo0.y) - 5) < 0.05f);
    // take the hood scoop out (shipped: hidden), copy the battery (a new add-on of the player's)
    ed.remove_addon(scoop);
    CHECK(ed.is_removed(scoop) && !ed.can_edit(scoop));
    CHECK(!ed.live_def().part(170) && !names_part(ed.live_def(), 170));
    const int battery = index_of(ed.def(), 61);
    const int copy = ed.copy_addon(battery);
    CHECK(copy >= 0 && ed.is_addon(copy) && !ed.is_shipped(copy));
    const int copy_id = ed.def().parts[size_t(copy)].id;
    const std::string copy_mesh = ed.def().parts[size_t(copy)].mesh;
    CHECK(gh::kit_part_id(copy_id) && copy_id >= 60 && copy_id < 100 && copy_mesh == "#battery_2");
    ed.nudge(copy, 0, 2, 20);
    gh::Model shown;
    ed.build_model(shown);
    gh::Vec3 bl, bh, cl, ch;
    CHECK(box(shown, "#battery", bl, bh) && box(shown, copy_mesh, cl, ch) && std::fabs(cl.z - bl.z - 20) < 0.01f);
    // undo goes back step by step
    ed.nudge(copy, 0, 2, 5);
    CHECK(ed.undo() && ed.place(copy).move[2] == 20);
    // what SAVE writes: only the changes
    gh::PlayerOverlay ov;
    CHECK(gh::open_overlay(root, "Mustang", ov, &err) && ov.doc.parts.empty());
    ed.apply_changes(ov, shown);
    CHECK(ov.doc.removed == std::vector<int>{170});
    CHECK(ov.doc.parts.size() == 2);  // the radiator and the copy
    auto has_mesh = [](const gh::PlayerOverlay& o, const std::string& n) {
        return std::any_of(o.meshes.meshes.begin(), o.meshes.meshes.end(), [&](const gh::ImportMesh& m) { return m.name == n; });
    };
    CHECK(has_mesh(ov, "#radiator") && has_mesh(ov, copy_mesh));
    CHECK(ov.doc.patches.size() == 1 && ov.doc.patches[0].id == 6 && ov.doc.patches[0].mutex == carb_mutex && ov.doc.patches[0].set);
    CHECK(ed.save_addons(root, shown, err));
    CHECK(!ed.dirty());
    CHECK(std::filesystem::exists(gh::u8path(root) / "parts" / "cars" / "Mustang" / "parts.gltf"));
    CHECK(user.open(root));

    // The game: the overlay after the shipped kit.
    gh::CarDef game;
    CHECK(gh::load_cardef(p, "Mustang", game, err));
    CHECK(game.part(60) && game.part(60)->name == "Copper Radiator" && game.part(60)->cost_max == 400);
    CHECK(game.part(60)->bolts.size() == bolts + 1 && std::fabs(game.part(60)->bolts[0][0] - (b0[0] + 10)) < 0.01f);
    CHECK(game.part(copy_id) && game.part(copy_id)->kit && !game.part(170) && game.part(6)->mutex == carb_mutex);
    gh::Model gm;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", gm, err));
    gh::Vec3 gl, gh_;
    CHECK(box(gm, "#radiator", gl, gh_) && std::fabs(gl.x - lo1.x) < 0.05f && std::fabs(gh_.y - hi1.y) < 0.05f);
    CHECK(box(gm, copy_mesh, gl, gh_) && std::fabs(gl.z - cl.z) < 0.05f);
    CHECK(!box(gm, "$hoodscoop", gl, gh_));  // taken out: not drawn
    size_t radiator_parts = 0;
    for (const auto& q : gm.parts) radiator_parts += q.node == "#radiator";
    size_t shipped_parts = 0;
    for (const auto& q : before.parts) shipped_parts += q.node == "#radiator";
    CHECK(radiator_parts == shipped_parts);  // replaced, not drawn twice

    // The editor again: the overlay is the starting point; the scoop can be restored.
    gh::CarEditor ed2;
    CHECK(ed2.open(p, mustang, err));
    load_editor_model(ed2);
    const int scoop2 = index_of(ed2.def(), 170), rad2 = index_of(ed2.def(), 60);
    CHECK(scoop2 >= 0 && ed2.is_removed(scoop2) && rad2 >= 0 && ed2.def().parts[size_t(rad2)].name == "Copper Radiator");
    CHECK(ed2.place(rad2).identity());  // the moved mesh is in the overlay now
    gh::PlayerOverlay same;
    CHECK(gh::open_overlay(root, "Mustang", same, &err));
    const nlohmann::json same_json = gh::kit_to_json(same.doc);
    const size_t same_meshes = same.meshes.meshes.size();
    ed2.apply_changes(same, shown);
    CHECK(gh::kit_to_json(same.doc) == same_json && same.meshes.meshes.size() == same_meshes);  // saving again keeps it all
    CHECK(same.doc.parts.size() == 2 && has_mesh(same, "#radiator") && has_mesh(same, copy_mesh) && same.doc.removed == ov.doc.removed);
    ed2.restore_addon(scoop2);
    CHECK(!ed2.is_removed(scoop2) && ed2.live_def().part(170));
    gh::Model shown2;
    ed2.build_model(shown2);
    CHECK(ed2.save_addons(root, shown2, err) && user.open(root));
    gh::CarDef game2;
    CHECK(gh::load_cardef(p, "Mustang", game2, err) && game2.part(170) && game2.part(copy_id));
    gh::Model gm2;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", gm2, err) && box(gm2, "#radiator", gl, gh_) && std::fabs(gl.x - lo1.x) < 0.05f);
    // deleting the player's own copy takes it away for good
    ed2.remove_addon(index_of(ed2.def(), copy_id));
    CHECK(index_of(ed2.def(), copy_id) < 0);
    // SAVE COPY of an official car copies car.json as shipped, without the add-ons
    std::string folder;
    CHECK(ed2.save_copy(p, root, folder, err));
    gh::AssetPack own;
    CHECK(own.open(root));
    gh::CarDef copied;
    CHECK(gh::load_cardef(own, folder, copied, err) && copied.parts.size() == 42 && !gh::has_kit(copied));
    // the player's own car never takes an overlay: parts/cars/<car>/ beside it in the same pack is its own kit
    // (what FIT CARS gives it), merged once by the kit path, never a second time as an overlay
    {
        gh::PlayerOverlay oo;
        oo.doc = overlay_doc(nlohmann::json::array({overlay_rec(61, "Own Battery", "#battery", 1, 5)}), {}, nlohmann::json::array());
        oo.doc.car = folder;
        CHECK(gh::save_overlay(root, oo, err) && own.open(root));
        gh::set_overlay_pack(&own);
        gh::CarDef owned;
        CHECK(gh::load_cardef(own, folder, owned, err) && owned.parts.size() - (owned.part(gh::kBlockHeaterId) ? 1 : 0) == 43 && owned.part(61));  // B4: with a kit it takes a block heater
        CHECK(std::count_if(owned.parts.begin(), owned.parts.end(), [](const gh::PartDef& q) { return q.id == 61; }) == 1);
        gh::Model om;
        CHECK(!gh::add_overlay_meshes(own, own, "cars/" + folder + "/" + folder + ".gltf", om));
        gh::CarEditor ed_own;
        CHECK(ed_own.open(own, {folder, "Copy", copied.id, true}, err) && !ed_own.addons() && ed_own.def().parts.size() == 42);
        gh::set_overlay_pack(&user);
    }
    // Original: the editor opens the official car without add-ons
    gh::set_parts_kit(false);
    gh::CarEditor ed3;
    CHECK(ed3.open(p, mustang, err) && !ed3.addons() && ed3.def().parts.size() == 42);
}

TEST(kit_overlay_old_save_with_taken_out_part) {
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    OverlayOff guard;
    const std::string root = overlay_user_root("gh_overlay_oldsave");
    gh::AssetPack p, user;
    CHECK(p.open(dir));
    gh::set_parts_kit(true);
    gh::CarDef shipped;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", shipped, err));
    // a save made with the shipped kit: stock car, headlights (160) fitted and one in the bin
    gh::Mechanic m;
    m.name = "Kit";
    gh::Auto a(shipped);
    a.fill_stock(3);
    CHECK(a.is_fitted(160));
    gh::OwnedCar c;
    c.car_id = shipped.id;
    c.kit = true;
    for (const auto& f : a.fitted()) c.parts.push_back({f.id, shipped.id, f.condition, f.wiggle, true, 0});
    m.cars.push_back(c);
    m.bank(shipped.id).bin.push_back({160, shipped.id, 2, 0, true, 0});
    const nlohmann::json saved = m.to_json();
    // then the player takes the headlights out of the Mustang's kit
    CHECK(save_doc(root, overlay_doc(nlohmann::json::array(), {160}, nlohmann::json::array()), err) && user.open(root));
    gh::set_overlay_pack(&user);
    gh::CarDef now;
    CHECK(gh::load_cardef(p, "Mustang", now, err) && !now.part(160));
    auto back = gh::Mechanic::from_json(saved);
    CHECK(back.has_value());
    if (!back) return;
    gh::Auto car(now);
    std::vector<gh::FittedPart> fp;
    for (const auto& q : back->cars[0].parts) fp.push_back({q.id, q.condition, q.bolted, q.wiggle, q.bolts_out});
    car.set_fitted(fp);
    CHECK(!car.is_fitted(160) && car.fitted().size() == fp.size() - 1);  // dropped from the car, safely
    CHECK(car.fit_missing_kit() == 0);                                   // nothing to fit, no crash
    for (const auto& n : car.hidden_nodes()) CHECK(n != "$headlights");
    CHECK(gh::car_value(car) > 0);
    auto def_of = [&](int id) { return id == now.id ? &now : nullptr; };
    CHECK(gh::give_kit_parts(*back, def_of) == 0);                      // kit already given: left alone
    // the save itself still names the part (restoring the add-on brings it back)
    auto again = gh::Mechanic::from_json(back->to_json());
    CHECK(again && std::any_of(again->cars[0].parts.begin(), again->cars[0].parts.end(), [](const gh::OwnedPart& q) { return q.id == 160; }));
    CHECK(again && again->bank(shipped.id).bin.size() == 1);
}

TEST(kit_overlay_fit_cars_and_editor_share_it) {
    // Model Creator FIT CARS and the Car Editor load, change and save the same overlay: neither wipes the other's
    // entries, whichever saves last, and a fitted part is set up by hand (moved) in the Car Editor.
    const std::string dir = lib_pack_dir();
    if (dir.empty()) return;
    OverlayOff guard;
    gh::AssetPack p, user;
    CHECK(p.open(dir));
    const std::string root = temp_custom("gh_overlay_shared");
    user.open(root);
    gh::set_overlay_pack(&user);
    gh::set_parts_kit(true);
    const auto lib = gh::list_library(p, nullptr);
    const gh::LibPart* cb = lib_find(lib, "cb_antenna");
    const gh::LibPart* dice = lib_find(lib, "fuzzy_dice");
    CHECK(cb && dice);
    if (!cb || !dice) return;
    const gh::EditorCar mustang{"Mustang", "1967 Ford Mustang", 4, false};
    std::string err;
    auto editor_model = [&](gh::CarEditor& ed) {
        gh::Model m;
        gh::set_overlay_pack(nullptr);
        CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", m, err));
        gh::set_overlay_pack(&user);
        gh::add_overlay_meshes(p, user, "cars/Mustang/Mustang.gltf", m, false, true);
        ed.set_base_model(m);
    };
    // 1. fit a library part (the CB antenna takes the kit's 181)
    auto reps = gh::fit_to_vehicles(*cb, p, p, user, root, {"Mustang"});
    CHECK(reps.size() == 1 && reps[0].ok && reps[0].id == 181);
    CHECK(user.open(root));
    // 2. the editor opens it, renames the radiator and saves
    gh::CarEditor ed;
    CHECK(ed.open(p, mustang, err));
    editor_model(ed);
    const int rad = index_of(ed.def(), 60), ant = index_of(ed.def(), 181);
    CHECK(rad >= 0 && ant >= 0);
    if (rad < 0 || ant < 0) return;
    ed.set_part_name(rad, "Brass Radiator");
    gh::Model shown;
    ed.build_model(shown);
    CHECK(ed.save_addons(root, shown, err) && user.open(root));
    gh::KitDoc on_disk;
    CHECK(gh::load_overlay(user, "Mustang", on_disk) && on_disk.part(181) && on_disk.part(60) &&
          on_disk.part(60)->name == "Brass Radiator");
    gh::PlayerOverlay po;
    CHECK(gh::open_overlay(root, "Mustang", po, &err));
    const std::string ant_mesh = on_disk.part(181)->mesh;
    CHECK(std::any_of(po.meshes.meshes.begin(), po.meshes.meshes.end(), [&](const gh::ImportMesh& m) { return m.name == ant_mesh; }));
    // 3. the editor is open (stale) while FIT CARS adds the fuzzy dice; the editor then moves the antenna by hand
    gh::CarEditor ed2;
    CHECK(ed2.open(p, mustang, err));
    editor_model(ed2);
    reps = gh::fit_to_vehicles(*dice, p, p, user, root, {"Mustang"});
    CHECK(reps.size() == 1 && reps[0].ok);
    const int dice_id = reps[0].id;
    const int ant2 = index_of(ed2.def(), 181);
    CHECK(ant2 >= 0 && ed2.is_addon(ant2) && ed2.can_edit(ant2));
    if (ant2 < 0) return;
    gh::Model before;
    ed2.build_model(before);
    ed2.nudge(ant2, 0, 1, 10);   // 10 units up
    gh::Model shown2;
    ed2.build_model(shown2);
    CHECK(ed2.save_addons(root, shown2, err) && user.open(root));
    gh::CarDef game;
    CHECK(gh::load_cardef(p, "Mustang", game, err));
    CHECK(game.part(181) && game.part(60) && game.part(60)->name == "Brass Radiator");
    CHECK(game.part(dice_id) && game.part(dice_id)->kit);                     // the fit made meanwhile is still there
    auto top = [](const gh::Model& m, const std::string& n) {
        float y = -1e30f;
        for (const auto& q : m.parts)
            if (q.node == n)
                for (uint32_t i = q.first; i < q.first + q.count; ++i) y = std::max(y, m.vertices[i].pos[1]);
        return y;
    };
    gh::Model gm;
    CHECK(gh::load_model(p, "cars/Mustang/Mustang.gltf", gm, err));
    CHECK(std::fabs(top(gm, ant_mesh) - (top(before, ant_mesh) + 10)) < 0.05f);   // drawn where the editor put it
    CHECK(top(gm, game.part(dice_id)->mesh) > -1e29f);                               // the dice are drawn too
    int ants = 0;
    for (const auto& q : gm.parts) ants += q.node == ant_mesh;
    int ants_before = 0;
    for (const auto& q : before.parts) ants_before += q.node == ant_mesh;
    CHECK(ants == ants_before);                                                        // replaced, not drawn twice
    // 4. FIT CARS again (the antenna afresh) keeps the editor's radiator and the dice
    reps = gh::fit_to_vehicles(*cb, p, p, user, root, {"Mustang"});
    CHECK(reps.size() == 1 && reps[0].ok && reps[0].id == 181);
    CHECK(user.open(root));
    gh::CarDef game2;
    CHECK(gh::load_cardef(p, "Mustang", game2, err) && game2.part(60)->name == "Brass Radiator" && game2.part(dice_id));
    // 5. RESET ADD-ONS: back to the shipped kit
    CHECK(gh::reset_overlay(root, "Mustang", err) && user.open(root));
    gh::CarDef reset;
    CHECK(gh::load_cardef(p, "Mustang", reset, err) && reset.part(60)->name == "Radiator" && reset.part(181));
    CHECK(!std::filesystem::exists(gh::u8path(root) / "parts" / "cars" / "Mustang" / "parts.json"));
}
