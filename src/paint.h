// Car paint colours, as the original picks them (paintcolors.cpp).
#pragma once

#include <array>
#include <vector>

#include "assets.h"

namespace gh {

using Rgb = std::array<float, 3>;

// The paint chart, Gfx24/PaintColors: 27 colours, read pixel by pixel from the top row (byte / 256, as the original).
std::vector<Rgb> load_paint_colors(const AssetPack& pack);

// A new car gets a random colour from the chart (the original rolls 0..26 with an equal chance each).
// roll: a number in [0, 1).
size_t pick_paint(size_t count, float roll);

}  // namespace gh
