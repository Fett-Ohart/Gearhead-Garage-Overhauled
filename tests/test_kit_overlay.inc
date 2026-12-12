// Player overlays for the parts kits (src/kit_overlay.*, Car Editor add-on parts): merge rules, taken-out parts,
// save / load round trip through the editor, the Original switch, old saves naming a taken-out part.
#include "kit_overlay.h"

namespace {

struct OverlayOff {  // global switches: leave them as the other tests expect
    ~OverlayOff() { gh::set_overlay_pack(nullptr); gh::set_parts_kit(false); }
};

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

std::string overlay_user_root(const char* name) {
    const auto root = std::filesystem::temp_directory_path() / name / "custom";
    std::error_code ec;
    std::filesystem::remove_all(root.parent_path(), ec);
    std::filesystem::create_directories(root, ec);
    return gh::u8str(root);
}

}  // namespace

TEST(kit_overlay_merge_rules) {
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
    const uint32_t carb_mutex = shipped.part(6)->mutex;
    CHECK(std::find(shipped.part(109)->remove_dep.begin(), shipped.part(109)->remove_dep.end(), 170) != shipped.part(109)->remove_dep.end());

    gh::KitOverlay ov;
    ov.car = "Mustang";
    ov.parts.push_back(overlay_rec(60, "Big Radiator", "#radiator", 1, 300));        // replaces the shipped kit part
    ov.parts.back()["stands_for"] = {10};
    ov.parts.push_back(overlay_rec(75, "Oil Cooler", "#radiator_2", 1, 90, 1));      // a new add-on
    ov.parts.push_back(overlay_rec(6, "Not The Carb", "#x", 1, 1));                  // official: never replaced
    ov.parts.push_back(overlay_rec(500, "Out Of Range", "#x", 1, 1));                // not a kit id: skipped
    ov.removed = {170, 6, 4242};                                                     // official / unknown ids: ignored
    ov.patch.push_back({{"id", 6}, {"mutex", 1u << 30}});                            // sets, not OR's
    ov.patch.push_back({{"id", 60}, {"mutex", 7}});                                  // kit parts aren't patched
    gh::CarDef d = shipped;
    gh::merge_kit_overlay(d, ov);
    CHECK(d.part(60) && d.part(60)->name == "Big Radiator" && d.part(60)->cost_max == 300 && d.part(60)->kit);
    CHECK(d.part(60)->stands_for == std::vector<int>{10});
    CHECK(d.part(60)->mutex == 0);
    CHECK(d.part(75) && d.part(75)->kit && d.part(75)->custom && d.part(75)->region == gh::Region::engine);
    CHECK(d.part(6) && d.part(6)->name == shipped.part(6)->name && !d.part(6)->kit);
    CHECK(d.part(6)->mutex == (1u << 30) && carb_mutex != (1u << 30));
    CHECK(!d.part(500) && !d.part(170) && !names_part(d, 170));                      // taken out, with every rule naming it
    CHECK(d.parts.size() == shipped.parts.size());                                    // +1 new, -1 taken out
    for (size_t i = 0; i < 42; ++i) CHECK(d.parts[i].id == shipped.parts[i].id);     // official order kept

    // The editor's car.json form gives the same car.
    auto car = p.load_json("cars/Mustang/car.json");
    auto kit = p.load_json("parts/cars/Mustang/parts.json");
    CHECK(car && kit);
    if (!car || !kit) return;
    nlohmann::json doc = *car;
    std::vector<int> kit_ids;
    gh::merge_shipped_kit(doc, *kit, &kit_ids);
    CHECK(!kit_ids.empty() && std::all_of(kit_ids.begin(), kit_ids.end(), gh::kit_part_id));
    std::set<int> removed;
    gh::merge_kit_overlay(doc, ov, &removed);
    CHECK(removed == std::set<int>{170});
    gh::CarDef e;
    CHECK(gh::cardef_from_json(doc, "Mustang", e, err));
    gh::drop_parts(e, removed);
    CHECK(e.parts.size() == d.parts.size());
    for (size_t i = 0; i < e.parts.size() && i < d.parts.size(); ++i) {
        CHECK(e.parts[i].id == d.parts[i].id && e.parts[i].name == d.parts[i].name && e.parts[i].mutex == d.parts[i].mutex);
        CHECK(e.parts[i].attach_dep == d.parts[i].attach_dep && e.parts[i].remove_dep == d.parts[i].remove_dep);
        CHECK(e.parts[i].bolts.size() == d.parts[i].bolts.size() && e.parts[i].cost_max == d.parts[i].cost_max);
    }
    // A broken overlay file is just left out.
    gh::KitOverlay bad;
    CHECK(!gh::overlay_from_json(nlohmann::json::array(), "Mustang", bad));
}

TEST(kit_overlay_original_switch_and_game_load) {
    const std::string dir = kit_pack_dir();
    if (dir.empty()) return;
    OverlayOff guard;
    const std::string root = overlay_user_root("gh_overlay_switch");
    gh::KitOverlay ov;
    ov.car = "Mustang";
    ov.parts.push_back(overlay_rec(61, "Gel Battery", "#battery", 1, 150));
    ov.removed = {160};
    std::string err;
    CHECK(gh::save_overlay(root, ov, nullptr, err));
    CHECK(gh::write_custom_index(root, err));
    gh::AssetPack p, user;
    CHECK(p.open(dir) && user.open(root));
    gh::set_overlay_pack(&user);
    gh::KitOverlay back;
    CHECK(gh::load_overlay(user, "Mustang", back) && back.parts.size() == 1 && back.removed == std::vector<int>{160});
    CHECK(back.meshes.empty());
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
    gh::CarDef own;
    CHECK(!gh::apply_kit_overlay(user, "Mustang", own));
    // Reset: back to the shipped kit
    CHECK(gh::reset_overlay(root, "Mustang", err));
    CHECK(gh::write_custom_index(root, err));
    gh::CarDef reset;
    CHECK(gh::load_cardef(p, "Mustang", reset, err));
    CHECK(reset.part(160) && reset.part(61)->name == "Battery");
    CHECK(!std::filesystem::exists(gh::u8path(root) / "parts" / "cars" / "Mustang"));
    gh::KitOverlay bad;
    bad.car = "../x";
    CHECK(!gh::save_overlay(root, bad, nullptr, err) && !gh::reset_overlay(root, "..", err));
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
        gh::add_overlay_meshes(p, "cars/Mustang/Mustang.gltf", m, false, true);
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
    const uint32_t carb_mutex = ed.def().parts[size_t(official)].mutex;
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
    const gh::KitOverlay ov = ed.overlay();
    CHECK(ov.removed == std::vector<int>{170});
    CHECK(ov.parts.size() == 2);  // the radiator and the copy
    CHECK(std::find(ov.meshes.begin(), ov.meshes.end(), "#radiator") != ov.meshes.end());
    CHECK(std::find(ov.meshes.begin(), ov.meshes.end(), copy_mesh) != ov.meshes.end());
    CHECK(ov.patch.size() == 1 && ov.patch[0]["id"] == 6 && ov.patch[0]["mutex"] == carb_mutex);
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
    const gh::KitOverlay same = ed2.overlay();
    CHECK(same.parts.size() == 2 && same.meshes.size() == 2 && same.removed == ov.removed);  // saving again keeps it all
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
    gh::KitOverlay ov;
    ov.car = "Mustang";
    ov.removed = {160};
    CHECK(gh::save_overlay(root, ov, nullptr, err) && gh::write_custom_index(root, err) && user.open(root));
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
