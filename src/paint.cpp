#include "paint.h"

#include <algorithm>

namespace gh {

std::vector<Rgb> load_paint_colors(const AssetPack& pack) {
    std::vector<Rgb> out;
    auto img = pack.load_image("gfx/Gfx24/paintcolors.png");
    if (!img) return out;
    for (size_t i = 0; i + 3 < img->rgba.size(); i += 4)
        out.push_back({img->rgba[i] / 256.0f, img->rgba[i + 1] / 256.0f, img->rgba[i + 2] / 256.0f});
    if (out.size() != kChartColors) return out;  // a chart we don't know: no extras after it
    for (const auto& e : extra_paints()) out.push_back(e.rgb);
    return out;
}

const std::vector<ExtraPaint>& extra_paints() {
    // Barn Red: Old Hank's barn (Chapter 2, job 120), deeper and darker than the chart's Brick Red.
    // The others: Chapter 2 payoffs (Rita, Mrs. Pickett, Vinnie, the Thunderbird, the race team). Keep the order:
    // saves store a car's colour by index.
    static const std::vector<ExtraPaint> list = {
        {"barn_red", "Barn Red", {124 / 256.0f, 18 / 256.0f, 12 / 256.0f}},
        {"ranger_green", "Ranger Green", {74 / 256.0f, 84 / 256.0f, 34 / 256.0f}},
        {"candy_apple_red", "Candy Apple Red", {236 / 256.0f, 8 / 256.0f, 16 / 256.0f}},
        {"primer_grey", "Primer Grey", {152 / 256.0f, 150 / 256.0f, 140 / 256.0f}},
        {"harvest_gold", "Harvest Gold", {218 / 256.0f, 148 / 256.0f, 16 / 256.0f}},
        {"pit_crew_orange", "Pit Crew Orange", {255 / 256.0f, 80 / 256.0f, 0 / 256.0f}},
        // Chapter 3 "Two Wheels" payoffs: the Bike Bay, Track Day and Ride Out acts
        {"candy_tangerine", "Candy Tangerine", {250 / 256.0f, 96 / 256.0f, 20 / 256.0f}},
        {"racing_green", "Racing Green", {0 / 256.0f, 66 / 256.0f, 37 / 256.0f}},
        {"bobber_black", "Bobber Black", {22 / 256.0f, 20 / 256.0f, 24 / 256.0f}},
        // the Naughty Sleigh secret (naughty.h), for every mechanic once it's open
        {"krampus_black", "Krampus Black", {40 / 256.0f, 6 / 256.0f, 10 / 256.0f}},
        {"coal_dust", "Coal Dust", {46 / 256.0f, 44 / 256.0f, 46 / 256.0f}},
        {"naughty_red", "Naughty Red", {150 / 256.0f, 0 / 256.0f, 26 / 256.0f}},
        {"brimstone", "Brimstone", {170 / 256.0f, 52 / 256.0f, 8 / 256.0f}},
        {"krampus_fur", "Krampus Fur", {58 / 256.0f, 40 / 256.0f, 30 / 256.0f}},
        {"frostbite", "Frostbite", {170 / 256.0f, 196 / 256.0f, 212 / 256.0f}},
    };
    return list;
}

int extra_paint_index(const std::string& key) {
    const auto& l = extra_paints();
    for (size_t i = 0; i < l.size(); ++i) if (key == l[i].key) return int(kChartColors + i);
    return -1;
}

std::string paint_name(size_t index) {
    // The chart's 27 colours in Gfx24/PaintColors order (the original never named them).
    static const char* chart[kChartColors] = {
        "Black", "Midnight Blue", "Royal Blue", "Oxblood", "Plum", "Violet", "Brick Red", "Raspberry", "Orchid",
        "Safety Orange", "Dusty Rose", "Lilac", "Olive Drab", "Gunmetal Grey", "Periwinkle", "Forest Green",
        "Deep Teal", "Lake Blue", "Kelly Green", "Sea Green", "Aqua", "Lime", "Mint", "Ice Blue", "Canary Yellow",
        "Cream", "White"};
    if (index < kChartColors) return chart[index];
    const auto& l = extra_paints();
    if (index - kChartColors < l.size()) return l[index - kChartColors].name;
    return "";
}

size_t pick_paint(size_t count, float roll) {
    if (count == 0) return 0;
    return std::min(count - 1, size_t(std::max(0.0f, roll) * float(count)));
}

}  // namespace gh
