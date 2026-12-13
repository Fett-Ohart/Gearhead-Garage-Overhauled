#include "paintunlock.h"

#include <algorithm>

#include "achievements.h"
#include "mechanic.h"
#include "naughty.h"
#include "paint.h"

namespace gh {

namespace {
bool has_unlock(const Mechanic& m, const char* key) { return std::find(m.unlocks.begin(), m.unlocks.end(), key) != m.unlocks.end(); }
double stat_of(const Mechanic& m, const char* key) { auto it = m.stats.find(key); return it == m.stats.end() ? 0.0 : it->second; }
}  // namespace

const char* finish_label(int id) {
    static const char* names[kFinishCount] = {"Gloss", "Metallic", "Pearl", "Matte", "Metalflake", "Candy", "Colour-Shift",
                                              "Satin", "Chrome", "Brushed", "Frost", "Glow", "Prism", "Patina"};
    return id >= 0 && id < kFinishCount ? names[id] : "";
}

bool finish_open(const Mechanic& m, int id) {
    if (m.sandbox) return true;
    switch (id) {
        case kPearl: return has_unlock(m, "finish:pearl") || m.job_done(144);           // Pearl, special customer
        case kCandy: return has_unlock(m, "finish:candy") || m.job_done(109);           // Mrs. Pickett's Candy Apple Red
        case kShift: return badge_earned(m, "full_spectrum");                           // secret: every chart colour
        case kChrome: return m.skill >= 4;                                              // Mekada
        case kBrushed: return m.skill >= 3 || (paint_booth_in_game() && has_paint_booth(m));  // Expert or the booth
        case kFrost: return m.skill >= 2;                                               // Handy
        case kGlow: return badge_earned(m, "graveyard_shift");                          // secret: paint after midnight
        case kPrism: return has_unlock(m, "finish:prism") || m.job_done(142);           // the gambler (special)
        case kPatina: return stat_of(m, "rat_rods") >= 1;                               // a rat rod job done Rusty
        default: return id >= 0 && id < kFinishCount;
    }
}

std::string finish_hint(int id) {
    switch (id) {
        case kPearl: return "A special customer's trick";
        case kCandy: return "A Chapter 2 payoff";
        case kShift: case kGlow: return "???";
        case kChrome: return "Reach Mekada";
        case kBrushed: return "Reach Expert";
        case kFrost: return "Reach Handy";
        case kPrism: return "A special customer's trick";
        case kPatina: return "Finish a rat rod job";
        default: return "";
    }
}

int finish_cost(int id, bool booth) {
    static const int cost[kFinishCount] = {0, 100, 200, 80, 250, 300, 450, 80, 600, 350, 150, 250, 350, 150};
    if (id <= 0 || id >= kFinishCount) return 0;
    return booth ? cost[id] * 3 / 4 : cost[id];
}

bool paint_booth_in_game() { return false; }
bool has_paint_booth(const Mechanic& m) { return has_unlock(m, "equip:paint_booth"); }

bool extra_paint_open(const Mechanic& m, size_t k) {
    const auto& l = extra_paints();
    if (k >= l.size()) return false;
    const std::string key = l[k].key;
    if (std::find(m.paints.begin(), m.paints.end(), key) != m.paints.end()) return true;
    const std::string src = l[k].source;
    if (src.rfind("badge:", 0) == 0 && badge_earned(m, src.substr(6))) return true;
    if (m.sandbox) {
        const auto& np = naughty::paints();
        return std::find(np.begin(), np.end(), key) == np.end();
    }
    return false;
}

bool mixer_open(const Mechanic& m) { return m.sandbox || m.skill >= 2 || (paint_booth_in_game() && has_paint_booth(m)); }

}  // namespace gh
