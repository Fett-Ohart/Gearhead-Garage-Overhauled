#include "editor.h"
#include "pick.h"

TEST(editor_custom_ids_and_folders) {
    std::vector<gh::EditorCar> cars = {{"a", "A", 4, false}, {"b", "B", 1000, true}, {"c", "C", 1002, true}};
    CHECK(gh::free_custom_id(cars) == 1001);
    CHECK(gh::free_custom_id({}) == 1000);
    CHECK(gh::custom_folder_name("My Car!", {}) == "my_car");
    CHECK(gh::custom_folder_name("1964 t-bird Copy", {}) == "1964_t_bird_copy");
    CHECK(gh::custom_folder_name("Mustang", {"mustang"}) == "mustang_2");
    CHECK(gh::custom_folder_name("Mustang", {"Mustang", "mustang_2"}) == "mustang_3");
    CHECK(gh::custom_folder_name("!!!", {}) == "car");
    CHECK(gh::custom_folder_name("Jos\xC3\xA9's car", {}) == "jos_s_car");
    CHECK(gh::custom_folder_name(std::string(40, 'x'), {}).size() == 24);
}

TEST(editor_save_copy_makes_a_playable_folder) {
    gh::AssetPack official;
    if (!official.open(assets_dir())) { CHECK(false); return; }
    const std::string root = gh::u8str(std::filesystem::temp_directory_path() / "gh_editor_test") + "/custom";
    std::filesystem::remove_all(gh::u8path(root).parent_path());
    gh::AssetPack custom;
    CHECK(!custom.open(root));
    gh::CarEditor ed;
    ed.refresh(official, custom);
    CHECK(ed.cars().size() >= 10);
    const gh::EditorCar* mustang = nullptr;
    for (const auto& c : ed.cars()) if (c.id == 4) mustang = &c;
    if (!mustang) { CHECK(false); return; }
    std::string err;
    CHECK(ed.open(official, *mustang, err));
    CHECK(ed.def().parts.size() > 20);
    ed.select(5);
    CHECK(ed.selected == 5);
    std::string folder;
    CHECK(ed.save_copy(official, root, folder, err));
    CHECK(folder == "1967_ford_mustang_copy");
    // A second copy gets the next id and folder.
    std::string folder2;
    CHECK(ed.save_copy(official, root, folder2, err));
    CHECK(folder2 != folder);
    CHECK(custom.open(root));
    auto list = gh::list_cars(custom);
    CHECK(list.size() == 2 && list[0].id != list[1].id);
    ed.refresh(official, custom);
    int yours = 0;
    for (const auto& c : ed.cars()) yours += c.custom;
    CHECK(yours == 2);
    CHECK(!ed.cars().front().custom);  // official cars first
    gh::CarDef d;
    CHECK(gh::load_cardef(custom, folder, d, err));
    CHECK(d.id >= 1000 && d.name == "1967 Ford Mustang Copy");
    gh::Model m;
    CHECK(gh::load_model(custom, "cars/" + folder + "/" + folder + ".gltf", m, err));
    CHECK(!m.parts.empty());
    std::filesystem::remove_all(gh::u8path(root).parent_path());
}

TEST(editor_changes_save_and_undo) {
    gh::AssetPack official;
    if (!official.open(assets_dir())) { CHECK(false); return; }
    const std::string root = gh::u8str(std::filesystem::temp_directory_path() / "gh_editor_test2") + "/custom";
    std::filesystem::remove_all(gh::u8path(root).parent_path());
    gh::AssetPack custom;
    gh::CarEditor ed;
    ed.refresh(official, custom);
    gh::EditorCar mustang;
    for (const auto& c : ed.cars()) if (c.id == 4) mustang = c;
    std::string err, folder;
    CHECK(ed.open(official, mustang, err));
    // Official cars don't change.
    ed.set_part_name(0, "Nope");
    CHECK(ed.def().parts[0].name != "Nope" && !ed.dirty());
    CHECK(ed.save_copy(official, root, folder, err));
    CHECK(custom.open(root));
    ed.refresh(official, custom);
    gh::EditorCar mine;
    for (const auto& c : ed.cars()) if (c.custom) mine = c;
    CHECK(ed.open(custom, mine, err));
    CHECK(ed.editable());
    const size_t n = ed.def().parts.size();
    ed.set_car_name("Test Car");
    ed.set_min_skill(9);
    CHECK(ed.def().name == "Test Car" && ed.def().min_skill == 4);
    ed.set_part_name(2, "Big Flywheel");
    ed.set_cost(2, 50, 20);  // the top price can't be below the bottom one
    CHECK(ed.def().parts[2].name == "Big Flywheel");
    CHECK(ed.def().parts[2].cost_min == 50 && ed.def().parts[2].cost_max == 50);
    ed.set_region(2, gh::Region::body);
    ed.set_special(2, 3);
    ed.set_custom(2, true);
    CHECK(ed.def().parts[2].region == gh::Region::body && ed.def().parts[2].special == 3 && ed.def().parts[2].custom);
    using R = gh::CarEditor::Relation;
    const bool had = ed.related(2, R::needs_first, 0);
    ed.toggle(2, R::needs_first, 0);
    CHECK(ed.related(2, R::needs_first, 0) != had);
    ed.toggle(2, R::off_first, 5);
    CHECK(ed.related(2, R::off_first, 5));
    ed.toggle(7, R::swaps_with, 8);
    CHECK(ed.related(7, R::swaps_with, 8) && ed.related(8, R::swaps_with, 7));
    ed.toggle(7, R::swaps_with, 8);
    CHECK(!ed.related(7, R::swaps_with, 8));
    CHECK(!ed.related(3, R::needs_first, 3));  // never with itself
    // No loops: 10 needs 11 first, 11 needs 12 first, so 12 can't need 10 first.
    if (!ed.related(10, R::needs_first, 11)) ed.toggle(10, R::needs_first, 11);
    if (!ed.related(11, R::needs_first, 12)) ed.toggle(11, R::needs_first, 12);
    if (!ed.related(12, R::needs_first, 10)) ed.toggle(12, R::needs_first, 10);
    CHECK(ed.related(10, R::needs_first, 11) && ed.related(11, R::needs_first, 12));
    CHECK(!ed.related(12, R::needs_first, 10));
    CHECK(ed.status.find("loop") != std::string::npos);
    // Typing into a box: the first key replaces the text, Enter keeps it.
    ed.select(4);
    CHECK(ed.click(float(gh::CarEditor::kInfo.x + 6 + 60), float(gh::CarEditor::kInfo.y + 5 + 19 + 5)));
    CHECK(ed.typing());
    ed.type("Pan");
    ed.key(SDLK_RETURN);
    CHECK(!ed.typing() && ed.def().parts[4].name == "Pan");
    CHECK(ed.undo());
    CHECK(ed.def().parts[4].name != "Pan");
    CHECK(ed.def().parts.size() == n);
    CHECK(ed.dirty());
    CHECK(ed.save(root, err));
    CHECK(!ed.dirty());
    // Read back from disk.
    gh::CarDef back;
    CHECK(gh::load_cardef(custom, mine.folder, back, err));
    CHECK(back.name == "Test Car" && back.min_skill == 4 && back.parts[2].name == "Big Flywheel");
    CHECK(back.parts[2].region == gh::Region::body && back.parts[2].custom);
    CHECK(gh::list_cars(custom).front().name == "Test Car");
    std::filesystem::remove_all(gh::u8path(root).parent_path());
}

