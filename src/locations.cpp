#include "locations.h"

#include <algorithm>
#include <cmath>

#include "crew.h"
#include "economy.h"
#include "rival.h"

namespace gh::locs {

using json = nlohmann::json;

Tuning& tuning() {
    static Tuning t;
    return t;
}

namespace {

json& state(Mechanic& m) {
    if (!m.crew.is_object()) m.crew = json::object();
    return m.crew;
}
const json* field(const Mechanic& m, const char* key) {
    if (!m.crew.is_object() || !m.crew.contains(key)) return nullptr;
    return &m.crew[key];
}
json& loc(Mechanic& m, const std::string& id) {
    json& all = state(m)["locs"];
    if (!all.is_object()) all = json::object();
    json& j = all[id];
    if (!j.is_object()) j = json::object();
    return j;
}
json loc_of(const Mechanic& m, const std::string& id) {
    const json* all = field(m, "locs");
    if (!all || !all->is_object() || !all->contains(id) || !(*all)[id].is_object()) return json::object();
    return (*all)[id];
}
float clamp01(float v) { return std::isfinite(v) ? std::clamp(v, 0.0f, 1.0f) : 0.5f; }
int round10(float v) { return int(std::lround(v / 10.0f)) * 10; }
std::string money(float v) { return econ::dollars(v); }
bool has_trait(const Staff& s, const char* t) { return std::find(s.traits.begin(), s.traits.end(), t) != s.traits.end(); }
std::vector<sites::Site> shop_sites(const Mechanic& m) {
    std::vector<sites::Site> v;
    for (const auto& s : sites::list(m)) if (s.kind == "shop") v.push_back(s);
    return v;
}
void remove_site(Mechanic& m, const std::string& id) {
    json& a = state(m)["sites"];
    if (!a.is_array()) return;
    for (auto it = a.begin(); it != a.end();) {
        if (it->is_object() && (it->value("id", "") == id || it->value("of", "") == id)) it = a.erase(it);
        else ++it;
    }
}
Shop shop_from(const Mechanic& m, const sites::Site& site, int index) {
    Shop s;
    s.site = site;
    s.index = index;
    const json j = loc_of(m, site.id);
    s.paid = j.value("paid", 0);
    s.weeks = j.value("weeks", 0);
    s.rating = clamp01(j.value("rating", 0.35f));
    s.streak = j.value("streak", 0);
    s.losing = j.value("losing", 0);
    s.share_level = std::clamp(j.value("share", 1), 0, 2);
    s.closed = j.value("closed", false);
    s.area = j.value("area", std::string());
    s.skimmed = j.value("skimmed", 0.0f);
    s.total = j.value("total", 0.0f);
    s.last_checkin = j.value("last_checkin", site.opened_day);
    return s;
}
const char* const kTowns[] = {"Cedar Falls", "Harlan", "Riverside", "Oak Street", "Northgate", "Mill Creek", "Pine Hill", "Lakeview"};
constexpr int kTownCount = int(sizeof kTowns / sizeof kTowns[0]);
const char* const kFirst[] = {"Ray", "Dolores", "Walt", "Bev", "Lonnie", "Marge", "Curtis", "Irene", "Duane", "Phyllis", "Hal", "Rosa", "Stan", "Lucille"};
const char* const kLast[] = {"Pruitt", "Kowalski", "Haynes", "Delgado", "Brandt", "McCoy", "Tolliver", "Ostrander", "Vance", "Whitfield", "Garza", "Lund"};

// The shop's own weekly changes from your answers (L3): {"what": "gross"|"wages", "mult", "weeks"}.
float mod_mult(const json& j, const char* what) {
    float k = 1.0f;
    if (j.contains("mods") && j["mods"].is_array())
        for (const auto& md : j["mods"])
            if (md.is_object() && md.value("what", "") == what) k *= md.value("mult", 1.0f);
    return k;
}
void age_mods(json& j) {
    if (!j.contains("mods") || !j["mods"].is_array()) return;
    json keep = json::array();
    for (auto md : j["mods"]) {
        const int w = md.value("weeks", 0) - 1;
        if (w > 0) { md["weeks"] = w; keep.push_back(md); }
    }
    j["mods"] = keep;
}

// L3: what an answer does to the shop.
void apply(Mechanic& m, const std::string& site_id, Staff* mgr, const json& e) {
    json& j = loc(m, site_id);
    if (e.contains("extra")) j["extra"] = j.value("extra", 0.0f) + e.value("extra", 0.0f);
    if (e.contains("rating")) j["rating"] = clamp01(j.value("rating", 0.35f) + e.value("rating", 0.0f));
    if (e.contains("mods") && e["mods"].is_array()) {
        if (!j.contains("mods") || !j["mods"].is_array()) j["mods"] = json::array();
        for (const auto& md : e["mods"]) j["mods"].push_back(md);
    }
    if (e.contains("risk")) j["risk"] = e["risk"];
    if (e.contains("once")) j[e.value("once", std::string("once"))] = true;
    if (mgr) {
        if (e.contains("loyalty")) mgr->loyalty = clamp01(mgr->loyalty + e.value("loyalty", 0.0f));
        if (e.contains("base_mult")) mgr->base_pay = float(round10(mgr->base_pay * e.value("base_mult", 1.0f)));
    }
}

json mods(std::initializer_list<json> l) { return json(l); }
json mod(const char* what, float mult, int weeks) { return {{"what", what}, {"mult", mult}, {"weeks", weeks}}; }

// L3: one question, its answers, and which one a good manager would pick by themselves.
struct Template { StaffDecision d; int wise = 0; };
std::vector<Template> templates(const Mechanic& m, const Shop& s, const Staff& mgr) {
    std::vector<Template> v;
    const json j = loc_of(m, s.site.id);
    auto choice = [](const char* label, const char* hint, json e, const std::string& result) {
        e["result"] = result;
        return StaffChoice{label, hint, e};
    };
    {
        Template t;
        t.d.question = "A delivery outfit wants us to keep their six vans running. Steady work, thin margins.";
        t.d.choices = {choice("Take the contract", "More work for two months, a bit more in wages.",
                              {{"mods", mods({mod("gross", 1.12f, 8), mod("wages", 1.08f, 8)})}, {"rating", 0.03f}}, "The vans start coming in next week."),
                       choice("Pass on it", "Things stay as they are.", json::object(), mgr.name + " tells them thanks, but no.")};
        v.push_back(t);
    }
    {
        Template t;
        t.d.question = "The lift's hydraulics gave out this morning.";
        t.d.choices = {choice("Replace it", "$3,000 from the shop's takings, done right.", {{"extra", 3000}}, "A new lift goes in this week."),
                       choice("Patch it up", "$600. It might not hold.", {{"extra", 600}, {"risk", "lift"}}, "Patched. Fingers crossed."),
                       choice("Make do without", "No cost, slower work for a month.", {{"mods", mods({mod("gross", 0.8f, 4)})}, {"rating", -0.03f}},
                              "The crew works around it.")};
        v.push_back(t);
    }
    {
        Template t;
        t.wise = 1;
        t.d.question = "One of the mechanics keeps showing up late, and the others are grumbling.";
        t.d.choices = {choice("Let them go", "Less in wages, a short-handed few weeks.",
                              {{"mods", mods({mod("wages", 0.85f, 3), mod("gross", 0.92f, 3)})}, {"rating", 0.02f}}, "They're gone by Friday."),
                       choice("Give a warning", "Usually does the trick.", {{"mods", mods({mod("gross", 0.97f, 2)})}}, mgr.name + " has a word with them."),
                       choice("Keep quiet", "No fuss, but the crew notices.", {{"rating", -0.04f}, {"loyalty", -0.02f}}, "Nothing is said.")};
        v.push_back(t);
    }
    {
        Template t;
        t.wise = 2;
        t.d.question = "A chain shop opened down the road and cut its prices.";
        t.d.choices = {choice("Match their prices", "Less per job for a while, keeps the customers.", {{"mods", mods({mod("gross", 0.9f, 6)})}},
                              "Prices come down to match."),
                       choice("Hold our prices", "Some customers will try them.", {{"rating", -0.08f}}, "Prices stay put."),
                       choice("Run some ads", "$1,200 in the paper.", {{"extra", 1200}, {"rating", 0.04f}}, "The ads run all week.")};
        v.push_back(t);
    }
    if (mgr.base_pay < float(fair_base(mgr.skill)) * 1.05f || mgr.loyalty < 0.4f) {
        Template t;
        const int more = round10(mgr.base_pay * 0.15f);
        t.wise = mgr.base_pay < float(fair_base(mgr.skill)) ? 0 : 1;
        t.d.question = mgr.name + " asks for a raise of " + money(float(more)) + " a week.";
        t.d.choices = {choice("Give it", "They'll remember it.", {{"base_mult", 1.15f}, {"loyalty", 0.15f}}, mgr.name + " thanks you."),
                       choice("Not now", "They may start looking around.", {{"loyalty", -0.12f}}, mgr.name + " takes it quietly.")};
        v.push_back(t);
    }
    if (!j.value("tires", false)) {
        Template t;
        t.d.question = "A used tire machine is for sale across town. We could take on tire work.";
        t.d.choices = {choice("Buy it", "$2,500 once, a little more work every week.",
                              {{"extra", 2500}, {"mods", mods({mod("gross", 1.06f, 100000)})}, {"once", "tires"}}, "The tire machine goes in by the door."),
                       choice("Not now", "Maybe later.", json::object(), "Maybe another time.")};
        v.push_back(t);
    }
    {
        Template t;
        t.d.question = "The waiting room is a mess, and customers notice.";
        t.d.choices = {choice("Fix it up", "$900: paint, chairs and a coffee pot.", {{"extra", 900}, {"rating", 0.06f}}, "Fresh paint and a coffee pot."),
                       choice("Leave it", "Saves the money.", {{"rating", -0.02f}}, "It stays as it is.")};
        v.push_back(t);
    }
    {
        Template t;
        t.d.question = "We're swamped. Pay the crew overtime this month?";
        t.d.choices = {choice("Pay overtime", "More work done, more in wages.", {{"mods", mods({mod("wages", 1.25f, 4), mod("gross", 1.15f, 4)})}},
                              "The lights stay on late all month."),
                       choice("Turn some away", "Some customers go elsewhere.", {{"rating", -0.03f}}, "A few jobs get turned away.")};
        v.push_back(t);
    }
    return v;
}

std::string voice(const Staff& mgr, int net, float rating, const Rng& rnd) {
    static const char* const good[] = {"Busy week. The phone didn't stop.", "Good week, boss. The regulars keep coming back.",
                                       "We're starting to get a name around here.", "Couldn't ask for a better week."};
    static const char* const flat[] = {"Steady. Nothing to write home about.", "About what I expected.", "Quiet, but we kept busy.",
                                       "Slow start, decent finish."};
    static const char* const bad[] = {"Rough week. We'll do better.", "Slow. I'm working on it.", "Not our week. The weather kept folks home.",
                                      "Tough one. Bills ate most of it."};
    static const char* const shady[] = {"Busy, busy. Numbers are all there, don't worry.", "Can't complain. Well, I could.", "Fine week. Trust me."};
    const int k = std::clamp(int(rnd() * 4.0f), 0, 3);
    if (mgr.honesty < 0.4f && rnd() < 0.35f) return shady[std::min(k, 2)];
    if (net > 900 && rating > 0.45f) return good[k];
    if (net >= 0) return flat[k];
    return bad[k];
}

std::string ad_line(float skill, float honesty, const Rng& rnd) {
    // L1: hints, never numbers. Now and then the ad oversells (or undersells) them.
    float sk = skill, ho = honesty;
    if (rnd() < 0.3f) sk = clamp01(sk + (rnd() < 0.5f ? -0.35f : 0.35f));
    if (rnd() < 0.3f) ho = clamp01(ho + (rnd() < 0.5f ? -0.35f : 0.35f));
    std::string a = sk > 0.75f ? "Ran a busy dealer service department for years." : sk > 0.5f ? "Managed a tire and brake shop."
                  : sk > 0.3f ? "Was assistant manager at a quick lube." : "Says they've always wanted to run a shop.";
    std::string b = ho > 0.75f ? " References glowing." : ho > 0.5f ? " References fine." : ho > 0.3f ? " References a little vague." : " No references to speak of.";
    return a + b;
}

}  // namespace

std::vector<Shop> shops(const Mechanic& m) {
    std::vector<Shop> v;
    int i = 0;
    for (const auto& s : shop_sites(m)) v.push_back(shop_from(m, s, i++));
    return v;
}
int count(const Mechanic& m) { return int(shop_sites(m).size()); }

Staff* manager(Mechanic& m, int index) {
    for (auto& s : m.staff) if (s.role == StaffRole::manager && s.location == index) return &s;
    const auto all = shop_sites(m);
    if (index < 0 || index >= int(all.size())) return nullptr;
    const std::string area = loc_of(m, all[size_t(index)].id).value("area", std::string());
    if (!area.empty())
        for (auto& s : m.staff) if (s.role == StaffRole::manager && s.id == area) return &s;
    return nullptr;
}
const Staff* manager(const Mechanic& m, int index) { return manager(const_cast<Mechanic&>(m), index); }

std::string ordinal_name(int index) {
    static const char* const n[] = {"Second Shop", "Third Shop", "Fourth Shop"};
    return n[std::clamp(index, 0, 2)];
}
std::string rating_word(float r) {
    return r < 0.2f ? "Poor" : r < 0.4f ? "Fair" : r < 0.6f ? "Good" : r < 0.8f ? "Very Good" : "Great";
}

Next next(const Mechanic& m, bool has_pc, bool chapter2_done) {
    Next n;
    const auto all = shops(m);
    const int c = int(all.size());
    if (c >= kMaxShops) { n.waiting = "All three extra shops are open."; return n; }
    const Tuning& t = tuning();
    n.index = c;
    n.price = t.down[c];
    n.rank = t.rank[c];
    static const char* const ranks[] = {"Learning", "Novice", "Handy", "Expert", "Mekada"};
    if (!has_pc) n.waiting = "Run from the office: needs the Office Computer.";
    else if (!m.sandbox && m.skill < n.rank) n.waiting = std::string("Opens at ") + ranks[std::clamp(n.rank, 0, 4)] + " rank.";
    else if (!m.sandbox && c == 2 && !chapter2_done) n.waiting = "Opens once Chapter 2 is done.";
    else if (!m.sandbox && c >= 1 && all.back().streak < t.streak_needed)
        n.waiting = "Opens once " + all.back().site.name + " makes a profit " + std::to_string(t.streak_needed) + " weeks running (" +
                    std::to_string(all.back().streak) + " so far).";
    return n;
}

bool open_next(Mechanic& m, int day, bool has_pc, bool chapter2_done) {
    const Next n = next(m, has_pc, chapter2_done);
    if (n.index < 0 || !n.waiting.empty() || m.cash < float(n.price)) return false;
    // a town name not in use, starting from one that depends on the mechanic so careers differ
    std::vector<std::string> used;
    for (const auto& s : sites::list(m)) used.push_back(s.name);
    size_t h = 0;
    for (char ch : m.name) h = h * 31 + size_t((unsigned char)ch);
    const int opened = int(m.stats.count("shops_opened") ? m.stats.at("shops_opened") : 0);
    std::string name;
    for (int k = 0; k < kTownCount && name.empty(); ++k) {
        const std::string cand = std::string(kTowns[(h + size_t(opened) + size_t(k)) % size_t(kTownCount)]) + " Garage";
        if (std::find(used.begin(), used.end(), cand) == used.end()) name = cand;
    }
    if (name.empty()) name = "Garage No. " + std::to_string(n.index + 2);
    int k = 1;
    for (const auto& s : sites::list(m))
        if (s.id.rfind("shop_", 0) == 0) k = std::max(k, std::atoi(s.id.c_str() + 5) + 1);
    const std::string id = "shop_" + std::to_string(k);
    m.cash -= float(n.price);
    sites::add(m, {id, name, "shop", day, ""});
    json& j = loc(m, id);
    j = {{"paid", n.price}, {"rating", 0.35f}, {"share", 1}, {"last_checkin", day}};
    m.stats["shops_opened"] = double(opened + 1);
    return true;
}

int sell_value(const Mechanic& m, int index) {
    const auto all = shops(m);
    if (index < 0 || index >= int(all.size())) return 0;
    const Shop& s = all[size_t(index)];
    const int paid = s.paid > 0 ? s.paid : tuning().down[std::clamp(index, 0, 2)];
    return round10(float(paid) * (0.6f + 0.3f * s.rating));
}

namespace {
// A manager goes (fired, moved on, the shop sold or gone under): shops they ran lose them.
void manager_leaves(Mechanic& m, const std::string& id, const std::string& why, int day) {
    for (auto& [k, j] : state(m)["locs"].items())
        if (j.is_object() && j.value("area", std::string()) == id) j.erase("area");
    crew::leave(m, id, why, day);
}
}  // namespace

int sell(Mechanic& m, int index, int day) {
    const auto all = shops(m);
    if (index < 0 || index >= int(all.size())) return 0;
    const int value = sell_value(m, index);
    const Shop& s = all[size_t(index)];
    // its own manager is let go; an area manager just stops looking after it
    std::vector<std::string> gone;
    for (const auto& st : m.staff) if (st.role == StaffRole::manager && st.location == index) gone.push_back(st.id);
    for (const auto& id : gone) manager_leaves(m, id, "let go", day);
    for (auto& st : m.staff) if (st.role == StaffRole::manager && st.location > index) --st.location;  // shops after it move up
    remove_site(m, s.site.id);
    state(m)["locs"].erase(s.site.id);
    m.cash += float(value);
    m.stats["shops_sold"] += 1;
    return value;
}

void set_closed(Mechanic& m, int index, bool closed) {
    const auto all = shop_sites(m);
    if (index < 0 || index >= int(all.size())) return;
    loc(m, all[size_t(index)].id)["closed"] = closed;
}
void set_share(Mechanic& m, int index, int level) {
    const auto all = shop_sites(m);
    if (index < 0 || index >= int(all.size())) return;
    loc(m, all[size_t(index)].id)["share"] = std::clamp(level, 0, 2);
    if (Staff* s = manager(m, index); s && s->location == index) s->share = tuning().share[std::clamp(level, 0, 2)];
}

int fair_base(float skill) { return round10(250.0f + 300.0f * clamp01(skill)); }

std::vector<Ad> ads(const Mechanic& m) {
    std::vector<Ad> v;
    if (const json* a = field(m, "mgr_ads"); a && a->is_array())
        for (const auto& j : *a)
            if (j.is_object()) v.push_back({Staff::from_json(j.value("who", json::object())), j.value("ask", 0), j.value("until", 0), j.value("line", std::string())});
    return v;
}
namespace {
void set_ads(Mechanic& m, const std::vector<Ad>& v) {
    json a = json::array();
    for (const auto& ad : v) a.push_back({{"who", ad.who.to_json()}, {"ask", ad.ask}, {"until", ad.until}, {"line", ad.line}});
    state(m)["mgr_ads"] = a;
}
bool needs_manager(const Mechanic& m) {
    const auto all = shops(m);
    for (const auto& s : all) if (!s.closed && !manager(m, s.index)) return true;
    return false;
}
}  // namespace

void weekly_ads(Mechanic& m, int day, const Rng& rnd, const std::vector<Face>& faces) {
    std::vector<Ad> v;
    for (auto& a : ads(m)) if (a.until >= day) v.push_back(std::move(a));
    if (!needs_manager(m)) { set_ads(m, {}); return; }
    // P1: some weeks nobody answers, most weeks one or two do
    const float r = rnd();
    const int n = r < 0.25f ? 0 : r < 0.7f ? 1 : 2;
    json& seen = state(m)["mgr_faces"];
    if (!seen.is_array()) seen = json::array();
    int serial = state(m).value("mgr_ad_serial", 0);
    for (int k = 0; k < n && v.size() < 4; ++k) {
        Ad a;
        a.who.role = StaffRole::manager;
        a.who.id = "mad_" + std::to_string(++serial);
        a.who.skill = clamp01(0.08f + 0.88f * rnd());
        a.who.honesty = rnd() < 0.75f ? clamp01(0.6f + 0.4f * rnd()) : clamp01(0.1f + 0.45f * rnd());
        const float nr = rnd();
        a.who.nature = nr < 0.4f ? StaffNature::ambitious : nr < 0.85f ? StaffNature::steady : StaffNature::lifer;
        a.who.rank = std::clamp(int(a.who.skill * 4.0f + 0.5f), 0, 4);
        bool named = false;
        for (const auto& f : faces) {
            if (std::find(seen.begin(), seen.end(), f.id) != seen.end()) continue;
            a.who.name = f.name;
            a.who.person = f.id;
            seen.push_back(f.id);
            named = true;
            break;
        }
        if (!named) {
            a.who.name = std::string(kFirst[std::clamp(int(rnd() * 14), 0, 13)]) + " " + kLast[std::clamp(int(rnd() * 12), 0, 11)];
            a.who.person = "seed:" + std::to_string(int(rnd() * 100000));
        }
        // P2: some ask far more than they're worth
        const float over = rnd() < 0.2f ? 1.6f + 0.6f * rnd() : 0.9f + 0.25f * rnd();
        a.ask = round10(float(fair_base(a.who.skill)) * over);
        a.until = day + 10;
        a.line = ad_line(a.who.skill, a.who.honesty, rnd);
        v.push_back(std::move(a));
    }
    state(m)["mgr_ad_serial"] = serial;
    set_ads(m, v);
}

bool hire(Mechanic& m, const std::string& id, int index, int day) {
    const auto all = shop_sites(m);
    if (index < 0 || index >= int(all.size())) return false;
    for (const auto& s : m.staff) if (s.role == StaffRole::manager && s.location == index) return false;
    auto v = ads(m);
    auto it = std::find_if(v.begin(), v.end(), [&](const Ad& a) { return a.who.id == id; });
    if (it == v.end()) return false;
    Staff s = it->who;
    s.id = staff::next_id(m.staff, StaffRole::manager);
    s.role = StaffRole::manager;
    s.location = index;
    s.bay = -1;
    s.base_pay = float(it->ask);
    json& j = loc(m, all[size_t(index)].id);
    s.share = tuning().share[std::clamp(j.value("share", 1), 0, 2)];
    s.hired_day = day;
    s.jobs = 0;
    s.loyalty = 0.3f;
    // an area manager stops looking after this shop, and their pay goes back down
    if (const std::string area = j.value("area", std::string()); !area.empty()) {
        j.erase("area");
        for (auto& st : m.staff)
            if (st.id == area) {
                st.base_pay = float(round10(st.base_pay / 1.5f));
                st.traits.erase(std::remove(st.traits.begin(), st.traits.end(), "area"), st.traits.end());
            }
    }
    j["losing"] = 0;
    m.staff.push_back(s);
    v.erase(it);
    set_ads(m, v);
    m.stats["managers_hired"] += 1;
    return true;
}

std::vector<const Staff*> promotable(const Mechanic& m) {
    std::vector<const Staff*> v;
    for (const auto& s : m.staff)
        if (s.role == StaffRole::crew && s.nature == StaffNature::lifer && s.rank >= 2 && s.jobs >= 20) v.push_back(&s);
    return v;
}

bool promote(Mechanic& m, const std::string& id, int index, int day) {
    const auto all = shop_sites(m);
    if (index < 0 || index >= int(all.size())) return false;
    for (const auto& s : m.staff) if (s.role == StaffRole::manager && s.location == index) return false;
    const auto ok = promotable(m);
    if (std::none_of(ok.begin(), ok.end(), [&](const Staff* s) { return s->id == id; })) return false;
    for (auto& s : m.staff) {
        if (s.id != id) continue;
        if (s.bay >= 0) crew::clear_work(m, s.bay);
        // a known quantity: their own record says how good they are; lifers stay honest and loyal
        s.role = StaffRole::manager;
        s.location = index;
        s.bay = -1;
        s.skill = clamp01(std::max(s.skill, 0.45f + 0.1f * float(s.rank)));
        s.honesty = std::max(s.honesty, 0.8f);
        s.loyalty = std::max(s.loyalty, 0.7f);
        s.base_pay = float(fair_base(s.skill));
        s.share = tuning().share[std::clamp(loc(m, all[size_t(index)].id).value("share", 1), 0, 2)];
        s.jobs = 0;
        s.hired_day = std::min(s.hired_day, day);
        s.traits.push_back("promoted");
        loc(m, all[size_t(index)].id)["losing"] = 0;
        m.stats["managers_promoted"] += 1;
        return true;
    }
    return false;
}

bool fire(Mechanic& m, int index, int day) {
    Staff* s = manager(m, index);
    if (!s) return false;
    const auto all = shops(m);
    // caught: a dishonest manager who has kept money back at any shop they ran
    float skimmed = 0;
    for (const auto& sh : all) {
        const Staff* mg = manager(m, sh.index);
        if (mg && mg->id == s->id) skimmed += sh.skimmed;
    }
    const bool caught = s->honesty < 0.5f && skimmed >= 300;
    for (const auto& sh : all) {
        const Staff* mg = manager(m, sh.index);
        if (mg && mg->id == s->id) { json& j = loc(m, sh.site.id); j["streak"] = 0; j["skimmed"] = 0; }  // L12: the count starts over
    }
    const std::string sid = s->id;
    // C5: a manager let go may come back as the rival down the road (a known rule: loyal ones rarely do)
    if (s->loyalty < 0.5f) rival::sore_leaver(m, s->name, s->person, day, float((day * 37 + int(s->name.size()) * 11) % 100) / 100.0f);
    manager_leaves(m, sid, "let go", day);
    m.stats["managers_fired"] += 1;
    if (caught) m.stats["caught_skimmer"] += 1;
    return caught;
}

std::vector<const Staff*> area_candidates(const Mechanic& m, int index) {
    std::vector<const Staff*> v;
    if (manager(m, index)) return v;
    for (const auto& s : m.staff)
        if (s.role == StaffRole::manager && s.location != index && s.jobs >= 8 && s.loyalty >= 0.5f && !has_trait(s, "area")) v.push_back(&s);
    return v;
}

bool make_area(Mechanic& m, const std::string& id, int index) {
    const auto ok = area_candidates(m, index);
    if (std::none_of(ok.begin(), ok.end(), [&](const Staff* s) { return s->id == id; })) return false;
    const auto all = shop_sites(m);
    for (auto& s : m.staff)
        if (s.id == id) {
            s.traits.push_back("area");
            s.base_pay = float(round10(s.base_pay * 1.5f));
            json& j = loc(m, all[size_t(index)].id);
            j["area"] = id;
            j["losing"] = 0;
            m.stats["area_managers"] += 1;
            return true;
        }
    return false;
}

const StaffDecision* question(const Mechanic& m, int index) {
    const Staff* s = manager(m, index);
    const auto all = shop_sites(m);
    if (!s || index < 0 || index >= int(all.size())) return nullptr;
    const std::string pre = all[size_t(index)].id + ":";
    for (const auto& d : s->waiting) if (d.id.rfind(pre, 0) == 0) return &d;
    return nullptr;
}

std::string answer(Mechanic& m, int index, int choice, int day) {
    const StaffDecision* d = question(m, index);
    Staff* s = manager(m, index);
    if (!d || !s) return {};
    const std::string site = shop_sites(m)[size_t(index)].id;
    const json e = staff::answer(*s, d->id, choice);
    apply(m, site, s, e);
    (void)day;
    return e.value("result", std::string());
}

std::vector<Report> reports(const Mechanic& m, int index) {
    std::vector<Report> v;
    const auto all = shop_sites(m);
    if (index < 0 || index >= int(all.size())) return v;
    const json j = loc_of(m, all[size_t(index)].id);
    if (!j.contains("reports") || !j["reports"].is_array()) return v;
    for (const auto& r : j["reports"]) {
        if (!r.is_object()) continue;
        Report o;
        o.week = r.value("week", 0); o.jobs = r.value("jobs", 0);
        o.takings = r.value("takings", 0); o.bills = r.value("bills", 0); o.crew = r.value("crew", 0); o.manager = r.value("manager", 0);
        o.net = r.value("net", 0); o.yours = r.value("yours", 0); o.rating = r.value("rating", 0.0f);
        o.voice = r.value("voice", std::string());
        if (r.contains("notes") && r["notes"].is_array())
            for (const auto& n : r["notes"]) if (n.is_string()) o.notes.push_back(n.get<std::string>());
        v.push_back(o);
    }
    return v;
}

std::string report_text(const Shop& s, const Report& r, const std::string& manager_name) {
    std::string t = s.site.name + ", week " + std::to_string(r.week) + ".\n";
    if (r.takings > 0) {
        t += std::to_string(r.jobs) + (r.jobs == 1 ? " job" : " jobs") + ", takings " + money(float(r.takings)) + ".\n";
        t += "Rent and power " + money(float(r.bills)) + ", crew " + money(float(r.crew)) + ", manager " + money(float(r.manager)) + ".\n";
    } else {
        t += "No takings. Rent and power " + money(float(r.bills)) + ".\n";
    }
    t += std::string(r.yours >= 0 ? "Your share: " : "Your loss: ") + money(float(std::abs(r.yours))) + ". Rating: " + rating_word(r.rating) + ".";
    if (!r.voice.empty() && !manager_name.empty()) t += "\n\"" + r.voice + "\" " + manager_name;
    for (const auto& n : r.notes) t += "\n" + n;
    return t;
}

Week weekly(Mechanic& m, int day, float own_week, bool owner, const Rng& rnd) {
    Week out;
    const Tuning& t = tuning();
    auto all = shops(m);
    if (all.empty()) return out;
    const int week = (day - 1) / 7 + 1;
    const float owner_bills = owner ? econ::tuning().owner_bills : 1.0f;
    struct Row { Report r; float pos = 0; int index = 0; float share_rate = 0; Staff* mgr = nullptr; float profit = 0; };
    std::vector<Row> rows;
    int open_count = 0;
    for (const auto& s : all) if (!s.closed && manager(m, s.index)) ++open_count;

    // answers past their day: the manager decides (a good one usually picks well)
    for (auto& s : all) {
        Staff* mg = manager(m, s.index);
        if (!mg) continue;
        const std::string pre = s.site.id + ":";
        for (auto it = mg->waiting.begin(); it != mg->waiting.end();) {
            if (it->id.rfind(pre, 0) != 0 || it->due_day <= 0 || day <= it->due_day) { ++it; continue; }
            const int wise = std::clamp(loc_of(m, s.site.id).value("wise_" + it->id.substr(pre.size()), 0), 0, int(it->choices.size()) - 1);
            const int pick = rnd() < mg->skill ? wise : std::clamp(int(rnd() * float(it->choices.size())), 0, int(it->choices.size()) - 1);
            const StaffChoice c = it->choices[size_t(pick)];
            it = mg->waiting.erase(it);
            apply(m, s.site.id, mg, c.effects);
            json& j = loc(m, s.site.id);
            if (!j.contains("pending_notes") || !j["pending_notes"].is_array()) j["pending_notes"] = json::array();
            j["pending_notes"].push_back("You didn't answer, so " + mg->name + " decided: " + c.label + ".");
        }
    }

    for (auto& s : all) {
        json& j = loc(m, s.site.id);
        Row row;
        row.index = s.index;
        Report& r = row.r;
        r.week = week;
        if (j.contains("pending_notes") && j["pending_notes"].is_array())
            for (const auto& n : j["pending_notes"]) if (n.is_string()) r.notes.push_back(n.get<std::string>());
        j.erase("pending_notes");
        Staff* mg = manager(m, s.index);
        row.mgr = mg;
        const float before = s.rating;
        float rating = s.rating;
        float extra = j.value("extra", 0.0f);
        j.erase("extra");
        float takings = 0, wages = 0, base = 0;
        float bills = float(t.rent[s.index]) * owner_bills;
        if (s.closed) {
            bills = std::round(bills * 0.6f);  // rent only: the power's off and the crew stood down
            rating = clamp01(rating - 0.02f);
            r.notes.push_back("Closed for now.");
            if (mg) mg->loyalty = clamp01(mg->loyalty - 0.04f);
        } else if (!mg) {
            rating = clamp01(rating - 0.03f);
            r.notes.push_back("No manager: the doors stay shut. Hire one in Shops on the office PC.");
        } else {
            const int weeks = j.value("weeks", 0) + 1;
            j["weeks"] = weeks;
            const float ramp = weeks == 1 ? 0.35f : weeks == 2 ? 0.6f : weeks == 3 ? 0.85f : 1.0f;  // L10: a name takes a few weeks
            float eff = mg->skill;
            const bool area_here = mg->location != s.index;
            if (has_trait(*mg, "area")) eff *= 0.92f;  // L15: spread over two shops
            if (s.share_level == 0 && mg->loyalty < 0.35f) {  // underpaid and unhappy: they slack off
                eff -= 0.12f;
                if (rnd() < 0.4f) r.notes.push_back("The crew says " + mg->name + " has been leaving early.");
            }
            eff = std::clamp(eff, 0.05f, 1.0f);
            rating = clamp01(rating + (0.25f + 0.7f * eff - rating) * 0.25f + (rnd() - 0.5f) * 0.06f);
            // L11: shops share the town; a good manager makes up some of it
            const float cut = t.town_cut * float(std::max(0, open_count - 1)) * (1.0f - std::max(0.0f, eff - 0.5f));
            float gross = float(t.gross[s.index]) * ramp * (0.35f + 0.8f * rating) * (0.6f + 0.7f * eff) * (1.0f - cut) * mod_mult(j, "gross") *
                          (0.85f + 0.3f * rnd());
            if (owner) gross = econ::owner_pay(true, gross);
            // a patched lift may give out again
            if (j.value("risk", std::string()) == "lift" && rnd() < 0.3f) {
                extra += 2400;
                j.erase("risk");
                r.notes.push_back("The patched lift gave out again. A new one cost $2,400.");
            }
            // L4: a dishonest manager keeps some back; underpaid ones more
            float skim = 0;
            if (mg->honesty < 0.55f) {
                skim = std::round(gross * (0.55f - mg->honesty) * 0.8f * (s.share_level == 0 ? 1.5f : s.share_level == 2 ? 0.6f : 1.0f));
                j["skimmed"] = j.value("skimmed", 0.0f) + skim;
                if (skim > 0 && rnd() < 0.45f) r.notes.push_back("The bank deposit came up " + money(skim) + " short of the register tape.");
            }
            takings = std::round(gross - skim);
            wages = std::round(float(t.wages[s.index]) * mod_mult(j, "wages") * owner_bills);
            // F1 soft opening: the first weeks' rent and crew wages come out of the down payment (opening budget)
            if (weeks <= t.opening_weeks) {
                bills = 0;
                wages = 0;
                r.notes.push_back("Opening weeks: the rent and crew wages come out of the opening budget.");
            }
            base = std::round(area_here || has_trait(*mg, "area") ? mg->base_pay * 0.5f : mg->base_pay);
            r.jobs = std::max(1, int(std::lround(takings / float(230 + 60 * s.index))));
            if (rating < 0.4f && rnd() < 0.25f) r.notes.push_back("One of the mechanics quit.");
            if (rating + 0.04f < before) r.notes.push_back("Fewer regulars this week.");
            if (rating < 0.3f && rnd() < 0.35f)
                out.mail.push_back({"A Customer", "Complaint about " + s.site.name,
                                    "I took my car to your " + s.site.name + " and waited three days for an oil change. Never again."});
            // L8 + U20: now and then a one-off visitor turns up at a shop, once each per career
            if (rnd() < 0.015f) {
                json& seen = state(m)["loc_visitors"];
                if (!seen.is_array()) seen = json::array();
                static const char* const who[][2] = {
                    {"collector", "A traveling collector stopped in and bought the old tin sign off the back wall for "},
                    {"props", "A film prop buyer rented the shop's old tow truck for a week of shooting, for "},
                    {"racer", "A retired racer stopped by to have a tire patched and signed autographs all afternoon. Word got around; the bucket by the door held "},
                    {"inventor", "An odd inventor paid to use a bay overnight for something with a lot of wires, "}};
                for (const auto& w : who) {
                    if (std::find(seen.begin(), seen.end(), w[0]) != seen.end()) continue;
                    seen.push_back(w[0]);
                    const float bonus = float(round10(300 + 1200 * rnd()));
                    takings += bonus;
                    r.notes.push_back(std::string(w[1]) + money(bonus) + ".");
                    if (std::string(w[0]) == "racer") rating = clamp01(rating + 0.05f);
                    m.stats["shop_visitors"] += 1;
                    break;
                }
            }
            mg->jobs += 1;  // weeks running a shop
        }
        j["rating"] = rating;
        r.rating = rating;
        r.takings = int(takings);
        r.bills = int(bills);
        r.crew = int(wages);
        const float profit = takings - bills - wages - base - extra;
        if (extra > 0) r.notes.push_back("Repairs and spending you OK'd: " + money(extra) + ".");
        row.share_rate = mg && !s.closed ? t.share[s.share_level] : 0.0f;
        const float share = profit > 0 ? std::round(profit * row.share_rate) : 0;
        r.manager = int(base + share);
        r.net = int(profit);
        row.profit = profit;
        row.pos = profit - share;
        if (mg && !s.closed) staff::week_loyalty(*mg, base + share, float(fair_base(mg->skill)) + std::max(0.0f, profit) * t.share[1]);
        age_mods(j);
        rows.push_back(std::move(row));
    }

    // L13: all shops together bring in at most about half of your own week
    float pos = 0;
    for (const auto& rw : rows) if (rw.pos > 0) pos += rw.pos;
    const float cap = std::max(t.own_cap * std::max(own_week, t.own_floor), t.per_shop_cap * float(std::max(1, open_count)));  // F3
    const float k = pos > cap && pos > 0 ? cap / pos : 1.0f;
    float week_total = 0;
    for (auto& rw : rows) {
        const Shop& s = all[size_t(rw.index)];
        json& j = loc(m, s.site.id);
        float yours = rw.pos > 0 ? std::floor(rw.pos * k) : std::max(rw.pos, -float(t.loss_cap[rw.index]));  // L6: losses capped
        rw.r.yours = int(yours);
        if (yours > 0) { m.cash += yours; out.cash_in += yours; }
        else if (yours < 0) out.cash_out += -yours;
        week_total += yours;
        j["total"] = j.value("total", 0.0f) + yours;
        m.stats["shop_profit"] += yours;
        const bool working = !s.closed && rw.mgr;
        if (yours > 0 && working) { j["streak"] = j.value("streak", 0) + 1; j["losing"] = 0; }
        else { j["streak"] = 0; if (working) j["losing"] = j.value("losing", 0) + 1; }
        rw.r.voice = rw.mgr && working ? voice(*rw.mgr, rw.r.yours, rw.r.rating, rnd) : "";
        // keep the last 6 reports
        json rep = {{"week", rw.r.week}, {"jobs", rw.r.jobs}, {"takings", rw.r.takings}, {"bills", rw.r.bills}, {"crew", rw.r.crew},
                    {"manager", rw.r.manager}, {"net", rw.r.net}, {"yours", rw.r.yours}, {"rating", rw.r.rating}, {"voice", rw.r.voice},
                    {"notes", rw.r.notes}};
        json& reps = j["reports"];
        if (!reps.is_array()) reps = json::array();
        reps.insert(reps.begin(), rep);
        while (reps.size() > 6) reps.erase(reps.end() - 1);
        Shop now = shop_from(m, s.site, rw.index);
        out.mail.push_back({rw.mgr ? rw.mgr->name : s.site.name, s.site.name + ": week " + std::to_string(week) + " report",
                            report_text(now, rw.r, rw.mgr && working ? rw.mgr->name : "")});
    }
    if (week_total > 0) m.stats["shop_profit_weeks"] += 1;  // L8: Absentee Owner

    // L4: a good manager who feels underpaid may take a better offer; L14: a shop that keeps losing goes under
    for (auto& rw : rows) {
        const Shop s = shop_from(m, all[size_t(rw.index)].site, rw.index);
        Staff* mg = manager(m, s.index);
        if (!mg || s.closed) continue;
        m.stats["manager_weeks_best"] = std::max(m.stats.count("manager_weeks_best") ? m.stats["manager_weeks_best"] : 0.0, double(mg->jobs));
        if (mg->location == s.index && mg->skill > 0.65f && mg->loyalty < 0.25f && rnd() < 0.2f) {
            out.news.push_back(mg->name + " took a better offer and left " + s.site.name + ". Hire a new manager in Shops on the office PC.");
            out.mail.push_back({mg->name, "Moving on", "I've had an offer I can't turn down. Thank you for the chance. The keys are with the crew."});
            const std::string sid = mg->id;
            rival::sore_leaver(m, mg->name, mg->person, day, rnd());  // left unhappy (C5)
            manager_leaves(m, sid, "moved on", day);
            continue;
        }
        if (s.losing >= t.under_weeks && s.rating < 0.3f) {
            out.news.push_back(s.site.name + " has gone under after " + std::to_string(s.losing) + " losing weeks. " + mg->name +
                               " has left and the doors are shut. It's still yours: sell it, or hire a new manager to try again.");
            if (mg->location == s.index) { const std::string sid = mg->id; manager_leaves(m, sid, "shop went under", day); }
            else {
                json& j = loc(m, s.site.id);
                j.erase("area");
            }
            json& j = loc(m, s.site.id);
            j["closed"] = true;
            j["losing"] = 0;
            m.stats["shops_gone_under"] += 1;
        }
    }

    // L3/L13: at most one question a week across all shops, each shop about every two or three weeks
    const int last_q = state(m).value("loc_q_day", 0);
    if (last_q == 0 || day - last_q >= 7) {
        const Shop* pick = nullptr;
        all = shops(m);
        for (const auto& s : all) {
            const Staff* mg = manager(m, s.index);
            if (!mg || s.closed || question(m, s.index) || s.weeks < 2) continue;
            if (day - s.last_checkin < 14 + (s.index * 3) % 7) continue;
            if (!pick || s.last_checkin < pick->last_checkin) pick = &s;
        }
        if (pick && rnd() < 0.6f) {
            Staff* mg = manager(m, pick->index);
            auto list = templates(m, *pick, *mg);
            const json j = loc_of(m, pick->site.id);
            const std::string last = j.value("last_q", std::string());
            Template tp = list[size_t(std::clamp(int(rnd() * float(list.size())), 0, int(list.size()) - 1))];
            if (tp.d.question == last && list.size() > 1) tp = list[(size_t(std::find_if(list.begin(), list.end(), [&](const Template& x) { return x.d.question == last; }) - list.begin()) + 1) % list.size()];
            const int serial = state(m).value("loc_q_serial", 0) + 1;
            state(m)["loc_q_serial"] = serial;
            tp.d.id = pick->site.id + ":" + std::to_string(serial);
            tp.d.due_day = day + 10;
            json& lj = loc(m, pick->site.id);
            lj["last_checkin"] = day;
            lj["last_q"] = tp.d.question;
            lj["wise_" + std::to_string(serial)] = tp.wise;
            mg->waiting.push_back(tp.d);
            state(m)["loc_q_day"] = day;
            ++out.questions;
            out.mail.push_back({mg->name, pick->site.name + ": a question", tp.d.question + "\nAnswer in Shops on the office PC. If you don't, " + mg->name +
                                " will decide in ten days."});
        }
    }
    return out;
}

int sell_newest(Mechanic& m, int day) {
    const int c = count(m);
    if (c == 0) return 0;
    return sell(m, c - 1, day);
}

void lose_all(Mechanic& m) {
    std::vector<std::string> gone;
    for (const auto& s : m.staff) if (s.role == StaffRole::manager) gone.push_back(s.id);
    for (const auto& id : gone) crew::leave(m, id, "let go", m.cal_day);
    for (const auto& s : shop_sites(m)) remove_site(m, s.id);
    state(m).erase("locs");
    state(m).erase("mgr_ads");
}

std::vector<std::string> pins(const Mechanic& m) {
    std::vector<std::string> v;
    for (const auto& s : shops(m)) {
        const auto reps = reports(m, s.index);
        std::string t = s.site.name + ": ";
        if (s.closed) t += "closed";
        else if (!manager(m, s.index)) t += "no manager";
        else t += rating_word(s.rating) + (reps.empty() ? std::string() : ", " + money(float(reps.front().yours)) + " last week");
        v.push_back(t);
    }
    return v;
}

}  // namespace gh::locs
