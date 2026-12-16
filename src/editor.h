// The car editor (phase 7): open any car, look at its parts, save your own copy to change.
// Your own cars live in <userdata>/custom/, laid out like the asset pack (cars/<folder>/..., hd/cars/<folder>/...,
// cars/index.json, MANIFEST.txt) so the same loaders read them. The official cars are never changed.
#pragma once

#include <SDL3/SDL.h>

#include <array>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "assets.h"
#include "cardef.h"
#include "kit.h"
#include "model.h"

namespace gh {

// New Design: the editors' pages in warm paper and brass instead of white and blue (off = the classic look)
void editor_warm_look(bool on);

class Draw2D;
struct Fonts;

struct EditorCar {
    std::string folder, name;
    int id = -1;
    bool custom = false;  // one of the player's own (in userdata/custom)
};

// First id at or above 1000 that no car uses (ids below 1000 are kept for official cars, SpecEd's rule).
int free_custom_id(const std::vector<EditorCar>& cars);
// "My Car!" -> "my_car"; empty or clashing names get a number. taken: folders already used.
std::string custom_folder_name(const std::string& name, const std::vector<std::string>& taken);
// Rewrites <custom_root>/cars/index.json and MANIFEST.txt from the car folders there.
bool write_custom_index(const std::string& custom_root, std::string& error);

struct OfficialStats;

// Where an add-on part sits, relative to its mesh as loaded: moved (units), turned (degrees about x, y, z through the
// middle of its box, z first) and sized (factor per axis, about the same middle).
struct PartPlace {
    std::array<float, 3> move{0, 0, 0}, turn{0, 0, 0}, size{1, 1, 1};
    bool identity() const;
    Mat4 matrix(Vec3 pivot) const;
    Mat4 inverse(Vec3 pivot) const;
};
// "Stock car 49 parts, 77 bolts (official 32-49 parts, 30-73 bolts): jobs as long as theirs." (stock parts only)
std::string job_length_report(const CarDef& def, const OfficialStats& s);
// Take-apart check (C2): strips the stock car part by part as a player would, then builds it back. Each problem has
// the part's index in def.parts (-1: the whole car). Empty: every stock part comes off and goes back on.
struct TakeApartIssue { int part = -1; std::string text; };
std::vector<TakeApartIssue> take_apart_check(const CarDef& def);

class CarEditor {
public:
    // Screen layout (640x480).
    static constexpr SDL_Rect kView{10, 44, 400, 250};    // 3D view
    static constexpr SDL_Rect kList{420, 44, 210, 394};   // the car's parts
    static constexpr SDL_Rect kInfo{10, 300, 400, 138};   // the car and the chosen part (fields to change them)
    static constexpr SDL_Rect kPicker{120, 60, 400, 330}; // Open Car list
    static constexpr int kRowH = 13, kHeaderH = 16;

    // Lists the official cars and the player's own (custom may be an unopened pack).
    void refresh(const AssetPack& official, const AssetPack& custom);
    const std::vector<EditorCar>& cars() const { return cars_; }

    // Loads a car's definition (its car.json as is, and the parts read from it). An official car opened while the
    // parts kit is on (Enhanced) also brings its add-on parts: the shipped kit (parts/cars/<car>/ in from) and the
    // player's overlay (overlay_pack()); those can be changed, the official parts stay read only.
    bool open(const AssetPack& from, const EditorCar& car, std::string& error);
    bool has_car() const { return has_car_; }
    const EditorCar& car() const { return car_; }
    const CarDef& def() const { return def_; }
    const nlohmann::json& doc() const { return doc_; }

    // Copies the open car into custom_root as a new car of the player's (new id, name "<name> Copy"), then
    // rewrites the custom index. out_folder: the new car's folder.
    bool save_copy(const AssetPack& from, const std::string& custom_root, std::string& out_folder, std::string& error);

    // Parts list.
    int selected = -1;  // index into def().parts, -1 = none
    int scroll = 0;     // first row shown
    int rows_shown() const { return (kList.h - kHeaderH - 4) / kRowH; }
    int row_at(float x, float y) const;  // part index under the point, or -1
    void scroll_by(int rows);
    void select(int part);               // also scrolls it into view
    void select_mesh(const std::string& mesh);

