// The model creator (phase 7.6): build a car out of simple shapes (boxes, rounds, wheels, wedges, balls), move,
// turn and size them, color them, and make the result a car of the player's that the car editor then opens.
// Models are kept as their shapes in <userdata>/models/<name>.json so they can be changed later.
#pragma once
#include "standard.h"

#include <SDL3/SDL.h>

#include <array>
#include <map>
#include <memory>
#include <string>
#include <functional>
#include <vector>

#include <nlohmann/json.hpp>

#include "cardef.h"
#include "import.h"
#include "math3d.h"
#include "model.h"
#include "partlib.h"
#include "personmaker.h"

namespace gh {

void modeler_warm_look(bool on);  // New Design: warm paper and brass (editor.h editor_warm_look)
// Pieces in one Model Creator file (semis and RVs at the Enhanced finish need several hundred).
inline constexpr size_t kMaxPieces = 1000;

class Draw2D;
struct Fonts;

enum class Shape { box, round, wheel, wedge, ball, outline, shell, mesh, tube, spin };
const char* shape_name(Shape s);

struct MPiece {
    std::string name;
    Shape shape = Shape::box;
    int region = 2;           // 1 engine, 2 body, 3 running gear (the part's tab once it's a car)
    Vec3 pos{0, 0, 0};        // center, in the game's car units (the Mustang is about 315 long, ground at y -41.15)
    Vec3 rot{0, 0, 0};        // degrees about x, y, z
    Vec3 size{60, 30, 40};    // full width (x), height (y), depth (z)
    float color[3] = {0.7f, 0.7f, 0.7f};
    bool paint = false;       // takes the car's paint color
    int finish = 0;           // 0 plain, 1 grille, 2 light, 3 tread, 4 glass (a texture the color shades)
    int special = 0;          // as in the car editor: 1 engine block, 2 starter, 3 spins when running, 4 accessory
    std::string part;         // pieces with the same part name make one part of the car (empty: its own part)
    // Moving part (A5): 0 none, 1 lifts on a hinge at its back (hood), 2 swings out on a hinge at its front (door),
    // 3 lifts on a hinge at its front (trunk lid, hatch), 4 drops on a hinge at its bottom (tailgate), 5 slides back
    // (sliding door). move_amount: degrees open (units for a slide). The piece's whole part moves with it.
    bool hitch = false;       // A4: the tow ball (tows from here) or a trailer's coupler: car.json "hitch"
    int moves = 0;
    float move_amount = 0;
    bool interior = false;    // inside (living area, cab: dash, seats, trim): MAKE CAR writes car.json "interior"; the Workshop's INTERIOR tab
    bool decal = false;       // A7: decals go here (MAKE CAR writes car.json "decal_spots"); none marked: anywhere
    bool smooth = false;      // smooth shading where faces meet at a gentle angle (sharp creases stay sharp)
    float edge = 0;           // boxes: rounded edges of this radius (0 = sharp); outlines: the outer face's rim rounded
    int steps = 0;            // boxes: steps per quarter round of the rounded edges (0 = the usual 4; 1 = a chamfer)
    // Outlines: a flat drawing in the piece's own x (along) / y (up) plane, in units around its center, pushed out
    // size.z deep. size.x / size.y are the drawing's width and height (changing them stretches the drawing).
    std::vector<std::array<float, 2>> points;
    std::vector<std::array<float, 3>> cuts;  // round cut-outs from the outline's edge: center x, y and radius
    // Shells: cross-sections along the piece's own x, joined into one body. Each is
    // {x, bottom y, top y, half width at the bottom, half width at the top, corner roundness 0..1}.
    std::vector<std::array<float, 6>> sections;
    // The mesh node in the car, exactly ("$hood", "#fan", "$ldoor&", "model"). Empty: tab prefix + part (or name).
    // A new piece given the part of an official car's piece joins that piece's node and takes its look.
    std::string node;
    // Pieces of an official car opened to remodel (Shape::mesh): its own triangles around pos, at size `base`.
    bool steers = false;      // C1: a wheel that steers (car.json "steers"; the auction stage shows it turned)
    std::vector<Vertex> mesh;
    Vec3 base{1, 1, 1};
    Vec3 pivot{0, 0, 0}, axis{0, 0, 1};  // the node's own origin (from pos) and z axis, before turning
    int texture = -1;                    // index into ModelDoc::texture_files
    bool hidden = false;                 // left out of the car (new pieces took its place); still lends its look
    bool spare = false;                  // an alternative copy (open hood, opened door, photo model): shown when chosen
    int detail = 0;                      // 0-3: each step splits every triangle in 4, bent to the smooth surface
    std::vector<std::string> only;       // the trims this piece is in (empty: all of them)
    // Tubes (bike frames, pipes, bars): a round pipe through these points (piece's own space, around its center,
    // full size), `thick` across. Smooth rounds the bends. size is the points' box plus the thickness.
    std::vector<std::array<float, 3>> path;
    float thick = 4;
    int spokes = 0;  // wheels: 0 = a solid car wheel; more = a round tire on a thin rim with this many wire spokes (8 or fewer: cast)
    // Taper and bend (B8): the front end (+x) this many times as high (y) / wide (z), and a bend along x (degrees
    // from end to end, + bends the ends down like an arch). Any shape but originals.
    std::array<float, 2> taper{1, 1};
    float bend = 0;
    int sides = 24;  // spin shapes (B6): points are {radius, height} of a side profile, turned round the piece's y axis
    int tire = 0;    // spoked wheels: 0 tire and rim, 1 the tire alone, 2 the rim alone (bike tires are their own part)
    // A picture the piece wears (a grille, lamp, badge, plate, wheel face...): one of the model's pictures
    // (ModelDoc::pictures) by name, or a built-in one ("Built-in: Headlight"). Empty: none. The piece's color
    // shades it (white shows it as drawn); a piece with a picture is never painted. Wheels wear it on the hub.
    std::string picture;
    // Outlines: the outer face shaded as if crowned by this many degrees at its rim (a door's gentle curve), from
    // its middle out to its edges, without moving a corner (so seams and bolts stay put). 0 = flat.
    float crown = 0;
    // Smooth pieces: faces meeting at more than `crease` degrees keep their own normal, a hard feature line (a
    // beltline crease, a lid's edge, a bumper's top); 0 = the usual 50. Tight radii between flat faces read as
    // pressed metal where one big smoothed radius reads as molded plastic.
    float crease = 0;
    // Shoulder line (shading): on faces looking out to the side (away from the car's middle line), normals above the
    // car-space height shoulder_y + shoulder_slope * x lean up by `shoulder` degrees, so the side shows a crisp
    // character line with a lit shoulder over it, the same line on every panel that has it. 0 = none.
    float shoulder = 0, shoulder_y = 0, shoulder_slope = 0;
    // Curved panels (real shape, not shading): outlines bow their faces out (toward the side away from the car's
    // middle line) by `bulge` at the middle of the piece's own height range bulge_y (lo, hi; equal = the drawing's
    // height), falling off as a parabola to 0 at lo and hi, plus `bow` along x over bow_x (equal = the drawing's
    // length); both in the piece's own space, so panels side by side given the same car-space ranges meet smoothly.
    // Smooth curved outlines (12.35): the outward face is cut into even triangles and both faces shade with the
    // curved surface's own normals (worked out from the bend), so panels on one side meet without a light step.
    // Shells: `bulge` bows the straight sides of every cross-section out, `bow` its top up and its bottom down
    // (at most 12% of a side's length).
    float bulge = 0;
    std::array<float, 2> bulge_y{0, 0};
    float bow = 0;
    std::array<float, 2> bow_x{0, 0};
    int uv = 0;      // how the picture lies on the piece: a PictureUV
    bool roof = false;    // painted roof: the Roof two-tone in Body Paint repaints exactly these pieces (car.json "roof")
    bool with_wheel = false;  // stays down with the wheels when the body rises or drops (axle, hub, brake): car.json "with_wheel"
    std::string zone;     // paint zone (kPaintZones: roof, upper, lower, stripe, trim, wood, rim, glass; "" none): car.json "paint_zones"
    float fastback = 0;   // 0..1: the top slopes down toward the back (1 = all the way to the bottom at the back end)
    float rake = 0;       // A6 0..1: the top slopes down toward the front, a raked nose (1 = the nose top 60% lower)
    // F1: what the piece is made of for the Enhanced renderer's light (kMaterials: "" lets the renderer guess from
    // its finish, color and name): MAKE CAR writes it on the piece's glTF material as extras "gh_material".
    std::string material;
    // F2: a lamp (kLamps: head, tail, brake, marker, reverse; "" none): glows at night, written as extras "gh_lamp".
    std::string lamp;
};
// Picture placing, in car space over the piece's box: fit = every face gets the whole picture (by the way it faces);
// front = seen along x (u across z, v down y), side = seen along z (u along x), top = seen from above (u across z,
// v along x, the front at the top). Each face reads the right way round from the side it looks to.
// Paint zones a piece can belong to (car.json "paint_zones"; "" = none). Body Paint's styles paint by zone.
constexpr const char* kPaintZones[] = {"", "roof", "upper", "lower", "stripe", "trim", "wood", "rim", "glass"};
constexpr int kPaintZoneCount = 9;
const char* paint_zone_name(const std::string& zone);
constexpr const char* kMaterials[] = {"", "plain", "paint", "chrome", "metal", "glass", "rubber", "plastic", "glow"};
constexpr int kMaterialCount = 9;
const char* material_label(const std::string& m);  // "Auto", "Chrome", "Bare Metal", "Lamp Lens"...
constexpr const char* kLamps[] = {"", "head", "tail", "brake", "marker", "reverse"};
constexpr int kLampCount = 6;
const char* lamp_label(const std::string& l);       // "None", "Headlight", "Tail light"...
// F3: a glass piece (glass finish, glass zone or glass material).
bool is_glass_piece(const MPiece& p);
enum class PictureUV { fit = 0, front = 1, side = 2, top = 3 };
constexpr int kPictureUVs = 4;
const char* picture_uv_name(int uv);
// A picture kept in the model: embedded (png: the file's bytes, saved base64) or a file next to the model file
// (file: a plain name, read by resolve_piece_pictures). image: decoded (not saved).
struct PiecePicture {
    std::string name;
    std::string file;
    std::string png;
    Image image;
};
constexpr const char* kBuiltInPicture = "Built-in: ";
const std::vector<std::string>& builtin_picture_names();   // "Grille Mesh", "Headlight"... (without the prefix)
const Image* builtin_picture(const std::string& name);      // by its name without the prefix; null if unknown
bool decode_picture(const std::string& bytes, Image& out);  // PNG / JPG / BMP file bytes
std::string base64_encode(const std::string& bytes);
std::string base64_decode(const std::string& text);
// Fills in u, v of a piece's triangles (car space, as piece_triangles gives them) for its picture's uv mode.
void picture_uvs(const MPiece& p, std::vector<Vertex>& v);
constexpr float kMinPieceSize = 0.25f;  // thinnest piece (spokes, cables): about 4 mm
void fit_tube_size(MPiece& p);
void fit_spin_size(MPiece& p);
void stretch_spin(MPiece& p, int axis, float new_size);
bool deformed(const MPiece& p);  // tapered or bent
void stretch_tube(MPiece& p, int axis, float new_size);  // scales the points along one axis
void fit_shell_size(MPiece& p);
void stretch_shell(MPiece& p, int axis, float new_size);
std::vector<std::array<float, 6>> shell_sections(const MPiece& p);
// A6: how far a raked nose lowers a point of piece p (its own space, centered) for a rake of `rake` (0..1).
float rake_drop(const MPiece& p, float px, float py, float rake);  // as built (smooth: extra blended sections)
// The outline as drawn (smoothed when the piece is smooth) with its cut-outs taken out, counter-clockwise.
std::vector<std::array<float, 2>> outline_shape(const MPiece& p);
void fit_outline_size(MPiece& p);                  // size.x / size.y from the points
void stretch_outline(MPiece& p, int axis, float new_size);  // scales points and cuts to a new width / height
const char* finish_name(int f);
constexpr int kFinishes = 15;  // 5-9 (Metal, Cast, Vinyl, Gauge, Rubber): car-style detail, made for the bikes;
                               // 10-14 (Wood, Canvas, Carbon, Plate, Rust): B10. Files store the number: never reorder.
const Image& finish_image(int f);  // 64x64 gray texture, empty for plain

// Ready-made groups of pieces (engine, seats, bumpers...), placed for a car of the starter model's size.
struct ReadyPart {
    std::string name;
    std::vector<MPiece> pieces;
    bool bike = false;  // placed for the starter bike's size; listed only for bikes (car parts only for cars)
    // G1: parts of other vehicle types (semis, campers, RVs, trailers, ATVs, karts): listed only for these types,
    // first in the list. fit: x and z of each piece are shares (-1..1) of the model's half length and half width
    // round its middle, y a share of its height above the ground (sizes stay as they are), so they land on any
    // size of that vehicle.
    std::vector<std::string> kinds;
    bool fit = false;
    bool ground = false;  // fit: y is units above the ground (wheels), not a share of the height
};
// G1: the ready parts listed for a vehicle type, in list order (indexes into ready_parts()).
std::vector<int> ready_parts_for(const std::string& kind);
const std::vector<ReadyPart>& ready_parts();       // car parts and bike parts (ReadyPart::bike)
const std::vector<ReadyPart>& bike_ready_parts();  // the bike ones

// How a part of a made car works in the workshop, set in the model file ("rules").
struct PartRule {
    bool custom = false;                          // aftermarket: not on the stock car, bought and swapped in
    float cost_min = -1, cost_max = -1;           // -1: the suggestion
    bool has_bolts = false;                       // bolts given (an empty list means none)
    std::vector<std::array<float, 3>> bolts;      // in car space, on the part
    std::vector<std::string> attach, remove;      // part names: fitted first / taken off first
    uint64_t mutex = 0;                           // parts sharing a bit can't be fitted together (stock vs upgrade)
};

struct ModelDoc {
    std::string name = "My Car";
    std::string kind = "car";  // the vehicle type (kinds.h: car, bike, or one from data/kinds): car.json "kind"
    bool upright = false;      // not a car: stands on its own wheels (sidecar rig, trike), no kickstand lean: car.json "upright"
    // Props (B17): a lot or auction stage piece (sign, booth, bidder), not a vehicle. Saved in <userdata>/props, never
    // made into a car. place: "lot", "stage" or "" (put away); spot: one of the place's spots (outdoor.h); turn: degrees.
    bool show_open = false;  // A5 preview: moving parts drawn open (not saved)
    bool prop = false;
    std::string place = "lot";
    std::string prop_unlock;  // D1: "" always shows; "secret" or a goal / unlock key (part_unlock_open, folder "prop")
    int spot = 0;
    float turn = 0;
    // Stripe guide (car.json "stripe_guide", car space): racing stripes run along z = stripe_z, side stripes and
    // pinstripes at height stripe_y. Unset: Body Paint works them out itself.
    bool stripe_set = false;
    float stripe_z = 0, stripe_y = 0;
    std::string engine;        // Enhanced engine sound type (engine_sound.h: vtwin, inline4, v8_modern...): MAKE CAR writes car.json "engine" (empty: the original sounds)
    std::vector<MPiece> pieces;
    std::string car_folder;                     // the car MAKE CAR made from it last (made again in place)
    std::string blueprint_side, blueprint_top;  // pictures in the blueprints folder shown behind / under the model
    bool link_sides = true;                     // a change to a "Left ..." piece is copied, mirrored, to its "Right ..." piece
    // Remodeling an official car: its folder, its picture files, and the pictures (loaded, not saved in the file).
    std::string source_car;
    std::vector<std::string> texture_files;
    std::shared_ptr<const std::vector<Image>> images;
    // Trims: versions of the car from one model (regular, police, taxi...). Each becomes its own car on MAKE CAR.
    std::vector<std::string> trims;
    std::vector<std::string> trim_cars;  // the car each trim made last (same order as trims)
    int trim = -1;                       // the trim shown (-1: every piece)
    // Part rules written by the car-building code (tools/carmodels), keyed by part name (the mesh node without its
    // tab prefix). MAKE CAR uses them for new parts instead of the suggestions; the car editor's own setup still wins.
    std::map<std::string, PartRule> rules;
    // Official library parts MAKE CAR fits onto the made car (the player's overlay of it), by library id: the code-made
    // cars offer the library's tires and rims this way (tools/carmodels/kit.py). Needs the library (write_model_car).
    std::vector<std::string> library;
    // Pictures the pieces wear (MPiece::picture), saved in the model (embedded) or beside it (file).
    std::vector<PiecePicture> pictures;
};
// The picture a piece wears (the model's own or a built-in), or null.
const Image* piece_picture(const ModelDoc& doc, const MPiece& p);
// Reads the model's file pictures (PiecePicture::file) from dir (the model file's folder). false: one is missing.
bool resolve_piece_pictures(ModelDoc& doc, const std::string& dir);
// Adds the picture file at path to the model, embedded, under its file stem (a free name); its name, or "" when it
// can't be read.
std::string add_picture_file(ModelDoc& doc, const std::string& path);
bool in_trim(const MPiece& p, const ModelDoc& doc, int trim);  // trim -1: always
// The model as one trim's car: only its pieces, named "<model> <trim>", made into that trim's car.
ModelDoc doc_for_trim(const ModelDoc& doc, int trim);

// An official car as pieces to remodel: one mesh piece per part of its model, with its own pictures.
bool model_from_car(const AssetPack& pack, const std::string& folder, ModelDoc& out, std::string& error, bool upscaled);
// A library part's mesh (part space) as original pieces to change (part mode).
ModelDoc doc_from_mesh(const Model& m, const std::string& name);
// The pictures of a remodel (after reading the model file).
void load_model_images(const AssetPack& pack, ModelDoc& doc, bool upscaled);
// Writes a remodel as the car's Enhanced model: <custom_root>/hd/cars/<car>/<car>.gltf (+ .bin, pictures, car.json
// copied from the official car so its parts, rules and bolts stay the same). triangles: how many it has.
bool write_remodel(const ModelDoc& doc, const AssetPack& pack, const std::string& custom_root, std::string& error,
                   size_t* triangles = nullptr);
size_t model_triangles(const ModelDoc& doc);  // what the car will have (hidden pieces left out)

// Real-world sizes: the game's cars are built at about 64 units to the meter.
constexpr float kUnitsPerMetre = 64.0f;
std::string feet_inches(float units);  // 315 -> 16'2"

constexpr float kGroundY = -41.15f;

// A new model: a body and four wheels standing on the ground.
ModelDoc starter_model();
// A new prop (B17): a sign on two posts, on the lot's first spot.
ModelDoc starter_prop();
ModelDoc starter_trailer();  // A4: a flatbed on one axle with a tongue and coupler (the hitch)
// A5: the moving parts by mesh node (the first moving piece of each part sets how its part moves), in car space.
std::vector<NodeMove> node_moves(const ModelDoc& doc);
const char* move_name(int moves);  // "Lifts, hinged at the back (hood)"...
constexpr int kMoveKinds = 6;
// Where props can stand (outdoor.h lot_prop_spot / stage_prop_spot / hall_prop_spot). C2: "lot2" by the second row
// (shows once it is bought), "hall" round the auction hall's walls.
constexpr int kLotPropSpots = 8, kStagePropSpots = 4, kHallPropSpots = 6;
constexpr int kWorkshopPropSpots = 4;  // D2: the workshop bay (bay.h kBayPropSpots)
inline int prop_spots(const std::string& place) {
    return place == "lot" || place == "lot2" ? kLotPropSpots : place == "stage" ? kStagePropSpots : place == "hall" ? kHallPropSpots
         : place == "workshop" ? kWorkshopPropSpots : 0;
}
const char* prop_place_name(const std::string& place);  // "the car lot", "the second row", ...; "" = "nowhere (put away)"
// The road wheels of a model (wheel pieces touching the ground): car.json "wheels" for the lot's cinder blocks and the
// auction stage (A9). A steering wheel or spare up off the ground is left out.
std::vector<WheelPoint> wheel_points(const ModelDoc& doc);
nlohmann::json wheel_points_json(const ModelDoc& doc);
// A new model of another vehicle type (kinds.h): its starter file in the pack's kinds/ folder if it has one, else the
// built-in car or the first bike starter, set to that type.
// "atv#1" picks that type's second data starter (KindProfile::starters).
ModelDoc starter_for_kind(const AssetPack& pack, const std::string& kind);
// A new bike of one type (bike_starter_names(): 0 cruiser = frame, two spoked wheels, fork, tank, seat and a V-twin;
// standard, sport, dirt, scooter, sidecar rig, trike), built from the bike ready parts with its engine sound set.
const std::vector<std::string>& bike_starter_names();
ModelDoc starter_bike(int type = 0);
MPiece new_piece(Shape s, const ModelDoc& doc);  // a fresh piece with a free name, near the middle
// The piece's mesh name in the car: tab prefix (# engine, $ body, ^ running gear) and its part name (or its own).
std::string piece_node(const MPiece& p);
// Triangles of one piece in car space; wheels have two lists (tire, hub).
std::vector<std::vector<Vertex>> piece_triangles(const MPiece& p);
std::vector<std::vector<Vertex>> shape_triangles(const MPiece& p);  // the same before smoothing
// The pieces as a drawable model (one draw part per piece and color) plus a ground grid ("model" node).
// side / top: blueprint pictures (empty = none), drawn the car's length (315 units) behind it and on the ground.
// show: a spare piece drawn anyway (the chosen one).
Model build_model(const ModelDoc& doc, bool ground = true, const Image* side = nullptr, const Image* top = nullptr,
                  int show = -1);
// The pieces as an import, for write_imported_car (already in game units).
ImportedModel to_imported(const ModelDoc& doc);
nlohmann::json model_to_json(const ModelDoc& doc);
bool model_from_json(const nlohmann::json& j, ModelDoc& out, std::string& error);
// Writes the model as a car in <custom_root>/cars/<folder>/ with the given id. If that folder already holds a car
// (made from this model before), what was set up for it in the car editor is kept for every piece still there:
// part numbers, names, prices, tabs, rules, specials and bolts, and the car's name and skill level.
// What the official cars' parts are like, for MAKE CAR's suggestions.
struct OfficialStats {
    struct Part { std::vector<std::string> words; int region = 2; float cost_min = 0, cost_max = 0; int bolts = 0; };
    std::vector<Part> parts;
    int cars = 0, min_parts = 0, max_parts = 0, min_bolts = 0, max_bolts = 0, median_bolts = 0;
};
OfficialStats official_stats(const AssetPack& pack);
std::vector<std::string> part_words(const std::string& name);  // "Left Front Wheels" -> {"wheel"}
// Price and bolt count of the official parts most like this one (same words, same tab first).
struct PartSuggestion { float cost_min = 10, cost_max = 100; int bolts = 0; bool matched = false; };
PartSuggestion suggest_part(const OfficialStats& s, const std::string& name, int region);
PartSuggestion suggest_bike_part(const std::string& name, int region);  // motorcycle parts (doc.kind "bike")
constexpr int kBikeParts[2] = {35, 55}, kBikeBolts[2] = {100, 190};  // a typical bike with the bolt standard (= the bike type's profile)
// n bolt spots on the piece's outward face (box lo..hi in car space; the car's box carlo..carhi), a ring for wheels.
std::vector<Vec3> suggest_bolts(int n, Vec3 lo, Vec3 hi, Vec3 carlo, Vec3 carhi, int region, bool wheel);
// A model built facing +x (its front wheels, by name, at +x; the Model Creator's way, so also a model without named
// wheels): MAKE CAR turns it half round to face -x like the official cars.
bool model_faces_plus_x(const ModelDoc& doc);
// stats: new pieces get prices and bolts like similar official parts; report: how the car compares (job length).
// library: the pack holding the official parts library; doc.library's parts are then fitted to the new car (Enhanced
// overlay, fit_to_vehicles), and the report says how many went on.
bool write_model_car(const ModelDoc& doc, const std::string& custom_root, const std::string& folder, int id,
                     std::string& error, const OfficialStats* stats = nullptr, std::string* report = nullptr,
                     const AssetPack* library = nullptr, bool fresh = false);
// Model check (B13): what might go wrong in the game, each with the piece to look at (-1: the whole model).
struct ModelIssue { int piece = -1; std::string text; };
std::vector<ModelIssue> check_model(const ModelDoc& doc);
std::vector<ModelIssue> light_issues(const ModelDoc& doc);  // F5: inside-out pieces, shared faces, slivers
const std::vector<std::string>& standard_interior_parts();  // the part names add_standard_interior makes
// The standard parts check on a model (standard.h): its parts (part name, aftermarket by its rules) against its
// type's list; rows a library part in doc.library fills count as there.
StandardResult model_standard(const ModelDoc& doc);
// Backups (B14): before a save overwrites <dir>/<stem>.json the old file goes to <dir>/backups/<stem>/<time>.json;
// the newest `keep` stay.
bool backup_model_file(const std::string& dir, const std::string& stem, int keep = 5);
std::vector<std::string> model_backups(const std::string& dir, const std::string& stem);  // file names, newest first
std::string backup_label(const std::string& file);  // "20261212-165132.json" -> "12 Dec 2026, 4:51 PM"
// The models saved in dir (file stems), sorted.
std::vector<std::string> saved_models(const std::string& dir);

class ModelCreator {
public:
    static constexpr SDL_Rect kView{10, 44, 400, 250};
    static constexpr SDL_Rect kList{420, 44, 210, 230};
    static constexpr SDL_Rect kShapes{420, 280, 210, 158};
    static constexpr SDL_Rect kInfo{10, 300, 400, 138};
    static constexpr SDL_Rect kPicker{120, 60, 400, 330};
    static constexpr int kRowH = 13, kHeaderH = 16, kPersonRowH = 17;

