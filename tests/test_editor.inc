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
    ed.set_store_size(2, 2);  // StoreRoom M2: shelf spots
    CHECK(ed.def().parts[2].store_size == 2);
    ed.set_store_size(2, 0);
    CHECK(ed.def().parts[2].store_size == 0);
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
    // The pick's hit point lands on the model: a ray straight down the camera's middle at the car's center.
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

TEST(editor_bolt_tools_and_vehicle_settings) {
    gh::AssetPack official;
    if (!official.open(assets_dir())) { CHECK(false); return; }
    const std::string root = gh::u8str(std::filesystem::temp_directory_path() / "gh_editor_test5") + "/custom";
    std::filesystem::remove_all(gh::u8path(root).parent_path());
    gh::AssetPack custom;
    gh::CarEditor ed;
    ed.refresh(official, custom);
    gh::EditorCar mustang;
    for (const auto& c : ed.cars()) if (c.id == 4) mustang = c;
    std::string err, folder;
    CHECK(ed.open(official, mustang, err));
    ed.set_vehicle_field("year", 1967);  // official: read only
    CHECK(!ed.dirty() && ed.def().year == 0);
    CHECK(ed.save_copy(official, root, folder, err));
    CHECK(custom.open(root));
    ed.refresh(official, custom);
    gh::EditorCar mine;
    for (const auto& c : ed.cars()) if (c.custom) mine = c;
    CHECK(ed.open(custom, mine, err));
    gh::Model m;
    CHECK(gh::load_model(custom, "cars/" + mine.folder + "/" + mine.folder + ".gltf", m, err) ||
          gh::load_model(official, "cars/Mustang/Mustang.gltf", m, err));
    ed.set_base_model(m);
    // Partners by name, both ways
    int left = -1, right = -1;
    for (int i = 0; i < int(ed.def().parts.size()); ++i) {
        const auto& nm = ed.def().parts[size_t(i)].name;
        if (left < 0 && nm.find("Left") != std::string::npos) left = i;
    }
    if (left >= 0) {
        right = ed.partner_part(left);
        CHECK(right >= 0 && ed.partner_part(right) == left);
        if (right >= 0 && !ed.def().parts[size_t(left)].bolts.empty()) {
            CHECK(ed.bolt_tool(right, "other"));
            const auto& a = ed.def().parts[size_t(left)].bolts;
            const auto& b = ed.def().parts[size_t(right)].bolts;
            CHECK(a.size() == b.size() && a[0][2] == -b[0][2] && a[0][0] == b[0][0]);
        }
    }
    CHECK(ed.partner_part(-1) == -1);
    // Clear, then ring and spread give the count asked for; mirror adds only missing other sides
    CHECK(ed.bolt_tool(1, "clear"));
    CHECK(ed.def().parts[1].bolts.empty());
    CHECK(ed.bolt_tool(1, "ring", 5));
    CHECK(ed.def().parts[1].bolts.size() == 5);
    CHECK(ed.bolt_tool(1, "suggest", 4));
    CHECK(ed.def().parts[1].bolts.size() == 4);
    CHECK(ed.bolt_tool(1, "clear"));
    CHECK(ed.add_bolt(1, {1, 2, 10}));
    CHECK(ed.bolt_tool(1, "mirror"));
    CHECK(ed.def().parts[1].bolts.size() == 2 && ed.def().parts[1].bolts[1][2] == -10);
    CHECK(!ed.bolt_tool(1, "mirror"));  // nothing left to add
    CHECK(!ed.bolt_tool(1, "nonsense"));
    CHECK(ed.undo() && ed.def().parts[1].bolts.size() == 1);  // each tool is one change
    // Settings: set, read back through car.json and the index, defaults take the key out
    ed.set_vehicle_field("year", 1967);
    ed.set_vehicle_field("often", 3);
    ed.set_vehicle_field("value", 1.5f);
    ed.set_vehicle_field("tags", nlohmann::json::array({"truck"}));
    ed.set_vehicle_field("engine", "v8_muscle");
    CHECK(ed.def().year == 1967 && ed.def().often == 3 && ed.def().value == 1.5f && ed.def().tags.size() == 1);
    CHECK(ed.def().engine == "v8_muscle");
    ed.set_vehicle_field("engine", nlohmann::json());
    CHECK(!ed.doc().contains("engine"));
    CHECK(ed.save(root, err));
    gh::CarDef back;
    CHECK(gh::load_cardef(custom, mine.folder, back, err));
    CHECK(back.year == 1967 && back.often == 3 && back.value == 1.5f && back.tags == std::vector<std::string>{"truck"});
    custom.open(root);
    const auto infos = gh::list_cars(custom);
    CHECK(!infos.empty() && infos.front().year == 1967 && infos.front().often == 3 && infos.front().tags.size() == 1);
    // Clamped on load
    CHECK(gh::clamp_value(9) == 2.0f && gh::clamp_value(0.1f) == 0.5f && gh::clamp_value(1.04f) == 1.0f);
    CHECK(gh::clamp_often(-3) == 0 && gh::clamp_often(7) == 3);
    std::filesystem::remove_all(gh::u8path(root).parent_path());
}

