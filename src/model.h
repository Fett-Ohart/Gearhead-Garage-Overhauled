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

struct DrawPart {
    std::string node;            // mesh node name ($ body, # engine, ^ chassis ...)
    uint32_t first = 0, count = 0;  // vertex range
    int texture = -1;            // index into Model::textures, or -1
    float color[4] = {0.7f, 0.7f, 0.7f, 1};
    bool paint = false;          // "MultiMatPaint": the player's paint colour
    bool photo_model = false;    // node "model": the figure/backdrop shown only with "Model in Photo"
    bool open_state = false;     // "Open Hood", "Open L Door"...: the opened copy of a panel, hidden normally
    bool rubber = false;         // a remodel's tyre (dark, plain, on a wheel node): drawn matte, no highlight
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

// Remodelled official cars (Model Creator, Enhanced only): while a pack is set, load_model takes
// "cars/<car>/<car>.gltf" from that pack's "hd/cars/<car>/<car>.gltf" when it has one. nullptr = off.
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
