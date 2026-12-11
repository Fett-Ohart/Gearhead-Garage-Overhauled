#include "editor.h"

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
