// Mechanic skill levels (the original's table, set up at start-up next to Gfx24 loading).
// Each level gives the ranges new cars are made from: part condition (0 worst .. 3 best), how much it
// varies between parts, and the share of the stock parts that are fitted at all.
#pragma once

#include <array>

namespace gh {

struct Range {
    float lo = 0, hi = 0;
    float pick(float roll) const { return lo + (hi - lo) * roll; }  // roll in [0, 1)
};

struct SkillLevel {
    const char* name;
    Range condition, spread, fitted;
};

inline constexpr std::array<SkillLevel, 5> kSkillLevels{{
    {"Learning", {3, 3}, {0, 0}, {0.95f, 1.0f}},
    {"Novice", {2, 3}, {1, 2}, {0.85f, 0.9f}},
    {"Handy", {0, 3}, {0, 2}, {0.75f, 0.85f}},
    {"Expert", {0, 2}, {0, 1}, {0.3f, 0.6f}},
    {"Mekada", {0, 1}, {0, 1}, {0.05f, 0.3f}},
}};

// The original clamps the index the same way (below 0 = Learning, 5 or more = Mekada).
inline const SkillLevel& skill_level(int index) {
    return kSkillLevels[index < 0 ? 0 : index > 4 ? 4 : size_t(index)];
}

}  // namespace gh