TEST(vehicle_often_weights_the_pick_and_tags_fit_sale_days) {
    std::vector<gh::CarInfo> cars(4);
    for (int i = 0; i < 4; ++i) { cars[size_t(i)].id = i; cars[size_t(i)].folder = "c" + std::to_string(i); }
    std::vector<const gh::CarInfo*> pool;
    for (const auto& c : cars) pool.push_back(&c);
    // All "as any other": the old even split, roll for roll
    for (float r : {0.0f, 0.1f, 0.3f, 0.5f, 0.74f, 0.76f, 0.99f})
        CHECK(gh::pick_vehicle(pool, 0.9f, r) == pool[std::min<size_t>(3, size_t(r * 4))]);
    cars[0].often = 0;  // never
    cars[3].often = 3;  // often: twice as likely
    int count[4] = {0, 0, 0, 0};
    for (int i = 0; i < 1000; ++i) ++count[gh::pick_vehicle(pool, 0.9f, (float(i) + 0.5f) / 1000.0f)->id];
    CHECK(count[0] == 0);
    CHECK(count[3] > count[1] + count[1] / 2 && count[1] == count[2]);
    for (auto& c : cars) c.often = 0;  // all never: still something
    CHECK(gh::pick_vehicle(pool, 0.9f, 0.5f) != nullptr);
    CHECK(!gh::sale_day_fits_tagged(gh::SaleDay::trucks, "x", "Plain Thing", {}));
    CHECK(gh::sale_day_fits_tagged(gh::SaleDay::trucks, "x", "Plain Thing", {"truck"}));
    CHECK(!gh::sale_day_fits_tagged(gh::SaleDay::muscle, "x", "Plain Thing", {"truck"}));
    CHECK(gh::sale_day_fits_tagged(gh::SaleDay::muscle, "x", "Plain Thing", {"muscle"}));
    CHECK(gh::sale_day_fits_tagged(gh::SaleDay::muscle, "x", "Old Camaro", {}));
}

TEST(editor_part_descriptions_and_share_files) {
    gh::AssetPack official;
    if (!official.open(assets_dir())) { CHECK(false); return; }
    const auto base = std::filesystem::temp_directory_path() / "gh_editor_test6";
    std::filesystem::remove_all(base);
    const std::string root = gh::u8str(base / "custom"), root2 = gh::u8str(base / "friend" / "custom");
    gh::AssetPack custom;
    gh::CarEditor ed;
    ed.refresh(official, custom);
    gh::EditorCar mustang;
    for (const auto& c : ed.cars()) if (c.id == 4) mustang = c;
    std::string err, folder, file;
    CHECK(ed.open(official, mustang, err));
    CHECK(!ed.export_share(root, gh::u8str(base / "share"), file, err));  // official: no
    CHECK(ed.save_copy(official, root, folder, err));
    CHECK(custom.open(root));
    ed.refresh(official, custom);
    gh::EditorCar mine;
    for (const auto& c : ed.cars()) if (c.custom) mine = c;
    CHECK(ed.open(custom, mine, err));
    // Typing a description in the list: letters, Backspace, keep
    ed.open_about(3);
    CHECK(ed.about_part == 3 && ed.picker_open);
    for (const char* c : {"S", "t", "o", "c", "k", " ", "p", "a", "n", "x"}) ed.find_type(c);
    ed.find_type("\\b");
    CHECK(ed.about_text == "Stock pan");
    CHECK(ed.list_title.find("DESCRIBE") == 0 && ed.list_rows.front() == "Stock pan_");
    ed.set_part_about(ed.about_part, ed.about_text + "  ");
    ed.close_picker();
    CHECK(ed.def().parts[3].about == "Stock pan");
    std::string longer(300, 'a');
    ed.set_part_about(4, longer);
    CHECK(ed.def().parts[4].about.size() == 200);
    ed.set_part_about(4, "");
    CHECK(ed.def().parts[4].about.empty());
    ed.set_vehicle_field("year", 1968);
    CHECK(!ed.export_share(root, gh::u8str(base / "share"), file, err));  // not saved yet
    CHECK(ed.save(root, err));
    CHECK(ed.export_share(root, gh::u8str(base / "share"), file, err));
    CHECK(std::filesystem::exists(gh::u8path(file)));
    CHECK(gh::importable_files(gh::u8str(base / "share")).size() == 1);
    // A friend takes it in: a new vehicle of theirs, same parts, model and settings
    gh::AssetPack none;
    gh::CarEditor fr;
    fr.refresh(official, none);
    std::string got;
    CHECK(fr.import_car(file, root2, got, err));
    gh::AssetPack theirs;
    CHECK(theirs.open(root2));
    gh::CarDef a, b;
    CHECK(gh::load_cardef(custom, mine.folder, a, err));
    CHECK(gh::load_cardef(theirs, got, b, err));
    CHECK(a.parts.size() == b.parts.size() && b.parts[3].about == "Stock pan" && b.year == 1968);
    CHECK(b.id >= 1000 && theirs.exists("cars/" + got + "/" + got + ".gltf"));
    CHECK(gh::list_cars(theirs).size() == 1);
    // Damaged or hostile files are refused
    {
        std::ofstream o(base / "share" / "bad.ghshare");
        o << R"({"gearhead_share":1,"folder":"x","files":{"cars/../../evil.txt":"QUJD","cars/car.json":"e30="}})";
    }
    CHECK(!fr.import_car(gh::u8str(base / "share" / "bad.ghshare"), root2, got, err));
    CHECK(!std::filesystem::exists(base / "friend" / "evil.txt"));
    std::filesystem::remove_all(base);
}

