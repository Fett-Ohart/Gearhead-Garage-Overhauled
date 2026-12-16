#include "unlocks.h"

#include <algorithm>

#include "achievements.h"
#include "career.h"
#include "crew.h"
#include "flips.h"
#include "keepsakes.h"
#include "rarefinds.h"
#include "office.h"
#include "paint.h"
#include "paintunlock.h"
#include "ranks.h"
#include "shopbays.h"
#include "shopplans.h"
#include "styleunlock.h"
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
        if (std::find(m.unlocks.begin(), m.unlocks.end(), std::string("decal:owner_plate")) == m.unlocks.end()) {
            m.unlocks.push_back("decal:owner_plate");
            got.push_back("the Owner Plate sticker");
        }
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
    v.push_back({"Owner", "Owner's Gold paint", mc.owner, "Beat Owner mode once"});
    v.push_back({"Owner", "Proprietor title", mc.owner, "Beat Owner mode once"});
    v.push_back({"Owner", "Gold name at sign-in", mc.owner, "Beat Owner mode once"});
    v.push_back({"Owner", "Gold tool chest", mc.owner, "Beat Owner mode once"});
    v.push_back({"Owner", "Gold PC wallpaper", mc.owner, "Beat Owner mode once"});
    v.push_back({"Owner", "Owner Plate sticker", mc.owner, "Beat Owner mode once"});
    v.push_back({"Grand", "Grand Mekada title", mc.grand, "Reach Grand Mekada once"});
    v.push_back({"Grand", "Better paying jobs", ranks::tier(m) >= 6, "Grand Mekada, this career"});
    v.push_back({"Reward", "Old Hank's tool chest", keepsakes::vintage_chest(m), "Hank's Pick (Chapter 2)"});
    v.push_back({"Reward", "Pit Crew Orange lift", keepsakes::racing_lift(m), "Pit Crew Legend (Chapter 2)"});
    for (const auto& pv : progress_vehicles())
        v.push_back({"Vehicles", pv.name, style_goal_met(pv.goal, m), style_goal_text(pv.goal)});
    for (const auto& r : rarefinds::collection(m)) v.push_back({"Rare", r.name, r.found, r.found ? "Found" : "???"});  // U19
    for (const auto& sc : secret_customers()) {
        const bool met = m.job_done(sc.id);
        v.push_back({"Secret", met ? sc.name : "???", met, met ? sc.how : "???"});
    }
    for (const auto& k : keepsakes::all()) v.push_back({"Keepsake", k.name, keepsakes::earned(m, k), k.how});
    for (const auto& st : keepsakes::sign_styles())
        if (std::string(st.id) != "classic") v.push_back({"Sign", st.name, keepsakes::sign_open(m, st.id, mc.owner), st.how});
    v.push_back({"Lot", "Vintage gas pump", keepsakes::lot_pump(m), "Finish Chapter 2"});
    v.push_back({"Lot", "Neon clock", keepsakes::lot_clock(m), "Finish 100 random jobs"});
    v.push_back({"Lot", "Old tow truck", keepsakes::lot_tow(m), "Finish Chapter 5"});
    for (const auto& u : keepsakes::uniforms())
        if (std::string(u.id) != "gray") v.push_back({"Shirts", u.name, keepsakes::uniform_open(m, u.id, mc.owner), u.how});
    for (const auto& p : keepsakes::patches())
        if (std::string(p.id) != "wrench") v.push_back({"Patch", p.name, keepsakes::patch_open(m, p.id, mc.owner), p.how});
    for (const auto& st : plans::steps(m)) {
        if (st.id == "bay") continue;
        v.push_back({st.group == "looks" ? "Looks" : "Plans", st.name, plans::has(m, st.id),
                     "$" + std::to_string(st.cost) + (st.rank > 0 ? ", " + ranks::tier_name(st.rank) : "")});
    }
    for (const auto& r : title_rules()) {
        const bool secret = std::string(r.name) == "Secret Keeper";
        const bool open = has_title(m, r.name);
        v.push_back({"Titles", open || !secret ? r.name : "???", open, open || !secret ? r.how : "???"});
    }
    for (const auto& w : wallpaper::all())
        if (std::string(w.id) != "plain" && std::string(w.id) != "owner")
            v.push_back({"Wallpaper", w.name, office::has_pc(m), "Buy the Office Computer"});
    for (const auto& p : paint_collection(m)) v.push_back({p.group, p.name, p.open, p.hint});
    return v;
}

}  // namespace gh::unlocks
