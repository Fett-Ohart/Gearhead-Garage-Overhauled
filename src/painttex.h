// Paint on the car's texture (PaintOnTex in the original, CAR_PAINTONTEX in saves): every painted panel
// ("MultiMatPaint" material) has its own square in one 256x256 picture, so Body Paint and decals draw into
// that picture where the pointer hits the car.
#pragma once

#include <map>
#include <vector>

#include <string>

#include "assets.h"
#include "model.h"
#include "paint.h"

namespace gh {

struct PaintTex {
    static constexpr int kSize = 256;  // the original's size; brush, sticker and texel sizes are given in these texels
    // The size new and loaded paint pictures get: kSize (Original) or 1024 (Enhanced "sharper paint"). A picture
    // saved at one size loads at the other, resampled.
    static void set_size(int texels);
    static int size();
    Image img;  // size() x size() RGBA

    void fill(const Rgb& c);
    // A round spot of paint at texture position (u, v) 0..1, radius in texels, soft at the edge.
    void spray(float u, float v, float radius, const Rgb& c);
    // Paints everything the part's triangles cover (the "Part" brush).
    void fill_part(const Model& m, const DrawPart& p, const Rgb& c);
    // The whole car in colour c, worn (Enhanced "Worn" finish): sun-faded where panels face up, road grime low
    // down, a few rust spots ringed with primer, fine grain. Worked out from each texel's place on the car, so it
    // runs on across panel seams. amount 0..1 (0 = plain fill); seed picks where the spots land.
    void weather(const Model& m, const Rgb& c, float amount, uint32_t seed);
    // Mud on top of the paint as it is (off-road vehicles brought in from the trails): thick and splashed low down
    // and round the wheels, flecks higher up. amount 0..1.
    void mud(const Model& m, float amount, uint32_t seed);
    // Enhanced lot: dust settled on a car left parked a long time, thickest on the panels facing up (hood, roof,
    // trunk), patchy, over whatever paint is there. amount 0..1. Shown on the lot only, never saved.
    void dust(const Model& m, float amount, uint32_t seed);
    // Two-tone: paints colour c where the painted panels sit between heights h0 and h1 (0 = their lowest point,
    // 1 = their highest), e.g. the roof (0.62..1) or the lower body (0..0.3), texel by texel across panel seams.
    void fill_band(const Model& m, const Rgb& c, float h0, float h1);
    // Bikes' two-tone: colour c on the fuel tank only (painted nodes named *tank*, not the oil tank): a stripe
    // round its middle, scallops from its front, or its top half. false when the vehicle has no painted tank.
    enum class TankStyle { stripe, scallops, top };
    // Paint texels per car-space unit on one painted part (how big a sticker of a given texel size looks there).
    static float texels_per_unit(const Model& m, const DrawPart& part);
    bool fill_tank(const Model& m, const Rgb& c, TankStyle style);
    // Paint styles (Enhanced, paint round 2), worked out from each texel's place on the car so they run on across
    // panel seams. c1 the car colour, c2 the stripe colour, c3 the outline colour. Tri-tone, fade and the camos
    // repaint the whole car; the rest paint over what is there. Zones and the stripe guide come from car.json
    // (CarDef::paint_zones, stripe_guide); without them heights and the car's middle are used.
    enum class Style { tritone, stripes, side_stripe, pinstripe, fade, scallops, flames, camo, desert_camo, urban_camo,
                       checker_roof, woodgrain, count };
    struct StyleGuide {
        const std::map<std::string, std::string>* zones = nullptr;  // mesh -> "roof", "upper", "lower", "stripe", "wood"...
        const std::vector<std::string>* roof = nullptr;              // car.json "roof"
        bool has_centre = false, has_line = false;
        float centre_z = 0, line_y = 0;
    };
    static const char* style_name(Style s);
    void style(const Model& m, Style s, const Rgb& c1, const Rgb& c2, const Rgb& c3, const StyleGuide& g);
    void style(const Model& m, Style s, const Rgb& c1, const Rgb& c2, const Rgb& c3) { style(m, s, c1, c2, c3, StyleGuide{}); }
    // A decal centred at (u, v): black pixels are see-through; scale 1 = its own size in texels.
    // turns: quarter turns clockwise. tint: colours the decal's white (decals marked recolourable), or null.
    void stamp(float u, float v, const Image& decal, float scale, int turns, bool flip_h, bool flip_v, const Rgb* tint,
               const std::vector<uint8_t>* mask = nullptr);  // mask: only texels set in it (part_mask)
    // The texels one painted node covers (img size, 1 = covered): keeps a sticker on the panel it was put on.
    std::vector<uint8_t> part_mask(const Model& m, const std::string& node) const;
    // Masking tape (Enhanced): puts back, from the picture as it was before, every texel of the taped panels, so
    // a spray, preset or style just done leaves them as they were.
    void keep_taped(const Image& before, const Model& m, const std::vector<std::string>& taped);

    // Takes src (any square size) at size(), resampled.
    void set_resampled(const Image& src);
    void fit();  // the picture brought to size() after set_size changed
    bool save(const std::string& path) const;  // PNG
    bool load(const std::string& path);
};

// The finish per panel (Enhanced paint round 2, F3): a small picture laid out like the paint picture, where each
// texel's red channel says which finish that spot has (finish id + 1; 0 = the car's own finish). A whole-car
// respray clears it. Kept at kSize texels whatever the paint size, read nearest-texel by the shader.
struct FinishMap {
    static constexpr int kSize = 256;
    Image img;  // empty = every spot has the car's own finish
    bool empty() const;
    void clear() { img = {}; }
    // Spot u, v (0..1), radius in kSize texels, hard edged: finish id (0 gloss .. 13), or -1 = back to the car's own.
    void spray(float u, float v, float radius, int finish);
    void fill_part(const Model& m, const DrawPart& p, int finish);
    void keep_taped(const Image& before, const Model& m, const std::vector<std::string>& taped);
    int at(float u, float v) const;  // the finish id there, -1 = the car's own
    bool save(const std::string& path) const;  // removes the file when empty
    bool load(const std::string& path);
};

}  // namespace gh