TEST(editor_bolts_and_hit_point) {
    gh::AssetPack official;
    if (!official.open(assets_dir())) { CHECK(false); return; }
    const std::string root = gh::u8str(std::filesystem::temp_directory_path() / "gh_editor_test3") + "/custom";
    std::filesystem::remove_all(gh::u8path(root).parent_path());
    gh::AssetPack custom;
    gh::CarEditor ed;
    ed.refresh(official, custom);
    gh::EditorCar mustang;
    for (const auto& c : ed.cars()) if (c.id == 4) mustang = c;
    std::string err, folder;
    CHECK(ed.open(official, mustang, err));
    CHECK(!ed.add_bolt(0, {1, 2, 3}));  // official: no
    CHECK(ed.save_copy(official, root, folder, err));
    CHECK(custom.open(root));
    ed.refresh(official, custom);
    gh::EditorCar mine;
    for (const auto& c : ed.cars()) if (c.custom) mine = c;
    CHECK(ed.open(custom, mine, err));
    const size_t before = ed.def().parts[1].bolts.size();
    CHECK(ed.add_bolt(1, {1.5f, -2.25f, 3}));
    CHECK(ed.def().parts[1].bolts.size() == before + 1);
    CHECK(ed.def().parts[1].bolts.back()[1] == -2.25f);
    ed.remove_bolt(1, 0);
    CHECK(ed.def().parts[1].bolts.size() == before);
    for (int i = 0; i < 40; ++i) ed.add_bolt(2, {float(i), 0, 0});
    CHECK(ed.def().parts[2].bolts.size() == 32);
    CHECK(ed.save(root, err));
    gh::CarDef back;
    CHECK(gh::load_cardef(custom, mine.folder, back, err));
    CHECK(back.parts[2].bolts.size() == 32 && back.parts[1].bolts.size() == before);
    // The pick's hit point lands on the model: a ray straight down the camera's middle at the car's centre.
    gh::Model m;
    CHECK(gh::load_model(official, "cars/Mustang/Mustang.gltf", m, err));
    gh::Camera cam;
    cam.frame(m.center(), m.radius());
    gh::Vec3 at;
    int hit = gh::pick_part(m, gh::Mat4{}, cam, 1.0f, 0, 0, nullptr, nullptr, &at);
    CHECK(hit >= 0);
    CHECK(at.x >= m.min.x - 0.01f && at.x <= m.max.x + 0.01f && at.y >= m.min.y - 0.01f && at.y <= m.max.y + 0.01f);
    std::filesystem::remove_all(gh::u8path(root).parent_path());
}

TEST(editor_take_apart_check_every_vehicle) {
    gh::AssetPack p;
    if (!p.open(GH_DEFAULT_ASSETS)) return;
    int checked = 0;
    for (const auto& ci : gh::list_cars(p)) {
        gh::CarDef def;
        std::string err;
        if (!gh::load_cardef(p, ci.folder, def, err)) continue;
        const auto issues = gh::take_apart_check(def);
        for (const auto& is : issues) std::printf("    take-apart %s: %s\n", ci.folder.c_str(), is.text.c_str());
        CHECK(issues.empty());
        ++checked;
    }
    CHECK(checked > 10);
    // a part that waits on itself through another never comes off; the check names it
    gh::CarDef d;
    d.parts.resize(2);
    d.parts[0].id = 100; d.parts[0].name = "Hood"; d.parts[0].remove_dep = {101};
    d.parts[1].id = 101; d.parts[1].name = "Latch"; d.parts[1].remove_dep = {100};
    const auto loop = gh::take_apart_check(d);
    CHECK(loop.size() >= 2 && loop[0].text.find("can't come off") != std::string::npos);
}
