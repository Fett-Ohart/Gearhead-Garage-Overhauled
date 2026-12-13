// Paint layers with undo (Enhanced paint round 2, F2). The car's paint picture stays one picture (saved as before,
// so Original and old saves are untouched), and beside it the work since a starting picture (the base) is kept as
// a list of steps: sprays, whole-part fills, Roof / Lower / tank presets, resprays, styles and stickers. Every step
// can be played again exactly, so a step can be undone, peeled off from the middle of the list, or given another
// colour, and the picture is made again from the base. Anything not kept as a step (a car arriving weathered, an
// old save) simply becomes the base. Past kMaxSteps the oldest step is pressed into the base.
#pragma once

#include <array>
#include <functional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "assets.h"
#include "model.h"
#include "paint.h"
#include "painttex.h"

namespace gh {

struct CarDef;

struct PaintStep {
    enum class Kind { spray, parts, band, tank, weather, fill, style, stamp };
    Kind kind = Kind::spray;
    Rgb c1{1, 1, 1}, c2{1, 1, 1}, c3{0, 0, 0};    // c1 the colour (style: car, stripe and outline colours)
    std::vector<std::array<float, 3>> dabs;       // spray: u, v, radius in 256-texel units
    std::vector<std::string> nodes;               // parts: the painted nodes filled
    std::vector<Rgb> node_colors;                 // parts: each node's own colour (donor panels), else all c1
    float a = 0, b = 0;                           // band: heights; weather: amount
    int i = 0;                                    // style: PaintTex::Style; tank: TankStyle; stamp: decal id
    uint32_t seed = 0;                            // weather
    bool has_centre = false, has_line = false;    // style: the stripe guide
    float centre_z = 0, line_y = 0;
    float u = 0, v = 0, scale = 1;                // stamp
    int turns = 0;
    bool flip_h = false, flip_v = false, tinted = false;
    std::string mask_node;                        // stamp: kept on this panel (bikes)
    std::vector<std::string> taped;               // masking tape at the time
    int finish = -2;                              // spray / parts: the finish laid on that spot (F3): -2 none, -1 the car's own, 0..13
    // The colour the Layers list shows and a new colour replaces: a style's stripe colour, else c1.
    const Rgb& key_color() const { return kind == Kind::style ? c2 : c1; }
    bool recolorable() const { return kind != Kind::weather && (kind != Kind::stamp || tinted); }
    std::string label() const;                    // as the Layers list shows it ("Spray, Royal Blue")
    nlohmann::json to_json() const;
    static PaintStep from_json(const nlohmann::json& j);
};

struct PaintReplay {
    const Model* model = nullptr;
    const CarDef* def = nullptr;
    std::function<std::optional<Image>(int)> decal;  // a sticker's picture by decal id
    FinishMap* fin = nullptr;                        // the finish per panel, played along when set
};

class PaintLayers {
public:
    static constexpr size_t kMaxSteps = 40;
    Image base;                    // the picture the steps start from (empty: no layers kept)
    Image base_fin;                // the finish map at the base (empty: the car's own everywhere)
    std::vector<PaintStep> steps;  // oldest first

    bool active() const { return !base.rgba.empty(); }
    void rebase(const Image& now, const Image& fin = {}) { base = now; base_fin = fin; steps.clear(); }
    void clear() { base = {}; base_fin = {}; steps.clear(); }
    // A new step, already painted on the picture; past kMaxSteps the oldest goes into the base.
    void push(const PaintStep& s, const PaintReplay& r);
    // Adds spray dabs to the last step (one held stroke), if it is a spray of the same colour.
    bool extend(const std::array<float, 3>& dab, const Rgb& c);
    // Make the picture again: the base, then every step.
    void replay(PaintTex& t, const PaintReplay& r) const;
    bool undo(PaintTex& t, const PaintReplay& r);
    bool remove(size_t k, PaintTex& t, const PaintReplay& r);
    bool recolor(size_t k, const Rgb& c, PaintTex& t, const PaintReplay& r);
    static void apply(PaintTex& t, const PaintStep& s, const PaintReplay& r);
    nlohmann::json steps_json() const;
    bool load_steps(const nlohmann::json& j);
    // Saved beside the paint picture: <png>.base.png and <png>.steps.json (and <png>.base.finish.png); all go when
    // there are no layers.
    bool save(const std::string& png_path) const;
    bool load(const std::string& png_path, int size);
};

}  // namespace gh
