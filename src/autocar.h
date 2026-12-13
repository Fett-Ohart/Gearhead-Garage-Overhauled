// A car in play (auto.cpp in the original): which of its parts are fitted, and in what condition.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "cardef.h"
#include "skill.h"

namespace gh {

struct FittedPart {
    int id = -1;
    int condition = 3;   // 0 worst .. 3 best (the original's grades)
    bool bolted = true;  // bolts still in (the Impact Wrench takes them out)
    float wiggle = 0;    // price offset of this part, -0.1 .. 0.1 (0x43dde0)
    uint32_t bolts_out = 0;  // one bit per PD_BOLT taken out with the Impact Wrench
    int size = 0;        // Enhanced tyre size 0 Stock, 1 Big, 2 Huge (parts that "sizes"; src/stance.h)
    bool wide = false;   // Enhanced Wide tyre
    std::string lib;     // Enhanced class kit: the library part it came from ("" none)
};

// What a part is worth and what fixing it costs (0x43e03a, 0x43e151, 0x43e0bc). Prices run from the part's
// COSTMIN (worn out) towards COSTMAX (perfect), nudged by its own wiggle.
float part_value(const PartDef& d, int condition, float wiggle);
float repair_cost(const PartDef& d, int condition, float wiggle);  // half of what perfect would add
float junk_value(const PartDef& d, int condition, float wiggle);   // what the junkyard pays
class Auto;
float car_value(const Auto& car);  // what its fitted parts are worth together (the auction's guide)
int missing_stock_parts(const Auto& car);  // stock parts not on the car (nothing standing in for them)
int condition_percent(const Auto& car);    // what its parts are worth against a perfect stock car, 0..100
inline uint32_t all_bolts(const PartDef& d) {
    size_t n = d.bolts.size() < 32 ? d.bolts.size() : 32;
    return n == 32 ? 0xffffffffu : (1u << n) - 1u;
}

// Answer of a fit or removal check, like the original's result codes.
struct FitCheck {
    enum Code { ok = 0, already_fitted = 1, needs_parts = 2, blocked = 3, not_fitted = 4, conflict = 5 };
    Code code = ok;
    std::vector<int> parts;  // the parts in the way, or the ones still needed
    explicit operator bool() const { return code == ok; }
};

class Auto {
public:
    using Random = std::function<float()>;  // returns a number in [0, 1)

    explicit Auto(const CarDef& def) : def_(&def) {}
    const CarDef& def() const { return *def_; }
    const std::vector<FittedPart>& fitted() const { return fitted_; }

    const FittedPart* find(int id) const;
    FittedPart* find(int id) { return const_cast<FittedPart*>(static_cast<const Auto*>(this)->find(id)); }
    bool is_fitted(int id) const { return find(id) != nullptr; }
    // A fitted part sharing a mutex bit with part id (hood vs performance hood), or nullptr.
    const FittedPart* conflict(int id) const;

    FitCheck can_attach(int id) const;   // original 0x4431cc
    FitCheck can_remove(int id) const;   // original 0x443344
    bool attach(int id, int condition, float wiggle = 0);  // fits the part if can_attach allows it
    bool remove(int id);                 // takes it off if can_remove allows it

    // Builds a fresh car the way the original does for the car lot, auction and jobs (0x443628):
    // shuffles the parts, then fits stock parts (with whatever they sit on) until the skill level's share
    // of stock parts is reached. Conditions come from the skill level's ranges.
    void random_fill(const SkillLevel& skill, const Random& rnd);
    // Every stock part fitted in its first-listed form, all in the given condition.
    void fill_stock(int condition = 3);

    // Enhanced parts kit: fits every stock kit part still missing that can go on, in the given condition
    // (a car from an older save, or one made while the kit was off). Returns how many went on.
    int fit_missing_kit(int condition = 3);

    // Puts back a saved set of fitted parts as they were (no fit checks; unknown ids are dropped).
    void set_fitted(std::vector<FittedPart> parts);

    // Mesh nodes of parts that are not fitted (to hide when drawing).
    std::vector<std::string> hidden_nodes() const;
    bool stood_in(int id) const;  // a fitted part lists id in its stands_for

private:
    bool add_random(int id, float cond, float spread, int max_parts, bool allow_custom, const Random& rnd);  // 0x44345a
    const CarDef* def_;
    std::vector<FittedPart> fitted_;
};

}  // namespace gh
