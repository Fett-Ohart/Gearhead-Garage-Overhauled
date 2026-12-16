#include "ndscreens.h"

#include <algorithm>
#include <cmath>

namespace gh::nd {

namespace {

constexpr SDL_Color kBg{30, 29, 28, 255}, kCardDark{30, 30, 32, 255}, kCardEdge{70, 70, 74, 255};

SDL_Color cond_color(float f) { return f >= 0.66f ? kGreen : f >= 0.4f ? kAmber : kRed; }

std::string pct(float f) { return std::to_string(int(std::lround(std::clamp(f, 0.0f, 1.0f) * 100))) + "%"; }

SDL_FRect show_plate(const SDL_FRect& c) { return {c.x + c.w - 44, c.y + 4, 38, 12}; }
SDL_FRect order_button(const WorkOrderView& o) {
    return o.job ? SDL_FRect{kWorkOrder.x + kWorkOrder.w - 58, kWorkOrder.y + kWorkOrder.h - 19, 52, 13}
                 : SDL_FRect{kWorkOrder.x + 40, kWorkOrder.y + kWorkOrder.h - 30, kWorkOrder.w - 80, 20};
}

void chevron(Kit& k, SDL_FRect r, bool up, SDL_Color c) {
    const float cx = r.x + r.w / 2, cy = r.y + r.h / 2, s = std::min(r.w, r.h) * 0.28f;
    const float d = up ? -1.0f : 1.0f;
    k.line(cx - s, cy - d * s * 0.5f, cx, cy + d * s * 0.5f, 2.2f, c);
    k.line(cx, cy + d * s * 0.5f, cx + s, cy - d * s * 0.5f, 2.2f, c);
}

}  // namespace

void draw_top_bar(Kit& k, const TopBarView& t) {
    k.round_fill(kTopBar, 0, {34, 32, 30, 255}, {16, 16, 16, 255});
    k.fill({0, kTopBar.h - 1.6f, kW, 1.6f}, {200, 150, 40, 255});
    if (!k.fit_icon("logo_header", {12, 4, 260, 24})) {  // the wordmark art, or the name in gold
        const char* name = "GEARHEAD GARAGE: OVERHAULED";
        k.text_fit(Face::plate, 18, 13, 7.6f, 262, name, {0, 0, 0, 200});
        k.text_fit(Face::plate, 18, 12, 6.6f, 262, name, kGold);
    }
    k.text(Face::label, 9, 286, 11, "MECHANIC:", {170, 170, 170, 255});
    k.text_fit(Face::plate, 12, 332, 9, 110, t.mechanic, kWhite);
    if (!t.place.empty()) k.text(Face::label, 10, 463, 10, t.place, {214, 214, 214, 255}, Align::center);
    if (!t.date.empty()) k.text(Face::label, 10, 560, 10, t.date, {214, 214, 214, 255}, Align::center);
    if (t.show_cash) {
        const SDL_FRect m{707, 3.5f, 142, 24};
        k.round_fill(m, 3, {10, 22, 12, 255});
        k.round_frame(m, 3, {70, 90, 70, 255}, 0.8f);
        char buf[40];
        const double c = double(t.cash);
        const long long whole = (long long)std::floor(std::fabs(c));
        std::string s = std::to_string(whole);
        for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ",");
        std::snprintf(buf, sizeof buf, ".%02d", int(std::lround((std::fabs(c) - double(whole)) * 100)) % 100);
        k.text_fit(Face::label, 16, m.x + m.w / 2, m.y + 3, m.w - 10, (c < 0 ? "-$" : "$") + s + buf, c < 0 ? kRed : kMoney, Align::center);
    }
}

