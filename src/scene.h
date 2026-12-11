// A 3D backdrop from Scenes.dat (converted by tools/convert_3ds.py): its model plus the helper
// markers placed in it (car parking slots car_01.., camera focus, ...).
#pragma once
#include <string>
#include <vector>

#include "assets.h"
#include "math3d.h"
#include "model.h"

namespace gh {

struct SceneMarker {
    std::string name;
    Vec3 min, max, center;
};

// A camera saved in the scene (the view the original uses there).
struct SceneCamera {
    std::string name;
    Vec3 position, target;
};

struct Scene {
    std::string name;
    Model model;
    std::vector<SceneMarker> markers;
    std::vector<SceneCamera> cameras;
    const SceneMarker* marker(const std::string& name) const;
    // Parking slots car_01, car_02, ... in order.
    std::vector<const SceneMarker*> car_slots() const;
    // Height of the highest surface at (x, z) that is at or below `below`; `fallback` if there is none.
    float ground_height(float x, float z, float below, float fallback) const;
};

// Loads scenes/<name>/<name>.gltf and scene.json.
bool load_scene(const AssetPack& pack, const std::string& name, Scene& out, std::string& error, bool upscaled = false);

}  // namespace gh
