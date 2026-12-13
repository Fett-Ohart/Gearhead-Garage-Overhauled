// Parts kits and the player's overlay, in one place (Enhanced only).
//
//   shipped kit    <pack>/parts/cars/<car>/parts.json + parts.gltf      (tools/parts/make_kit.py, read only)
//   player overlay <userdata>/custom/parts/cars/<car>/parts.json + parts.gltf   (written by the game)
//
// Both use the kit format (docs/formats.md "Parts kits" / "Player overlay"). The overlay is merged AFTER the shipped
// kit: an overlay part with the id of a kit part replaces it (record and mesh), "removed" hides shipped kit parts
// (their meshes too, and their ids leave every rule), patches are OR'd in like the kit's (a patch marked "set" gives
// the official part's values outright: the Car Editor's undoing of a swap). Official car.json parts are never
// replaced or hidden. Cars read from the overlay pack itself (the player's own cars) never take an overlay.
// load_cardef does the merging by itself while the kit is switched on (set_parts_kit) and an overlay pack is set
// (set_overlay_pack); load_model adds the meshes. Original: neither kit nor overlay.
//
// Every tool that writes an overlay (Model Creator FIT CARS, Car Editor add-on parts) loads, changes and saves it
// through the same calls, so one never wipes the other's entries:
//   PlayerOverlay o;  open_overlay(custom_root, "Mustang", o);
//   overlay_put(o, part, meshes, patches);   // add or replace by id
//   overlay_remove(o, id);     // an overlay part goes; a shipped kit part's id goes into "removed"
//   overlay_take_out(o, id);   // a shipped kit part hidden, the player's changes to it dropped
//   overlay_restore(o, id);    // a hidden shipped kit part back
//   save_overlay(custom_root, o, error);     // reset_overlay: back to the shipped kit
#pragma once

#include <set>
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
    bool set = false;  // mutex and remove_dep REPLACE the part's own (overlay only: the Car Editor's changes)
};

// One kit file (parts.json): a car's shipped kit or the player's overlay.
struct KitDoc {
    std::string car;
    std::string about;
    std::vector<PartDef> parts;      // records in car.json form; stands_for kept in PartDef
    std::vector<KitPatch> patches;
    std::vector<int> removed;        // overlay only: shipped kit parts it hides
    std::vector<std::string> interior;  // meshes on the Workshop's INTERIOR tab (kit parts or the car's own), merged into CarDef::interior
    const PartDef* part(int id) const;
};

std::string kit_folder(const std::string& car);  // "parts/cars/<car>/"
nlohmann::json part_record(const PartDef& p);    // the record list (tags 300-313) of one part
nlohmann::json kit_to_json(const KitDoc& doc);
bool kit_from_json(const nlohmann::json& j, const std::string& car, KitDoc& out, std::string& error);
// Merges with an existing patch of the same id: OR'd / appended; a "set" patch replaces it (and stays "set").
void add_patch(std::vector<KitPatch>& patches, const KitPatch& p);
// Same record (every field part_record writes) and the same stands_for.
bool same_part(const PartDef& a, const PartDef& b);

// Reading. False when the car has none (or it can't be read; then error says why).
bool load_shipped_kit(const AssetPack& pack, const std::string& car, KitDoc& out, std::string* error = nullptr);
bool load_overlay(const AssetPack& custom, const std::string& car, KitDoc& out, std::string* error = nullptr);

// Merging into a car's parts. merge_kit: shipped kit (parts whose id the car has are skipped, ids outside the kit
// ranges skipped). merge_overlay: replaces kit parts with the same id, hides "removed" kit parts, skips ids of
// official parts. Both mark their parts kit = true and apply their patches (known ids only). keep_removed: the
// "removed" kit parts stay (the Car Editor shows them to restore; live_def drops them).
void merge_kit(CarDef& def, const KitDoc& kit);
void merge_overlay(CarDef& def, const KitDoc& overlay, bool keep_removed = false);
// Takes kit parts out of a car, with every rule naming them (attach / remove dependencies, stands_for).
void drop_kit_parts(CarDef& def, const std::set<int>& ids);

// The game's switch: the pack holding the player's overlays (<userdata>/custom), nullptr = none (Original).
void set_overlay_pack(const AssetPack* custom);
const AssetPack* overlay_pack();
// False for a car read from the overlay pack itself (the player's own cars: the Car Editor changes them directly).
bool takes_overlay(const AssetPack& car_pack, const AssetPack& custom);
// Merges <custom>/parts/cars/<car>/parts.json into def. False if there is none.
bool apply_overlay(const AssetPack& custom, const std::string& car, CarDef& def);
// The merged view whatever the switches say: official parts, then the shipped kit, then the overlay (custom may be
// nullptr; never for the player's own cars). This is what fitting and editing work against.
bool load_merged_cardef(const AssetPack& pack, const AssetPack* custom, const std::string& car, CarDef& out,
                        std::string& error);

// Meshes. add_overlay_meshes appends <custom>/parts/cars/<car>/parts.gltf to a car model loaded with its kit (once,
// from load_model): nodes the overlay replaces (same node name) and the meshes of "removed" kit parts are taken out
// first, wherever they are (a kit part may use the car's own unused art), but never an official part's mesh;
// aftermarket overlay parts start hidden like the car's own. pack: the car's own pack (car.json, shipped kit).
// keep_removed: removed parts' meshes stay (the Car Editor shows them to restore). False without an overlay.
bool add_overlay_meshes(const AssetPack& pack, const AssetPack& custom, const std::string& gltf_rel, Model& out,
                        bool upscaled = false, bool keep_removed = false);
// A loaded model (car space) as meshes to write again, one per draw part, keeping colours, pictures, paint, rubber.
// only: just these nodes.
ImportedModel model_to_meshes(const Model& m, const std::set<std::string>* only = nullptr);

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
// Hides a shipped kit part: listed in "removed", and the player's own version of it (same id) dropped with its meshes.
void overlay_take_out(PlayerOverlay& o, int id);
// Un-hides a shipped kit part again.
void overlay_restore(PlayerOverlay& o, int id);
// Writes parts.json + parts.gltf/.bin + pictures (or deletes the folder when the overlay is empty) and refreshes the
// custom pack's MANIFEST so it opens.
bool save_overlay(const std::string& custom_root, const PlayerOverlay& o, std::string& error);
// Back to the shipped kit: the car's overlay files go (the player's mounts.json stays), MANIFEST refreshed.
bool reset_overlay(const std::string& custom_root, const std::string& car, std::string& error);

}  // namespace gh