TEST(editor_scores_horsepower_and_unused_art) {
    gh::CarDef d;
    d.folder = "mine";
    gh::PartDef up;
    up.id = 160; up.name = "Fancy Thing"; up.custom = true; up.region = gh::Region::body;
    const gh::PerfGain guess = gh::perf_gain(up);
    up.has_perf = true; up.perf_hp = 0.1f; up.perf_handling = 3; up.perf_looks = 7;
    const gh::PerfGain set = gh::perf_gain(up);
    CHECK(set.hp == 0.1f && set.handling == 3 && set.looks == 7);
    CHECK(guess.looks != 7 || guess.handling != 3);
    const int worked = gh::stock_horsepower(d);
    d.hp = 333;
    CHECK(gh::stock_horsepower(d) == 333 && worked != 333);
    // the kit file keeps the scores and descriptions
    gh::KitDoc k;
    k.car = "mine";
    up.kit = true;
    up.about = "Shiny";
    k.parts.push_back(up);
    gh::KitDoc back;
    std::string err;
    CHECK(gh::kit_from_json(gh::kit_to_json(k), "mine", back, err));
    CHECK(back.parts.size() == 1 && back.parts[0].has_perf && back.parts[0].perf_looks == 7 && back.parts[0].about == "Shiny");
    CHECK(gh::same_part(back.parts[0], up));
    // Unused original art on an official car becomes an upgrade part
    gh::AssetPack official;
    if (!official.open(assets_dir())) return;
    gh::AssetPack none;
    bool tried = false;
    const bool was_kit = gh::parts_kit();
    gh::set_parts_kit(true);
    for (const auto& ci : gh::list_cars(official)) {
        if (ci.id >= 14 || tried) continue;
        gh::CarEditor ed;
        ed.refresh(official, none);
        gh::EditorCar car;
        for (const auto& c : ed.cars()) if (c.folder == ci.folder) car = c;
        if (!ed.open(official, car, err) || !ed.addons()) continue;
        gh::Model m;
        if (!gh::load_model(official, "cars/" + ci.folder + "/" + ci.folder + ".gltf", m, err)) continue;
        if (gh::parts_kit()) gh::add_kit_meshes(official, "cars/" + ci.folder + "/" + ci.folder + ".gltf", m, false);
        ed.set_base_model(m);
        const auto art = ed.unused_art();
        if (std::getenv("GH_LIST_ART")) { std::printf("    %s:", ci.folder.c_str()); for (const auto& a : art) std::printf(" %s", a.c_str()); std::printf("\n"); continue; }
        if (art.empty()) continue;
        tried = true;
        const size_t n = ed.def().parts.size();
        const int idx = ed.promote_art(art[0]);
        CHECK(idx == int(n) && ed.def().parts.size() == n + 1);
        CHECK(ed.def().parts.back().custom && ed.def().parts.back().mesh == art[0] && gh::kit_part_id(ed.def().parts.back().id));
        CHECK(ed.unused_art().size() == art.size() - 1);
        CHECK(ed.promote_art(art[0]) < 0);  // only once
        std::printf("    unused art on %s: %zu (%s made into %s)\n", ci.folder.c_str(), art.size(), art[0].c_str(), ed.def().parts.back().name.c_str());
    }
    gh::set_parts_kit(was_kit);
}
