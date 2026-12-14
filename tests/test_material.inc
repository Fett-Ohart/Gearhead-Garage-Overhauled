#include "material.h"
#include <filesystem>
#include <fstream>

TEST(material_names_round_trip) {
    for (int i = 0; i < gh::kMaterialKinds; ++i) {
        gh::Material m;
        CHECK(gh::material_from_name(gh::material_name(gh::Material(i)), m) && int(m) == i);
        CHECK(std::string(gh::material_label(gh::Material(i))).size() > 2);
    }
    gh::Material m;
    CHECK(gh::material_from_name("Chrome", m) && m == gh::Material::chrome);
    CHECK(gh::material_from_name("tire", m) && m == gh::Material::rubber);
    CHECK(gh::material_from_name("window", m) && m == gh::Material::glass);
    CHECK(!gh::material_from_name("auto", m));
    CHECK(!gh::material_from_name("", m));
    CHECK(!gh::material_from_name("velvet", m));
}

TEST(material_guesses) {
    auto part = [](const char* node, const char* mat, float r, float g, float b, int tex = -1) {
        gh::DrawPart p;
        p.node = node; p.material = mat; p.texture = tex;
        p.color[0] = r; p.color[1] = g; p.color[2] = b;
        return p;
    };
    gh::DrawPart p = part("$hood", "MultiMatPaint", 1, 0.2f, 0.2f);
    p.paint = true;
    CHECK(gh::guess_material(p) == gh::Material::paint);
    CHECK(gh::guess_material(part("$fwindow", "windows", 0.59f, 0.86f, 0.86f)) == gh::Material::glass);
    CHECK(gh::guess_material(part("$fwindowt", "tinted windows", 0, 0, 0)) == gh::Material::glass);
    CHECK(gh::guess_material(part("$roof02", "Material #57", 0.588f, 0.863f, 0.863f)) == gh::Material::glass);  // the original's window color
    CHECK(gh::guess_material(part("Windshield", "Windshield", 0.2f, 0.25f, 0.3f)) == gh::Material::glass);
    CHECK(gh::guess_material(part("^flwheel", "Material #761", 0.22f, 0.22f, 0.22f)) == gh::Material::rubber);
    CHECK(gh::guess_material(part("^flwheel", "Material #751", 1, 1, 1, 0)) == gh::Material::metal);
    CHECK(gh::guess_material(part("Trunk Chrome", "Trunk Chrome", 0.85f, 0.85f, 0.87f)) == gh::Material::chrome);
    CHECK(gh::guess_material(part("Left Headlight", "Left Headlight", 1, 1, 0.9f)) == gh::Material::glow);
    CHECK(gh::guess_material(part("^lmuffler", "Material #5", 0.31f, 0.31f, 0.31f)) == gh::Material::metal);
    CHECK(gh::guess_material(part("#block", "Bug", 0.53f, 0.62f, 0.43f)) == gh::Material::plain);  // a colored engine part
    CHECK(gh::guess_material(part("$seats", "Material #15", 0.53f, 0.53f, 0.53f)) == gh::Material::plain);
    // the sweep's fixes: wheel styles, lamps by name, pale soft things, polished bodies, dull appliance doors
    CHECK(gh::guess_material(part("^flrim_wire", "^flrim_wire", 0.8f, 0.8f, 0.8f)) == gh::Material::chrome);
    CHECK(gh::guess_material(part("^flrim_mag", "^flrim_mag", 0.6f, 0.6f, 0.6f)) == gh::Material::metal);
    CHECK(gh::guess_material(part("^Left Front Sport Wheel", "Left Front Sport Wheel", 0.2f, 0.2f, 0.2f)) == gh::Material::metal);
    CHECK(gh::guess_material(part("$Marker Lights", "Left Rear Marker Light", 0.9f, 0.3f, 0.1f)) == gh::Material::glow);
    CHECK(gh::guess_material(part("$Headlights", "Left Headlight Seam", 0.09f, 0.09f, 0.1f)) == gh::Material::plastic);
    CHECK(gh::guess_material(part("$acc_fog_lamps", "$acc_fog_lamps", 0.07f, 0.07f, 0.08f)) == gh::Material::plastic);
    CHECK(gh::guess_material(part("$acc_fog_lamps", "$acc_fog_lamps", 1.0f, 0.86f, 0.36f)) == gh::Material::glow);
    CHECK(gh::guess_material(part("$acc_window_louvers", "$acc_window_louvers", 0.07f, 0.07f, 0.08f)) != gh::Material::glass);
    CHECK(gh::guess_material(part("$acc_sport_wheel", "$acc_sport_wheel", 0.07f, 0.07f, 0.08f)) != gh::Material::rubber);
    CHECK(gh::guess_material(part("$Light Bar", "Light Bar Housing", 0.1f, 0.1f, 0.1f)) != gh::Material::glow);
    CHECK(gh::guess_material(part("$Fuzzy Dice", "Dice String", 0.9f, 0.9f, 0.9f)) == gh::Material::plain);
    CHECK(gh::guess_material(part("$Bed", "Pillow", 0.9f, 0.9f, 0.9f)) == gh::Material::plain);
    CHECK(gh::guess_material(part("$Shell", "Upper Shell", 0.8f, 0.81f, 0.84f)) == gh::Material::chrome);
    CHECK(gh::guess_material(part("#Air Filter", "Air Filter", 0.85f, 0.85f, 0.85f)) == gh::Material::metal);
    CHECK(gh::guess_material(part("$Water Heater", "Water Heater Door", 0.85f, 0.85f, 0.85f)) == gh::Material::metal);
    CHECK(gh::guess_material(part("$Polished Fuel Tank", "Left Polished Fuel Tank", 0.6f, 0.6f, 0.6f, 0)) == gh::Material::chrome);
    gh::DrawPart rub = part("hose", "Rubber", 0.1f, 0.1f, 0.1f);
    rub.rubber = true;
    CHECK(gh::guess_material(rub) == gh::Material::rubber);
    gh::DrawPart tagged = part("$fwindow", "windows", 0.59f, 0.86f, 0.86f);
    tagged.material_tag = int(gh::Material::chrome);  // the model file's own tag wins
    CHECK(gh::part_material(tagged) == gh::Material::chrome);
    tagged.material_tag = 99;  // out of range: guessed
    CHECK(gh::part_material(tagged) == gh::Material::glass);
}

