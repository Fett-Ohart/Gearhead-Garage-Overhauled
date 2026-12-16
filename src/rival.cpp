#include "rival.h"

#include <algorithm>

#include <nlohmann/json.hpp>

#include "achievements.h"
#include "mechanic.h"

namespace gh::rival {

using nlohmann::json;

namespace {

json& state(Mechanic& m) {
    if (!m.crew.is_object()) m.crew = json::object();
    json& r = m.crew["rival"];
    if (!r.is_object()) r = json::object();
    return r;
}
json get(const Mechanic& m) {
    if (!m.crew.is_object() || !m.crew.contains("rival") || !m.crew["rival"].is_object()) return json::object();
    return m.crew["rival"];
}
float r01(const Rng& rnd) { return std::clamp(rnd ? rnd() : 0.5f, 0.0f, 0.9999f); }
constexpr int kHelpWeeks = 5, kOpenWeeks = 8, kPeaceJobs = 15;
constexpr float kTip = 120.0f;

}  // namespace

Phase phase(const Mechanic& m) {
    const std::string p = get(m).value("phase", std::string());
    return p == "waiting" ? Phase::waiting : p == "helping" ? Phase::helping : p == "open" ? Phase::open : p == "peace" ? Phase::peace : Phase::none;
}
std::string name(const Mechanic& m) { return get(m).value("name", std::string()); }
std::string person(const Mechanic& m) { return get(m).value("person", std::string()); }
std::string shop(const Mechanic& m) { return get(m).value("shop", std::string()); }
bool ex_hire(const Mechanic& m) { return get(m).value("kind", std::string()) == "exhire"; }
bool planned(const Mechanic& m) { return get(m).contains("planned"); }

void plan(Mechanic& m, int day, const Rng& rnd) {
    if (planned(m)) return;
    json& s = state(m);
    s["planned"] = day;
    if (r01(rnd) < 1.0f / 3.0f) {
        s["phase"] = "waiting";
        s["start"] = day + 30 + int(r01(rnd) * 170.0f);
    }
}

void sore_leaver(Mechanic& m, const std::string& who, const std::string& face, int day, float roll) {
    json& s = state(m);
    json& sore = s["sore"];
    if (!sore.is_array()) sore = json::array();
    sore.push_back({{"name", who}, {"person", face}});
    // a sore leaver makes a rival more likely, if the career has none yet
    if (s.value("phase", std::string()).empty() && !s.contains("had") && roll < 0.25f) {
        s["phase"] = "waiting";
        s["start"] = day + 21;
    }
}

Week weekly(Mechanic& m, int day, int jobs_done, const Rng& rnd, const std::string& date) {
    Week w;
    const Phase p = phase(m);
    if (p == Phase::none || p == Phase::peace) return w;
    json& s = state(m);
    if (p == Phase::waiting) {
        if (day < s.value("start", 0)) return w;
        s["had"] = true;
        const json sore = s.value("sore", json::array());
        if (sore.is_array() && !sore.empty()) {  // a hire who left on bad terms
            const json who = sore.back();
            const std::string n = who.value("name", std::string("Your old hire"));
            const std::string last = n.find(' ') == std::string::npos ? n : n.substr(n.rfind(' ') + 1);
            s["kind"] = "exhire";
            s["name"] = n;
            s["person"] = who.value("person", std::string());
            s["shop"] = last + " Auto";
            s["phase"] = "open";
            s["since"] = day;
            s["jobs_at"] = jobs_done;
            w.title = "Down the Road";
            w.text = n + ", who left your shop on bad terms, has opened " + last + " Auto down the road. Expect to see them at the Auction, and "
                     "to lose a customer to them now and then.";
            return w;
        }
        s["kind"] = "helper";
        s["name"] = "Vince Darrow";
        s["person"] = "rival";
        s["shop"] = "Darrow Motors";
        s["phase"] = "helping";
        s["since"] = day;
        w.title = "A Helping Hand";
        w.text = "A man in a pressed shirt leans on your counter. \"Vince Darrow. I'm between shops right now. Let me keep your books straight and "
                 "talk to the walk-ins for a few weeks. I don't need much.\" He's sharp. He starts today.";
        return w;
    }
    const int weeks = (day - s.value("since", day)) / 7;
    if (p == Phase::helping) {
        if (weeks < kHelpWeeks) {
            w.cash = kTip;
            static const char* lines[3] = {"Vince sorted the paperwork and talked two walk-ins into an oil change. $120 in tips this week.",
                                           "Vince haggled a parts bill down and kept the counter tidy. $120 in tips this week.",
                                           "Vince chatted up every customer who came in. One left a $120 tip for the shop."};
            w.news.push_back(lines[std::clamp(int(r01(rnd) * 3.0f), 0, 2)]);
            return w;
        }
        s["phase"] = "open";
        s["since"] = day;
        s["jobs_at"] = jobs_done;
        w.title = "Darrow Motors";
        w.text = "Vince thanks you for the weeks at your counter and shakes your hand. Two weeks later a sign goes up down the road: Darrow Motors. "
                 "He learned how you run things, and now he wants your customers.";
        return w;
    }
    // open: how it's going, then peace once you've held your own long enough
    const int lost = s.value("lost_week", 0);
    s["lost_week"] = 0;
    const std::string sh = s.value("shop", std::string("The rival shop"));
    if (weeks >= kOpenWeeks && jobs_done - s.value("jobs_at", jobs_done) >= kPeaceJobs) {
        s["phase"] = "peace";
        w.peace = true;
        w.title = "Making Peace";
        w.text = s.value("name", std::string("Your rival")) + " walks over with two coffees. \"Town's big enough for both of us. Send me the jobs you "
                 "can't fit, I'll send you the ones I can't fix.\" You shake on it.";
        earn_title(m, "Good Neighbor", "Made peace with the rival shop down the road", date);
        return w;
    }
    if (lost > 0) w.news.push_back(sh + " took " + std::to_string(lost) + (lost == 1 ? " customer" : " customers") + " who would have come to you this week.");
    else if (r01(rnd) < 0.3f) w.news.push_back("Word around town is that " + sh + " is busy. Your regulars still come to you.");
    return w;
}

bool bids_today(const Mechanic& m, float roll) { return phase(m) == Phase::open && roll < 0.35f; }
bool takes_customer(const Mechanic& m, float roll) { return phase(m) == Phase::open && roll < 0.15f; }
void customer_lost(Mechanic& m) {
    json& s = state(m);
    s["lost_week"] = s.value("lost_week", 0) + 1;
    s["lost"] = s.value("lost", 0) + 1;
}

}  // namespace gh::rival
