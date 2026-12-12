// Player overlays for the Enhanced parts kits (Car Editor: add-on parts of official cars set up by hand).
//
// An official car may have a shipped kit (parts/cars/<car>/ in the asset pack, see cardef.h). The player's own
// changes to it live in <userdata>/custom/parts/cars/<car>/ (the "user pack", set_overlay_pack), in the same form
// as the shipped kit: parts.json + parts.gltf/.bin + textures. They are merged AFTER the shipped kit, Enhanced only
// (the same switch as the kit, set_parts_kit):
//   - an overlay part whose id the car already has as a kit part replaces that part (record and stands_for);
//   - a new id (kit ranges 60-99 / 160-199 / 1060-1099) adds a part; official ids are never replaced;
//   - "removed": shipped kit part ids to hide (their meshes are left out too, and every rule naming them is dropped);
//   - "patch": official parts' swap groups / off-first lists SET to these values (not OR'd like the shipped kit's);
//   - parts.gltf nodes replace the car's or the kit's meshes of the same name, or add new ones.
// A save naming a hidden part keeps loading: Auto::set_fitted drops unknown ids and the save keeps them as they were.
// The overlay is per car, shared by every tool that writes it (Car Editor; part library / fit to many).
#pragma once

#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "assets.h"
#include "cardef.h"
#include "model.h"

namespace gh {

struct KitOverlay {
    std::string car;                      // the official car's folder, e.g. "Mustang"
    std::vector<nlohmann::json> parts;    // {"record": [car.json part tags], "stands_for": [ids]}
    std::vector<int> removed;             // shipped kit part ids hidden
    std::vector<nlohmann::json> patch;    // {"id", "mutex"?, "remove_dep"?}: set on official parts
    std::vector<std::string> meshes;      // node names in parts.gltf (load_overlay fills it; save_overlay writes them)
    bool empty() const { return parts.empty() && removed.empty() && patch.empty(); }
    nlohmann::json to_json() const;       // parts.json as written
};
bool overlay_from_json(const nlohmann::json& j, const std::string& car, KitOverlay& out, std::string* error = nullptr);

// Where it lives in the user pack (and in <custom_root>): "parts/cars/<car>/".
std::string overlay_dir(const std::string& car);

// The user pack overlays are read from (<userdata>/custom). nullptr = none. Cars read from that pack itself (the
// player's own cars, ids 1000+) never take an overlay.
void set_overlay_pack(const AssetPack* user);
const AssetPack* overlay_pack();

// Reads <user>/parts/cars/<car>/parts.json (+ the node names of parts.gltf). False if there is none or it's broken.
bool load_overlay(const AssetPack& user, const std::string& car, KitOverlay& out, std::string* error = nullptr);

// Takes parts out of a car and every rule naming them (attach / remove dependencies, stands_for).
void drop_parts(CarDef& def, const std::set<int>& ids);

// Game side (CarDef): merges an overlay into a car already holding its shipped kit.
void merge_kit_overlay(CarDef& def, const KitOverlay& ov);
// load_cardef's hook (kit switched on): the overlay pack's overlay for this official car, if any.
bool apply_kit_overlay(const AssetPack& pack, const std::string& folder, CarDef& def);

// Editor side (car.json form): the same merge on a document with "parts" records. removed_out: the ids hidden
// (their records stay in the document, so the editor can show and restore them).
void merge_kit_overlay(nlohmann::json& doc, const KitOverlay& ov, std::set<int>* removed_out = nullptr);
// The shipped kit merged into car.json form the way apply_parts_kit merges it into a CarDef. kit_ids: ids added.
void merge_shipped_kit(nlohmann::json& doc, const nlohmann::json& kit, std::vector<int>* kit_ids = nullptr);

// load_model's hook (kit switched on): overlay meshes in, hidden parts' meshes out. keep_removed: leave the hidden
// parts' meshes in (the Car Editor shows them to restore). False if there is no overlay.
bool add_overlay_meshes(const AssetPack& pack, const std::string& gltf_rel, Model& out, bool upscaled = false,
                        bool keep_removed = false);

// Writes the overlay to <user_root>/parts/cars/<car>/ (the folder is emptied first). meshes: the model to take
// the nodes named in ov.meshes from (nullptr or no names: no parts.gltf). An empty overlay removes the folder.
// The caller rewrites the user pack's MANIFEST (write_custom_index) and reopens it.
bool save_overlay(const std::string& user_root, const KitOverlay& ov, const Model* meshes, std::string& error);
// Removes the car's overlay ("Reset add-ons"). The caller rewrites the MANIFEST, as for save_overlay.
bool reset_overlay(const std::string& user_root, const std::string& car, std::string& error);

}  // namespace gh
