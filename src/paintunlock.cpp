#include "paintunlock.h"

#include <algorithm>

#include "achievements.h"
#include "mechanic.h"
#include "naughty.h"
#include "carlook.h"
#include "paint.h"

namespace gh {

namespace {
bool has_unlock(const Mechanic& m, const char* key) { return std::find(m.unlocks.begin(), m.unlocks.end(), key) != m.unlocks.end(); }
double stat_of(const Mechanic& m, const char* key) { auto it = m.stats.find(key); return it == m.stats.end() ? 0.0 : it->second; }
}  // namespace

const char* finish_label(int id) {
    static const char* names[kFinishCount] = {"Gloss", "Metallic", "Pearl", "Matte", "Metalflake", "Candy", "Color-Shift",
                                              "Satin", "Chrome", "Brushed", "Frost", "Glow", "Prism", "Patina"};
    return id >= 0 && id < kFinishCount ? names[id] : "";
}

bool finish_open(const Mechanic& m, int id) {
    if (m.sandbox) return true;
    switch (id) {
        case kPearl: return has_unlock(m, "finish:pearl") || m.job_done(144);           // Pearl, special customer
        case kCandy: return has_unlock(m, "finish:candy") || m.job_done(109);           // Mrs. Pickett's Candy Apple Red
        case kShift: return badge_earned(m, "full_spectrum");                           // secret: every chart color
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
        case kBrushed: return "Reach Expert or build a Paint Booth";
        case kFrost: return "Reach Handy";
        case kPrism: return "A special customer's trick";
        case kPatina: return "Finish a rat rod job";
        default: return "Open from the start";
    }
}

int finish_cost(int id, bool booth) {
    static const int cost[kFinishCount] = {0, 100, 200, 80, 250, 300, 450, 80, 600, 350, 150, 250, 350, 150};
    if (id <= 0 || id >= kFinishCount) return 0;
    return booth ? cost[id] * 3 / 4 : cost[id];
}

bool paint_booth_in_game() { return true; }  // shop growth: the Paint Booth is a Shop Plans step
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

std::vector<PaintUnlock> paint_collection(const Mechanic& m) {
    std::vector<PaintUnlock> out;
    for (int id = 1; id < kFinishCount; ++id) {
        const bool open = finish_open(m, id);
        const bool secret = id == kShift || id == kGlow;
        std::string hint = finish_hint(id);
        if (secret && open) hint = id == kShift ? "Badge: Full Spectrum" : "Badge: Graveyard Shift";
        out.push_back({"Finishes", finish_label(id), open, hint});
    }
    const auto& np = naughty::paints();
    for (size_t k = 0; k < extra_paints().size(); ++k) {
        const ExtraPaint& e = extra_paints()[k];
        const bool open = extra_paint_open(m, k);
        const bool naughty = std::find(np.begin(), np.end(), std::string(e.key)) != np.end();
        if (naughty && !open) continue;  // the Naughty Sleigh secret stays off the list until found
        if (std::string(e.source) == "secret" && !open) continue;  // secret customers' colors (shop growth U13): the same
        std::string hint = "A story reward";
        if (std::string(e.source).rfind("badge:", 0) == 0) {
            hint = "Badge";
            for (const auto& b : badges())
                if (std::string(e.source).substr(6) == b.id) hint = std::string("Badge: ") + (b.secret && !open ? "???" : b.name);
        }
        if (naughty) hint = "A secret";
        if (std::string(e.source) == "trade") hint = "A customer's trade";
        if (std::string(e.source) == "owner") hint = "Beat Owner mode on this computer";
        if (std::string(e.source) == "secret") hint = "A secret customer";
        if (std::string(e.source) == "diag:hard") hint = "Rare: a hard diagnose job, solved clean";
        if (std::string(e.source).rfind("holiday:", 0) == 0) {
            const std::string h = std::string(e.source).substr(8);
            hint = h == "christmas" ? "Holiday: fix Santa's Sleigh in December"
                 : h == "halloween" ? "Holiday: a Halloween visitor"
                 : h == "stpatrick" ? "Holiday: a St. Patrick's Day visitor"
                 : h == "easter"    ? "Holiday: an Easter visitor" : "A holiday visitor";
        }
        out.push_back({"Colors", e.name, open, hint});
    }
    out.push_back({"Colors", "Color Mixer", mixer_open(m), paint_booth_in_game() ? "Reach Handy or build a Paint Booth" : "Reach Handy"});
    out.push_back({"Extras", "Gold Rims", look_open(m, LookOption::rim_gold), "Reach Expert"});
    out.push_back({"Extras", "Blackout Trim", look_open(m, LookOption::blackout), "Reach Handy"});
    out.push_back({"Extras", "Engine Bay Colors", look_open(m, LookOption::bay), "Reach Expert"});
    const bool glow = look_open(m, LookOption::underglow);
    out.push_back({"Extras", "Underglow", glow, glow ? "Graveyard Shift and a Glow car" : "???"});
    return out;
}

}  // namespace gh
