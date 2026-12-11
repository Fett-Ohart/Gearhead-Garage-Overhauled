// The car editor (phase 7): open any car, look at its parts, save your own copy to change.
// Your own cars live in <userdata>/custom/, laid out like the asset pack (cars/<folder>/..., hd/cars/<folder>/...,
// cars/index.json, MANIFEST.txt) so the same loaders read them. The official cars are never changed.
#pragma once

#include <SDL3/SDL.h>

#include <array>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "assets.h"
#include "cardef.h"

namespace gh {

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

    // Loads a car's definition (its car.json as is, and the parts read from it).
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
    int picker_count() const { return int(picker_import ? import_files.size() : cars_.size()); }
    // Brings a SpecEd / 3ds / glTF / OBJ file in as a new car of the player's (id 1000+), then rewrites the
    // custom index. out_folder: the new car's folder.
    bool import_car(const std::string& file, const std::string& custom_root, std::string& out_folder, std::string& error);

    std::string status;  // last message (saved, couldn't open...)

    // Changing a car (only the player's own; official cars are read only). Every change can be undone.
    bool editable() const { return has_car_ && car_.custom; }
    bool dirty() const { return dirty_; }
    unsigned version() const { return version_; }  // goes up with every change (the game redraws hidden parts)
    void set_car_name(const std::string& name);
    void set_min_skill(int skill);  // 0..4
    void set_part_name(int part, const std::string& name);
    void set_region(int part, Region r);
    void set_cost(int part, float lo, float hi);
    void set_special(int part, int special);  // 0 none, 1 engine block, 2 starter, 3 spinner, 4 accessory
    void set_custom(int part, bool aftermarket);
    // Bolts (PD_BOLT, at most 32 a part): points on the model, in its own coordinates.
    bool add_bolt(int part, const std::array<float, 3>& at);  // false when the part has 32 already
    void remove_bolt(int part, int bolt);
    bool bolt_mode = false;  // while set, clicks on the chosen part in the 3D view add bolts, clicks on a bolt remove it
    enum class Relation { none, needs_first, off_first, swaps_with };
    bool related(int part, Relation rel, int other) const;
    void toggle(int part, Relation rel, int other);
    bool undo();
    // Writes the open car's car.json back to its folder in custom_root (own cars only).
    bool save(const std::string& custom_root, std::string& error);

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
    bool has_car_ = false;
};

const char* region_name(Region r);

}  // namespace gh