    ModelDoc doc;
    int selected = -1;
    int scroll = 0;
    std::string file;    // the model's file stem in the models folder (empty until saved)
    std::string status;

    void reset(ModelDoc d, std::string file_stem = {});
    bool dirty() const { return dirty_; }
    void mark_saved() { dirty_ = false; }
    void mark_unsaved() { dirty_ = true; }
    unsigned version() const { return version_; }  // goes up with every change (the game rebuilds the 3D model)

    // Changes (each can be undone).
    void add(Shape s);
    void duplicate();
    void mirror();       // a copy on the other side (z flipped), "Left" <-> "Right" in the name
    void remove();
    void move(int axis, float by, bool snap_ok = false);  // snap_ok: with Snap on, faces close to another piece's line up
    void turn(int axis, float degrees);
    void grow(int axis, float by, bool one_side = false);  // size, at least 1; one_side: the - face stays put (extrude)
    void set_finish(int finish);
    void set_special(int special);
    void set_smooth(bool on);
    void add_cut();      // outlines: a round cut-out (wheel arch) in the bottom edge
    void remove_cut();   // the last one added
    void add_section();      // shells: a new cross-section in the middle of the longest gap
    void remove_section();   // the last one in the list (at least two stay)
    void set_thick(float t);   // tubes
    void set_spokes(int n);    // wheels: 0 = solid
    void set_edge(float radius);  // boxes only; kept under half the smallest side
    void set_detail(int level);   // original pieces: 0-3
    void set_hidden(bool on);     // original pieces: left out of the car
    void add_trim();              // a new trim with every piece the shown one has, then shown (its name typed next)
    void remove_trim();           // the shown one
    void next_trim();             // shows the next trim (after the last: every piece)
    void rename_trim(const std::string& name);
    void set_in_trim(bool on);    // the chosen piece in the shown trim or not
    // Axles (A2): road wheels standing in a row across the vehicle (same x) make one axle.
    std::vector<std::vector<int>> axles() const;  // piece indexes per axle, front to back
    int axle_of(int piece) const;                 // index into axles(), -1 if it isn't a road wheel
    bool add_axle();      // a copy of the last axle behind it (a third axle for a truck, a trailer's second)
    bool remove_axle();   // the chosen wheel's axle (one always stays)
    bool toggle_duals();
    bool toggle_steering();  // C1: the chosen wheel's axle steers (or not)  // twin wheels on the chosen wheel's axle (a truck's rear), or back to single
    void add_ready(int index);           // one of ready_parts()
    // Your own ready parts: <parts_dir>/<name>.json, model files holding just those pieces.
    std::string parts_dir;
    bool save_part();                    // the chosen piece with the rest of its part (and the other side's, when linked)
    void add_pieces(const std::vector<MPiece>& pieces);  // added where they were saved, names kept free
    std::vector<std::string> own_parts() const;          // file stems in parts_dir, sorted
    void set_blueprint(const std::string& file);  // "top" in the name: under the model; otherwise behind it; "" clears both
    void set_color(const float rgb[3]);
    void set_paint(bool on);
    void set_region(int region);
    void set_name(const std::string& name);
    void set_part(const std::string& part);  // "" = its own part
    void set_model_name(const std::string& name);
    bool undo();
    bool redo();  // what undo took away (until the next change)
    bool can_redo() const { return !redo_.empty(); }

