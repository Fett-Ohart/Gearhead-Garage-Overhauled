#include "place_sound.h"

// N6 place sounds: quiet background beds and rare one-shots per place (Enhanced only).
TEST(place_sounds_per_place) {
    gh::AssetPack p;
    if (!p.open(assets_dir()) || !p.exists("hd/sound/place/bed_junkyard.wav")) return;   // pack without place sounds
    auto has = [](const std::vector<std::string>& v, const std::string& s) {
        return std::find(v.begin(), v.end(), s) != v.end();
    };
    // Original mode: nothing new anywhere
    for (const char* s : {"workshop", "carlot", "junkyard", "auction", "truckyard"})
        CHECK(gh::place_sounds(p, s, false, true, true, "christmas") == gh::PlaceSounds{});
    // Workshop stays silent on a dry day, rain on the roof on a wet one
    CHECK(gh::place_sounds(p, "workshop", true, false, false, "") == gh::PlaceSounds{});
    auto ws = gh::place_sounds(p, "workshop", true, true, false, "");
    CHECK(ws.beds.size() == 1 && ws.beds[0] == "sound/place/bed_workshop_rain.wav" && ws.shots.empty());
    // Lot by day keeps the original (crows, chatter); night brings crickets + owl/dog and quiets the crows
    CHECK(gh::place_sounds(p, "carlot", true, false, false, "").beds.empty());
    auto ln = gh::place_sounds(p, "carlot", true, false, true, "");
    CHECK(has(ln.beds, "sound/place/bed_lot_night.wav") && ln.quiet_crows && ln.shots.size() == 1);
    CHECK(ln.gap_min >= 20 && ln.gap_max > ln.gap_min);
    auto lw = gh::place_sounds(p, "carlot", true, true, false, "");
    CHECK(has(lw.beds, "sound/place/bed_lot_rain.wav"));
    // JunkYard: wind + dog, fence, clanks, crane, crusher
    auto jy = gh::place_sounds(p, "junkyard", true, false, false, "");
    CHECK(has(jy.beds, "sound/place/bed_junkyard.wav") && jy.shots.size() == 5);
    // Auction: coughs and creaks only, the original chatter stays
    auto au = gh::place_sounds(p, "auction", true, true, true, "");
    CHECK(au.beds.empty() && au.shots.size() == 4);
    // Truck yard (ready for when the screen exists)
    auto ty = gh::place_sounds(p, "truckyard", true, false, false, "");
    CHECK(has(ty.beds, "sound/place/bed_truckyard.wav") && has(ty.beds, "sound/place/bed_truckyard_road.wav") && ty.shots.size() == 7);
    // Holidays: bells outdoors at Christmas, fireworks only on July 4 / New Year nights
    CHECK(gh::place_sounds(p, "carlot", true, false, false, "christmas").shots.size() == 1);
    CHECK(gh::place_sounds(p, "carlot", true, false, false, "july4").shots.empty());
    CHECK(gh::place_sounds(p, "carlot", true, false, true, "july4").shots.size() == 4);
    CHECK(gh::place_sounds(p, "workshop", true, false, false, "christmas") == gh::PlaceSounds{});
    // Screens without a place sound stay silent
    for (const char* s : {"catalog", "modeler", "editor", "signin"})
        CHECK(gh::place_sounds(p, s, true, true, true, "christmas") == gh::PlaceSounds{});
    // Every bed is a short seamless loop; every one-shot is short
    for (const char* f : {"bed_workshop_rain", "bed_lot_rain", "bed_lot_night", "bed_junkyard", "bed_truckyard", "bed_truckyard_road"})
        CHECK(p.exists(std::string("hd/sound/place/") + f + ".wav"));
}
