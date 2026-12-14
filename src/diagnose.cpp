#include "diagnose.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <optional>
#include <set>

#include "jobgen.h"
#include "kinds.h"

namespace gh {
namespace diag {

namespace {
// A part's name as a customer or the status line says it: some original part names carry a double space
// ("Tailgate  Right Door"), which the talk lines' tidy-up would close up anyway.
std::string spoken(const std::string& name) {
    std::string out;
    for (char ch : name) {
        if (ch == ' ' && (out.empty() || out.back() == ' ')) continue;
        out += ch;
    }
    while (!out.empty() && out.back() == ' ') out.pop_back();
    return out;
}

std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return " " + s + " ";
}
bool has(const std::string& low, const char* w) { return low.find(w) != std::string::npos; }
template <class... W> bool any(const std::string& low, W... w) { return (has(low, w) || ...); }

size_t pick(size_t n, const Rng& rnd) { return n == 0 ? 0 : std::min(n - 1, size_t(rnd() * float(n))); }

bool engine_side(const std::string& sys) {
    return sys == "starter" || sys == "charging" || sys == "ignition" || sys == "fuel" || sys == "cooling" || sys == "engine" ||
           sys == "exhaust";
}

std::vector<int> ids(const nlohmann::json& d, const char* key) {
    std::vector<int> out;
    if (d.contains(key) && d[key].is_array())
        for (const auto& v : d[key]) if (v.is_number_integer()) out.push_back(v.get<int>());
    return out;
}
bool in(const std::vector<int>& v, int id) { return std::find(v.begin(), v.end(), id) != v.end(); }

// Parts that have to come off before this one can (what sits on it, what its remove list names), all the way out.
std::set<int> in_the_way(const CarDef& def, int part) {
    std::set<int> way{part};
    for (bool grew = true; grew;) {
        grew = false;
        for (const auto& p : def.parts) {
            if (p.custom || way.count(p.id)) continue;
            bool on = false;
            for (int d : p.attach_dep) on = on || way.count(d);
            for (int w : way)
                if (const PartDef* wd = def.part(w)) on = on || std::find(wd->remove_dep.begin(), wd->remove_dep.end(), p.id) != wd->remove_dep.end();
            if (on) { way.insert(p.id); grew = true; }
        }
    }
    way.erase(part);
    return way;
}

// Misleading symptoms (Fett's idea): what the customer feels points at one system, the cause sits in another.
struct Mislead { const char* mis; const char* told; const char* real; };
const Mislead kMislead[] = {
    {"mis_pull", "steering", "brakes"},       // pulls to one side: a sticking brake
    {"mis_click", "starter", "charging"},     // clicks, won't start: the battery or alternator
    {"mis_shake", "wheels", "driveline"},     // shakes at speed: an axle or the drive train
    {"mis_clunk", "suspension", "exhaust"},   // clunks over bumps: a loose exhaust
    {"mis_hot", "cooling", "exhaust"},        // runs hot, no power: a clogged muffler
    {"mis_bog", "fuel", "ignition"},          // bogs down and stalls: the spark
    {"mis_squeal", "brakes", "wheels"},       // squeals when braking: a worn wheel
};
// What the customer calls a system when they're sure it's that ("It's the {part}. I just know it.").
const char* guess_word(const std::string& sys) {
    static const std::map<std::string, const char*> w = {
        {"starter", "starter"}, {"charging", "battery"}, {"ignition", "spark plugs"}, {"fuel", "carburetor"}, {"cooling", "radiator"},
        {"engine", "engine"}, {"exhaust", "muffler"}, {"brakes", "brakes"}, {"suspension", "shocks"}, {"steering", "steering"},
        {"wheels", "tires"}, {"driveline", "transmission"}, {"body", "door"}, {"glass", "windshield"}, {"lights", "wiring"}};
    auto it = w.find(sys);
    return it == w.end() ? "engine" : it->second;
}
// Chain reactions (Fett): a bad part (the root) has wrecked another (the victim), and the customer only notices the
// victim. Fix only the victim and they come back. Keywords narrow a system to the parts that can do it ("" any part).
struct Chain { const char* root_sys; const char* root_kw; const char* victim_sys; const char* victim_kw; bool same_side, front; const char* clue; };
const Chain kChains[] = {
    {"cooling", "", "engine", "", false, false, "chain_hot"},                      // a bad radiator or fan cooks the engine
    {"charging", "alternator|generator|stator", "charging", "battery", false, false, "chain_drain"},  // the battery drained flat
    {"suspension", "shock|strut", "wheels", "", true, false, "chain_corner"},      // a dead shock chews up that tire
    {"brakes", "", "wheels", "", true, false, "chain_heat"},                       // a sticking brake burns up that wheel
    {"ignition", "", "exhaust", "", false, false, "chain_rich"},                   // misfires cook the muffler
    {"fuel", "", "engine", "", false, false, "chain_lean"},                        // running lean makes the engine knock
    {"steering", "", "wheels", "", false, true, "chain_align"},                    // a loose steering rod wears the front tires
};
bool kw_match(const std::string& name, const char* kws) {
    if (!*kws) return true;
    const std::string n = lower(name);
    std::string k;
    for (const char* p = kws;; ++p) {
        if (*p == '|' || *p == 0) { if (!k.empty() && n.find(k) != std::string::npos) return true; k.clear(); if (!*p) break; }
        else k += *p;
    }
    return false;
}
// How much each rank gets told (Fett: less hinty as you go up). By skill 0..4.
struct RankRules { float side; int hint2_wrong, hint2_secs, hint3_wrong, hint3_secs; bool names_part, status_line; float mislead, chain; };
const RankRules& rank(int skill) {
    static const RankRules r[5] = {
        {1.0f, 1, 300, 2, 600, true, true, 0.0f, 0.0f},      // Learning (no diagnose jobs yet)
        {1.0f, 1, 300, 2, 600, true, true, 0.0f, 0.0f},      // Novice: the side, quick hints, the part named
        {0.75f, 1, 360, 3, 900, true, true, 0.33f, 0.2f},    // Handy
        {0.4f, 2, 480, 4, 1200, true, true, 0.4f, 0.3f},     // Expert
        {0.0f, 2, 600, 5, 1500, false, false, 0.45f, 0.35f}, // Mekada: no side, the system only, just the sounds
    };
    return r[std::clamp(skill, 0, 4)];
}

// The fault the customer talks about (a chain's victim, else the first).
const nlohmann::json& lead(const nlohmann::json& d) {
    for (const auto& f : d["faults"]) if (f.value("role", std::string("fault")) == "victim") return f;
    return d["faults"][0];
}
bool required(const nlohmann::json& f) { const std::string r = f.value("role", std::string("fault")); return r == "fault" || r == "victim"; }

bool cold_kind(const std::string& sys) { return sys == "starter" || sys == "charging" || sys == "ignition" || sys == "fuel"; }

talk::Ctx ctx(const Job& job, const talk::Library& lib, const talk::DressInput& in) {
    talk::Ctx c = talk::job_ctx(lib, job, in);
    return c;
}

}  // namespace

const std::vector<std::string>& systems() {
    static const std::vector<std::string> s = {"starter", "charging", "ignition", "fuel", "cooling", "engine", "exhaust", "brakes",
                                               "suspension", "steering", "wheels", "driveline", "body", "glass", "lights"};
    return s;
}

std::string system_of(const PartDef& d) {
    if (d.custom) return "";
    const std::string n = lower(d.name);
    if (d.special == 2 || has(n, "starter")) return "starter";
    if (any(n, "alternator", "battery", "generator", "stator")) return "charging";
    if (any(n, "distributor", "spark", " coil", "ignition", "magneto")) return "ignition";
    if (has(n, "fuel tank") || has(n, "gas tank")) return "fuel";
    if (any(n, "exhaust", "muffler", "header", "tail pipe", "tailpipe")) return "exhaust";
    if (any(n, "brake", "rotor", "caliper", " drum")) return "brakes";
    if (d.region == Region::engine) {
        if (any(n, "carb", "injection", "injector", "fuel", "intake manifold", "air filter", "throttle")) return "fuel";
        if (any(n, "cooling", "radiator", " fan ", "water pump", "shroud")) return "cooling";
        if (any(n, "block", "crank", "flywheel", "oil pan", "oilpan", "oil pump", "piston", "cylinder", " head", "cam ", "camshaft",
                "rocker", "valve cover"))
            return "engine";
        if (any(n, "transmission", "gearbox", "clutch")) return "driveline";
        return "";
    }
    if (d.region == Region::running_gear) {
        if (any(n, "steering", "tie rod", "handlebar", " fork")) return "steering";
        if (any(n, "shock", "strut", "spring", "suspension", " arm ", " arm", "prong", "swingarm", "swing arm")) return "suspension";
        if (any(n, "transmission", "drive train", "drivetrain", "axle", "transfer", "driveshaft", "drive shaft", "chain", "clutch",
                "gearbox", "differential", "sprocket", "final drive"))
            return "driveline";
        if (any(n, "wheel", " tire", "tyre", " rim") && !any(n, "cover", "spare", "steering")) return "wheels";
        return "";
    }
    // body
    if (any(n, "windshield", "window", "glass")) return "glass";
    if (any(n, "light", "lamp", "spots", "headlight")) return "lights";
    if (any(n, " door", "hood", "trunk", "fender", "tailgate", "hatch", "bumper", "panel")) return "body";
    return "";
}

std::string side_of(const std::string& name) {
    const std::string n = lower(name);
    const bool left = any(n, " left", " l ", "left "), right = any(n, " right", " r ", "right ");
    const bool front = any(n, "front", " f ", "nose"), back = any(n, " back", " rear", " b ", "tail");
    if (left == right && front == back) return "";
    std::string s;
    if (front != back) s = front ? "front" : "back";
    if (left != right) s += std::string(s.empty() ? "" : " ") + (left ? "left" : "right");
    return s;
}

std::string where_words(const std::string& side, Region region, bool bike) {
    if (side == "left" || side == "right") return "the " + side + " side";
    if (!side.empty()) return "the " + side;
    switch (region) {
        case Region::engine: return bike ? "the engine" : "under the hood";
        case Region::running_gear: return bike ? "down low, by the wheels" : "underneath";
        default: return "the body";
    }
}

float chance(int skill) {
    static const float c[5] = {0.0f, 0.12f, 0.15f, 0.18f, 0.2f};
    return c[std::clamp(skill, 0, 4)];
}

namespace {
bool make_into(Job& job, const CarDef& def, int skill, const talk::Library& lib, talk::State& st, const talk::DressInput& in,
               const Rng& rnd) {
    Auto car(def);
    car.fill_stock(3);
    const bool bike = def.kind == VehicleKind::bike;
    // Candidates: stock parts on the car in a system, grouped by system and side.
    struct Group { std::string sys, side; std::vector<int> parts; };
    std::vector<Group> groups;
    for (const auto& f : car.fitted()) {
        const PartDef* d = def.part(f.id);
        if (!d || d->custom || d->bolts.empty() && d->region != Region::body) continue;
        const std::string sys = system_of(*d);
        if (sys.empty()) continue;
        if (in_the_way(def, d->id).size() > 8) continue;  // a whole engine out for one bad part: not fair
        const std::string side = side_of(d->name);
        auto g = std::find_if(groups.begin(), groups.end(), [&](const Group& x) { return x.sys == sys && x.side == side; });
        if (g == groups.end()) groups.push_back({sys, side, {d->id}});
        else g->parts.push_back(d->id);
    }
    // How many parts could it be: what the customer said narrows it to the system (and the side, if they can tell).
    auto suspects = [&](const Group& g) {
        int n = 0;
        for (const auto& o : groups) if (o.sys == g.sys && (g.side.empty() || o.side == g.side)) n += int(o.parts.size());
        return n;
    };
    const int most = skill <= 2 ? 4 : 8;
    std::vector<std::pair<const Group*, float>> pool;
    float total = 0;
    for (const auto& g : groups) {
        const int n = suspects(g);
        if (n > most) continue;
        float w = engine_side(g.sys) ? 1.4f : g.sys == "body" || g.sys == "glass" || g.sys == "lights" ? 0.5f : 1.0f;
        if (n >= 2) w *= 1.5f;  // a real hunt
        pool.push_back({&g, w});
        total += w;
    }
    if (pool.empty()) return false;
    // A misleading symptom (from Handy, about 1 in 3): the fault in the real system, the words about the told one.
    const Mislead* mis = nullptr;
    std::vector<std::pair<int, const Group*>> faults;
    const RankRules& rules = rank(skill);
    const Chain* chain = nullptr;
    std::vector<int> chain_parts;  // root first, victim last (a middle part on a three-step chain)
    const char* force_chain = std::getenv("GH_DIAG_CHAIN");
    if (!std::getenv("GH_DIAG_MISLEAD") && (force_chain || rnd() < rules.chain)) {
        auto parts_of = [&](const char* sys, const char* kw) {
            std::vector<int> v;
            for (const auto& g : groups) if (g.sys == sys) for (int id : g.parts) if (kw_match(def.part(id)->name, kw)) v.push_back(id);
            return v;
        };
        std::vector<std::pair<const Chain*, std::pair<int, int>>> can;
        for (const auto& ch : kChains) {
            if (force_chain && *force_chain && std::string(ch.clue) != force_chain) continue;
            for (int root : parts_of(ch.root_sys, ch.root_kw))
                for (int victim : parts_of(ch.victim_sys, ch.victim_kw)) {
                    if (root == victim) continue;
                    const std::string rs = side_of(def.part(root)->name), vs = side_of(def.part(victim)->name);
                    if (ch.same_side && (rs.empty() || rs != vs)) continue;
                    if (ch.front && vs.rfind("front", 0) != 0) continue;
                    const std::string vsys = system_of(*def.part(victim));
                    auto vg = std::find_if(groups.begin(), groups.end(), [&](const Group& x) { return x.sys == vsys && x.side == vs; });
                    if (vg == groups.end() || suspects(*vg) > most) continue;  // still a fair hunt for the wrecked part
                    can.push_back({&ch, {root, victim}});
                }
        }
        if (!can.empty()) {
            const auto& [ch, rv] = can[pick(can.size(), rnd)];
            chain = ch;
            chain_parts = {rv.first, rv.second};
            // Expert up: now and then three steps (a flat battery has burned out the starter too)
            if (skill >= 3 && std::string(ch->clue) == "chain_drain" && rnd() < 0.5f) {
                auto st = parts_of("starter", "");
                if (!st.empty()) chain_parts.push_back(st[pick(st.size(), rnd)]);
            }
        }
    }
    if (chain) {
        for (int id : chain_parts) {
            const PartDef* pd = def.part(id);
            const std::string sys = system_of(*pd), side = side_of(pd->name);
            auto g = std::find_if(groups.begin(), groups.end(), [&](const Group& x) { return x.sys == sys && x.side == side; });
            faults.push_back({id, &*g});
        }
    } else if (skill >= 2 && (rnd() < rules.mislead || std::getenv("GH_DIAG_MISLEAD"))) {
        std::vector<std::pair<const Mislead*, const Group*>> can;
        for (const auto& m : kMislead) {
            bool told = false;
            int told_n = 0;
            for (const auto& g : groups) if (g.sys == m.told) told_n += int(g.parts.size());
            told = told_n > 0;
            if (told_n > most * 2) continue;  // too many parts it could seem to be
            if (!told && std::string(m.mis) != "mis_pull" && std::string(m.mis) != "mis_click") continue;  // nothing to suspect
            for (const auto& g : groups) {
                if (g.sys != m.real) continue;
                // pulling and squealing come from one corner: they need a side
                if ((std::string(m.mis) == "mis_pull" || std::string(m.mis) == "mis_squeal") && g.side.find_first_of("lr") == std::string::npos) continue;
                can.push_back({&m, &g});
            }
        }
        if (const char* want = std::getenv("GH_DIAG_MISLEAD"); want && *want)
            can.erase(std::remove_if(can.begin(), can.end(), [&](const auto& x) { return std::string(x.first->mis) != want; }), can.end());
        if (!can.empty()) {
            const auto& [m, g] = can[pick(can.size(), rnd)];
            mis = m;
            faults.push_back({g->parts[pick(g->parts.size(), rnd)], g});
        }
    }
    const int faults_wanted = mis || chain ? 0 : skill >= 3 && rnd() < 0.25f ? 2 : 1;
    for (int k = 0; k < faults_wanted && !pool.empty(); ++k) {
        float r = rnd() * total;
        size_t at = 0;
        for (; at + 1 < pool.size(); ++at) { if (r < pool[at].second) break; r -= pool[at].second; }
        const Group* g = pool[at].first;
        faults.push_back({g->parts[pick(g->parts.size(), rnd)], g});
        total -= pool[at].second;
        pool.erase(pool.begin() + long(at));
        // a second fault: never the same system (two symptoms, two hunts)
        for (size_t i = 0; i < pool.size();)
            if (pool[i].first->sys == g->sys) { total -= pool[i].second; pool.erase(pool.begin() + long(i)); } else ++i;
    }

    nlohmann::json d = nlohmann::json::object();
    std::set<int> way;
    float parts_cost = 0;
    int cands = 0;
    job.start.clear();
    job.complete.clear();
    const bool side_told = rnd() < rules.side;
    for (size_t k = 0; k < faults.size(); ++k) {
        const auto& [id, g] = faults[k];
        const PartDef* pd = def.part(id);
        const int cond = rnd() < 0.7f ? 0 : 1;
        // a chain: the last part is what the customer notices; the ones before it did it (root, then middle)
        const std::string role = !chain ? "fault" : k + 1 == faults.size() ? "victim" : k == 0 ? "root" : "middle";
        d["faults"].push_back({{"part", id}, {"cond", cond}, {"sys", g->sys}, {"side", side_told ? g->side : std::string()},
                               {"where", where_words(side_told ? g->side : std::string(), pd->region, bike)}, {"role", role}});
        job.start.push_back({0, id, 2});      // looks Good on the car
        if (role == "fault" || role == "victim") job.complete.push_back({0, id, 3});   // repaired or new
        if (role == "fault" || role == "victim") { cands += suspects(*g); parts_cost += pd->cost_max; }
        if (mis)
            for (const auto& o : groups) if (o.sys == mis->told) cands += int(o.parts.size());
        for (int w : in_the_way(def, id)) way.insert(w);
    }
    if (mis) { d["mis"] = mis->mis; d["told"] = mis->told; }
    if (chain) d["chain"] = chain->clue;
    d["skill"] = std::clamp(skill, 0, 4);
    job.complete.push_back({1, 0, 0});  // and every part back on the car
    // Twists: the last shop already replaced a part of the system it seems to be (it comes in Excellent: a tell),
    // and faults that only act up cold (the first Start Engine of the job).
    const std::string told_sys = mis ? mis->told : lead(d)["sys"].get<std::string>();
    int last_shop = -1;
    if (faults.size() == 1 && !chain && rnd() < 0.2f) {
        std::vector<int> other;
        for (const auto& g : groups)
            if (g.sys == told_sys)
                for (int id : g.parts) {
                    const std::string a = def.part(id)->name, b = def.part(faults[0].first)->name;
                    if (id != faults[0].first && a.find(b) == std::string::npos && b.find(a) == std::string::npos) other.push_back(id);
                }
        if (!other.empty()) { last_shop = other[pick(other.size(), rnd)]; d["last_shop"] = last_shop; }
    }
    if (faults.size() == 1 && !chain && cold_kind(d["faults"][0]["sys"].get<std::string>()) && rnd() < 0.3f) d["cold"] = true;
    // Arrival wear that hides it: about a third of the other stock parts are Good, not Excellent.
    for (const auto& f : car.fitted()) {
        const PartDef* pd = def.part(f.id);
        if (!pd || pd->custom || f.id == last_shop || std::any_of(faults.begin(), faults.end(), [&](const auto& x) { return x.first == f.id; })) continue;
        if (rnd() < 0.35f) job.start.push_back({0, f.id, 2});
    }
    d["found"] = nlohmann::json::array();
    d["wrong"] = nlohmann::json::array();
    d["way"] = std::vector<int>(way.begin(), way.end());
    d["cands"] = cands;
    const float bonus = std::round((50.0f + 25.0f * float(std::clamp(skill, 0, 4)) + 8.0f * float(cands)) * float(faults.size()) *
                                   (mis ? 1.4f : 1.0f) * (chain ? 0.5f : 1.0f) / 5.0f) * 5.0f;
    d["bonus"] = bonus;
    float fee = parts_cost * 1.25f * pay_factor(skill);
    const float labor = kind_profile(def).labor[size_t(std::clamp(skill, 0, 4))];
    if (labor != 1.0f) fee *= labor;
    job.fee = std::max(kMinFee, std::round(fee + bonus));
    if (chain) d["root_bonus"] = std::round(bonus * 1.2f / 5.0f) * 5.0f;  // finding what did it pays well
    job.anxiety = mis || chain ? 3 : cands <= 2 && faults.size() == 1 ? 1 : cands <= 5 && faults.size() == 1 ? 2 : 3;
    job.extras.clear();
    job.diag = d;

    // The symptom in the customer's words: the job's first hint phase (dress_job puts it in the request).
    talk::Ctx c = ctx(job, lib, in);
    std::vector<std::string> said;
    for (const auto& f : d["faults"]) {
        if (f["role"] == "root" || f["role"] == "middle") continue;  // a chain: they only notice what's wrecked
        c.event = mis ? mis->mis : f["sys"].get<std::string>();
        said.push_back(talk::say(lib, st, "diag_symptom", c, rnd));
        if (d.value("cold", false)) said.push_back(talk::say(lib, st, "diag_cold", c, rnd));
        if (!f["side"].get<std::string>().empty()) {
            c.slots["where"] = f["where"].get<std::string>();
            said.push_back(talk::say(lib, st, "diag_where", c, rnd));
            c.slots.erase("where");
        }
    }
    c.event.clear();
    if (last_shop >= 0) {
        c.slots["part"] = spoken(def.part(last_shop)->name);
        said.push_back(talk::say(lib, st, "diag_last_shop", c, rnd));
        c.slots.erase("part");
    } else if (rnd() < (mis ? 0.6f : 0.25f)) {  // the customer is sure: wrong on a misleading job, half right otherwise
        const std::string guess = told_sys;
        c.slots["part"] = guess_word(guess);
        said.push_back(talk::say(lib, st, "diag_guess", c, rnd));
        c.slots.erase("part");
        d["guess"] = guess;
        job.diag["guess"] = guess;
    }
    std::string text;
    for (const auto& s : said) if (!s.empty()) text += (text.empty() ? "" : " ") + s;
    if (text.empty()) { job.diag = nullptr; return false; }
    job.phases.erase(std::remove_if(job.phases.begin(), job.phases.end(), [](const JobPhase& p) { return p.type == 1; }), job.phases.end());
    size_t at = job.phases.empty() || job.phases[0].type != 0 ? 0 : 1;
    job.phases.insert(job.phases.begin() + long(at), JobPhase{1, text, 0});
    for (auto& ph : job.phases) if (ph.type == 0) { ph.text = text; break; }  // the plain request, before talk
    return true;
}
}  // namespace

bool make(Job& job, const CarDef& def, int skill, const talk::Library& lib, talk::State& st, const talk::DressInput& in,
          const Rng& rnd) {
    Job tmp = job;
    if (!make_into(tmp, def, skill, lib, st, in, rnd)) return false;
    job = std::move(tmp);
    return true;
}

void dress(Job& job, const CarDef& def, const talk::Library& lib, talk::State& st, const talk::DressInput& in, const Rng& rnd) {
    if (!is_diag(job)) return;
    talk::Ctx c = ctx(job, lib, in);
    auto& d = job.diag;
    const nlohmann::json f0 = lead(d);
    c.event = f0["sys"].get<std::string>();
    std::vector<std::string> hints;
    const std::string mis = d.value("mis", std::string());
    if (!mis.empty()) c.event = mis;
    hints.push_back(talk::say(lib, st, "diag_hint1", c, rnd));
    c.slots["where"] = f0["where"].get<std::string>();
    std::string h2 = mis.empty() ? std::string() : talk::say(lib, st, "diag_tell", c, rnd);  // the tell: where it really is
    if (!h2.empty()) h2 += " ";
    c.event = f0["sys"].get<std::string>();
    h2 += talk::say(lib, st, "diag_hint2", c, rnd);
    hints.push_back(h2);
    std::string names;  // the last hint names the part; at the top rank only the system
    const bool name_it = rank(d.value("skill", 2)).names_part;
    for (const auto& f : d["faults"]) {
        if (!required(f)) continue;
        const PartDef* pd = def.part(f["part"].get<int>());
        const std::string w = name_it && pd ? spoken(pd->name) : guess_word(f["sys"].get<std::string>());
        if (names.find(w) == std::string::npos) names += (names.empty() ? "" : " or the ") + w;
    }
    c.slots["part"] = names;
    hints.push_back(talk::say(lib, st, "diag_hint3", c, rnd));
    d["hints"] = hints;
    if (d.contains("chain")) {  // what the wrecked part tells you when it comes off
        c.event = d["chain"].get<std::string>();
        c.slots.erase("part");
        const talk::Line* l = talk::pick_line(lib, st, "diag_listen", c, rnd);
        d["chain_line"] = l ? talk::fill(lib, l->text, c, rnd) : std::string("Something did this to it.");
    }
    // What Start Engine shows: the first engine-side fault's lines, else "runs fine".
    std::string sys = "brakes";
    for (const auto& f : d["faults"]) if (engine_side(f["sys"].get<std::string>())) { sys = f["sys"].get<std::string>(); break; }
    c.event = d.value("mis", std::string()) == "mis_click" ? "mis_click" : sys;
    c.slots.erase("part");
    c.slots.erase("where");
    std::vector<std::string> listen;
    for (int k = 0; k < 2; ++k) {
        const talk::Line* l = talk::pick_line(lib, st, "diag_listen", c, rnd);
        if (l) { std::string s = talk::fill(lib, l->text, c, rnd); if (std::find(listen.begin(), listen.end(), s) == listen.end()) listen.push_back(s); }
    }
    d["listen"] = listen;
    d["listen_sys"] = sys;
    if (d.value("cold", false)) {  // and once it's warm
        c.event = "warm";
        const talk::Line* l = talk::pick_line(lib, st, "diag_listen", c, rnd);
        d["warm"] = l ? talk::fill(lib, l->text, c, rnd) : std::string("Warm now, it starts fine.");
    }
}

std::string on_pull(Job& job, FittedPart& taken, const CarDef& def) {
    if (!is_diag(job)) return "";
    auto& d = job.diag;
    const PartDef* pd = def.part(taken.id);
    for (const auto& f : d["faults"]) {
        if (f["part"].get<int>() != taken.id) continue;
        std::vector<int> found = ids(d, "found");
        if (in(found, taken.id)) return "";  // known already: it came off before, as it really is
        taken.condition = std::clamp(f.value("cond", 0), 0, 3);
        d["found"].push_back(taken.id);
        const std::string name = pd ? spoken(pd->name) : "part";
        const std::string how = taken.condition == 0 ? "worn out" : "in poor shape";
        const std::string role = f.value("role", std::string("fault"));
        if (role == "root" || role == "middle") return "That's what did it: the " + name + " is " + how + ".";
        if (role == "victim" && !all_found(job)) return "The " + name + " is " + how + ". " + d.value("chain_line", std::string());
        return all_found(job) ? "Found it: the " + name + " is " + how + "." : "Found one: the " + name + " is bad. There's more to it.";
    }
    if (required_found(job)) return "";  // hunting for what caused it costs nothing but time
    const std::vector<int> way = ids(d, "way"), wrong = ids(d, "wrong");
    if (in(way, taken.id) || in(wrong, taken.id)) return "";
    d["wrong"].push_back(taken.id);
    return pd ? "The " + spoken(pd->name) + " looks fine." : "";
}

bool required_found(const Job& job) {
    if (!is_diag(job)) return true;
    const std::vector<int> found = ids(job.diag, "found");
    for (const auto& f : job.diag["faults"]) if (required(f) && !in(found, f["part"].get<int>())) return false;
    return true;
}

bool root_fixed(const Job& job, const Auto& car) {
    if (!is_diag(job) || !job.diag.contains("chain")) return true;
    const std::vector<int> found = ids(job.diag, "found");
    for (const auto& f : job.diag["faults"]) {
        if (required(f)) continue;
        const int id = f["part"].get<int>();
        const FittedPart* on = car.find(id);
        if (!in(found, id) || !on || on->condition < 2) return false;
    }
    return true;
}

std::optional<Job> comeback(const Job& done, const talk::Library& lib, talk::State& st, const talk::DressInput& in, const Rng& rnd) {
    if (!is_diag(done) || !done.diag.contains("chain") || done.diag.value("comeback", false)) return std::nullopt;
    Job j = done;
    auto& d = j.diag;
    for (auto& f : d["faults"]) f["role"] = "fault";  // this time everything has to be right
    d["comeback"] = true;
    d["found"] = nlohmann::json::array();
    d["wrong"] = nlohmann::json::array();
    d.erase("root_bonus");
    d["bonus"] = 0;
    j.start.clear();
    j.complete.clear();
    for (const auto& f : d["faults"]) { j.start.push_back({0, f["part"].get<int>(), 2}); j.complete.push_back({0, f["part"].get<int>(), 3}); }
    j.complete.push_back({1, 0, 0});
    j.fee = 0;  // the redo is on the house
    j.extras.clear();
    if (!j.talk.is_object()) j.talk = nlohmann::json::object();
    j.talk["mood"] = "angry";
    j.talk["comeback"] = true;
    for (const char* k : {"haggle", "call", "bad", "rush", "plain", "follow", "then", "paint_in"}) j.talk.erase(k);
    talk::Ctx c = ctx(j, lib, in);
    std::string symptom;
    for (const auto& ph : done.phases) if (ph.type == 1) { symptom = ph.text; break; }
    const std::string back = talk::say(lib, st, "diag_comeback", c, rnd);
    for (auto& ph : j.phases) if (ph.type == 0) { ph.text = back + (symptom.empty() ? "" : " " + symptom); break; }
    return j;
}

bool all_found(const Job& job) {
    if (!is_diag(job)) return true;
    const std::vector<int> found = ids(job.diag, "found");
    for (const auto& f : job.diag["faults"]) if (!in(found, f["part"].get<int>())) return false;
    return true;
}

int wrong_pulls(const Job& job) { return is_diag(job) ? int(ids(job.diag, "wrong").size()) : 0; }

void reset(Job& job) {
    if (!is_diag(job)) return;
    job.diag["found"] = nlohmann::json::array();
    job.diag["wrong"] = nlohmann::json::array();
}

std::vector<std::string> hints_now(const Job& job, int seconds) {
    std::vector<std::string> out;
    if (!is_diag(job) || !job.diag.contains("hints")) return out;
    const auto& h = job.diag["hints"];
    const RankRules& r = rank(job.diag.value("skill", 2));
    const int wrong = wrong_pulls(job);
    const size_t open = wrong >= r.hint3_wrong || seconds >= r.hint3_secs ? 3 : wrong >= r.hint2_wrong || seconds >= r.hint2_secs ? 2 : 1;
    for (size_t i = 0; i < std::min(open, h.size()); ++i)
        if (h[i].is_string() && !h[i].get<std::string>().empty()) out.push_back(h[i].get<std::string>());
    if (job.diag.contains("chain") && required_found(job) && !all_found(job) && job.diag.contains("chain_line"))
        out.push_back(job.diag["chain_line"].get<std::string>());
    return out;
}

StartClue start_clue(Job& job, unsigned roll, bool count) {
    StartClue c;
    if (!is_diag(job) || all_found(job)) return c;
    auto& d = job.diag;
    const std::vector<int> found = ids(d, "found");
    std::string sys;
    for (const auto& f : d["faults"])
        if (!in(found, f["part"].get<int>()) && engine_side(f["sys"].get<std::string>())) { sys = f["sys"].get<std::string>(); break; }
    c.any = true;
    if (d.value("cold", false) && d.value("warmed", false)) {  // it only acts up cold: warm now, it starts
        c.r = EngineStart::runs;
        c.line = d.value("warm", std::string("Warm now, it starts fine."));
        return c;
    }
    if (d.value("cold", false) && count) d["warmed"] = true;
    const bool flat = sys == "charging" && d.value("mis", std::string()) == "mis_click";  // a flat battery: just a click
    if (sys == "starter" || flat) c.r = EngineStart::no_starter;
    else if (sys == "ignition" || sys == "fuel") c.r = EngineStart::false_start;
    else c.r = EngineStart::runs;
    c.pitch = sys == "engine" ? 0.9f : sys == "exhaust" ? 0.95f : 1.0f;
    // the line: this job's own (said in dress) when it is about this system, else a plain one
    const nlohmann::json l = d.value("listen", nlohmann::json::array());
    const std::string own = d.value("listen_sys", std::string());
    const bool own_fits = sys.empty() ? !engine_side(own) : own == sys;
    if (own_fits && l.is_array() && !l.empty()) c.line = l[roll % l.size()].get<std::string>();
    if (c.line.empty() && sys.empty()) c.line = "It starts and runs fine.";
    if (!rank(d.value("skill", 2)).status_line) c.line.clear();  // the top rank goes by ear
    return c;
}

float dyno_factor(const Job& job) {
    if (!is_diag(job) || all_found(job)) return 1.0f;
    const std::vector<int> found = ids(job.diag, "found");
    float k = 1.0f;
    for (const auto& f : job.diag["faults"]) {
        if (in(found, f["part"].get<int>())) continue;
        const std::string s = f["sys"].get<std::string>();
        if (s == "engine") k *= 0.78f;
        else if (s == "fuel" || s == "ignition") k *= 0.85f;
        else if (s == "cooling" || s == "exhaust" || s == "charging") k *= 0.93f;
        else if (s == "driveline") k *= 0.9f;
    }
    return k;
}

Result result(const Job& job) {
    Result r;
    if (!is_diag(job)) return r;
    r.wrong = wrong_pulls(job);
    // one free look per fault, two on a misleading one
    const int free_pulls = int(job.diag["faults"].size()) + (job.diag.contains("mis") ? 1 : 0);
    const int paid = std::max(0, r.wrong - free_pulls);
    const float bonus = job.diag.value("bonus", 0.0f);
    r.cut = std::round(bonus * std::min(1.0f, 0.25f * float(paid)));
    r.grade = r.wrong == 0 ? "spot_on" : paid <= 1 ? "ok" : "fumble";
    if (r.wrong > 0 && paid == 0) r.grade = "ok";
    return r;
}

std::string pickup_line(const Job& job, const talk::Library& lib, talk::State& st, const talk::DressInput& in, const Rng& rnd) {
    if (!is_diag(job)) return "";
    talk::Ctx c = ctx(job, lib, in);
    if (job.diag.value("comeback", false)) return talk::say(lib, st, "diag_comeback_done", c, rnd);
    return talk::say(lib, st, "diag_" + result(job).grade, c, rnd);
}

bool hard_solve(const Job& job, int seconds, const Auto* car) {
    if (!is_diag(job) || job.diag.value("comeback", false) || job.diag.value("skill", 0) < 3) return false;
    if (!job.diag.contains("mis") && !job.diag.contains("chain")) return false;
    if (result(job).cut > 0 || hints_now(job, seconds).size() > 1) return false;
    return !job.diag.contains("chain") || (car && root_fixed(job, *car));
}

bool sherlock(const Job& job, int seconds, const Auto* car) {
    return hard_solve(job, seconds, car) && job.diag.value("skill", 0) >= 4 && job.diag.contains("chain") && wrong_pulls(job) == 0;
}

Reward hard_reward(const Job& job, const std::vector<std::string>& unlocks, const std::vector<std::string>& paints,
                   const std::vector<std::string>& titles, float roll, float pick_roll) {
    Reward r;
    if (roll >= 0.15f) return r;  // a rare chance
    auto has = [](const std::vector<std::string>& v, const std::string& k) { return std::find(v.begin(), v.end(), k) != v.end(); };
    const float tier = roll / 0.15f;  // 0..1 within the lucky ones
    if (tier < 0.13f) {  // about 2% of hard solves
        if (!has(titles, kWhispererTitle)) { r.kind = "title"; r.key = kWhispererTitle; return r; }
        r.kind = "car";
        return r;
    }
    if (tier < 0.4f) {
        if (!has(unlocks, "decal:shop_doctor")) { r.kind = "decal"; r.key = "decal:shop_doctor"; return r; }
        std::vector<std::string> left;
        for (const char* k : {"stethoscope_silver", "check_engine_amber"}) if (!has(paints, k)) left.push_back(k);
        if (!left.empty()) { r.kind = "paint"; r.key = left[std::min(left.size() - 1, size_t(pick_roll * float(left.size())))]; return r; }
    }
    r.kind = "tip";
    r.cash = std::max(100.0f, std::round(job.fee * 0.5f / 5.0f) * 5.0f);
    return r;
}

}  // namespace diag
}  // namespace gh
