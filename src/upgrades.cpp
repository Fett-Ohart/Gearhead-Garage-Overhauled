#include "upgrades.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "jobs.h"
#include "kinds.h"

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

int stock_horsepower(const CarDef& def) {
    struct Hp { const char* folder; int hp; };
    static const Hp table[] = {{"mustang", 225}, {"torino", 250}, {"tbird", 300}, {"cammod", 290}, {"f150", 205},
                               {"f350", 215},    {"bronco", 150}, {"escort", 90},  {"fairmont", 140}, {"ecoline", 150},
                               {"cab", 210},     {"indycar", 720}, {"dbuggy", 110}, {"santa", 9}};
    if (def.hp > 0) return def.hp;  // set in the Car Editor (own vehicles)
    const std::string f = lower(def.folder);
    for (const auto& t : table)
        if (f == t.folder) return t.hp;
    float engine = 0;  // a car of our own: its stock engine parts' price says roughly how much engine it has
    for (const auto& p : def.parts)
        if (!p.custom && p.region == Region::engine) engine += p.cost_max;
    return int(std::lround(std::clamp(engine / 7.0f, 80.0f, 400.0f) / 5.0f)) * 5;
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
    if (has(n, "mud tire")) { g.handling = -1; g.looks = 3; return g; }
    if (!d.stripe.empty()) { g.handling = 1; g.looks = d.stripe == "portawall" ? 2 : 3; return g; }
    if (has(n, "big chrome") || has(n, "big alloy") || has(n, "big wire")) { g.handling = 1; g.looks = 4; return g; }
    const bool wheelish = wheel_part_id(d.id) || d.sizes || has(n, " rim") || has(n, "tire") || has(n, "tyre") || has(n, "5-spoke");
    // horsepower, as a share of the factory figure
    if (has(n, "nitrous bottle")) g.hp = 0.12f;
    else if (has(n, "nitrous")) g.hp = 0.04f;
    else if (has(n, "blower") || has(n, "supercharg") || has(n, "turbo")) g.hp = 0.20f;
    else if (has(n, "hemi") && d.region == Region::engine) g.hp = 0.25f;
    else if (has(n, "carb") || has(n, "injection") || has(n, "intake")) g.hp = 0.08f;
    else if (has(n, "header")) g.hp = 0.06f;
    else if (has(n, "side pipe") || has(n, "exhaust") || has(n, "muffler")) g.hp = 0.04f;
    else if (has(n, "air filter") || has(n, "radiator") || has(n, "scoop") || (has(n, "hood") && d.region == Region::body)) g.hp = 0.02f;
    else if (d.region == Region::engine) g.hp = 0.05f;
    // handling points
    if (wheelish) {
        if (has(n, "low-profile")) g.handling = 3;
        else if (has(n, "drag slick") || has(n, "raised letter")) g.handling = 1;
        else if (has(n, "alloy") || has(n, "mag")) g.handling = 2;
        else if (has(n, "5-spoke")) g.handling = 1;
    } else if (has(n, "disc brake")) g.handling = 4;
    else if (has(n, "monster")) g.handling = -4;
    else if (has(n, "strut") || has(n, "shock")) g.handling = 4;
    else if (has(n, "lift kit")) g.handling = -6;
    else if (has(n, "spare")) g.handling = 0;
    else if (has(n, "dune wheel")) g.handling = 2;
    else if (has(n, "wheel") && (has(n, "sport") || has(n, "custom"))) g.handling = 3;
    else if (has(n, "wheel")) g.handling = 1;
    else if (has(n, "spoiler") || has(n, "wing 2000") || has(n, "front wing") || has(n, "aero")) g.handling = 3;
    else if (has(n, "racing seat") || has(n, "bucket seat") || (has(n, "roll bar") && !has(n, "support"))) g.handling = 2;
    else if (has(n, "tire cover")) g.handling = 1;
    else if (d.region == Region::running_gear && g.hp == 0) g.handling = 2;
    // looks points
    if (wheelish) {
        if (has(n, "tyre") || has(n, " tire")) g.looks = (has(n, "whitewall") || has(n, "raised letter")) ? 2 : 1;
        else g.looks = has(n, "steel") ? 1 : 2;
    } else if (has(n, "convertible") || has(n, "chop")) g.looks = 6;
    else if (has(n, "lift kit") || has(n, "monster")) g.looks = 5;
    else if (has(n, "chrome") || has(n, "spoiler") || has(n, "wing") || has(n, "scoop") || has(n, "side pipe") ||
             (has(n, "hood") && d.region == Region::body)) g.looks = 4;
    else if (has(n, "spare")) g.looks = 1;
    else if (has(n, "wheel")) g.looks = 2;
    else if (has(n, "tint") || has(n, "seat") || has(n, "light bar") || has(n, "spot") || (has(n, "roll bar") && !has(n, "support")) ||
             has(n, " fin")) g.looks = 2;
    else if (has(n, "dice") || has(n, "skirt") || has(n, "stripe") || has(n, "rack") || has(n, "hitch") || has(n, "antenna"))
        g.looks = 1;
    else if (d.region == Region::body) g.looks = 2;
    return g;
}