    // Tools (TOOLS button): a list of model tools, some with settings shown in the fields panel before APPLY.
    struct ToolRow { std::string id, label; };
    // H1: the TOOLS list in groups (View, Shape, Paint, Parts, Vehicle, Checks): the list opens on the groups,
    // a group shows its tools under a Back row. -1: the groups. Part mode's short list has no groups.
    int tools_group = -1;
    static constexpr int kToolGroups = 6;
    static const char* tool_group_name(int g);
    static int tool_group_of(const std::string& id);
    std::vector<ToolRow> all_tool_rows() const;    // every tool that fits now, ungrouped
    std::vector<ToolRow> tool_rows() const;        // what fits now (wheel tools only with a wheel chosen...)
    std::vector<std::string> tool_ids;             // the picker's rows (Pick::tools)
    void list_tools(bool again = false);  // again: the same list redrawn (a row changed), keeps its page
    // Runs a tool from the list. Returns "" when done here, or an action for the game ("view:front", "photo",
    // "ghost", "check", "backups") the game carries out.
    std::string run_tool(const std::string& id);
    struct ToolOpt { std::string name; float value, lo, hi; bool whole = true; std::vector<std::string> choices; };
    std::string active_tool;                       // a tool waiting for APPLY (its settings show in the fields)
    std::vector<ToolOpt> tool_opts;
    bool apply_tool();                             // false (and status says why) if it can't
    void cancel_tool() { active_tool.clear(); tool_opts.clear(); }
    // Repeat (B5): copies of the chosen piece (and its other side) in a row or around a circle; one undo.
    bool repeat_row(int copies, float gap, int axis);     // axis 0 along, 1 up, 2 across; gap between copies
    bool repeat_ring(int total, float radius, int axis);  // total pieces round the circle incl. the chosen one
    bool set_shape_bend(float taper_y, float taper_z, float bend, float fastback = -1);  // the chosen piece (and its other side)
    // Cars-thread tools (part 6): a lamp moved onto the body in front of it (or behind, at the back) and turned to
    // follow its curve; a chrome copy of the chosen piece as an upgrade part that swaps with it; brake discs and
    // calipers behind every road wheel (each wheel comes off first); the chosen pieces take the Roof two-tone.
    // A1: hard feature lines on smooth pieces: crease degrees (0 = the usual 50) and a shoulder line (degrees it
    // leans up, its height and slope); the piece and its other side.
    bool set_edges(float crease, float shoulder, float shoulder_y, float shoulder_slope);
    // A2: shells: corner roundness 0..1 at the front end, the middle and the back end, blended slice by slice.
    bool set_corners(float front, float middle, float back);
    // A5: a black rubber band round the edge of the chosen glass piece (a new tube piece of its part); width in units.
    // A6: a raked nose on the chosen piece (0..1); lamps, grille and badges on its nose move down and tip with it.
    bool set_rake(float rake);
    bool add_glass_band(float width);
    // A4: a thin dark seam round a box or outline panel's edge, on its outer face (same part and node).
    bool add_seam_line(float width);
    bool set_curve(float bulge, float bow);  // outlines and shells: curved panels (bulge out, bow along), units -50..50
    bool sit_on_body();
    bool chrome_shell();
    int add_brakes();
    // M1: the standard INTERIOR tab set (as the code-made cars have): Dash, Gauges, Stereo, Carpet, Headliner, Door
    // Panels and their upgrades plus three seat covers, measured from the windshield, seats, roof and doors; prices,
    // bolts, swaps and what comes off first set in the rules. Parts already there are left alone. Returns parts added.
    int add_standard_interior();
    void set_roof(bool on);
    void set_zone(const std::string& zone);   // the selected piece's paint zone (kPaintZones)
    void set_material(const std::string& m);  // F1: the selected pieces' material (kMaterials)
    void set_lamp(const std::string& l);      // F2: the selected pieces light up as this lamp (kLamps); glow material
    bool set_glass_clear(float clear);        // F3: the chosen glass piece's see-through amount 0.1..1 (its tint)
    void stripe_guide(int what);              // 0: side stripe line at the piece's middle height, 1: center on it, 2: automatic
    bool remake_fresh = false;  // the next MAKE CAR drops what the Car Editor set up (bolts, prices, rules) on the old car
    bool set_moves(int kind, float amount);     // A5: the chosen piece (and its other side) hinges or slides
    void set_decal_spot(bool on);              // A7: the chosen pieces take decals (and only marked pieces do)
    void set_engine(const std::string& type);  // the engine sound MAKE CAR writes (A6); "" = the original sounds
    std::vector<std::string> engine_rows;      // the engine picker's types, row by row (Pick::engines)
    // Measure (B9): the next pieces clicked; the result shows in status.
    bool measuring = false;
    int measure_from = -1;
    std::string measure(int a, int b) const;  // "Gap 1'2" front-back, 0" up...; centers 3'4" apart"
    void set_value(int row, int axis, float v);  // row 0 move, 1 turn, 2 size: a typed number
    bool snap = true;                             // Snap: moved pieces line up with faces they come close to
    int partner_of(int i) const;                  // the other side's piece ("Left Door" <-> "Right Door"), or -1

