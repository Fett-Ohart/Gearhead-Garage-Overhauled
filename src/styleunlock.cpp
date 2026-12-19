#include "styleunlock.h"

#include <algorithm>

#include "achievements.h"
#include "mechanic.h"

namespace gh {

namespace {
double stat(const Mechanic& m, const char* k) {
    auto it = m.stats.find(k);
    return it == m.stats.end() ? 0 : it->second;
}
}  // namespace

bool style_goal_met(const std::string& goal, const Mechanic& m) {
    if (goal.empty()) return true;
    if (goal == "jobs25") return m.completed_job_count() + m.random_done >= 25;
    if (goal == "rival") return std::find(m.titles.begin(), m.titles.end(), "Rival Beaten") != m.titles.end();
    if (goal == "pickett") return badge_earned(m, "picketts_favourite");
    if (goal == "trackday") return badge_earned(m, "track_day");
    if (goal == "santa") return badge_earned(m, "santas_helper");
    if (goal == "scrap150") return stat(m, "parts_scrapped") >= 150;
    if (goal == "fit1000") return badge_earned(m, "grease_monkey");
    if (goal == "badges30") return badges_earned(m) >= 30;
    if (goal == "chapters")
        return badge_earned(m, "chapter_one") && badge_earned(m, "every_last_job") && badge_earned(m, "two_wheel_legend");
    if (goal == "secrets3") return secret_count(m).found >= 3;  // shop growth U10
    if (goal == "handy") return m.skill >= 2;                     // shop growth U1: ranks
    if (goal == "expert") return m.skill >= 3;
    if (goal == "mekada") return m.skill >= 4;
    if (goal == "legend2w") return badge_earned(m, "two_wheel_legend");    // Chapter 3 done
    if (goal == "mudseason") return badge_earned(m, "mud_season_champion");  // Chapter 4 done
    if (goal == "owner") return stat(m, "owner_beaten") >= 1;   // K2: any career on this computer beat Owner mode
    return false;
}

std::string style_goal_text(const std::string& goal) {
    if (goal == "jobs25") return "Finish 25 jobs";
    if (goal == "rival") return "Beat the rival garage";
    if (goal == "pickett") return "Finish Mrs. Pickett's jobs";
    if (goal == "trackday") return "Win the track day";
    if (goal == "santa") return "Finish the Santa job";
    if (goal == "scrap150") return "Scrap 150 parts";
    if (goal == "fit1000") return "Bolt on 1,000 parts";
    if (goal == "badges30") return "Earn 30 badges";
    if (goal == "chapters") return "Finish every chapter";
    if (goal == "secrets3") return "Find 3 secret badges";
    if (goal == "handy") return "Reach Handy";
    if (goal == "expert") return "Reach Expert";
    if (goal == "mekada") return "Reach Mekada";
    if (goal == "legend2w") return "Finish Chapter 3";
    if (goal == "mudseason") return "Finish Chapter 4";
    if (goal == "owner") return "Beat Owner mode";
    return "";
}

std::set<std::string> locked_styles(const std::vector<std::pair<std::string, std::string>>& styles,
                                    const std::vector<const Mechanic*>& mechanics) {
    std::set<std::string> out;
    for (const auto& [id, goal] : styles) {
        if (goal.empty()) continue;
        bool open = false;
        for (const Mechanic* m : mechanics) open = open || (m && !m->sandbox && style_goal_met(goal, *m));
        if (!open) out.insert(id);
    }
    return out;
}

}  // namespace gh
