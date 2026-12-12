// Parts kits and the player's overlay, in one place (Enhanced only).
//
//   shipped kit    <pack>/parts/cars/<car>/parts.json + parts.gltf      (tools/parts/make_kit.py, read only)
//   player overlay <userdata>/custom/parts/cars/<car>/parts.json + parts.gltf   (written by the game)
//
// Both use the kit format (docs/formats.md "Parts kits"). The overlay is merged AFTER the shipped kit: an overlay
// part with the id of a shipped kit part replaces it, "removed" hides shipped kit parts, patches are OR'd in like
// the kit's. Official car.json parts are never replaced or hidden. load_cardef does the merging by itself while the
// kit is switched on (set_parts_kit) and an overlay pack is set (set_overlay_pack); load_model adds the meshes.
//
// Editing an overlay (Model Creator "fit to cars", Car Editor changes to kit parts on official cars):
//   PlayerOverlay o;  open_overlay(custom_root, "Mustang", o);
//   overlay_put(o, part, meshes, stands_for, patches);   // add or replace by id
//   overlay_remove(o, id);   // an overlay part goes; a shipped kit part's id goes into "removed"
//   save_overlay(custom_root, o, error);
#pragma once

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "assets.h"
#include "cardef.h"
#include "import.h"
#include "model.h"

namespace gh {

// A change to an official (or kit) part of the car: mutex bits OR'd in, parts that must come off first appended.
struct KitPatch {
    int id = -1;
    uint32_t mutex = 0;
    std::vector<int> remove_dep;
    int amea = -1;  // -1 leave as is, 0 / 1 set
};

// One kit file (parts.json): a car's shipped kit or the player's overlay.
struct KitDoc {
    std::string car;
    std::string about;
    std::vector<PartDef> parts;      // records in car.json form; stands_for kept in PartDef
    std::vector<KitPatch> patches;
    std::vector<int> removed;        // overlay only: shipped kit parts it hides
    const PartDef* part(int id) const;
};

std::string kit_folder(const std::string& car);  // "parts/cars/<car>/"
nlohmann::json part_record(const PartDef& p);    // the record list (tags 300-313) of one part
nlohmann::json kit_to_json(const KitDoc& doc);
bool kit_from_json(const nlohmann::json& j, const std::string& car, KitDoc& out, std::string& error);
void add_patch(std::vector<KitPatch>& patches, const KitPatch& p);  // merges with an existing patch of the same id

// Reading. False when the car has none (or it can't be read; then error says why).
bool load_shipped_kit(const AssetPack& pack, const std::string& car, KitDoc& out, std::string* error = nullptr);
bool load_overlay(const AssetPack& custom, const std::string& car, KitDoc& out, std::string* error = nullptr);

// Merging into a car's parts. merge_kit: shipped kit (parts whose id the car has are skipped, ids outside the kit
// ranges skipped). merge_overlay: replaces kit parts with the same id, hides "removed" kit parts, skips ids of
// official parts. Both mark their parts kit = true and apply their patches (known ids only).
void merge_kit(CarDef& def, const KitDoc& kit);
void merge_overlay(CarDef& def, const KitDoc& overlay);

// The game's switch: the pack holding the player's overlays (<userdata>/custom), nullptr = none (Original).
void set_overlay_pack(const AssetPack* custom);
const AssetPack* overlay_pack();
// Merges <custom>/parts/cars/<car>/parts.json into def. False if there is none.
bool apply_overlay(const AssetPack& custom, const std::string& car, CarDef& def);
// The merged view whatever the switches say: official parts, then the shipped kit, then the overlay (custom may be
// nullptr). This is what fitting and editing work against.
bool load_merged_cardef(const AssetPack& pack, const AssetPack* custom, const std::string& car, CarDef& out,
                        std::string& error);

// Meshes. add_overlay_meshes appends <custom>/parts/cars/<car>/parts.gltf to a car model loaded with its kit:
// shipped kit nodes the overlay replaces (same node name) or removes are taken out first; aftermarket overlay parts
// start hidden like the car's own. kit_first: the model's first part from the shipped kit (out.parts.size() before
// add_kit_meshes), so official nodes are never taken out. pack: the car's own pack (its shipped kit).
bool add_overlay_meshes(const AssetPack& pack, const AssetPack& custom, const std::string& gltf_rel, Model& out,
                        size_t kit_first, bool upscaled = false);
// A loaded model (car space) as meshes to write again, one per draw part, keeping colours, pictures, paint, rubber.
ImportedModel model_to_meshes(const Model& m);

// A player's overlay being edited: its parts file and every mesh it draws (car space).
struct PlayerOverlay {
    KitDoc doc;
    ImportedModel meshes;
};
// Reads <custom_root>/parts/cars/<car>/ (an empty overlay when there is none yet; false only if it can't be read).
bool open_overlay(const std::string& custom_root, const std::string& car, PlayerOverlay& out, std::string* error = nullptr);
// Adds the part or replaces the overlay part with its id (its old meshes go); meshes are named part.mesh.
// A part with the id of a shipped kit part replaces that kit part in the game. Patches are merged in.
void overlay_put(PlayerOverlay& o, const PartDef& part, const ImportedModel& meshes, const std::vector<KitPatch>& patches = {});
// Takes a part out: an overlay part is dropped (with its meshes and the patches naming it); any other id (a shipped
// kit part) is listed in "removed".
void overlay_remove(PlayerOverlay& o, int id);
// Un-hides a shipped kit part again.
void overlay_restore(PlayerOverlay& o, int id);
// Writes parts.json + parts.gltf/.bin + pictures (or deletes the folder when the overlay is empty) and refreshes the
// custom pack's MANIFEST so it opens.
bool save_overlay(const std::string& custom_root, const PlayerOverlay& o, std::string& error);

}  // namespace gh
