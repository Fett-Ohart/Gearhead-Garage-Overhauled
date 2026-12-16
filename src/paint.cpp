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
    // saves store a car's color by index.
    static const std::vector<ExtraPaint> list = {
        {"barn_red", "Barn Red", {124 / 256.0f, 18 / 256.0f, 12 / 256.0f}},
        {"ranger_green", "Ranger Green", {74 / 256.0f, 84 / 256.0f, 34 / 256.0f}},
        {"candy_apple_red", "Candy Apple Red", {236 / 256.0f, 8 / 256.0f, 16 / 256.0f}},
        {"primer_grey", "Primer Gray", {152 / 256.0f, 150 / 256.0f, 140 / 256.0f}},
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
        // Paint round 2 (D3): twenty colors earned with badges, shown on the chart once the badge is in
        {"mekada_gold", "Mekada Gold", {201 / 256.0f, 152 / 256.0f, 40 / 256.0f}, "badge:mekada"},
        {"money_green", "Money Green", {34 / 256.0f, 110 / 256.0f, 60 / 256.0f}, "badge:six_figures"},
        {"midnight_purple", "Midnight Purple", {46 / 256.0f, 20 / 256.0f, 70 / 256.0f}, "badge:night_owl"},
        {"sunset_orange", "Sunset Orange", {238 / 256.0f, 120 / 256.0f, 52 / 256.0f}, "badge:rainbow"},
        {"rust_bucket", "Rust Bucket", {120 / 256.0f, 58 / 256.0f, 28 / 256.0f}, "badge:rat_rod"},
        {"scrapyard_teal", "Scrapyard Teal", {60 / 256.0f, 120 / 256.0f, 96 / 256.0f}, "badge:junkyard_dog"},
        {"hayloft_tan", "Hayloft Tan", {196 / 256.0f, 164 / 256.0f, 112 / 256.0f}, "badge:barn_find"},
        {"cafe_racer_silver", "Cafe Racer Silver", {176 / 256.0f, 180 / 256.0f, 186 / 256.0f}, "badge:two_wheel_legend"},
        {"hellfire_red", "Hellfire Red", {200 / 256.0f, 24 / 256.0f, 8 / 256.0f}, "badge:doom_driver"},
        {"showroom_ivory", "Showroom Ivory", {236 / 256.0f, 228 / 256.0f, 204 / 256.0f}, "badge:collector"},
        {"legend_blue", "Legend Blue", {20 / 256.0f, 70 / 256.0f, 150 / 256.0f}, "badge:legend"},
        {"holly_green", "Holly Green", {16 / 256.0f, 92 / 256.0f, 44 / 256.0f}, "badge:holiday_spirit"},
        {"pearl_white", "Pearl White", {224 / 256.0f, 228 / 256.0f, 244 / 256.0f}, "badge:full_spectrum"},
        {"graveyard_green", "Graveyard Green", {150 / 256.0f, 220 / 256.0f, 70 / 256.0f}, "badge:graveyard_shift"},
        {"guest_book_blue", "Guest Book Blue", {80 / 256.0f, 140 / 256.0f, 200 / 256.0f}, "badge:special_guest"},
        {"vip_violet", "VIP Violet", {110 / 256.0f, 40 / 256.0f, 150 / 256.0f}, "badge:all_the_specials"},
        {"hometown_blue", "Hometown Blue", {40 / 256.0f, 90 / 256.0f, 130 / 256.0f}, "badge:know_everybody"},
        {"chatterbox_coral", "Chatterbox Coral", {240 / 256.0f, 118 / 256.0f, 100 / 256.0f}, "badge:word_of_mouth"},
        {"bare_metal", "Bare Metal", {160 / 256.0f, 162 / 256.0f, 170 / 256.0f}, "badge:ground_up"},
        {"factory_fresh_red", "Factory Fresh Red", {178 / 256.0f, 20 / 256.0f, 28 / 256.0f}, "badge:like_new"},
        // holiday colors (holiday pick K1): a holiday's visitor job, or the first December Sleigh job, puts them on the chart
        {"pumpkin_orange", "Pumpkin Orange", {226 / 256.0f, 104 / 256.0f, 10 / 256.0f}, "holiday:halloween"},
        {"candy_cane_red", "Candy Cane Red", {214 / 256.0f, 30 / 256.0f, 52 / 256.0f}, "holiday:christmas"},
        {"shamrock_green", "Shamrock Green", {0 / 256.0f, 150 / 256.0f, 80 / 256.0f}, "holiday:stpatrick"},
        {"robins_egg", "Robin's Egg", {140 / 256.0f, 212 / 256.0f, 214 / 256.0f}, "holiday:easter"},
        {"peep_yellow", "Peep Yellow", {250 / 256.0f, 226 / 256.0f, 80 / 256.0f}, "holiday:easter"},
        {"bunny_pink", "Bunny Pink", {244 / 256.0f, 176 / 256.0f, 200 / 256.0f}, "holiday:easter"},
        // Chapter 4 "Mud Season" payoffs: Beach Week and the Mud Bog
        {"dune_sand", "Dune Sand", {214 / 256.0f, 182 / 256.0f, 124 / 256.0f}},
        {"marsh_green", "Marsh Green", {44 / 256.0f, 100 / 256.0f, 74 / 256.0f}},
        // trade-only colors (trades K5): only a customer's trade at pickup puts them on the chart
        {"swap_meet_blue", "Swap Meet Blue", {52 / 256.0f, 96 / 256.0f, 168 / 256.0f}, "trade"},
        {"flea_market_mint", "Flea Market Mint", {150 / 256.0f, 214 / 256.0f, 180 / 256.0f}, "trade"},
        {"barter_bronze", "Barter Bronze", {150 / 256.0f, 96 / 256.0f, 48 / 256.0f}, "trade"},
        {"garage_sale_green", "Garage Sale Green", {96 / 256.0f, 140 / 256.0f, 40 / 256.0f}, "trade"},
        {"trading_post_tan", "Trading Post Tan", {184 / 256.0f, 150 / 256.0f, 104 / 256.0f}, "trade"},
        {"handshake_maroon", "Handshake Maroon", {104 / 256.0f, 22 / 256.0f, 40 / 256.0f}, "trade"},
        // Diagnose jobs (gap check N5): rare rewards for a hard diagnosis (diagnose.h hard_reward)
        {"stethoscope_silver", "Stethoscope Silver", {140 / 256.0f, 165 / 256.0f, 190 / 256.0f}, "diag:hard"},
        {"check_engine_amber", "Check Engine Amber", {255 / 256.0f, 176 / 256.0f, 0 / 256.0f}, "diag:hard"},
        // holiday arcs (story/holidays.json): each arc's payoff color
        {"graveyard_purple", "Graveyard Purple", {74 / 256.0f, 28 / 256.0f, 96 / 256.0f}},
        {"old_glory_blue", "Old Glory Blue", {30 / 256.0f, 44 / 256.0f, 110 / 256.0f}},
        {"cranberry", "Cranberry", {140 / 256.0f, 20 / 256.0f, 48 / 256.0f}},
        {"lucky_green", "Lucky Green", {20 / 256.0f, 168 / 256.0f, 72 / 256.0f}},
        {"sweetheart_red", "Sweetheart Red", {200 / 256.0f, 30 / 256.0f, 70 / 256.0f}},
        {"easter_lilac", "Easter Lilac", {190 / 256.0f, 160 / 256.0f, 220 / 256.0f}},
        // shop growth K2: a career on this computer beat Owner mode (unlocks.h carries it to every career)
        {"owners_gold", "Owner's Gold", {212 / 256.0f, 170 / 256.0f, 52 / 256.0f}, "owner"},
        // shop growth U13: secret customers' colors (story/farm.json 320-323), off the lists until given
        {"swap_teal", "Swap Teal", {40 / 256.0f, 150 / 256.0f, 150 / 256.0f}, "secret"},
        {"graveyard_blue", "Graveyard Shift Blue", {50 / 256.0f, 80 / 256.0f, 150 / 256.0f}, "secret"},
        {"lucky_lime", "Lucky Lime", {170 / 256.0f, 220 / 256.0f, 40 / 256.0f}, "secret"},
        {"phoenix_orange", "Phoenix Orange", {255 / 256.0f, 130 / 256.0f, 60 / 256.0f}, "secret"},
    };
    return list;
}