TEST(material_official_cars) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    // every official car has glass, tires and paint, and no paint part is guessed as anything else
    for (const char* car : {"Mustang", "tbird", "torino", "f150", "bronco"}) {
        gh::Model m; std::string err;
        const std::string rel = std::string("cars/") + car + "/" + car + ".gltf";
        if (!gh::load_original_model(p, rel, m, err)) { CHECK(false); continue; }
        int glass = 0, rubber = 0, paint = 0;
        for (const auto& part : m.parts) {
            const gh::Material t = gh::part_material(part);
            glass += t == gh::Material::glass;
            rubber += t == gh::Material::rubber;
            paint += t == gh::Material::paint;
            if (part.paint) CHECK(t == gh::Material::paint);
        }
        if (glass == 0 || rubber == 0 || paint == 0) std::printf("  %s: glass %d rubber %d paint %d\n", car, glass, rubber, paint);
        CHECK(glass > 0 && rubber > 0 && paint > 0);
    }
}

TEST(material_tag_from_model_file) {
    // a model file's glTF material extras {"gh_material": ...} becomes the part's tag
    const std::string dir = (std::filesystem::temp_directory_path() / "gh_material_test").string();
    std::filesystem::create_directories(dir + "/cars/t");
    const float tri[9] = {0, 0, 0, 1, 0, 0, 0, 1, 0};
    std::ofstream(dir + "/cars/t/t.bin", std::ios::binary).write(reinterpret_cast<const char*>(tri), sizeof tri);
    std::ofstream(dir + "/cars/t/t.gltf") << R"({"asset":{"version":"2.0"},"scenes":[{"nodes":[0,1]}],"scene":0,
      "nodes":[{"name":"$a","mesh":0},{"name":"$b","mesh":1}],
      "meshes":[{"primitives":[{"attributes":{"POSITION":0},"material":0}]},{"primitives":[{"attributes":{"POSITION":0},"material":1}]}],
      "materials":[{"name":"A","extras":{"gh_material":"chrome"}},{"name":"B","extras":{"gh_material":"nonsense"}}],
      "accessors":[{"bufferView":0,"componentType":5126,"count":3,"type":"VEC3","min":[0,0,0],"max":[1,1,0]}],
      "bufferViews":[{"buffer":0,"byteLength":36}],
      "buffers":[{"byteLength":36,"uri":"t.bin"}]})";
    std::ofstream(dir + "/MANIFEST.txt") << std::string(64, '0') << "  cars/t/t.gltf\n" << std::string(64, '0') << "  cars/t/t.bin\n";
    gh::AssetPack p;
    gh::Model m; std::string err;
    const bool opened = p.open(dir);
    const bool ok = opened && gh::load_original_model(p, "cars/t/t.gltf", m, err);
    if (!ok) std::printf("  material test model: %s\n", err.c_str());
    CHECK(ok && m.parts.size() == 2);
    if (ok && m.parts.size() == 2) {
        CHECK(m.parts[0].material_tag == int(gh::Material::chrome) && m.parts[0].material == "A");
        CHECK(m.parts[1].material_tag == -1);
    }
    std::error_code ec;
    std::filesystem::remove_all(dir, ec);
}
