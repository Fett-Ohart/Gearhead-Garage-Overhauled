#include "autocar.h"

#include <algorithm>
#include <cmath>

namespace gh {

const FittedPart* Auto::find(int id) const {
    for (const auto& f : fitted_)
        if (f.id == id) return &f;
    return nullptr;
}

const FittedPart* Auto::conflict(int id) const {
    const PartDef* d = def_->part(id);
    if (!d || !d->mutex) return nullptr;
    for (const auto& f : fitted_) {
        const PartDef* o = def_->part(f.id);
        if (o && (o->mutex & d->mutex)) return &f;
    }
    return nullptr;
}

FitCheck Auto::can_attach(int id) const {
    FitCheck r;
    if (const FittedPart* f = find(id)) {
        r.code = FitCheck::already_fitted;
        r.parts.push_back(f->id);
        return r;
    }
    if (const FittedPart* c = conflict(id)) {
        r.code = FitCheck::conflict;
        r.parts.push_back(c->id);
        return r;
    }
    const PartDef* d = def_->part(id);
    if (!d) { r.code = FitCheck::needs_parts; return r; }
    for (int dep : d->attach_dep) {
        // With AMEA, a part that shares the dependency's mutex bits stands in for it; so does a fitted kit
        // part that names it in stands_for (Enhanced parts kit).
        if (!is_fitted(dep) && (!d->amea || !conflict(dep)) && !stood_in(dep)) r.parts.push_back(dep);
    }
    if (!r.parts.empty()) r.code = FitCheck::needs_parts;
    return r;
}

bool Auto::stood_in(int id) const {
    for (const auto& f : fitted_)
        if (const PartDef* o = def_->part(f.id); o && !o->stands_for.empty() &&
            std::find(o->stands_for.begin(), o->stands_for.end(), id) != o->stands_for.end())
            return true;
    return false;
}

int Auto::fit_missing_kit(int condition) {
    int added = 0;
    for (bool more = true; more;) {
        more = false;
        for (const auto& p : def_->parts)
            if (p.kit && !p.custom && attach(p.id, condition)) { ++added; more = true; }
    }
    return added;
}

FitCheck Auto::can_remove(int id) const {
    FitCheck r;
    const FittedPart* f = find(id);
    const PartDef* d = def_->part(id);
    if (!f || !d) { r.code = FitCheck::not_fitted; return r; }
    for (int dep : d->remove_dep) {
        if (is_fitted(dep)) r.parts.push_back(dep);
        if (conflict(dep)) r.parts.push_back(dep);
    }
    if (!r.parts.empty()) r.code = FitCheck::blocked;
    return r;
}

bool Auto::attach(int id, int condition, float wiggle) {
    if (!can_attach(id)) return false;
    fitted_.push_back({id, std::clamp(condition, 0, 3), true, wiggle});
    return true;
}

void Auto::set_fitted(std::vector<FittedPart> parts) {
    fitted_.clear();
    for (auto& p : parts)
        if (def_->part(p.id) && !is_fitted(p.id)) {
            p.condition = std::clamp(p.condition, 0, 3);
            fitted_.push_back(p);
        }
}

bool Auto::remove(int id) {
    if (!can_remove(id)) return false;
    fitted_.erase(std::remove_if(fitted_.begin(), fitted_.end(), [&](const FittedPart& f) { return f.id == id; }),
                  fitted_.end());
    return true;
}

bool Auto::add_random(int id, float cond, float spread, int max_parts, bool allow_custom, const Random& rnd) {
    float lo = cond - spread;
    if (lo < 0) lo = 0;
    float hi = cond + spread + 1.0f;
    if (hi > 3.99f) hi = 3.99f;
    const PartDef* d = def_->part(id);
    if (!d) return false;
    if (!allow_custom && d->custom) return false;
    FitCheck c = can_attach(id);
    if (!c) {
        if (c.code == FitCheck::already_fitted) return true;
        if (c.code != FitCheck::needs_parts) return false;
        for (int dep : d->attach_dep)
            if (!add_random(dep, cond, spread, max_parts, allow_custom, rnd)) return false;
        if (!can_attach(id)) return false;  // a dependency's alternative took the spot
    }
    int condition = std::clamp(int(lo + rnd() * (hi - lo)), 0, 3);
    if (d->special == 4) condition = 3;  // these parts never wear (0x43de31)
    fitted_.push_back({id, condition, true, rnd() * 0.2f - 0.1f});
    return int(fitted_.size()) < max_parts;
}

void Auto::random_fill(const SkillLevel& skill, const Random& rnd) {
    fitted_.clear();
    float cond = skill.condition.pick(rnd()), spread = skill.spread.pick(rnd()), share = skill.fitted.pick(rnd());
    // Shuffle the part list by drawing at random from what is left.
    std::vector<const PartDef*> left, order;
    for (const auto& p : def_->parts) left.push_back(&p);
    while (!left.empty()) {
        size_t i = std::min(left.size() - 1, size_t(rnd() * float(left.size())));
        order.push_back(left[i]);
        left.erase(left.begin() + long(i));
    }
    int stock = int(std::count_if(def_->parts.begin(), def_->parts.end(), [](const PartDef& p) { return !p.custom; }));
    int target = int(float(stock) * share);
    for (const PartDef* p : order) {
        if (p->custom) continue;
        add_random(p->id, cond, spread, target, false, rnd);
        if (int(fitted_.size()) >= target) break;
    }
}

void Auto::fill_stock(int condition) {
    fitted_.clear();
    // Repeat until nothing more fits: a part can need others listed after it.
    for (bool added = true; added;) {
        added = false;
        for (const auto& p : def_->parts)
            if (!p.custom && attach(p.id, condition)) added = true;
    }
}

std::vector<std::string> Auto::hidden_nodes() const {
    std::vector<std::string> out;
    for (const auto& p : def_->parts)
        if (!p.mesh.empty() && !is_fitted(p.id)) out.push_back(p.mesh);
    out.insert(out.end(), def_->hidden_meshes.begin(), def_->hidden_meshes.end());
    return out;
}

float part_value(const PartDef& d, int condition, float wiggle) {
    if (condition <= 0) return 0;
    float v = (float(condition) / 3.0f) * (d.cost_max - d.cost_min) * (1.0f + wiggle) + d.cost_min;
    return v < 0 ? 0 : v;
}

float repair_cost(const PartDef& d, int condition, float wiggle) {
    float c = (d.cost_max - part_value(d, condition, wiggle)) * 0.5f;
    return c < 0 ? 0 : c;
}

float junk_value(const PartDef& d, int condition, float wiggle) {
    float top = (d.cost_max - d.cost_min) * (2.0f / 3.0f) + d.cost_min;
    float v = (float(condition) / 3.0f) * (top - d.cost_min) * (1.0f + wiggle) + d.cost_min;
    return v < 0 ? 0 : v;
}

float car_value(const Auto& car) {
    float v = 0;
    for (const auto& f : car.fitted())
        if (const PartDef* d = car.def().part(f.id)) v += part_value(*d, f.condition, f.wiggle);
    return v;
}

int missing_stock_parts(const Auto& car) {
    Auto full(car.def());
    full.fill_stock(3);
    int n = 0;
    for (const auto& f : full.fitted())
        if (!car.is_fitted(f.id) && !car.conflict(f.id) && !car.stood_in(f.id)) ++n;
    return n;
}

int condition_percent(const Auto& car) {
    Auto full(car.def());
    full.fill_stock(3);
    const float perfect = car_value(full);
    if (perfect <= 0) return 0;
    return std::clamp(int(std::lround(car_value(car) / perfect * 100)), 0, 100);
}

}  // namespace gh
