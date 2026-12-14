// Bringing cars made elsewhere into the car editor (phase 7.4): SpecEd cars (.spec + .3ds, the original's own
// car maker), 3D Studio .3ds models, Blender exports (.gltf / .glb) and .obj files. Each import becomes a new car
// of the player's in <userdata>/custom/cars/<folder>/, written the same way as the converted official cars.
#pragma once

#include <cstdint>
#include <map>
#include <string>
#include <vector>

#include "assets.h"
#include "math3d.h"
#include "model.h"

namespace gh {

struct ImportMaterial {
    std::string name;
    float color[4] = {0.7f, 0.7f, 0.7f, 1};
    Image image;          // empty = no texture
    bool paint = false;   // the player's paint color (MultiMatPaint in the original)
    std::string image_key;  // materials with the same key share one picture file (written once)
    std::string tag;        // Model Creator F1: extras "gh_material" (the Enhanced renderer's material), "" = its guess
    std::string lamp;       // Model Creator F2: extras "gh_lamp" (head, tail, brake, marker, reverse)
};
struct ImportMesh {       // one piece of the model with one material; several may share a name
    std::string name;
    std::vector<Vertex> verts;  // triangle corners in car space
    int material = -1;
};
struct ImportedModel {
    std::vector<ImportMaterial> materials;
    std::vector<ImportMesh> meshes;
    std::vector<std::pair<std::string, Vec3>> bolts;  // "bolt..." objects: the piece they are linked to, and where
    std::map<std::string, Vec3> axes;                 // a piece's own z axis (spinning engine parts turn about it)
    std::map<std::string, Vec3> pivots;               // a piece's own origin (default: the middle of its box)
    bool game_units = false;  // already in the game's size and axes (3ds from SpecEd); otherwise fitted to size
};

struct SpecPart {
    int id = -1;
    std::string name, mesh;
    bool custom = false;
    int region = 1;  // 1 engine, 2 body, 3 running gear
    float cost_min = 10, cost_max = 100;
    std::vector<int> attach, remove;
    uint64_t mutex = 0;
    int special = 0;
    bool vic = false;
};
struct SpecFile {
    std::string name, model_file;
    int id = -1, min_skill = 0;
    std::vector<SpecPart> parts;
    std::string engine;  // Enhanced engine sound type for car.json ("" = none)
    std::string kind;    // "bike": car.json "kind" (and the custom index); anything else is a car
    bool upright = false;  // bikes: car.json "upright" (stands on its own wheels)
    nlohmann::json extra = nlohmann::json::object();  // more car.json fields (wheels, the editor's vehicle settings)
};

// A .png / .jpg / .bmp / .tga file as an image (empty if it can't be read).
Image read_image_file(const std::string& path);

bool parse_spec(const std::string& text, SpecFile& out, std::string& error);
bool import_3ds(const std::string& path, ImportedModel& out, std::string& error);
bool import_gltf(const std::string& path, ImportedModel& out, std::string& error);  // .gltf or .glb
bool import_obj(const std::string& path, ImportedModel& out, std::string& error);

// Turns and scales a model from another program to the game's: longest side along x, about the size of the
// original Mustang, centered, standing on the ground.
void fit_to_game(ImportedModel& m);

// Parts for a model without a spec: one per piece (not "model", bolts or #0/$0/^0 frames). The first letter
// picks the tab like SpecEd's names: # engine, ^ running gear, anything else body.
SpecFile spec_from_model(const ImportedModel& m, const std::string& name);

// Writes the car folder: <folder>.gltf + .bin, texNN.png, car.json. Bolts go to the parts whose piece they link to.
bool write_imported_car(const ImportedModel& m, const SpecFile& spec, int id, const std::string& custom_root,
                        const std::string& folder, std::string& error);

// Just the model: <dir>/<folder>.gltf + .bin and texNN.png (one node per piece name).
bool write_car_model(const ImportedModel& m, const std::string& dir, const std::string& folder,
                     const std::string& scene_name, std::string& error);

// Files in dir that can be imported (.spec, .3ds, .gltf, .glb, .obj), sorted; a .3ds named by a .spec beside it
// is left out (importing the .spec brings it in).
std::vector<std::string> importable_files(const std::string& dir);

// Reads any of those files into model + spec (the spec made from the model when there is none).
bool load_import(const std::string& path, ImportedModel& model, SpecFile& spec, std::string& error);

}  // namespace gh
