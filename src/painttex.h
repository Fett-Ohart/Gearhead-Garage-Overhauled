// Paint on the car's texture (PaintOnTex in the original, CAR_PAINTONTEX in saves): every painted panel
// ("MultiMatPaint" material) has its own square in one 256x256 picture, so Body Paint and decals draw into
// that picture where the pointer hits the car.
#pragma once

#include <vector>

#include <string>

#include "assets.h"
#include "model.h"
#include "paint.h"

namespace gh {

struct PaintTex {
    static constexpr int kSize = 256;
    Image img;  // kSize x kSize RGBA

    void fill(const Rgb& c);
    // A round spot of paint at texture position (u, v) 0..1, radius in texels, soft at the edge.
    void spray(float u, float v, float radius, const Rgb& c);
    // Paints everything the part's triangles cover (the "Part" brush).
    void fill_part(const Model& m, const DrawPart& p, const Rgb& c);
    // The whole car in colour c, worn (Enhanced "Worn" finish): sun-faded where panels face up, road grime low
    // down, a few rust spots ringed with primer, fine grain. Worked out from each texel's place on the car, so it
    // runs on across panel seams. amount 0..1 (0 = plain fill); seed picks where the spots land.
    void weather(const Model& m, const Rgb& c, float amount, uint32_t seed);
    // The whole car in camouflage (Enhanced "Camo" finish): blotches of a dark, a brown and a pale tone made from
    // colour c, worked out from each texel's place on the car so they run on across panel seams.
    void camo(const Model& m, const Rgb& c, uint32_t seed);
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
    // A decal centred at (u, v): black pixels are see-through; scale 1 = its own size in texels.
    // turns: quarter turns clockwise. tint: colours the decal's white (decals marked recolourable), or null.
    void stamp(float u, float v, const Image& decal, float scale, int turns, bool flip_h, bool flip_v, const Rgb* tint,
               const std::vector<uint8_t>* mask = nullptr);  // mask: only texels set in it (part_mask)
    // The texels one painted node covers (kSize x kSize, 1 = covered): keeps a sticker on the panel it was put on.
    std::vector<uint8_t> part_mask(const Model& m, const std::string& node) const;

    bool save(const std::string& path) const;  // PNG
    bool load(const std::string& path);
};

}  // namespace gh
