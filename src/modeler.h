// The model creator (phase 7.6): build a car out of simple shapes (boxes, rounds, wheels, wedges, balls), move,
// turn and size them, colour them, and make the result a car of the player's that the car editor then opens.
// Models are kept as their shapes in <userdata>/models/<name>.json so they can be changed later.
#pragma once

#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "import.h"
#include "math3d.h"
#include "model.h"

namespace gh {

class Draw2D;
struct Fonts;

enum class Shape { box, round, wheel, wedge, ball };
const char* shape_name(Shape s);

struct MPiece {
    std::string name;
    Shape shape = Shape::box;
    int region = 2;           // 1 engine, 2 body, 3 running gear (the part's tab once it's a car)
    Vec3 pos{0, 0, 0};        // centre, in the game's car units (the Mustang is about 315 long, ground at y -41.15)
    Vec3 rot{0, 0, 0};        // degrees about x, y, z
    Vec3 size{60, 30, 40};    // full width (x), height (y), depth (z)
    float color[3] = {0.7f, 0.7f, 0.7f};
    bool paint = false;       // takes the car's paint colour
};

struct ModelDoc {
    std::string name = "My Car";
    std::vector<MPiece> pieces;
};

constexpr float kGroundY = -41.15f;

// A new model: a body and four wheels standing on the ground.
ModelDoc starter_model();
MPiece new_piece(Shape s, const ModelDoc& doc);  // a fresh piece with a free name, near the middle
// The piece's mesh name in the car: tab prefix (# engine, $ body, ^ running gear) and its name.
std::string piece_node(const MPiece& p);
// Triangles of one piece in car space; wheels have two lists (tyre, hub).
std::vector<std::vector<Vertex>> piece_triangles(const MPiece& p);
// The pieces as a drawable model (one draw part per piece and colour) plus a ground grid ("model" node).
Model build_model(const ModelDoc& doc, bool ground = true);
// The pieces as an import, for write_imported_car (already in game units).
ImportedModel to_imported(const ModelDoc& doc);
nlohmann::json model_to_json(const ModelDoc& doc);
bool model_from_json(const nlohmann::json& j, ModelDoc& out, std::string& error);
// The models saved in dir (file stems), sorted.
std::vector<std::string> saved_models(const std::string& dir);

class ModelCreator {
public:
    static constexpr SDL_Rect kView{10, 44, 400, 250};
    static constexpr SDL_Rect kList{420, 44, 210, 230};
    static constexpr SDL_Rect kShapes{420, 280, 210, 158};
    static constexpr SDL_Rect kInfo{10, 300, 400, 138};
    static constexpr SDL_Rect kPicker{120, 60, 400, 330};
    static constexpr int kRowH = 13, kHeaderH = 16;

    ModelDoc doc;
    int selected = -1;
    int scroll = 0;
    std::string file;    // the model's file stem in the models folder (empty until saved)
    std::string status;

    void reset(ModelDoc d, std::string file_stem = {});
    bool dirty() const { return dirty_; }
    void mark_saved() { dirty_ = false; }
    unsigned version() const { return version_; }  // goes up with every change (the game rebuilds the 3D model)

    // Changes (each can be undone).
    void add(Shape s);
    void duplicate();
    void mirror();       // a copy on the other side (z flipped), "Left" <-> "Right" in the name
    void remove();
    void move(int axis, float by);
    void turn(int axis, float degrees);
    void grow(int axis, float by);  // size, at least 1
    void set_color(const float rgb[3]);
    void set_paint(bool on);
    void set_region(int region);
    void set_name(const std::string& name);
    void set_model_name(const std::string& name);
    bool undo();

    int row_at(float x, float y) const;  // piece under the point in the list, or -1
    void scroll_by(int rows);
    int rows_shown() const { return (kList.h - kHeaderH - 4) / kRowH; }
    void select(int i);

    // Panel and shape buttons. true if the click was taken.
    bool click(float x, float y);
    bool typing() const { return field_ != Field::none; }
    void type(const char* utf8);
    void key(SDL_Keycode k, bool shift);  // typing keys, or (not typing) arrows / PgUp / PgDn move, Delete removes
    void commit_typing();

    // Open Model list.
    bool picker_open = false;
    std::vector<std::string> picker_files;
    int picker_at(float x, float y) const;  // index, -1 none, -2 Close

    void draw(Draw2D& d, const Fonts& f) const;
    void draw_picker(Draw2D& d, const Fonts& f) const;

    static const std::vector<std::array<float, 3>>& palette();

private:
    enum class Field { none, model_name, piece_name };
    struct Hot { SDL_Rect r; std::string id; };
    std::vector<Hot> hots() const;
    void begin_edit();
    void done();
    std::vector<ModelDoc> undo_;
    bool dirty_ = false;
    unsigned version_ = 0;
    Field field_ = Field::none;
    std::string buffer_;
    bool fresh_ = false;
};

}  // namespace gh