    // Open Car list (drawn over the screen while open).
    bool picker_open = false;
    int picker_scroll = 0;
    int picker_rows() const { return (kPicker.h - kHeaderH - 30) / kRowH; }
    int picker_at(float x, float y) const;  // index into cars(), or -1; -2 = the list's Close button
    void picker_scroll_by(int rows);
    // The same list in import mode: files in the import folder (<userdata>/import) instead of cars.
    bool picker_import = false;
    std::string import_dir;
    std::vector<std::string> import_files;
    int picker_count() const {
        return int(!list_rows.empty() ? list_rows.size() : picker_import ? import_files.size() : cars_.size());
    }
    // A plain list in the picker (TOOLS and its sub-lists): rows shown, an id per row the game acts on
    // ("editortool:<id>"), and the header. Empty list_rows: the Open Car / Import list as before.
    std::vector<std::string> list_rows, list_ids;
    std::string list_title;
    void open_list(std::string title, std::vector<std::string> rows, std::vector<std::string> ids);
    void close_picker() { picker_open = false; list_rows.clear(); list_ids.clear(); picker_find.clear(); about_part = -1; }
    // Part descriptions (C6): open_about shows the part's text in the list for typing (letters add, Backspace takes
    // off, Enter or "Keep it" saves with set_part_about). An add-on part's text goes in the overlay like its rules.
    int about_part = -1;
    std::string about_text;
    // The same typing for the vehicle itself (own vehicles): its description (G2) and owner's manual page (G3).
    static constexpr int kAboutVehicle = 1 << 20, kAboutOwners = (1 << 20) + 1;
    static constexpr size_t kAboutMax = 200, kVehicleAboutMax = 150, kOwnersMax = 440;
    void open_about(int part);
    void show_about();  // the list again with about_text as typed
    void set_part_about(int part, const std::string& text);  // "" takes it out
    void set_part_unlock(int part, const std::string& unlock);  // D1/G4: "" always there; "secret" or a goal key
    // D3: the part's angle in its Parts Bin slot ("bin_turn"); clear = back to the usual angle.
    void set_part_bin_turn(int part, bool clear, float turn = 0, float tilt = 0);
    // Type to find (C9): letters typed while a list is open jump to the first row holding them (any case).
    std::string picker_find;
    void find_type(const std::string& text);
    std::string picker_row_text(int i) const;
    // Brings a SpecEd / 3ds / glTF / OBJ file in as a new car of the player's (id 1000+), then rewrites the
    // custom index. out_folder: the new car's folder.
    bool import_car(const std::string& file, const std::string& custom_root, std::string& out_folder, std::string& error);
    // Share files (C7): one .ghshare file holding an own vehicle's folder (car.json, model, textures, upscaled
    // textures), to give to another player; their Import list takes it in as a new vehicle of theirs (new id and
    // folder). export_share: the open own vehicle, saved, from the custom pack root, into out_dir.
    bool export_share(const std::string& custom_root, const std::string& out_dir, std::string& out_file, std::string& error) const;

    std::string status;  // last message (saved, couldn't open...)

    // Changing a car (only the player's own; official cars are read only). Every change can be undone.
    bool editable() const { return has_car_ && car_.custom; }
    bool dirty() const { return dirty_; }
    unsigned version() const { return version_; }  // goes up with every change (the game redraws hidden parts)
    void set_car_name(const std::string& name);
    void set_min_skill(int skill);  // 0..4
    // Vehicle settings (C5, C11; own vehicles): a car.json field ("year", "often", "value", "tags", "engine") set to v,
    // or taken out (v null: the default). One change each.
    void set_vehicle_field(const std::string& key, const nlohmann::json& v);
    void set_part_name(int part, const std::string& name);
    void set_region(int part, Region r);
    void set_cost(int part, float lo, float hi);
    void set_special(int part, int special);  // 0 none, 1 engine block, 2 starter, 3 spinner, 4 accessory
    void set_custom(int part, bool aftermarket);
    void set_store_size(int part, int spots);  // StoreRoom M2: shelf spots 1..3, 0 = worked out from the name
    // Bolts (PD_BOLT, at most 32 a part): points on the model, in its own coordinates.
    bool add_bolt(int part, const std::array<float, 3>& at);  // false when the part has 32 already
    void remove_bolt(int part, int bolt);
    // Bolt tools (C4), each one change: "mirror" adds the other side's copy of each bolt, "other" copies the
    // matching Left/Right part's bolts across, "ring" n bolts round the outward face (wheels, hubs), "suggest" n
    // spread over it, "clear" takes them all off. False (status says why) when it can't.
    bool bolt_tool(int part, const std::string& tool, int n = 0);
    int partner_part(int part) const;  // "Left Door" <-> "Right Door", "F L Shock" <-> "F R Shock"; -1 if none
    bool bolt_mode = false;  // while set, clicks on the chosen part in the 3D view add bolts, clicks on a bolt remove it
    enum class Relation { none, needs_first, off_first, swaps_with };
    bool related(int part, Relation rel, int other) const;
    void toggle(int part, Relation rel, int other);
    bool undo();
    // Writes the open car's car.json back to its folder in custom_root (own cars only).
    bool save(const std::string& custom_root, std::string& error);