    // Point editing: the chosen outline's points and cut-outs, or the chosen shell's sections, as handles in the
    // 3D view. A handle moves in a plane given by two directions (car space, one unit each).
    enum class HandleKind { point, cut_centre, cut_radius, top, bottom, side_top, side_bottom, tube_point,
                            move, size };  // drag handles (B3): index = axis; move along the car's axes (the whole
                                           // multi-pick), size pulls the piece's own + face out (the - face stays)
    static bool gizmo(HandleKind k) { return k == HandleKind::move || k == HandleKind::size; }
    struct Handle { HandleKind kind; int index; Vec3 at, u, v; };
    std::vector<Handle> handles() const;
    int active_handle = -1;                   // index into handles(), kept while the same piece stays chosen
    void begin_drag();                        // one undo step for a whole drag
    void drag_handle(int h, float du, float dv, bool record = false);  // moves it du along u and dv along v
    void end_drag();
    void add_point();                         // outlines: a new point halfway to the next one after the active point
    void remove_point();                      // the active point (an outline keeps at least 3) or cut-out

    int row_at(float x, float y) const;  // piece under the point in the list, or -1
    void scroll_by(int rows);
    int rows_shown() const { return (kList.h - kHeaderH - 4) / kRowH; }
    void select(int i);
    // Multi-select (B1): Ctrl+click adds or takes away pieces; move, turn, size, color, finish, paint, tab, part,
    // smooth, copy, mirror and delete then work on all of them as one change. `selected` stays the main one.
    std::vector<int> also;
    void toggle_also(int i);      // Ctrl+click
    void clear_group() { also.clear(); }
    std::vector<int> group() const;  // selected + also (valid, no repeats; a linked side's partner left out)
    bool in_group(int i) const;

