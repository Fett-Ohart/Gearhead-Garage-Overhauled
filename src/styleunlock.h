// UI style unlocks (Enhanced, Settings "Style Unlocks", off by default = every style open). A style can name
// a goal (skins/index.json "unlock"); it opens for good once any mechanic on the sign-in list has met it, so
// one career opens it for all, and an old save opens what it already proves.
#pragma once
#include <set>
#include <string>
#include <vector>

namespace gh {

struct Mechanic;

// Goals: "" (always open), jobs25, rival, pickett, trackday, santa, scrap150, fit1000, badges30, chapters, secrets3 (3 secret badges), owner (beat Owner mode).
bool style_goal_met(const std::string& goal, const Mechanic& m);
// What the goal asks, for the Settings row ("Finish 25 jobs"). Unknown goals: "".
std::string style_goal_text(const std::string& goal);
// Of these styles (id, goal), the ids still locked for the mechanics given. Unknown goals stay locked.
std::set<std::string> locked_styles(const std::vector<std::pair<std::string, std::string>>& styles,
                                    const std::vector<const Mechanic*>& mechanics);

}  // namespace gh
