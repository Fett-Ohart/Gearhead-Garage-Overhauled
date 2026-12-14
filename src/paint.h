// Car paint colors, as the original picks them (paintcolors.cpp).
#pragma once

#include <array>
#include <string>
#include <vector>

#include "assets.h"

namespace gh {

using Rgb = std::array<float, 3>;

// The paint chart, Gfx24/PaintColors: 27 colors, read pixel by pixel from the top row (byte / 256, as the original).
// The extra colors (extra_paints) follow at 27 and up, so saved cars painted in them keep their color.
std::vector<Rgb> load_paint_colors(const AssetPack& pack);
constexpr size_t kChartColors = 27;

// Colors the original never had, unlocked by story rewards (Enhanced; Mechanic.paints holds the keys).
struct ExtraPaint {
    const char* key;   // as the story file and saves name it
    const char* name;  // as the player sees it
    Rgb rgb;
    const char* source = "";  // "" a story reward (reward "paint"); "badge:<id>" opens with that badge (paint round 2, D3);
                              // "holiday:<name>" a holiday reward, kept in Mechanic::paints like a story one;
                              // "trade" only a customer's trade brings it (trades.h, K5), kept in Mechanic::paints;
                              // "diag:hard" a rare reward for a hard diagnose job (diagnose.h hard_reward), kept the same way
};
const std::vector<ExtraPaint>& extra_paints();
// The holiday colors a holiday's visitor job (or, for "christmas", the first December Sleigh job) puts on the chart.
std::vector<std::string> holiday_paints(const std::string& holiday);
int extra_paint_index(const std::string& key);  // its color index (27 and up), or -1

// Enhanced My Colors (color mixer, D1): the signed-in mechanic's own mixed colors sit at these indexes, after a
// gap the extras will never reach, so saved cars keep pointing at the same slot.
constexpr size_t kMyColorBase = 200, kMyColors = 12;

// The color's name as the player sees it (chart colors and extras), or "" past the end.
std::string paint_name(size_t index);

// A new car gets a random color from the chart (the original rolls 0..26 with an equal chance each).
// roll: a number in [0, 1).
size_t pick_paint(size_t count, float roll);

// Enhanced: a vehicle with factory colors (car.json "colors") arrives in one of them 3 times in 4, otherwise any
// chart color. roll_any picks "factory or any", roll the color itself.
size_t pick_arrival_paint(const std::vector<int>& factory, size_t count, float roll_any, float roll);

}  // namespace gh