Perf perf_scores(const Auto& car, const PerfPaint& paint) {
    const CarDef& def = car.def();
    const float base = float(stock_horsepower(def));
    Auto slots(def);
    slots.fill_stock(3);
    float hp = base * region_health(car, slots, Region::engine);
    float handling = 50.0f * region_health(car, slots, Region::running_gear);
    static const float paint_pts[4] = {20, 12, 6, 2};
    static const float finish_pts[4] = {0, 4, 6, 3};
    // Inside parts (a camper's or an RV's) count for comfort, not looks: the outside body alone makes the looks.
    float comfort = -1, inside_sum = 0, body_sum = 0;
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
        comfort = 100.0f * (inside_n ? inside_sum / float(inside_n) : 1.0f);
    }
    const float body_health = def.interior.empty() ? region_health(car, slots, Region::body)
                                                   : (body_n ? body_sum / float(body_n) : 1.0f);
    float looks = 40.0f * body_health + paint_pts[std::clamp(paint.worn, 0, 3)] +
                  finish_pts[std::clamp(paint.finish, 0, 3)];
    for (const auto& f : car.fitted()) {
        const PartDef* d = def.part(f.id);
        if (!d || !d->custom) continue;
        const PerfGain g = perf_gain(*d);
        const float c = cond_factor(f.condition);
        hp += base * g.hp * c;
        handling += float(g.handling) * c;
        if (d->sizes) {  // G3: bigger tires look meaner, Huge ones handle worse, Wide ones grip
            looks += float(f.size) * 0.5f * c;
            handling += ((f.size >= 2 ? -1.0f : 0.0f) + (f.wide ? 1.0f : 0.0f)) * c;
        }
        if (comfort >= 0 && def.is_interior(d->mesh)) comfort += float(g.looks) * c;
        else looks += float(g.looks) * c;
    }
    Perf p;
    if (comfort >= 0) p.comfort = std::clamp(int(std::lround(comfort)), 0, 100);
    if (!kind_profile(def).engine) hp = -1;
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

float perf_price_factor(const Perf& now, const Perf& stock) {
    float bonus = 0;
    if (stock.comfort > 0) bonus += 0.003f * float(std::max(0, now.comfort - stock.comfort));
    if (stock.hp > 0) bonus += 0.3f * std::max(0.0f, float(now.hp - stock.hp) / float(stock.hp));
    bonus += 0.003f * float(std::max(0, now.handling - stock.handling));
    bonus += 0.003f * float(std::max(0, now.looks - stock.looks));
    return 1.0f + std::min(0.15f, bonus);
}

std::string perf_line(const Perf& p) {
    char b[96];
    std::string s;
    if (p.hp >= 0) { std::snprintf(b, sizeof b, "HP %d  ", p.hp); s += b; }
    if (p.comfort >= 0) { std::snprintf(b, sizeof b, "Comfort %d  ", p.comfort); s += b; }
    std::snprintf(b, sizeof b, "Handling %d  Looks %d", p.handling, p.looks);
    return s + b;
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
