#include "upgrades.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <map>

#include "jobs.h"
#include "kinds.h"
#include "talk.h"

namespace gh {

namespace {

std::string lower(std::string s) {
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

bool has(const std::string& s, const char* w) { return s.find(w) != std::string::npos; }

// How much a part in this condition counts (0 worn out .. 3 excellent).
float cond_factor(int condition) {
    static const float f[4] = {0.4f, 0.7f, 0.9f, 1.0f};
    return f[std::clamp(condition, 0, 3)];
}

// The fitted part that took the place of stock part s (a swap sharing its mutex bits, or a stand-in), or nullptr.
// A stock part that sat on a swapped part and can't go on its replacement (the carb and air filter on a stock intake
// a fuel injection manifold replaced) counts as replaced by it too, so an upgrade never reads as a missing part.
const FittedPart* replaced_by(const Auto& car, const PartDef& s, int depth = 0) {
    const CarDef& def = car.def();
    for (const auto& f : car.fitted()) {
        const PartDef* o = def.part(f.id);
        if (!o || o->id == s.id) continue;
        const bool swap = s.mutex && (o->mutex & s.mutex);
        const bool stands = std::find(o->stands_for.begin(), o->stands_for.end(), s.id) != o->stands_for.end();
        if (swap || stands) return &f;
    }
    if (depth > 6 || car.can_attach(s.id)) return nullptr;  // it could go back on: left off, so missing
    for (int d : s.attach_dep) {
        const PartDef* dp = def.part(d);
        if (!dp || car.is_fitted(d)) continue;
        if (const FittedPart* f = replaced_by(car, *dp, depth + 1)) return f;
    }
    return nullptr;
}

// The region's health: each part a stock car has (slots: the model's fill_stock car), or whatever fitted part took its
// place (a swap or a stand-in, or the upgrade that took what it sat on), by condition.
float region_health(const Auto& car, const Auto& slots, Region region) {
    const CarDef& def = car.def();
    float sum = 0;
    int n = 0;
    for (const auto& sf : slots.fitted()) {
        const PartDef* sp = def.part(sf.id);
        if (!sp || sp->custom || sp->region != region) continue;
        ++n;
        if (const FittedPart* f = car.find(sp->id)) { sum += cond_factor(f->condition); continue; }
        if (const FittedPart* f = replaced_by(car, *sp)) sum += cond_factor(f->condition);
    }
    return n ? sum / float(n) : 1.0f;
}

bool take_off(Auto& a, int id, std::vector<int>& removed, int depth = 0) {
    if (!a.is_fitted(id)) return true;
    if (depth > 12) return false;
    for (int tries = 0; tries < 16; ++tries) {
        const FitCheck c = a.can_remove(id);
        if (c) {
            a.remove(id);
            removed.push_back(id);
            return true;
        }
        if (c.code != FitCheck::blocked) return false;
        for (int q : c.parts)
            if (!take_off(a, q, removed, depth + 1)) return false;
    }
    return false;
}

bool fit_route(Auto& a, const std::vector<int>& want, std::vector<int>& removed) {
    const CarDef& def = a.def();
    for (int w : want) {
        if (!def.part(w)) return false;
        for (int tries = 0; tries < 8 && !a.is_fitted(w); ++tries) {
            const FitCheck c = a.can_attach(w);
            if (c) { a.attach(w, 3); break; }
            if (c.code != FitCheck::conflict) return false;
            for (int q : c.parts)
                if (std::find(want.begin(), want.end(), q) != want.end() || !take_off(a, q, removed)) return false;
        }
        if (!a.is_fitted(w)) return false;
    }
    for (int pass = 0; pass < 4; ++pass)  // what sat on a swapped part goes back on its replacement
        for (int id : removed)
            if (!a.is_fitted(id) && a.can_attach(id)) a.attach(id, 3);
    return true;
}

std::optional<std::pair<Auto, std::vector<int>>> route(const Auto& stock, const std::vector<int>& want) {
    Auto a = stock;
    std::vector<int> removed;
    if (!fit_route(a, want, removed) || !car_complete(a, 0)) return std::nullopt;
    std::vector<int> off;
    for (int id : removed)
        if (!a.is_fitted(id) && std::find(off.begin(), off.end(), id) == off.end()) off.push_back(id);
    return std::make_pair(std::move(a), std::move(off));
}

}  // namespace

float aftermarket_markup(const PartDef& d, int condition) {
    if (!d.custom || condition < 2) return 0;
    float base = d.region == Region::engine ? 0.35f : d.region == Region::running_gear ? 0.25f : 0.20f;
    if (d.cost_max < 50) base = 0.10f;
    return condition >= 3 ? base : base * 0.4f;
}

float resale_value(const PartDef& d, int condition, float wiggle, bool enhanced) {
    const float v = part_value(d, condition, wiggle);
    if (!enhanced) return v;
    const float m = aftermarket_markup(d, condition);
    return m > 0 ? std::max(v, d.cost_max * (1.0f + m)) : v;
}

float car_resale_value(const Auto& car, bool enhanced) {
    if (!enhanced) return car_value(car);
    float v = 0;
    for (const auto& f : car.fitted())
        if (const PartDef* d = car.def().part(f.id)) v += resale_value(*d, f.condition, f.wiggle, true);
    return v;
}

// --- The starting figures (data/perf/vehicles.json) -------------------------------------------------------------------

namespace {

struct PerfTable {
    bool loaded = false;
    std::map<std::string, VehiclePerf> vehicles, classes;  // folder (lower case) / class name
};
PerfTable& perf_table() { static PerfTable t; return t; }

// Built-in class starts: a pack without the table, and vehicles of our own whose class the table doesn't name.
const std::map<std::string, VehiclePerf>& builtin_classes() {
    static const std::map<std::string, VehiclePerf> m = {
        {"economy", {"economy", 120, 50, 44, 48}},   {"family", {"family", 165, 48, 44, 58}},
        {"luxury", {"luxury", 230, 46, 60, 68}},     {"sports", {"sports", 260, 80, 72, 40}},
        {"muscle", {"muscle", 300, 58, 66, 44}},     {"suv", {"suv", 220, 38, 46, 56}},
        {"truck", {"truck", 240, 34, 46, 46}},       {"van", {"van", 200, 30, 36, 56}},
        {"race", {"race", 600, 94, 70, -1}},         {"special", {"special", 150, 60, 60, -1}},
        {"scooter", {"scooter", 10, 54, 58, -1}},    {"bike_small", {"bike_small", 30, 64, 50, -1}},
        {"bike_mid", {"bike_mid", 60, 60, 60, -1}},  {"bike_sport", {"bike_sport", 130, 84, 66, -1}},
        {"bike_big", {"bike_big", 80, 46, 68, -1}},  {"semi", {"semi", 380, 18, 56, 40}},
        {"rv", {"rv", 180, 30, 58, 64}},             {"camper", {"camper", -1, 50, 58, 54}},
        {"trailer", {"trailer", -1, 48, 50, -1}},
        {"atv", {"atv", 30, 50, 50, -1}},           {"sxs", {"sxs", 35, 40, 46, 40}},
        {"kart", {"kart", 10, 58, 48, -1}},         {"minibike", {"minibike", 4, 48, 52, -1}},
        {"buggy", {"buggy", 70, 62, 64, -1}},
        {"tractor", {"tractor", 40, 24, 52, -1}},   {"garden", {"garden", 12, 40, 50, -1}},
        {"puller", {"puller", 600, 30, 70, -1}},
    };
    return m;
}

const VehiclePerf* find_class(const std::string& c) {
    const auto& t = perf_table().classes;
    if (auto it = t.find(c); it != t.end()) return &it->second;
    const auto& b = builtin_classes();
    if (auto it = b.find(c); it != b.end()) return &it->second;
    return nullptr;
}

// The Car Editor's "class" words (talk::vehicle_classes) and the vehicle types, in the table's classes.
std::string class_for(const CarDef& def) {
    const std::string c = lower(def.cls);
    static const std::map<std::string, std::string> words = {
        {"family", "family"}, {"work", "truck"}, {"muscle", "muscle"}, {"luxury", "luxury"}, {"cab", "family"},
        {"hotrod", "muscle"}, {"race", "race"}, {"holiday", "special"}, {"cruiser", "bike_big"}, {"tourer", "bike_big"},
        {"sport", "bike_sport"}, {"dirt", "bike_small"}, {"scooter", "scooter"}, {"standard", "bike_mid"},
        {"police", "luxury"}, {"offroad", "buggy"}, {"atv", "atv"}, {"kart", "kart"}, {"minibike", "minibike"}, {"sxs", "sxs"}, {"camper", "camper"}, {"rig", "semi"}, {"tractor", "tractor"}, {"garden", "garden"}, {"puller", "puller"}};
    const KindProfile& k = kind_profile(def);
    const bool bike = k.base == VehicleKind::bike;
    if (!c.empty()) {
        if (find_class(c)) return c;
        if (auto it = words.find(c); it != words.end()) {
            if (bike && (c == "police" || c == "family" || c == "work")) return "bike_big";
            if (!bike && (c == "sport")) return "sports";
            return it->second;
        }
    }
    if (bike) return "bike_mid";
    if (k.id == "semi_trailer") return "trailer";  // a semi trailer: no engine and no living area
    if (!k.engine) return "camper";
    if (k.id == "rv") return "rv";  // (cars have an INTERIOR tab too: a living area is the RV type)
    if (k.id == "rig" || k.id == "semi") return "semi";
    if (k.id == "atv" || k.id == "kart" || k.id == "tractor") return k.id;
    return "family";
}

}  // namespace

void load_vehicle_perf(const AssetPack& pack) {
    reset_vehicle_perf();
    auto j = pack.load_json("perf/vehicles.json");
    if (!j || !j->is_object()) return;
    auto read = [](const nlohmann::json& e, VehiclePerf& v) {
        if (!e.is_object()) return false;
        v.cls = e.value("class", v.cls);
        v.hp = e.value("hp", v.hp);
        v.handling = std::clamp(e.value("handling", v.handling), 0, 100);
        v.looks = std::clamp(e.value("looks", v.looks), 0, 100);
        v.comfort = std::clamp(e.value("comfort", v.comfort), -1, 100);
        return true;
    };
    auto& t = perf_table();
    if (j->contains("classes") && (*j)["classes"].is_object())
        for (const auto& [k, e] : (*j)["classes"].items()) {
            VehiclePerf v;
            v.cls = k;
            if (read(e, v)) t.classes[k] = v;
        }
    if (j->contains("vehicles") && (*j)["vehicles"].is_object())
        for (const auto& [k, e] : (*j)["vehicles"].items()) {
            VehiclePerf v;
            if (read(e, v)) t.vehicles[lower(k)] = v;
        }
    t.loaded = true;
}

void reset_vehicle_perf() { perf_table() = PerfTable{}; }
bool vehicle_perf_loaded() { return perf_table().loaded; }

VehiclePerf vehicle_perf(const CarDef& def) {
    const auto& t = perf_table().vehicles;
    if (auto it = t.find(lower(def.folder)); it != t.end()) return it->second;
    const std::string c = class_for(def);
    if (const VehiclePerf* v = find_class(c)) return *v;
    VehiclePerf v;
    v.cls = c;
    return v;
}

std::string perf_class(const CarDef& def) {
    const VehiclePerf v = vehicle_perf(def);
    return v.cls.empty() ? class_for(def) : v.cls;
}

int stock_horsepower(const CarDef& def) {
    struct Hp { const char* folder; int hp; };
    static const Hp table[] = {{"mustang", 225}, {"torino", 250}, {"tbird", 300}, {"cammod", 290}, {"f150", 205},
                               {"f350", 215},    {"bronco", 150}, {"escort", 90},  {"fairmont", 140}, {"ecoline", 150},
                               {"cab", 210},     {"indycar", 720}, {"dbuggy", 110}, {"santa", 9}};
    if (def.hp > 0) return def.hp;  // set in the Car Editor (own vehicles)
    const std::string f = lower(def.folder);
    for (const auto& t : table)
        if (f == t.folder) return t.hp;
    const VehiclePerf v = vehicle_perf(def);
    if (v.hp > 0) return v.hp;
    if (!kind_profile(def).engine) return -1;
    // a vehicle of our own with no figure: its class's, nudged by how much its stock engine parts cost (so two
    // home-made cars of one class don't read the same)
    const VehiclePerf* c = find_class(class_for(def));
    const int base = c && c->hp > 0 ? c->hp : 150;
    float engine = 0;
    for (const auto& p : def.parts)
        if (!p.custom && p.region == Region::engine) engine += p.cost_max;
    const float nudge = std::clamp((engine / 7.0f) / float(std::max(1, base)), 0.75f, 1.25f);
    const int hp = int(std::lround(float(base) * nudge));
    return base >= 40 ? std::max(5, hp / 5 * 5) : std::max(1, hp);
}

PerfGain perf_gain(const PartDef& d) {
    PerfGain g;
    if (!d.custom) return g;
    if (d.has_perf) {  // set in the Car Editor
        g.hp = d.perf_hp;
        g.handling = d.perf_handling;
        g.looks = d.perf_looks;
        return g;
    }
    if (!d.stance_step.empty()) {  // G3 stance kits: low handles better, lifted looks the part and handles worse
        const std::string& s = d.stance_step;
        g.handling = s == "slammed" ? 4 : s == "lowered" ? 5 : s == "rake" ? 1 : s == "lifted" ? -3 : -6;
        g.looks = s == "lowered" ? 3 : s == "biglift" ? 5 : 4;
        return g;
    }
    const std::string n = lower(d.name);
    // holiday bolt-ons (antlers, bat wings, hood ornaments...) are seasonal fun: a little looks, nothing else, even
    // where a word like "wing" or "hood" would count it as a real part
    if (!talk::holiday_part_theme(d.name).empty()) { g.looks = 1; return g; }
    if (has(n, "mud tire")) { g.handling = -1; g.looks = 3; return g; }
    if (!d.stripe.empty()) { g.handling = 1; g.looks = d.stripe == "portawall" ? 2 : 3; return g; }
    if (has(n, "big chrome") || has(n, "big alloy") || has(n, "big wire")) { g.handling = 1; g.looks = 4; return g; }
    const bool tire = has(n, "tyre") || has(n, "tire");
    const bool wheelish = wheel_part_id(d.id) || d.sizes || has(n, " rim") || tire || has(n, "5-spoke");
    // horsepower, as a share of the factory figure: engine parts only
    if (has(n, "nitrous bottle")) g.hp = 0.12f;
    else if (has(n, "nitrous")) g.hp = 0.04f;
    else if (has(n, "blower") || has(n, "supercharg") || has(n, "turbo")) g.hp = 0.20f;
    else if (has(n, "hemi") && d.region == Region::engine) g.hp = 0.25f;
    else if (has(n, "carb") || has(n, "injection") || has(n, "intake")) g.hp = 0.08f;
    else if (has(n, "header")) g.hp = 0.06f;
    else if (has(n, "side pipe") || has(n, "exhaust") || has(n, "muffler")) g.hp = 0.04f;
    else if (has(n, "ecu") || has(n, "tune chip")) g.hp = 0.05f;
    else if (has(n, "air filter") || has(n, "scoop")) g.hp = 0.02f;
    else if (has(n, "cooler") || has(n, "battery") || has(n, "brace")) g.hp = 0;  // reliability parts: no power
    else if (d.region == Region::engine && !has(n, "radiator") && !has(n, "chrome") && !has(n, "cover") && !has(n, "dress"))
        g.hp = 0.04f;
    // handling: brakes, suspension, wheels, tires and wings, in bigger steps
    if (wheelish) {
        if (has(n, "low-profile") || has(n, "performance")) g.handling = 4;
        else if (has(n, "slick")) g.handling = 3;
        else if (has(n, "mud") || has(n, "all-terrain")) g.handling = -1;
        else if (has(n, "alloy") || has(n, "mag")) g.handling = 2;
    } else if (has(n, "disc brake") || has(n, "big brake")) g.handling = 4;
    else if (has(n, "monster")) g.handling = -10;
    else if (has(n, "coilover") || has(n, "strut") || has(n, "shock") || has(n, "sway") || has(n, "lowering")) g.handling = 5;
    else if (has(n, "lift kit")) g.handling = -8;
    else if (has(n, "spoiler") || has(n, "wing 2000") || has(n, "front wing") || has(n, "aero") || has(n, "splitter")) g.handling = 6;
    else if (has(n, "dune wheel") || (has(n, "wheel") && (has(n, "sport") || has(n, "custom")) && !has(n, "steering"))) g.handling = 3;
    else if (d.region == Region::running_gear && g.hp == 0 && !has(n, "spare") && !has(n, "cover") && !has(n, "steering") &&
             !has(n, "seat") && !has(n, "rack") && !has(n, "hitch") && !has(n, "bumper"))
        g.handling = 2;
    // comfort: what makes the inside nicer
    if (has(n, "racing seat")) g.comfort = 0;
    else if (has(n, "bucket seat")) g.comfort = 3;
    else if (has(n, "seat") || has(n, "cushion") || has(n, "upholster")) g.comfort = 6;
    else if (has(n, "air cond") || has(n, "a/c") || has(n, "heater")) g.comfort = 8;
    else if (has(n, "stereo") || has(n, "radio") || has(n, "speaker") || has(n, "cd player") || has(n, "tape deck") ||
             has(n, "subwoofer") || has(n, "sound bar")) g.comfort = 5;
    else if (has(n, "tint") || has(n, "carpet") || has(n, "curtain") || has(n, "awning") || has(n, "mattress") || has(n, "bed")) g.comfort = 4;
    else if (has(n, "headliner") || has(n, "door panel") || has(n, "floor mat")) g.comfort = 3;
    else if (has(n, "cb antenna") || has(n, "cb radio") || has(n, "air freshener")) g.comfort = 2;
    // looks
    if (wheelish) {
        if (tire) g.looks = (has(n, "whitewall") || has(n, "raised letter") || has(n, "white letter")) ? 2 : 1;
        else g.looks = has(n, "steel") ? 1 : 2;
    } else if (has(n, "convertible") || has(n, "chop")) g.looks = 8;
    else if (has(n, "lift kit") || has(n, "monster")) g.looks = 6;
    else if (has(n, "chrome") || has(n, "carbon") || has(n, "spoiler") || has(n, "wing") || has(n, "scoop") || has(n, "side pipe") ||
             (has(n, "hood") && d.region == Region::body)) g.looks = 5;
    else if (has(n, "spare")) g.looks = 1;
    else if (has(n, "wheel") && !has(n, "steering")) g.looks = 3;
    else if (has(n, "tint") || has(n, "seat") || has(n, "light bar") || has(n, "spot") || has(n, "fog light") || has(n, "roll bar") || has(n, " fin") ||
             has(n, "steering")) g.looks = 3;
    else if (has(n, "dice") || has(n, "skirt") || has(n, "stripe") || has(n, "rack") || has(n, "hitch") || has(n, "antenna"))
        g.looks = 2;
    else if (d.region == Region::body) g.looks = 2;
    else if (g.hp > 0) g.looks = 1;  // a shiny new engine part under the hood
    return g;
}

namespace {
// Adds `pts` to a 0-100 score with less effect near the top: 40 points of parts close about two thirds of the gap.
float ease_up(float score, float pts) {
    if (pts <= 0) return score + pts;
    return score + (100.0f - score) * (1.0f - std::exp(-pts / 40.0f));
}
}  // namespace

Perf perf_scores(const Auto& car, const PerfPaint& paint) {
    const CarDef& def = car.def();
    const VehiclePerf start = vehicle_perf(def);
    const int factory = stock_horsepower(def);
    const float base = float(std::max(0, factory));
    Auto slots(def);
    slots.fill_stock(3);
    float hp = base * region_health(car, slots, Region::engine);
    float handling = float(start.handling) * region_health(car, slots, Region::running_gear);
    static const float paint_pts[4] = {20, 12, 6, 2};
    static const float finish_pts[4] = {0, 4, 6, 3};
    // Inside parts (a camper's or an RV's) count for comfort, not looks: the outside body alone makes the looks.
    float inside_sum = 0, body_sum = 0;
    int inside_n = 0, body_n = 0;
    if (!def.interior.empty()) {
        for (const auto& sf : slots.fitted()) {
            const PartDef* sp = def.part(sf.id);
            if (!sp || sp->custom || sp->region != Region::body) continue;
            float h = 0;
            if (const FittedPart* f = car.find(sp->id)) h = cond_factor(f->condition);
            else if (const FittedPart* f = replaced_by(car, *sp)) h = cond_factor(f->condition);
            if (def.is_interior(sp->mesh)) { inside_sum += h; ++inside_n; } else { body_sum += h; ++body_n; }
        }
    }
    const float body_health = def.interior.empty() ? region_health(car, slots, Region::body)
                                                   : (body_n ? body_sum / float(body_n) : 1.0f);
    const float inside_health = def.interior.empty() ? body_health : (inside_n ? inside_sum / float(inside_n) : 1.0f);
    int start_comfort = start.comfort;
    if (start_comfort < 0 && !def.interior.empty()) start_comfort = 60;  // a living area always has comfort
    float comfort = start_comfort < 0 ? -1.0f : float(start_comfort) * inside_health;
    float looks = float(std::max(0, start.looks - 20)) * body_health + paint_pts[std::clamp(paint.worn, 0, 3)] +
                  finish_pts[std::clamp(paint.finish, 0, 3)];
    float looks_pts = 0, comfort_pts = 0;
    for (const auto& f : car.fitted()) {
        const PartDef* d = def.part(f.id);
        if (!d || !d->custom) continue;
        const PerfGain g = perf_gain(*d);
        const float c = cond_factor(f.condition);
        hp += base * g.hp * c;
        handling += float(g.handling) * c;
        if (d->sizes) {  // tire sizes: bigger looks meaner, Huge handles worse, Wide grips
            looks_pts += float(f.size) * 1.0f * c;
            handling += ((f.size >= 2 ? -2.0f : 0.0f) + (f.wide ? 2.0f : 0.0f)) * c;
        }
        if (comfort >= 0 && def.is_interior(d->mesh)) comfort_pts += float(std::max(g.looks, g.comfort)) * c;
        else {
            looks_pts += float(g.looks) * c;
            comfort_pts += float(g.comfort) * c;
        }
    }
    looks = ease_up(looks, looks_pts);
    Perf p;
    if (comfort >= 0) p.comfort = std::clamp(int(std::lround(ease_up(comfort, comfort_pts))), 0, 100);
    if (factory < 0 || !kind_profile(def).engine) hp = -1;
    p.hp = hp < 0 ? -1 : std::max(0, int(std::lround(hp)));
    p.handling = std::clamp(int(std::lround(handling)), 0, 100);
    p.looks = std::clamp(int(std::lround(looks)), 0, 100);
    return p;
}

Perf stock_perf(const CarDef& def) {
    Auto a(def);
    a.fill_stock(3);
    return perf_scores(a);
}

float perf_stars(int score) {
    const int halves = std::clamp(int(std::floor((float(score) + 5.0f) / 10.0f)), 1, 10);
    return float(halves) * 0.5f;
}

int next_star_score(int score) {
    const int halves = std::clamp(int(std::floor((float(score) + 5.0f) / 10.0f)), 1, 10);
    return std::min(100, halves * 10 + 5);
}

std::string stars_text(int score) {
    const float s = perf_stars(score);
    char b[16];
    if (s == std::floor(s)) std::snprintf(b, sizeof b, "%d", int(s));
    else std::snprintf(b, sizeof b, "%.1f", double(s));
    return b;
}

float perf_price_factor(const Perf& now, const Perf& stock) {
    float bonus = 0;
    if (stock.comfort > 0) bonus += 0.003f * float(std::max(0, now.comfort - stock.comfort));
    if (stock.hp > 0) bonus += 0.3f * std::max(0.0f, float(now.hp - stock.hp) / float(stock.hp));
    bonus += 0.003f * float(std::max(0, now.handling - stock.handling));
    bonus += 0.003f * float(std::max(0, now.looks - stock.looks));
    return 1.0f + std::min(0.15f, bonus);
}

std::string perf_line(const Perf& p) {
    std::string s;
    if (p.hp >= 0) s += "HP " + std::to_string(p.hp) + "  ";
    s += "Handling " + stars_text(p.handling) + "  Looks " + stars_text(p.looks);
    if (p.comfort >= 0) s += "  Comfort " + stars_text(p.comfort);
    return s;
}

std::optional<std::vector<int>> upgrade_route(const Auto& stock, const std::vector<int>& want) {
    auto r = route(stock, want);
    if (!r) return std::nullopt;
    return r->second;
}

std::optional<std::vector<int>> upgrade_route(const CarDef& def, const std::vector<int>& want) {
    Auto a(def);
    a.fill_stock(3);
    return upgrade_route(a, want);
}

std::optional<Auto> upgraded_car(const CarDef& def, const std::vector<int>& want) {
    Auto a(def);
    a.fill_stock(3);
    auto r = route(a, want);
    if (!r) return std::nullopt;
    return std::move(r->first);
}

bool fit_upgrades(Auto& car, const std::vector<int>& want) {
    Auto a = car;
    std::vector<int> removed;
    if (!fit_route(a, want, removed)) return false;
    car = a;
    return true;
}

std::string wheel_position(const std::string& name) {
    const size_t a = name.find(' ');
    if (a == std::string::npos) return {};
    const size_t b = name.find(' ', a + 1);
    if (b == std::string::npos) return {};
    const std::string w1 = name.substr(0, a), w2 = name.substr(a + 1, b - a - 1);
    if ((w1 == "Front" || w1 == "Back" || w1 == "Rear") && (w2 == "Left" || w2 == "Right")) return name.substr(0, b);
    return {};
}

std::string without_position(const std::string& name) {
    const std::string p = wheel_position(name);
    return p.empty() ? name : name.substr(p.size() + 1);
}

}  // namespace gh