std::vector<std::string> holiday_paints(const std::string& holiday) {
    std::vector<std::string> out;
    if (holiday.empty()) return out;
    for (const auto& e : extra_paints()) if (std::string(e.source) == "holiday:" + holiday) out.push_back(e.key);
    return out;
}

int extra_paint_index(const std::string& key) {
    const auto& l = extra_paints();
    for (size_t i = 0; i < l.size(); ++i) if (key == l[i].key) return int(kChartColors + i);
    return -1;
}

size_t pick_arrival_paint(const std::vector<int>& factory, size_t count, float roll_any, float roll) {
    if (factory.empty() || count == 0 || roll_any >= 0.75f) return pick_paint(count, roll);
    const size_t i = size_t(factory[pick_paint(factory.size(), roll)]);
    return i < count ? i : pick_paint(count, roll);
}

std::string paint_name(size_t index) {
    // The chart's 27 colors in Gfx24/PaintColors order (the original never named them).
    static const char* chart[kChartColors] = {
        "Black", "Midnight Blue", "Royal Blue", "Oxblood", "Plum", "Violet", "Brick Red", "Raspberry", "Orchid",
        "Safety Orange", "Dusty Rose", "Lilac", "Olive Drab", "Gunmetal Gray", "Periwinkle", "Forest Green",
        "Deep Teal", "Lake Blue", "Kelly Green", "Sea Green", "Aqua", "Lime", "Mint", "Ice Blue", "Canary Yellow",
        "Cream", "White"};
    if (index < kChartColors) return chart[index];
    const auto& l = extra_paints();
    if (index - kChartColors < l.size()) return l[index - kChartColors].name;
    if (index >= kMyColorBase && index < kMyColorBase + kMyColors) return "My Color " + std::to_string(index - kMyColorBase + 1);
    return "";
}

size_t pick_paint(size_t count, float roll) {
    if (count == 0) return 0;
    return std::min(count - 1, size_t(std::max(0.0f, roll) * float(count)));
}

}  // namespace gh
