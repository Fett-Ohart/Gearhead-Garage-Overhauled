// Paint on the car's texture (PaintOnTex in the original, CAR_PAINTONTEX in saves): every painted panel
// ("MultiMatPaint" material) has its own square in one 256x256 picture, so Body Paint and decals draw into
// that picture where the pointer hits the car.
#pragma once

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
    // A decal centred at (u, v): black pixels are see-through; scale 1 = its own size in texels.
    // turns: quarter turns clockwise. tint: colours the decal's white (decals marked recolourable), or null.
    void stamp(float u, float v, const Image& decal, float scale, int turns, bool flip_h, bool flip_v, const Rgb* tint);

    bool save(const std::string& path) const;  // PNG
    bool load(const std::string& path);
};

}  // namespace gh
