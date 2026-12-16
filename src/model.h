// A 3D model loaded from the asset pack's glTF files (made by tools/convert_car.py), ready to draw.
// Node transforms are applied at load time, so every vertex is in model space.
#pragma once
#include <string>
#include <utility>
#include <vector>

#include "assets.h"
#include "math3d.h"

namespace gh {

struct Vertex {
    float pos[3], normal[3], uv[2];
};

// A moving part (A5, Model Creator): the whole mesh node turns about an axis through a pivot (hinge) and/or slides,
// all of it when fully open. car.json "moves": [{"node", "pivot", "axis", "angle" (radians), "slide"}].
struct NodeMove {
    std::string node;
    Vec3 pivot{0, 0, 0}, axis{0, 0, 1};
    float angle = 0;
    Vec3 slide{0, 0, 0};
};
Mat4 node_move_matrix(const NodeMove& m, float open);  // open 0 (shut) .. 1 (fully open), in car space
std::vector<NodeMove> node_moves_from_json(const nlohmann::json& j);  // car.json "moves" (bad entries left out)

struct DrawPart {
    std::string node;            // mesh node name ($ body, # engine, ^ chassis ...)
    uint32_t first = 0, count = 0;  // vertex range
    int texture = -1;            // index into Model::textures, or -1
    float color[4] = {0.7f, 0.7f, 0.7f, 1};
    bool paint = false;          // "MultiMatPaint": the player's paint color
    bool photo_model = false;    // node "model": the figure/backdrop shown only with "Model in Photo"
    bool open_state = false;     // "Open Hood", "Open L Door"...: the opened copy of a panel, hidden normally
    bool glow = false;           // a bulb or lamp lens: shines in its own color at night (Enhanced outdoor scenes)
    bool rubber = false;         // a remodel's tire (dark, plain, on a wheel node): drawn matte, no highlight
    std::string material;        // the model file's material name ("MultiMatPaint", "Rubber", "Glass" ...)
    int material_tag = -1;       // Enhanced look 3 material set in the model file (src/material.h Material), -1 = guess
    Vec3 pivot;                  // the node's own origin and z axis in car space (spinning engine parts turn
    Vec3 axis{0, 0, 1};          // around them, like the original's 0.628 rad steps about the part's z)
};

struct Model {
    std::string name;
    std::vector<Vertex> vertices;
    std::vector<DrawPart> parts;
    std::vector<Image> textures;
    Vec3 min{1e30f, 1e30f, 1e30f}, max{-1e30f, -1e30f, -1e30f};
    Vec3 center() const { return (min + max) * 0.5f; }
    float radius() const { return length(max - min) * 0.5f; }
};

// Loads e.g. "cars/Mustang/Mustang.gltf". Returns false and sets error on failure.
// upscaled: take each texture from hd/<path> when the pack has an upscaled copy.
bool load_model(const AssetPack& pack, const std::string& gltf_rel, Model& out, std::string& error,
                bool upscaled = false);

// Remodeled official cars (Model Creator, Enhanced only): while a pack is set, load_model takes
// "cars/<car>/<car>.gltf" from that pack's "hd/cars/<car>/<car>.gltf" when it has one. nullptr = off.
// The vehicle's own shapes as load_model would draw them (its Enhanced remodel if there is one), with no pictures
// decoded and no kit or auto parts: for placing parts made at load (autoparts.h block heater).
bool load_model_geometry(const AssetPack& pack, const std::string& gltf_rel, Model& out);
void set_remodel_pack(const AssetPack* pack);
const AssetPack* remodel_pack();
// Enhanced only: where the remodel of an official car file lives (cars/<car>/...), if there is one: the
// player's own in the remodel pack's hd/ first, then the one shipped in <pack>/remodel/. {nullptr, ""} if none.
std::pair<const AssetPack*, std::string> remodel_file(const AssetPack& pack, const std::string& rel);
// Enhanced parts kit (set_parts_kit): appends the meshes of parts/cars/<car>/parts.gltf to a loaded car model.
// load_model does this itself while the kit is on. False if the car has no kit.
bool add_kit_meshes(const AssetPack& pack, const std::string& gltf_rel, Model& out, bool upscaled = false);
// The car's own model, never a remodel (the Model Creator opens it to remodel).
bool load_original_model(const AssetPack& pack, const std::string& gltf_rel, Model& out, std::string& error,
                         bool upscaled = false);

}  // namespace gh