void draw_workshop_back(Kit& k, const WorkshopView& v) {
    k.steel({0, kTopBar.h, kW, kH - kTopBar.h}, 0, {150, 146, 140, 255});
    draw_top_bar(k, v.top);
    // the view's frame (the 3D view is drawn into kView after this)
    k.round_fill({kViewFrame.x - 1, kViewFrame.y - 1, kViewFrame.w + 2, kViewFrame.h + 2}, 5, {10, 10, 10, 255});
    k.round_fill(kViewFrame, 4, {58, 56, 54, 255}, {34, 33, 32, 255});
    k.fill(kView, {20, 20, 22, 255});
    // --- the work order (paper on a clip) ---
    const WorkOrderView& o = v.order;
    const SDL_FRect wo = kWorkOrder;
    k.paper(wo, true);
    k.text(Face::type, 9, wo.x + 8, wo.y + 7, "WORK ORDER", kInk);
    if (o.job) {
        if (!o.fee.empty()) k.text(Face::hand, 14, wo.x + wo.w - 24, wo.y + 2, o.fee, kBlue, Align::right);
        k.disc(wo.x + wo.w - 11, wo.y + 10, 3.5f, kInk);
        float tx = wo.x + 8, tw = wo.w - 16;
        if (o.face) {  // the customer's picture, a little snapshot clipped on
            const SDL_FRect ph{wo.x + wo.w - 50, wo.y + 24, 42, 46};
            k.shadow(ph, 1, 2, 90);
            k.fill(ph, kCream);
            SDL_FRect in{ph.x + 3, ph.y + 3, ph.w - 6, ph.w - 6};
            SDL_RenderTexture(k.renderer(), o.face, nullptr, &in);
            tw -= 46;
        }
        k.wrap(Face::hand, 11, tx, wo.y + 20, tw, o.request, kBlue, o.steps.empty() ? 4 : 2, 1.05f);
        float sy = wo.y + 20 + (o.steps.empty() ? 46 : 24);
        for (const auto& [text, done] : o.steps) {
            if (sy > wo.y + wo.h - 26) break;
            k.frame({tx, sy + 2.5f, 6, 6}, kInk, 0.8f);
            if (done) { k.line(tx + 1, sy + 5.5f, tx + 2.8f, sy + 8, 1.2f, kInk); k.line(tx + 2.8f, sy + 8, tx + 7, sy + 1.5f, 1.2f, kInk); }
            k.text_fit(Face::hand, 10.5f, tx + 10, sy, tw - 10, text, kBlue);
            sy += 10.5f;
        }
        for (float ly = wo.y + 31; ly < wo.y + wo.h - 22; ly += 11) k.fill({wo.x + 6, ly, wo.w - 12, 0.5f}, {120, 140, 170, 70});
        std::string foot = o.who;
        if (!o.car.empty()) foot += (foot.empty() ? "" : " \xC2\xB7 ") + o.car;
        if (!o.due.empty()) foot += (foot.empty() ? "" : " \xC2\xB7 ") + o.due;
        k.text_fit(Face::type, 7, wo.x + 8, wo.y + wo.h - 16, wo.w - 74, foot, {70, 60, 50, 255});
        k.plate(order_button(o), "JOB HELP", PlateKind::gray, o.button_hot, false, false, 7.5f);
    } else {
        k.text(Face::hand, 14, wo.x + 10, wo.y + 24, "No job on the board.", kBlue);
        k.text(Face::hand, 11, wo.x + 10, wo.y + 42, "A customer could be waiting.", {80, 90, 120, 255});
        k.plate(order_button(o), "GET A JOB", PlateKind::gold, o.button_hot);
    }
    // --- the vehicle's condition ---
    const ConditionView& c = v.cond;
    const SDL_FRect cc = kCondition;
    k.round_fill({cc.x - 1, cc.y - 1, cc.w + 2, cc.h + 2}, 4, {8, 8, 8, 255});
    k.steel(cc, 3, {120, 118, 116, 255});
    k.round_frame(cc, 3, kCardEdge, 0.8f);
    k.fill({cc.x + 3, cc.y + 3, cc.w - 6, 15}, {14, 14, 14, 255});
    k.text_fit(Face::plate, 9.5f, cc.x + 8, cc.y + 5.5f, cc.w - 60, c.car ? c.name : "NO VEHICLE", kGold);
    if (c.car) {
        k.plate(show_plate(cc), "SHOW", c.show_on ? PlateKind::gold : PlateKind::gray, c.show_hot, c.show_on, c.show_disabled, 6.5f);
        float y = cc.y + 27;
        for (const auto& [label, f] : c.rows) {
            k.text(Face::label, 8.5f, cc.x + 9, y - 1, label, {214, 214, 210, 255});
            k.bar({cc.x + 72, y + 2, 108, 5}, f, cond_color(f));
            k.text(Face::label, 8.5f, cc.x + cc.w - 8, y - 1, pct(f), {220, 220, 216, 255}, Align::right);
            y += 18;
        }
        if (!c.worth.empty()) k.text(Face::plate, 10, cc.x + 9, cc.y + cc.h - 17, c.worth, kMoney);
        if (!c.extra.empty()) k.text(Face::label, 8, cc.x + cc.w - 8, cc.y + cc.h - 15, c.extra, {210, 210, 206, 255}, Align::right);
    } else {
        k.text(Face::label, 9, cc.x + 10, cc.y + 30, "The bay is empty.", {200, 200, 196, 255});
    }
    // --- today on the chalkboard ---
    k.chalkboard(kToday);
    k.text(Face::marker, 11, kToday.x + 10, kToday.y + 6, v.today.title, kChalk);
    float ty = kToday.y + 22;
    for (const auto& l : v.today.lines) {
        if (ty > kToday.y + kToday.h - 14) break;
        k.text_fit(Face::chalk, 8.5f, kToday.x + 10, ty, kToday.w - 20, "- " + l, {226, 222, 204, 255});
        ty += 11.5f;
    }
    // --- the tray: Parts Bin, its arrows, and the slots ---
    const WorkshopPlan& p = v.plan;
    const SDL_FRect tray{kTray.x, kSlotY - 6, p.bin_up.x + p.bin_up.w + 6 - kTray.x, kSlotH + 10};
    k.round_fill({tray.x - 1, tray.y - 1, tray.w + 2, tray.h + 2}, 4, {8, 8, 8, 255});
    k.round_fill(tray, 3, {20, 20, 20, 255}, {12, 12, 12, 255});
    const float tw = k.text_w(Face::plate, 10, v.bin_title) + 22;
    k.round_fill({tray.x, tray.y - 13, tw, 15}, 3, {24, 24, 24, 255});
    k.line(tray.x + tw - 1, tray.y - 12.5f, tray.x + tw + 8, tray.y + 1, 2, {24, 24, 24, 255});
    k.text(Face::plate, 10, tray.x + 8, tray.y - 11.5f, v.bin_title, kWhite);
    auto slot = [&](const SDL_FRect& r, const char* id, const char* icon, const char* label, int count, const std::string& sub) {
        if (r.w <= 0) return;
        k.slot(r, icon, label, v.slot_hot == id, false, count);
        if (!sub.empty()) k.text(Face::label, 6.5f, r.x + r.w / 2, r.y + r.h - 13, sub, {170, 170, 170, 255}, Align::center);
    };
    slot(p.slot_store, "store", "store", "STORE", -1,
         v.store_used >= 0 ? std::to_string(v.store_used) + "/" + std::to_string(v.store_spots) : v.store_price);
    slot(p.slot_repair, "repair", "repair", "REPAIR", -1, "");
    slot(p.slot_scrap, "scrap", "scrap", "SCRAP", -1, "");
    slot(p.slot_sell, "sell", "sellpile", "SELL PILE", v.sell_count > 0 ? v.sell_count : -1, "");
    // --- the places rail, slid out over the cards ---
    if (v.rail_open) {
        const SDL_FRect rr{kRail.x - 4, kRail.y - 3, kRail.w + 8, kRail.h + 6};
        k.shadow(rr, 4, 6, 140);
        k.panel(rr);
        for (const auto& b : v.rail) {
            if (b.r.w <= 0) continue;
            k.plate(b.r, b.label, b.selected ? PlateKind::gold : PlateKind::gray, b.hot, b.down, b.disabled, 7.5f);
        }
    }
    k.gold_edge_tab(kEdgeTab, v.rail_open, v.edge_hot);
}

