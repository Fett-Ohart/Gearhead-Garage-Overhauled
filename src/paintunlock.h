// Enhanced paint finishes (OwnedCar.finish): which ones a mechanic has opened, what they cost, and their names.
// Gloss (0) and the original-era four (metallic, pearl, matte, metalflake) came first; paint round 2 added nine.
#pragma once

#include <string>
#include <vector>

namespace gh {

struct Mechanic;

enum FinishId {
    kGloss = 0, kMetallic, kPearl, kMatte, kMetalflake,
    kCandy, kShift, kSatin, kChrome, kBrushed, kFrost, kGlow, kPrism, kPatina,
    kFinishCount
};

const char* finish_label(int id);      // as on the finish list ("Candy", "Colour-Shift")
// Opened for this mechanic: story payoffs, ranks, secret badges, a special customer (see paintunlock.cpp).
// Sandbox has every one.
bool finish_open(const Mechanic& m, int id);
// How it is opened, for the Collection page ("Reach Expert"), "" when always open. Secret ones say "???".
std::string finish_hint(int id);
// What a whole-car respray in this finish costs (Enhanced; plain gloss and the aged looks are free), less in a
// paint booth.
int finish_cost(int id, bool booth);
// The shop growth thread's paint booth (E3): false until that equipment exists in the game. When it does, it sets
// the "equip:paint_booth" unlock and this turns true.
bool paint_booth_in_game();
// Extra chart colours (extra_paints index k): a story reward in Mechanic::paints, or a badge colour once the badge
// is earned. Sandbox: every story and badge colour (the naughty secret's stay secret).
bool extra_paint_open(const Mechanic& m, size_t k);
// Every paint unlock for a Collection page (shop growth U15, paint round 2 E5): group ("Finishes", "Colours",
// "Extras"), name, open for this mechanic, and how to get it (secret ones read "???" until open).
struct PaintUnlock { std::string group, name; bool open = false; std::string hint; };
std::vector<PaintUnlock> paint_collection(const Mechanic& m);
// The colour mixer (D1) and My Colours: from Handy, or with the paint booth. Sandbox: open.
bool mixer_open(const Mechanic& m);
bool has_paint_booth(const Mechanic& m);

}  // namespace gh
