// Enhanced shop growth U6/U7: keepsakes earned along the way, shown on a shelf over the bench (trophy shelf), and
// the few pieces of reward equipment only the story gives (Old Hank's vintage tool chest, the race team's lift).
// All of it comes from titles the career already keeps, so nothing new is saved.
#pragma once

#include <string>
#include <vector>

#include "mechanic.h"

namespace gh::keepsakes {

enum class Kind { frame, plaque, cup, rosette, poster, egg };
struct Keepsake {
    const char* id;
    const char* name;  // as the Collection lists it
    const char* how;   // how to earn it
    Kind kind;
    float r, g, b;     // the plate, cup or ribbon color
};
const std::vector<Keepsake>& all();
bool earned(const Mechanic& m, const Keepsake& k);
std::vector<const Keepsake*> shelf(const Mechanic& m);  // earned ones, in shelf order
constexpr int kShelfMax = 8;

// U6 reward equipment
bool vintage_chest(const Mechanic& m);  // Hank's Pick (Chapter 2): Old Hank's barn-red tool chest
bool racing_lift(const Mechanic& m);    // Pit Crew Legend (Chapter 2 race season): the lift in Pit Crew Orange

// U8/K2: roadside sign and garage front styles, earned along the way. owner: a career on this computer beat
// Owner mode (unlocks::Machine). Chosen on the Shop Plans sheet's LOOKS tab; until then the newest earned one.
struct SignStyle { const char* id; const char* name; const char* how; };
const std::vector<SignStyle>& sign_styles();  // classic, gas, neon, gold
bool sign_open(const Mechanic& m, const std::string& id, bool owner);
std::string sign(const Mechanic& m, bool owner);  // the style shown
void set_sign(Mechanic& m, const std::string& id);
std::string next_sign(const Mechanic& m, bool owner);  // the next open style after the one shown

// U12: lot decorations, earned and kept.
bool lot_pump(const Mechanic& m);   // Every Last Job (Chapter 2): a vintage gas pump by the garage
bool lot_clock(const Mechanic& m);  // 100 random jobs: a neon clock on the garage wall
bool lot_tow(const Mechanic& m);    // King of the Road (Chapter 5): an old tow truck by the side wall

// U9/K2: the crew's shirt color and the shop patch, earned with ranks (and Owner mode). The patch also shows by
// your name at sign-in and on the roadside sign (you have no 3D model). Kept in Mechanic::crew ("uniform").
struct Uniform { const char* id; const char* name; const char* how; float r, g, b; };
const std::vector<Uniform>& uniforms();  // shirt colors
struct Patch { const char* id; const char* name; const char* how; };
const std::vector<Patch>& patches();     // wrench, gear, piston, star, crown, laurel, crest
bool uniform_open(const Mechanic& m, const std::string& id, bool owner);
bool patch_open(const Mechanic& m, const std::string& id, bool owner);
const Uniform& uniform(const Mechanic& m, bool owner);  // chosen, else the newest earned
const Patch& patch(const Mechanic& m, bool owner);
void next_uniform(Mechanic& m, bool owner);
void next_patch(Mechanic& m, bool owner);
// The patch as a round embroidered badge, size x size RGBA (transparent outside the badge).
std::vector<unsigned char> patch_picture(const std::string& id, int size);

}  // namespace gh::keepsakes