    // ---- Add-on parts of an official car (Enhanced parts kit + the player's overlay) ----
    bool addons() const { return has_car_ && addons_; }
    bool is_addon(int part) const;      // a kit part (shipped or the player's), green in the list
    bool is_removed(int part) const;    // a shipped kit part the player took out (shown to restore)
    bool is_shipped(int part) const;    // in the shipped kit (removing hides it; the player's own are deleted)
    bool can_edit(int part) const;      // own car's part, or an add-on part still in
    void remove_addon(int part);        // shipped: hidden (restore brings it back); the player's own: deleted
    void restore_addon(int part);
    int copy_addon(int part);           // a new add-on part like this one (new id and mesh); its index, or -1
    // Original art no part uses (the Mustang's nitrous, Santa's parachute): its mesh nodes, and one made into an
    // add-on upgrade part (hidden until fitted, like the kit's); its index, or -1.
    std::vector<std::string> unused_art() const;
    int promote_art(const std::string& node);
    // An upgrade's own horsepower / handling / looks (part "perf"); clear: back to the guess from its name.
    void set_part_perf(int part, float hp, int handling, int looks, bool clear = false);
    PartPlace place(int part) const;
    void set_place(int part, const PartPlace& p);  // the part's bolts move with it
    void nudge(int part, int what, int axis, float amount);  // what: 0 move (units), 1 turn (degrees), 2 size (units)
    bool move_bolt(int part, int bolt, const std::array<float, 3>& at);
    // The car's geometry as loaded (removed parts' meshes included) and the shown one: copies and placements applied.
    void set_base_model(const Model& m);
    void build_model(Model& out) const;
    std::string geometry_key() const;   // changes whenever build_model would give something else
    // The car as the game will have it: removed parts left out with every rule naming them.
    CarDef live_def() const;
    // The changes made since the car was opened, put into an overlay read from disk (kit.h open_overlay): changed or
    // new add-ons (overlay_put; moved / copied ones with their meshes from the shown model), deleted ones
    // (overlay_remove), taken out / restored shipped ones (overlay_take_out / overlay_restore) and official parts'
    // changed rules ("set" patches). Entries it didn't touch (other tools': FIT CARS) stay as they are.
    void apply_changes(PlayerOverlay& o, const Model& shown) const;
    // SAVE for an official car: open_overlay + apply_changes + save_overlay (custom index rewritten).
    bool save_addons(const std::string& custom_root, const Model& shown, std::string& error);
    bool place_mode = false;  // the fields panel shows Move / Turn / Size for the chosen add-on part
    int held_bolt = -1;       // bolt mode: the bolt picked up (the next click on the part puts it there)
    std::string pending;      // a panel button the game carries out ("reset_addons": asks, then reset_overlay)

    // The fields panel (kInfo) and typing into its boxes.
    Relation rel_mode = Relation::none;  // while set, clicks in the parts list tick that relation for the chosen part
    bool click(float x, float y);        // true if the panel took the click
    bool typing() const { return field_ != Field::none; }
    void type(const char* utf8);
    void key(SDL_Keycode k);             // Backspace, Enter (keep), Escape (drop)
    void commit_typing();

    void draw(Draw2D& d, const Fonts& f) const;         // the page around the 3D view
    void draw_picker(Draw2D& d, const Fonts& f) const;  // the Open Car list, over the buttons

private:
    enum class Field { none, car_name, part_name, cost_min, cost_max };
    struct Hot { SDL_Rect r; std::string id; };
    std::vector<Hot> hots() const;
    Vec3 pivot_of(const std::string& mesh) const;
    Vec3 extent_of(const std::string& mesh) const;
    std::string source_mesh(const std::string& mesh) const;  // a copy's original mesh
    std::set<int> removed_ids() const;
    void begin_edit();
    void reparse();
    void set_record(int part, int tag, const nlohmann::json& v);
    std::vector<size_t> doc_index_;  // def_.parts[i] is doc_["parts"][doc_index_[i]]
    std::vector<nlohmann::json> undo_;
    bool dirty_ = false;
    unsigned version_ = 0;
    Field field_ = Field::none;
    std::string buffer_;
    bool fresh_ = false;  // box just clicked: typing replaces its text
    std::vector<EditorCar> cars_;
    EditorCar car_;
    CarDef def_;
    nlohmann::json doc_;
    nlohmann::json plain_doc_;   // car.json as is (SAVE COPY of an official car copies only that)
    CarDef base_def_;            // car.json + the shipped kit (is_shipped)
    CarDef opened_def_;          // + the overlay, removed parts kept: what SAVE measures changes against
    std::set<int> opened_removed_;
    bool addons_ = false;
    Model base_;                 // geometry as loaded
    bool has_car_ = false;
};

const char* region_name(Region r);

}  // namespace gh
