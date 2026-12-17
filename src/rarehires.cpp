#include "rarehires.h"

#include <algorithm>
#include <cstdio>

#include "achievements.h"
#include "crew.h"
#include "mechanic.h"

namespace gh::rarehires {

using nlohmann::json;

namespace {

json& state(Mechanic& m) {
    if (!m.crew.is_object()) m.crew = json::object();
    json& r = m.crew["rare"];
    if (!r.is_object()) r = json::object();
    return r;
}
const json* field(const Mechanic& m, const char* key) {
    if (!m.crew.is_object() || !m.crew.contains("rare") || !m.crew["rare"].is_object()) return nullptr;
    const json& r = m.crew["rare"];
    return r.contains(key) ? &r[key] : nullptr;
}
std::vector<std::string> strings(const Mechanic& m, const char* key) {
    std::vector<std::string> v;
    if (const json* a = field(m, key); a && a->is_array())
        for (const auto& e : *a) if (e.is_string()) v.push_back(e.get<std::string>());
    return v;
}
void push(Mechanic& m, const char* key, const std::string& s) {
    json& a = state(m)[key];
    if (!a.is_array()) a = json::array();
    a.push_back(s);
}
float r01(const Rng& rnd) { return std::clamp(rnd ? rnd() : 0.5f, 0.0f, 0.9999f); }
bool free_bay(Mechanic& m) { return m.bays > 1 && int(crew::crew(m).size()) < crew::max_crew(m); }

}  // namespace

const std::vector<Kind>& kinds() {
    static const std::vector<Kind> v = {
        {"teen", "hire_stray_teen", "Courtney Dubois", "Under a Lot Car",
         "Late on a cold night something rattles under one of the lot cars. A teenager crawls out: thin jacket, greasy hands, "
         "nowhere to go. \"I'm Courtney. I wasn't stealing, I swear. I just know cars.\" Take them in?",
         "Courtney starts at the very bottom in Bay %d. They have everything to learn, but they're not going anywhere.",
         "You give Courtney a few dollars for a hot meal. They pull up their hood and walk off into the dark.",
         "A customer mentions a kid named Courtney pumping gas across town. Seems to be doing all right."},
        {"oldtimer", "hire_old_timer", "Roy Pruitt", "Roy Wants In",
         "Roy looks your work over for a long time. \"Not bad, kid. Not bad at all.\" He'd come in a few days a week if you'll "
         "have him. He works slow, but your crew would learn plenty just watching him. Take him on?",
         "Roy hangs his jacket in Bay %d. The whole crew stands up a little straighter.",
         "\"Suit yourself,\" Roy says, and drives his truck back toward the junkyard.",
         "Roy still hangs around the junkyard. The yard man says he always asks how your shop is doing."},
        {"second", "hire_second_chance", "Dale Toliver", "A Second Chance",
         "A man is waiting by the door when you open up. \"Name's Dale. I did some time, and I paid for it. Nobody will hire "
         "me. I'm a good mechanic. All I need is a chance.\" Give him one?",
         "Dale starts in Bay %d. A few customers mutter about it for a while.",
         "Dale thanks you for hearing him out and walks away. He doesn't look surprised.",
         "You hear Dale found work on a fishing boat up north. Good for him."},
        {"prodigy", "hire_prodigy", "Danny Washington", "The Hotshot",
         "A kid in a racing jacket leans on your counter. \"Danny Washington. Three generations of racers in my family. I'm "
         "fast, real fast.\" He's sloppy, and every race team in the state wants him. Hire him?",
         "Danny is already in Bay %d with the radio up. Fast hands. Maybe too fast.",
         "Danny shrugs. \"Your loss,\" he says, and roars off.",
         "Danny is wrenching for a race team now. Word is they keep him on a short leash."},
        {"comeback", "hire_comeback", "Gloria Ochoa", "Back to Work",
         "Gloria Ochoa ran the best shop in the county until she stepped away to raise her kids. They're grown now. \"I'm rusty,\" "
         "she says, \"but I won't stay that way.\" Take her on?",
         "Gloria takes Bay %d. She's slow the first week, then not slow at all.",
         "Gloria smiles. \"Maybe another time.\"",
         "Gloria opened a little shop of her own across town. She sends you a customer now and then."},
    };
    return v;
}

const Kind* kind(const std::string& id) {
    for (const auto& k : kinds()) if (id == k.id) return &k;
    return nullptr;
}

std::string kind_of(const Staff& s) {
    for (const auto& t : s.traits)
        if (t.rfind("rare:", 0) == 0) return t.substr(5);
    return {};
}

bool planned(const Mechanic& m) { return field(m, "plan") != nullptr; }

int planned_count(const Mechanic& m) {
    const json* p = field(m, "plan");
    return (p && p->is_array() ? int(p->size()) : 0) + int(met(m).size()) + (truck_open(m) ? 1 : 0) + (asking(m).empty() ? 0 : 1);
}

void plan(Mechanic& m, int day, const std::map<std::string, int>& met_elsewhere, const Rng& rnd) {
    if (planned(m)) return;
    // N1: one for sure, now and then a second, very rarely a third
    const float r = r01(rnd);
    const int n = r < 0.05f ? 3 : r < 0.30f ? 2 : 1;
    // the people met least on this computer first, in a random order among equals
    std::vector<std::pair<float, std::string>> order;
    for (const auto& k : kinds()) {
        auto it = met_elsewhere.find(k.id);
        order.push_back({float(it == met_elsewhere.end() ? 0 : it->second) + r01(rnd) * 0.5f, k.id});
    }
    std::sort(order.begin(), order.end());
    json plan = json::array();
    int at = day + 20 + int(r01(rnd) * 36.0f);  // a random time: weeks 3 to 8 for the first (C3: short careers meet them too)
    for (int i = 0; i < n; ++i) {
        plan.push_back({{"kind", order[size_t(i)].second}, {"day", at}});
        at += 40 + int(r01(rnd) * 120.0f);
    }
    state(m)["plan"] = plan;
}

std::string asking(const Mechanic& m) {
    const json* a = field(m, "ask");
    return a && a->is_string() ? a->get<std::string>() : std::string();
}

bool truck_open(const Mechanic& m) {
    const json* t = field(m, "truck");
    return t && t->is_boolean() && t->get<bool>() && !m.job_done(kTruckJob);
}

void truck_done(Mechanic& m) {
    if (!field(m, "truck")) return;
    state(m).erase("truck");
    state(m)["ask"] = "oldtimer";
}

std::string day_check(Mechanic& m, int day) {
    if (!asking(m).empty() || truck_open(m)) return {};
    json* p = nullptr;
    if (m.crew.is_object() && m.crew.contains("rare") && m.crew["rare"].contains("plan")) p = &m.crew["rare"]["plan"];
    if (!p || !p->is_array() || p->empty()) return {};
    const json next = (*p)[0];
    if (next.value("day", 0) > day || m.bays <= 1) return {};  // C1: they turn up even when every bay is taken
    const std::string k = next.value("kind", std::string());
    p->erase(0);
    if (!kind(k)) return {};
    if (k == "oldtimer") state(m)["truck"] = true;  // he wants his truck fixed first
    else state(m)["ask"] = k;
    return k;
}

bool take(Mechanic& m, const std::string& k, int day) {
    const Kind* kd = kind(k);
    if (!kd || !free_bay(m)) return false;
    Staff s;
    s.id = "rare_" + k;  // the ad's id (hire() gives the crew id)
    s.name = kd->name;
    s.person = kd->person;
    s.role = StaffRole::crew;
    s.traits = {"rare:" + k};
    if (k == "teen") { s.rank = 0; s.skill = 0.15f; s.nature = StaffNature::lifer; s.loyalty = 0.5f; }
    else if (k == "oldtimer") { s.rank = 4; s.steps = 2; s.skill = 0.95f; s.nature = StaffNature::lifer; s.loyalty = 0.6f; s.traits.push_back("careful"); }
    else if (k == "second") { s.rank = 2; s.skill = 0.6f; s.nature = StaffNature::steady; s.loyalty = 0.6f; }
    else if (k == "prodigy") { s.rank = 2; s.skill = 0.7f; s.nature = StaffNature::ambitious; s.loyalty = 0.2f; s.traits.push_back("fast"); }
    else { s.rank = 2; s.skill = 0.55f; s.nature = StaffNature::steady; s.loyalty = 0.5f; }
    std::vector<crew::Ad> ads = crew::ads(m);
    crew::Ad ad;
    ad.who = s;
    ad.ask = crew::fair_share(s.rank);
    ad.until = day + 1;
    ad.source = "rare";
    ads.push_back(ad);
    crew::set_ads(m, ads);
    if (!crew::hire(m, crew::ads(m).size() - 1, day)) {
        ads.pop_back();
        crew::set_ads(m, ads);
        return false;
    }
    state(m).erase("ask");
    push(m, "met", k);
    push(m, "taken", k);
    if (!field(m, "first_taken")) state(m)["first_taken"] = day;
    return true;
}

void send(Mechanic& m, const std::string& k, int day) {
    state(m).erase("ask");
    push(m, "met", k);
    json& s = state(m)["sent"];
    if (!s.is_object()) s = json::object();
    s[k] = day;
}

std::vector<std::string> met(const Mechanic& m) { return strings(m, "met"); }
std::vector<std::string> taken(const Mechanic& m) { return strings(m, "taken"); }

void wait(Mechanic& m) { state(m)["waiting"] = true; }
bool waiting(const Mechanic& m) {
    const json* w = field(m, "waiting");
    return w && w->is_boolean() && w->get<bool>() && !asking(m).empty();
}

std::vector<std::string> weekly(Mechanic& m, int day) {
    std::vector<std::string> lines;
    if (!m.crew.is_object() || !m.crew.contains("rare")) return lines;
    if (waiting(m) && free_bay(m)) {  // C1: a bay came free
        const std::string k = asking(m);
        if (take(m, k, day)) {
            state(m).erase("waiting");
            if (const Kind* kd = kind(k)) lines.push_back(std::string(kd->name) + " started in Bay " + std::to_string(m.staff.back().bay + 1) + ", as promised.");
        }
    }
    json& st = state(m);
    json& told = st["told"];
    if (!told.is_object()) told = json::object();
    // N9: the story goes on without you
    if (st.contains("sent") && st["sent"].is_object())
        for (auto it = st["sent"].begin(); it != st["sent"].end(); ++it) {
            const Kind* kd = kind(it.key());
            if (!kd || told.contains("later_" + it.key()) || day - it.value().get<int>() < 40) continue;
            told["later_" + it.key()] = day;
            lines.push_back(kd->later);
        }
    bool all_here = true;
    for (const auto& k : taken(m)) {
        const Staff* s = nullptr;
        for (const auto& x : m.staff) if (kind_of(x) == k) s = &x;
        if (!s) { all_here = false; continue; }
        if (k == "teen" && s->rank >= 3 && !told.contains("teen_car")) {  // N2: their first car
            told["teen_car"] = day;
            for (auto& x : m.staff) if (kind_of(x) == "teen") x.loyalty = 1.0f;
            m.stats["rare_teen_expert"] = 1;
            lines.push_back(std::string(s->name) + " bought a rusted-out pickup with their first real savings. You spent a weekend "
                            "helping bring it back. They haven't stopped grinning.");
        }
        if (k == "second" && day - s->hired_day >= 28 && !told.contains("second_ok")) {
            told["second_ok"] = day;
            lines.push_back("Nobody grumbles about " + s->name + " anymore. Some customers ask for him by name.");
        }
    }
    // N10 Family: every rare hire you took in is still with you, a long while after the first
    const auto tk = taken(m);
    if (all_here && !tk.empty() && st.contains("first_taken") && day - st["first_taken"].get<int>() >= 300) m.stats["rare_family"] = 1;
    return lines;
}

float speed_factor(const Staff& s) {
    const std::string k = kind_of(s);
    return k == "oldtimer" ? 1.4f : k == "prodigy" ? 0.8f : k == "teen" && s.rank < 2 ? 1.2f : 1.0f;
}

float botch_factor(const Staff& s) {
    const std::string k = kind_of(s);
    if (k == "teen") return s.rank < 2 ? 2.5f : 1.2f;  // costly mistakes early on
    if (k == "prodigy") return 1.6f;                   // sloppy
    return 1.0f;
}

float learn_factor(const Mechanic& m, const Staff& s) {
    const std::string k = kind_of(s);
    float f = k == "teen" ? 1.5f : k == "comeback" ? 0.5f : 1.0f;  // the teen learns slowly, the comeback fast
    if (k != "oldtimer")
        for (const auto& x : m.staff)
            if (x.role == StaffRole::crew && kind_of(x) == "oldtimer") { f *= 0.7f; break; }  // N3: the crew learns faster
    return f;
}

float loyalty_boost(const Staff& s) {
    const std::string k = kind_of(s);
    if (k.empty()) return 0;
    return k == "teen" ? 0.12f : k == "prodigy" ? 0.03f : 0.08f;  // N8: rare hires grow loyal much faster
}

float fee_factor(const Mechanic& m, const Staff& s, int day) {
    (void)m;
    return kind_of(s) == "second" && day - s.hired_day < 28 ? 0.92f : 1.0f;
}

float poach_chance(const Staff& s) { return kind_of(s) == "prodigy" && s.loyalty < 0.6f ? 0.04f * (1.0f - s.loyalty) : 0.0f; }

bool retires(const Staff& s, int day) { return kind_of(s) == "oldtimer" && day - s.hired_day >= 112; }

int stars(const Staff& s) { return std::clamp(int(s.loyalty * 5.0f + 0.5f), 0, 5); }

std::string stars_text(const Staff& s) { return "loyalty " + std::to_string(stars(s)) + " of 5"; }

}  // namespace gh::rarehires