    // Panel and shape buttons. true if the click was taken.
    bool click(float x, float y);
    bool typing() const { return field_ != Field::none; }
    void type(const char* utf8);
    void key(SDL_Keycode k, bool shift);  // typing keys, or (not typing) arrows / PgUp / PgDn move, Delete removes
    void commit_typing();

    // The list over the screen: saved models, ready parts or blueprint pictures.
    enum class Pick { models, parts, blueprints, library, vehicles, kinds, tools, ghosts, backups, check, engines, pictures };
    std::vector<int> check_pieces;  // Pick::check: the piece each row points at  // kinds: NEW asks Car or Bike (Enhanced)
    std::vector<int> ready_shown;  // Pick::parts: the ready_parts() index of each built-in row (cars or bikes)
    void list_ready();             // fills picker_files / ready_shown for the model's kind
    Pick pick = Pick::models;
    bool picker_open = false;
    std::vector<std::string> picker_files;
    // Open list pictures (B15): <thumb_dir>/<stem>.png, taken by the game on each save; the row under the pointer
    // (picker_hover) or the open model shows beside the list. Empty thumb_dir: no pictures.
    std::string thumb_dir;
    std::string prop_thumb_dir;  // "Prop: <stem>" rows' pictures
    // Type to find (C9): letters typed while a list is open jump to the first row holding them; "\b" takes one off.
    std::string picker_find;
    void find_type(const std::string& text);
    int picker_hover = -1;
    std::string blueprint_dir;  // shown when there are no pictures yet
    int picker_at(float x, float y) const;  // index, -1 none, -2 Close, -3 Fit (vehicles)
    int picker_scroll = 0;  // first row shown
    // H2: the TOOLS list stands at the right, beside the model (no dimming), so the 3D view stays in sight.
    static constexpr SDL_Rect kToolsPicker{300, 44, 330, 394};
    SDL_Rect picker_rect() const { return pick == Pick::tools ? kToolsPicker : kPicker; }
    bool picker_beside() const { return picker_open && pick == Pick::tools; }
    int picker_rows() const { return (picker_rect().h - kHeaderH - 30) / kRowH; }
    void picker_scroll_by(int rows);
    // Pictures on pieces: the PIC button lists the uv modes, None, the model's pictures, the built-in set and the
    // picture files in pictures_dir (<userdata>/models/pictures; a file chosen is embedded in the model).
    std::string pictures_dir;
    void list_pictures();                       // fills picker_files, opens the picker (Pick::pictures)
    bool pick_picture(int row);                 // a row of that list chosen; false if it wasn't a row
    void set_picture(const std::string& name);  // the chosen piece (and its linked other side); "" takes it off
    void set_uv(int uv);
    // A picker row chosen that the Model Creator handles itself (pictures). false: the caller's.
    bool pick_row(int row);