void draw_workshop_front(Kit& k, const WorkshopView& v) {
    for (const auto& b : v.tabs)
        k.plate(b.r, b.label, b.selected ? PlateKind::gold : PlateKind::gray, b.hot, b.down && !b.selected, b.disabled);
    for (const auto& b : v.plates) {
        k.plate(b.r, b.label, b.selected ? PlateKind::gold : PlateKind::dark, b.hot, false, false, 7);
        if (!b.icon.empty()) {
            const SDL_Color c = b.icon == "done" ? kGreen : b.icon == "late" ? kRed : b.icon == "news" ? kGold : kAmber;
            k.disc(b.r.x + b.r.w - 3, b.r.y + 3, 2.6f, {0, 0, 0, 200});
            k.disc(b.r.x + b.r.w - 3, b.r.y + 3, 2, c);
        }
    }
    if (!v.badges.empty()) {
        const SDL_FRect bp = v.plan.badge_panel;
        k.round_fill(bp, 8, {20, 20, 20, 150}, {10, 10, 10, 190});
        k.round_frame(bp, 8, {255, 255, 255, 30}, 0.7f);
        for (size_t i = 0; i < v.badges.size() && i < v.plan.badges.size(); ++i) {
            const ButtonView& b = v.badges[i];
            const Badge& g = v.plan.badges[i];
            k.badge(g.cx, g.cy, g.r, b.icon, b.label, b.hot, b.down, b.disabled, b.selected);
        }
    }
    // up/down arrows at the tray's right end
    for (int i = 0; i < 2; ++i) {
        const SDL_FRect r = i == 0 ? v.plan.bin_up : v.plan.bin_down;
        k.plate(r, "", PlateKind::gold, false, false, false);
        chevron(k, r, i == 0, kInk);
    }
    if (!v.hint.empty()) {
        const float w = k.text_w(Face::label, 9, v.hint) + 16;
        const SDL_FRect h{kView.x + kView.w - w - 6, kView.y + kView.h - 22, w, 16};
        k.round_fill(h, 3, {12, 12, 12, 220});
        k.text(Face::label, 9, h.x + 8, h.y + 3, v.hint, kWhite);
    }
}

std::vector<NdHit> workshop_hits(const WorkshopView& v) {
    std::vector<NdHit> out;
    out.push_back({{kEdgeTab.x - 8, kEdgeTab.y - 6, kEdgeTab.w + 8, kEdgeTab.h + 12}, "rail"});
    if (v.rail_open) return out;  // the rail covers the cards
    out.push_back({order_button(v.order), "getjob"});
    if (v.order.job) out.push_back({kWorkOrder, "getjob"});
    if (v.cond.car && !v.cond.show_disabled) out.push_back({show_plate(kCondition), "condition"});
    return out;
}

}  // namespace gh::nd
