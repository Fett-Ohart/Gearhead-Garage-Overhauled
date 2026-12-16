#include "unlocks.h"

#include <algorithm>

#include "achievements.h"
#include "crew.h"
#include "flips.h"
#include "office.h"
#include "paint.h"
#include "paintunlock.h"
#include "ranks.h"
#include "shopbays.h"
#include "shopplans.h"
#include "wallpaper.h"

namespace gh::unlocks {

namespace {
bool has_title(const Mechanic& m, const std::string& t) { return std::find(m.titles.begin(), m.titles.end(), t) != m.titles.end(); }
double stat(const Mechanic& m, const std::string& k) {
    const auto it = m.stats.find(k);
    return it == m.stats.end() ? 0.0 : it->second;
}
struct TitleRule { const char* name; const char* how; bool (*met)(const Mechanic&); };
const std::vector<TitleRule>& title_rules() {
    static const std::vector<TitleRule> v = {
        {"Shop Owner", "Built a second bay", [](const Mechanic& m) { return bays::full(m) >= 2; }},
        {"Garage Boss", "Built all four bays", [](const Mechanic& m) { return bays::full(m) >= 4; }},
        {"Boss of the Crew", "Had three hires on the floor at once", [](const Mechanic& m) {
             int n = 0;
             for (const auto& s : m.staff) n += s.role == StaffRole::crew ? 1 : 0;
             return n >= 3;
         }},
        {"Fully Equipped", "Bought every tool in Shop Plans", [](const Mechanic& m) {
             for (const char* id : {"lift", "air_tools", "paint_booth", "office_pc"}) if (!plans::has(m, id)) return false;
             return true;
         }},
        {"Deal Maker", "A crew flip cleared $5,000", [](const Mechanic& m) { return stat(m, "flip_big_score") >= 1; }},
        {"Master Mekada", "Reached Master Mekada", [](const Mechanic& m) { return ranks::tier(m) >= 5; }},
        {"Grand Mekada", "Reached Grand Mekada", [](const Mechanic& m) { return ranks::tier(m) >= 6; }},
        {"Secret Keeper", "Found every secret badge", [](const Mechanic& m) {
             const SecretCount c = secret_count(m);
             return c.total > 0 && c.found >= c.total;
         }},
    };
    return v;
}
}  // namespace

bool story_done(const Mechanic& m) {
    for (const char* b : {"chapter_one", "every_last_job", "two_wheel_legend", "mud_season_champion", "king_of_the_road"})
        if (!badge_earned(m, b)) return false;
    return true;
}

OwnerGoal owner_goal(const Mechanic& m, int people_met) {
    OwnerGoal g;
    g.story = story_done(m);
    g.jobs_done = m.random_done;
    g.jobs = m.random_done >= kOwnerJobs;
    g.people_met = people_met;
    g.people = people_met >= kOwnerPeople;
    g.garage = bays::full(m) >= 4;
    return g;
}

bool owner_beaten(const Mechanic& m) { return stat(m, "owner_beaten") >= 1; }

bool mark_owner_beaten(Mechanic& m, int people_met, const std::string& date) {
    if (!m.owner || m.sandbox || owner_beaten(m) || !owner_goal(m, people_met).met()) return false;
    m.stats["owner_beaten"] = 1;
    earn_title(m, "Proprietor", "Beat Owner mode", date);
    return true;
}

std::string owner_progress(const Mechanic& m, int people_met) {
    if (owner_beaten(m)) return "Beaten";
    const OwnerGoal g = owner_goal(m, people_met);
    const int n = int(g.story) + int(g.jobs) + int(g.people) + int(g.garage);
    return std::to_string(n) + " of 4 goals";
}

Machine machine(const std::vector<const Mechanic*>& all) {
    Machine mc;
    for (const Mechanic* m : all) {
        if (!m) continue;
        mc.owner = mc.owner || owner_beaten(*m);
        mc.grand = mc.grand || ranks::tier(*m) >= 6;
    }
    return mc;
}

std::vector<std::string> carry(Mechanic& m, const Machine& mc, const std::string& date) {
    std::vector<std::string> got;
    if (mc.owner) {
        if (!has_title(m, "Proprietor") && earn_title(m, "Proprietor", "A career on this computer beat Owner mode", date)) got.push_back("the Proprietor title");
        if (std::find(m.paints.begin(), m.paints.end(), std::string(kOwnersGold)) == m.paints.end()) {
            m.paints.push_back(kOwnersGold);
            got.push_back("Owner's Gold paint");
        }
    }
    if (mc.grand && !has_title(m, "Grand Mekada") && earn_title(m, "Grand Mekada", "A career on this computer reached Grand Mekada", date))
        got.push_back("the Grand Mekada title");
    return got;
}

float grand_fee_factor(const Mechanic& m) { return ranks::tier(m) >= 6 ? 1.05f : 1.0f; }

std::vector<std::string> award_titles(Mechanic& m, const std::string& date) {
    std::vector<std::string> got;
    if (m.sandbox) return got;
    for (const auto& r : title_rules())
        if (!has_title(m, r.name) && r.met(m) && earn_title(m, r.name, r.how, date)) got.push_back(r.name);
    return got;
}

std::vector<Item> collection(const Mechanic& m, const Machine& mc) {
    std::vector<Item> v;
    for (const auto& p : paint_collection(m)) v.push_back({p.group, p.name, p.open, p.hint});
    for (const auto& st : plans::steps(m)) {
        if (st.id == "bay") continue;
        v.push_back({st.group == "looks" ? "Shop Looks" : "Shop Plans", st.name, plans::has(m, st.id),
                     "$" + std::to_string(st.cost) + (st.rank > 0 ? ", rank " + std::to_string(st.rank) : "")});
    }
    for (const auto& r : title_rules()) {
        const bool secret = std::string(r.name) == "Secret Keeper";
        const bool open = has_title(m, r.name);
        v.push_back({"Titles", open || !secret ? r.name : "???", open, open || !secret ? r.how : "???"});
    }
    v.push_back({"Titles", mc.owner || owner_beaten(m) ? "Proprietor" : "???", has_title(m, "Proprietor"), "Beat Owner mode"});
    for (const auto& w : wallpaper::all())
        if (std::string(w.id) != "plain" && std::string(w.id) != "owner")
            v.push_back({"Office Wallpapers", w.name, office::has_pc(m), "Buy the Office Computer in Shop Plans"});
    v.push_back({"Owner Rewards", "Owner's Gold paint", mc.owner, "Beat Owner mode once on this computer"});
    v.push_back({"Owner Rewards", "Proprietor title", mc.owner, "Beat Owner mode once on this computer"});
    v.push_back({"Owner Rewards", "Gold name frame at sign-in", mc.owner, "Beat Owner mode once on this computer"});
    v.push_back({"Owner Rewards", "Gold tool chest", mc.owner, "Beat Owner mode once on this computer"});
    v.push_back({"Owner Rewards", "Gold Owner wallpaper", mc.owner, "Beat Owner mode once on this computer"});
    v.push_back({"Grand Mekada", "Grand Mekada title", mc.grand, "Reach Grand Mekada once on this computer"});
    v.push_back({"Grand Mekada", "Better paying customers", ranks::tier(m) >= 6, "Reach Grand Mekada in this career"});
    return v;
}

}  // namespace gh::unlocks