    void draw(Draw2D& d, const Fonts& f) const;
    void draw_picker(Draw2D& d, const Fonts& f) const;

    // Part mode (Enhanced parts library): the pieces make ONE part for the library, built around the middle of the
    // mount spot it attaches to (the origin), inside the spot's size box. The fields panel shows the part's setup
    // (SETUP) or the chosen piece (PIECE). Saved to the player's library (<userdata>/custom/partlib/<id>/), fitted to
    // many vehicles from the Fit picker (main.cpp: fit_to_vehicles into each vehicle's overlay).
    bool part_mode = false;
    // G6 person maker (NEW, Person): a 3D person for the auction crowd or crew ads, changed row by row in the
    // list (a click steps a row to its next choice), saved to the people folder. Any other model opened ends it.
    bool person_mode = false;
    PersonLook person;
    std::string person_file;  // stem in the people folder (empty until saved)
    void new_person(uint32_t seed);
    void open_person(const PersonLook& p, const std::string& stem);
    int person_row_at(float x, float y) const;  // index into person_rows(person), or -1
    static SDL_Rect person_panel();             // where the rows show
    bool person_click(float x, float y);        // steps the row under the point; false if none
    // C12: light the 3D view like the car lot (0 off: the workshop's light, 1 lot at noon, 2 lot in the evening, 3 lot
    // at night under the lamps). The Car Editor shares it. Not saved.
    int light_preview = 0;
    static const char* light_name(int l);
    bool part_setup = true;                   // the panel shows the part's setup, not the chosen piece
    LibPart part;                             // name = doc.name; official: opened from the pack (saved as a copy)
    std::map<std::string, Vec3> spot_sizes;   // a size reference for each spot (an official car's), drawn as a box
    bool bolt_mode = false;                   // clicks on the part in the 3D view add bolts, on a bolt take it off
    void start_part(const LibPart& p, ModelDoc d);  // into part mode with this part (d: its pieces, part space)
    void new_part();                          // a fresh part: one box at the spot's middle
    void leave_part_mode();
    void set_spot(const std::string& spot);   // also takes the spot's size reference
    bool add_part_bolt(Vec3 at);              // false at 32
    void remove_part_bolt(int i);
    Vec3 spot_size() const;                   // the size box shown (part.size)
    // Saves the part to <custom_root>/partlib/<id>/ (an official part or a new one gets a new id). error: why not.
    bool save_to_library(const std::string& custom_root, std::string& error);
    // Tire maker (Enhanced, tyregen.h): the part becomes a made tire (tread 0 smooth / 1 street / 2 mud, rubber
    // kTireRubbers, sidewall 0 plain or 1 + stripe_styles()). Running gear, comes in tire sizes; SAVE PART writes one
    // part per wheel ("<tire_set>_fl" ...), each set up like the official whitewall at that wheel (tire_templates).
    bool make_tire_part(int tread, int rubber, int sidewall);
    static constexpr int kTireRubbers = 4;
    static const char* tire_rubber_name(int i);   // "Black", "Charcoal", "Gray", "Tan"
    static std::string sidewall_name(const std::string& stripe);  // "Plain", "Wide whitewall", "Red-line"...
    std::vector<LibPart> tire_templates;          // the official whitewall at each wheel (main.cpp fills it)
    std::vector<std::string> class_names;         // every vehicle class for the Fits classes list (main.cpp)
    bool tools_classes = false;                   // the TOOLS list shows the classes to tick
    // The Fit picker (pick == vehicles): ticked rows, a note per row, FIT button (picker_at -3).
    std::vector<bool> picker_ticked;
    std::vector<std::string> picker_notes;

    static const std::vector<std::array<float, 3>>& palette();

private:
    bool add_edge_band(float width, bool seam);
    enum class Field { none, model_name, piece_name, number, part_name, trim_name, tool_opt, cost_min, cost_max, swaps, needs, blocked, off_first, covers };
    int tool_opt_ = 0;
    std::vector<ModelDoc> redo_;
    int num_row_ = 0, num_axis_ = 0;
    void sync_partner(int i);   // copies piece i, mirrored, onto its other-side piece when Link Sides is on
    void snap_piece(int i, int axis);
    mutable unsigned measured_ = ~0u;
    mutable std::string size_text_, tris_text_, meter_text_;
    mutable bool meter_over_ = false;
    struct Hot { SDL_Rect r; std::string id; };
    std::vector<Hot> hots() const;
    void begin_edit();
    void done();
    bool in_group_ = false;
    bool group_run(const std::function<void()>& f);  // f once per group piece (as `selected`), one undo
    bool group_make(const std::function<void()>& f); // the same for copy/mirror: the new pieces become the group
    std::vector<ModelDoc> undo_;
    bool dirty_ = false;
    unsigned version_ = 0;
    Field field_ = Field::none;
    std::string buffer_;
    bool fresh_ = false;
};

}  // namespace gh
