#include "layout.h"

#include <cmath>

namespace gh {

int Layout::extra_for(int window_w, int window_h, bool wide_on) {
    if (!wide_on || window_h <= 0) return 0;
    const float a = float(window_w) / float(window_h);
    if (a >= 1.70f) return kFull;  // 16:9 and wider
    if (a >= 1.55f) return 128;    // 16:10 (Steam Deck, many laptops)
    return 0;
}

std::vector<float> Layout::widths(const WideBand& b) const {
    std::vector<float> out;
    float left = float(extra_);
    for (size_t i = 0; i < b.ins.size(); ++i) {
        float w = i + 1 == b.ins.size() ? left : std::round(b.ins[i].w * float(extra_) / float(kFull));
        out.push_back(w);
        left -= w;
    }
    return out;
}

const WideBand* Layout::band_at(float y) const {
    if (!plan_ || plan_->bands.empty()) return nullptr;
    for (const auto& b : plan_->bands)
        if (y >= b.y0 && y < b.y1) return &b;
    return y < plan_->bands.front().y0 ? &plan_->bands.front() : &plan_->bands.back();
}

float Layout::piece(const WideBand& b, float x, bool right_edge) const {
    const std::vector<float> w = widths(b);
    float add = 0;
    for (size_t i = 0; i < b.ins.size(); ++i)
        if (right_edge ? b.ins[i].x < x : b.ins[i].x <= x) add += w[i];
    return x + add;
}

const SDL_FRect* Layout::grow_at(float x, float y) const {
    if (!plan_) return nullptr;
    for (const auto& g : plan_->grow)
        if (x >= g.x && x <= g.x + g.w && y >= g.y && y < g.y + g.h) return &g;
    return nullptr;
}

float Layout::wide_x(float x, float y) const {
    if (extra_ == 0) return x;
    if (!plan_) return x + centre_dx();
    const WideBand* b = band_at(y);
    if (!b) return x;
    if (const SDL_FRect* g = grow_at(x, y)) {
        const float l = piece(*b, g->x, false), r = piece(*b, g->x + g->w, true);
        return l + (x - g->x) * (r - l) / g->w;
    }
    return piece(*b, x, false);
}

const std::vector<SkinMove>* Layout::moves() const {
    if (!skin_) return nullptr;
    if (extra_ > 0 && !skin_->wide.empty()) return &skin_->wide;
    return skin_->moves.empty() ? nullptr : &skin_->moves;
}

bool Layout::skinned() const { return moves() != nullptr; }

static bool inside(const SDL_FRect& r, float x, float y) {
    return x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h;
}

SDL_FPoint Layout::design_pt(float x, float y) const {
    if (const auto* ms = moves())
        for (const auto& m : *ms)
            if (inside(m.from, x, y))
                return {m.to.x + (x - m.from.x) * m.to.w / m.from.w, m.to.y + (y - m.from.y) * m.to.h / m.from.h};
    return {x, y};
}

SDL_FRect Layout::design(SDL_FRect r) const {
    if (const auto* ms = moves()) {
        const float cx = r.x + r.w / 2, cy = r.y + r.h / 2;
        for (const auto& m : *ms)
            if (inside(m.from, cx, cy)) {
                const float kx = m.to.w / m.from.w, ky = m.to.h / m.from.h;
                return {m.to.x + (r.x - m.from.x) * kx, m.to.y + (r.y - m.from.y) * ky, r.w * kx, r.h * ky};
            }
    }
    return r;
}

SDL_FPoint Layout::map_pt(float x, float y) const {
    if (!stack_.empty()) {
        const Shift& t = stack_.back();
        return {(x - t.cx) * t.k + t.cx + t.dx, (y - t.cy) * t.k + t.cy + t.dy};
    }
    if (skinned()) {
        const SDL_FPoint d = design_pt(x, y);
        if (skin_wide()) return {d.x * skin_k(), d.y};
        return {extra_ > 0 ? d.x + centre_dx() : d.x, d.y};
    }
    return {wide_x(x, y), y};
}

SDL_FRect Layout::map_rect(SDL_FRect r) const {
    if (!stack_.empty()) {
        const SDL_FPoint p = map_pt(r.x, r.y);
        return {p.x, p.y, r.w * stack_.back().k, r.h * stack_.back().k};
    }
    if (skinned()) {
        const SDL_FRect d = design(r);
        if (skin_wide()) return {d.x * skin_k(), d.y, d.w * skin_k(), d.h};
        return {extra_ > 0 ? d.x + centre_dx() : d.x, d.y, d.w, d.h};
    }
    if (extra_ == 0) return r;
    if (!plan_) return {r.x + centre_dx(), r.y, r.w, r.h};
    const float ym = r.y + r.h / 2;
    const WideBand* b = band_at(ym);
    if (!b) return r;
    bool spans = false;
    for (const auto& in : b->ins) spans |= in.x > r.x && in.x < r.x + r.w;
    // inside a grow rectangle (a Parts Bin slot): stretches with it
    if (const SDL_FRect* g0 = grow_at(r.x, ym); g0 && g0 == grow_at(r.x + r.w, ym)) spans = true;
    const float x0 = wide_x(r.x, ym);
    if (!spans) return {x0, r.y, r.w, r.h};
    const SDL_FRect* g = grow_at(r.x + r.w, ym);
    const float x1 = g ? wide_x(r.x + r.w, ym) : piece(*b, r.x + r.w, true);
    return {x0, r.y, x1 - x0, r.h};
}

SDL_FPoint Layout::to_classic(SDL_FPoint c) const {
    if (const auto* ms = moves()) {
        SDL_FPoint d = c;
        if (skin_wide()) d.x /= skin_k();
        else if (extra_ > 0) d.x -= centre_dx();
        for (const auto& m : *ms)
            if (inside(m.to, d.x, d.y))
                return {m.from.x + (d.x - m.to.x) * m.from.w / m.to.w, m.from.y + (d.y - m.to.y) * m.from.h / m.to.h};
        if (skin_->strict) return {-10000, d.y};
        for (const auto& m : *ms)
            if (inside(m.from, d.x, d.y)) return {-10000, d.y};  // where a moved thing used to be: nothing now
        return d;
    }
    if (extra_ == 0) return c;
    if (!plan_) return {c.x - centre_dx(), c.y};
    const WideBand* b = band_at(c.y);
    if (!b) return c;
    for (const auto& g : plan_->grow) {
        if (c.y < g.y || c.y >= g.y + g.h) continue;
        const float l = piece(*b, g.x, false), r = piece(*b, g.x + g.w, true);
        if (c.x >= l && c.x <= r) return {g.x + (c.x - l) * g.w / (r - l), c.y};
    }
    const std::vector<float> w = widths(*b);
    float acc = 0;
    for (size_t i = 0; i < b->ins.size(); ++i) {
        if (c.x < b->ins[i].x + acc) return {c.x - acc, c.y};
        if (c.x < b->ins[i].x + acc + w[i]) return {-10000, c.y};
        acc += w[i];
    }
    return {c.x - acc, c.y};
}

}  // namespace gh
