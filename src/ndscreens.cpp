#include "ndscreens.h"

#include <algorithm>
#include <cmath>
#include <tuple>

namespace gh::nd {

namespace {

constexpr SDL_Color kBg{30, 29, 28, 255}, kCardDark{30, 30, 32, 255}, kCardEdge{70, 70, 74, 255};

SDL_Color cond_color(float f) { return f >= 0.66f ? kGreen : f >= 0.4f ? kAmber : kRed; }

std::string pct(float f) { return std::to_string(int(std::lround(std::clamp(f, 0.0f, 1.0f) * 100))) + "%"; }

SDL_FRect show_plate(const SDL_FRect& c) { return {c.x + c.w - 44, c.y + 4, 38, 12}; }
SDL_FRect log_plate(const SDL_FRect& c) { return {c.x + c.w - 84, c.y + 4, 36, 12}; }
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

void draw_condition(Kit& k, const ConditionView& c, SDL_FRect cc, bool show_button) {
    k.round_fill({cc.x - 1, cc.y - 1, cc.w + 2, cc.h + 2}, 4, {8, 8, 8, 255});
    k.steel(cc, 3, {120, 118, 116, 255});
    k.round_frame(cc, 3, kCardEdge, 0.8f);
    k.fill({cc.x + 3, cc.y + 3, cc.w - 6, 15}, {14, 14, 14, 255});
    k.text_fit(Face::plate, 9.5f, cc.x + 8, cc.y + 5.5f, cc.w - (c.car && c.log && show_button ? 100 : 60), c.car ? c.name : "NO VEHICLE", kGold);
    if (c.car) {
        if (show_button && c.log) k.plate(log_plate(cc), "LOG", PlateKind::gray, c.log_hot, false, false, 6.5f);
        if (show_button) k.plate(show_plate(cc), "SHOW", c.show_on ? PlateKind::gold : PlateKind::gray, c.show_hot, c.show_on, c.show_disabled, 6.5f);
        float y = cc.y + 27;
        const float step = std::min(18.0f, (cc.h - 50) / float(std::max<size_t>(1, c.rows.size())));
        for (const auto& [label, f] : c.rows) {
            k.text(Face::label, 8.5f, cc.x + 9, y - 1, label, {214, 214, 210, 255});
            k.bar({cc.x + 72, y + 2, cc.w - 114, 5}, f, cond_color(f));
            k.text(Face::label, 8.5f, cc.x + cc.w - 8, y - 1, pct(f), {220, 220, 216, 255}, Align::right);
            y += step;
        }
        if (!c.worth.empty()) k.text(Face::plate, 10, cc.x + 9, cc.y + cc.h - 17, c.worth, kMoney);
        if (!c.extra.empty()) k.text(Face::label, 8, cc.x + cc.w - 8, cc.y + cc.h - 15, c.extra, {210, 210, 206, 255}, Align::right);
    } else {
        k.text(Face::label, 9, cc.x + 10, cc.y + 30, "The bay is empty.", {200, 200, 196, 255});
    }
}

void draw_board(Kit& k, const TodayView& t, SDL_FRect r) {
    k.chalkboard(r);
    k.text(Face::marker, 11, r.x + 10, r.y + 6, t.title, kChalk);
    float ty = r.y + 22;
    for (const auto& l : t.lines) {
        if (ty > r.y + r.h - 14) break;
        k.text_fit(Face::chalk, 8.5f, r.x + 10, ty, r.w - 20, "- " + l, {226, 222, 204, 255});
        ty += 11.5f;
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
    draw_condition(k, v.cond, kCondition, true);
    draw_board(k, v.today, kToday);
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
    if (v.cond.car && v.cond.log) out.push_back({log_plate(kCondition), "logbook"});
    return out;
}

// ---------------------------------------------------------------- the Car Lot

namespace {
constexpr SDL_FRect kSaleCard{626, 40, 222, 104};
SDL_FRect lot_card_rect(const LotView& v, int i) {
    const SDL_FRect s = v.plan.strip;
    const float gap = 6, w = (s.w - gap * float(kLotStripCards - 1)) / float(kLotStripCards);
    return {s.x + float(i) * (w + gap), s.y, w, s.h - 2};
}
}  // namespace

void draw_lot_back(Kit& k, const LotView& v) {
    k.steel({0, kTopBar.h, kW, kH - kTopBar.h}, 0, {150, 146, 140, 255});
    draw_top_bar(k, v.top);
    k.round_fill({kViewFrame.x - 1, kViewFrame.y - 1, kViewFrame.w + 2, kViewFrame.h + 2}, 5, {10, 10, 10, 255});
    k.round_fill(kViewFrame, 4, {58, 56, 54, 255}, {34, 33, 32, 255});
    k.fill(kView, {20, 20, 22, 255});
    // the For Sale card: paper with a red edge when it's up for sale
    const SaleCard& sc = v.sale;
    const SDL_FRect r = kSaleCard;
    if (sc.red) k.round_fill({r.x - 2, r.y - 2, r.w + 4, r.h + 4}, 2, {190, 40, 36, 255});
    k.paper(r, false);
    if (v.empty && v.yard) {
        k.text(Face::plate, 12, r.x + r.w / 2, r.y + 7, "TRUCK YARD", kInk, Align::center);
        k.text(Face::hand, 12, r.x + 12, r.y + 30, "Pick a bay below,", kBlue);
        k.text(Face::hand, 12, r.x + 12, r.y + 46, "or walk the bays with the arrows.", kBlue);
    } else if (v.empty) {
        k.text(Face::hand, 14, r.x + 12, r.y + 24, "The lot is empty.", kBlue);
        k.text(Face::hand, 11, r.x + 12, r.y + 44, "Buy at the Auction or the JunkYard,", {80, 90, 120, 255});
        k.text(Face::hand, 11, r.x + 12, r.y + 58, "or put the Workshop car here.", {80, 90, 120, 255});
    } else {
        k.text(Face::plate, 12, r.x + r.w / 2, r.y + 7, sc.title, sc.red ? kRed : kInk, Align::center);
        k.text_fit(Face::hand, 13, r.x + r.w / 2, r.y + 23, r.w - 16, sc.name, kInk, Align::center);
        k.text_fit(Face::plate, 20, r.x + r.w / 2, r.y + 42, r.w - 20, sc.price, {40, 120, 60, 255}, Align::center);
        k.text_fit(Face::hand, 10.5f, r.x + 10, r.y + 70, r.w - 20, sc.sub1, kBlue);
        k.text_fit(Face::type, 7, r.x + 10, r.y + 87, r.w - 20, sc.sub2, {70, 60, 50, 255});
    }
    draw_condition(k, v.cond, kCondition, false);
    draw_board(k, v.info, kToday);
    // the tray: Your Lot strip and the WORKSHOP / AUCTION slots
    const LotPlan& p = v.plan;
    const SDL_FRect tray{kTray.x, kSlotY - 6, p.strip_right.x + p.strip_right.w + 6 - kTray.x, kSlotH + 10};
    k.round_fill({tray.x - 1, tray.y - 1, tray.w + 2, tray.h + 2}, 4, {8, 8, 8, 255});
    k.round_fill(tray, 3, {20, 20, 20, 255}, {12, 12, 12, 255});
    const std::string title = v.yard ? "Your Rigs" : "Your Lot";
    const float tw = k.text_w(Face::plate, 10, title) + 22;
    k.round_fill({tray.x, tray.y - 13, tw, 15}, 3, {24, 24, 24, 255});
    k.line(tray.x + tw - 1, tray.y - 12.5f, tray.x + tw + 8, tray.y + 1, 2, {24, 24, 24, 255});
    k.text(Face::plate, 10, tray.x + 8, tray.y - 11.5f, title, kWhite);
    if (v.room > 0)
        k.text(Face::label, 8.5f, p.strip.x + p.strip.w, tray.y + 3, std::to_string(v.total) + " of " + std::to_string(v.room) + (v.yard ? " bays used" : " spaces"),
               {200, 200, 196, 255}, Align::right);
    for (size_t i = 0; i < v.cars.size(); ++i) {
        const LotCarCard& c = v.cars[i];
        const SDL_FRect cr = lot_card_rect(v, int(i));
        k.round_fill(cr, 3, c.selected ? SDL_Color{70, 58, 30, 255} : SDL_Color{38, 38, 38, 255}, c.selected ? SDL_Color{50, 42, 22, 255} : SDL_Color{26, 26, 26, 255});
        k.round_frame(cr, 3, c.selected ? kGold : c.hot ? SDL_Color{200, 200, 200, 255} : SDL_Color{70, 70, 70, 255}, c.selected ? 1.4f : 0.8f);
        if (v.yard) k.text(Face::plate, 9, cr.x + 6, cr.y + 4, std::to_string(v.first + int(i) + 1), kGold);
        k.icon(v.yard ? "truckyard" : "carlot", {cr.x + cr.w / 2 - 14, cr.y + 6, 28, 28}, c.name.empty() ? 70 : 200);
        if (c.name.empty()) {
            k.text(Face::label, 8.5f, cr.x + cr.w / 2, cr.y + 42, "Empty bay", {150, 150, 146, 255}, Align::center);
            continue;
        }
        if (c.for_sale) {
            k.fill({cr.x + 3, cr.y + 3, 30, 8}, kRed);
            k.text(Face::plate, 5, cr.x + 18, cr.y + 4.5f, c.buyer ? "BUYER" : "SALE", kWhite, Align::center);
        }
        k.text_fit(Face::plate, 7, cr.x + cr.w / 2, cr.y + 40, cr.w - 8, c.name, kWhite, Align::center);
        k.text_fit(Face::label, 8.5f, cr.x + cr.w / 2, cr.y + 52, cr.w - 8, c.price, kMoney, Align::center);
        k.bar({cr.x + 8, cr.y + cr.h - 12, cr.w - 16, 4}, c.cond, cond_color(c.cond));
    }
    if (v.empty && !v.yard) k.text(Face::label, 10, p.strip.x + 10, p.strip.y + 30, "No vehicles on the lot.", {170, 170, 166, 255});
    k.slot(p.slot_workshop, "workshop", "WORKSHOP", v.slot_hot == "workshop");
    k.slot(p.slot_auction, "auction", "AUCTION", v.slot_hot == "auction");
}

void draw_lot_front(Kit& k, const LotView& v) {
    const LotPlan& p = v.plan;
    if (!v.space.empty()) k.plate({kView.x + 6, kView.y + 6, 84, 16}, v.space, PlateKind::gold, false, false, false, 7.5f);
    for (const auto& b : v.plates) k.plate(b.r, b.label, b.selected ? PlateKind::gold : PlateKind::gray, b.hot, b.down, b.disabled, 7);
    if (v.arrows) {
        k.plate(p.prev, "", PlateKind::gold, v.prev_hot, false, false);
        k.plate(p.next, "", PlateKind::gold, v.next_hot, false, false);
        for (int i = 0; i < 2; ++i) {  // < and >
            const SDL_FRect r = i == 0 ? p.prev : p.next;
            const float cx = r.x + r.w / 2, cy = r.y + r.h / 2, s = 5, d = i == 0 ? -1.0f : 1.0f;
            k.line(cx - d * s * 0.5f, cy - s, cx + d * s * 0.5f, cy, 2.2f, kInk);
            k.line(cx + d * s * 0.5f, cy, cx - d * s * 0.5f, cy + s, 2.2f, kInk);
        }
    }
    if (!v.badges.empty()) {
        const SDL_FRect bp = p.badge_panel;
        k.round_fill(bp, 8, {20, 20, 20, 150}, {10, 10, 10, 190});
        k.round_frame(bp, 8, {255, 255, 255, 30}, 0.7f);
        for (size_t i = 0; i < v.badges.size() && i < p.badges.size(); ++i) {
            const ButtonView& b = v.badges[i];
            const Badge& g = p.badges[i];
            k.badge(g.cx, g.cy, g.r, b.icon, b.label, b.hot, b.down, b.disabled, b.selected);
        }
    }
    for (int i = 0; i < 2; ++i) {  // the strip's page arrows
        const bool on = i == 0 ? v.page_left : v.page_right;
        if (!on) continue;
        const SDL_FRect r = i == 0 ? p.strip_left : p.strip_right;
        k.plate(r, "", PlateKind::gold, false, false, false);
        const float cx = r.x + r.w / 2, cy = r.y + r.h / 2, s = 4.5f, d = i == 0 ? -1.0f : 1.0f;
        k.line(cx - d * s * 0.5f, cy - s, cx + d * s * 0.5f, cy, 2, kInk);
        k.line(cx + d * s * 0.5f, cy, cx - d * s * 0.5f, cy + s, 2, kInk);
    }
}

std::vector<NdHit> lot_hits(const LotView& v) {
    std::vector<NdHit> out;
    for (size_t i = 0; i < v.cars.size(); ++i) out.push_back({lot_card_rect(v, int(i)), "car:" + std::to_string(v.first + int(i))});
    if (v.page_left) out.push_back({v.plan.strip_left, "page-"});
    if (v.page_right) out.push_back({v.plan.strip_right, "page+"});
    out.push_back({v.plan.slot_auction, "auction"});
    return out;
}

// ---------------------------------------------------------------- the JunkYard

namespace {
void side_arrows(Kit& k, SDL_FRect prev, SDL_FRect next, bool prev_hot, bool next_hot) {
    k.plate(prev, "", PlateKind::gold, prev_hot, false, false);
    k.plate(next, "", PlateKind::gold, next_hot, false, false);
    for (int i = 0; i < 2; ++i) {
        const SDL_FRect r = i == 0 ? prev : next;
        const float cx = r.x + r.w / 2, cy = r.y + r.h / 2, s = 5, d = i == 0 ? -1.0f : 1.0f;
        k.line(cx - d * s * 0.5f, cy - s, cx + d * s * 0.5f, cy, 2.2f, kInk);
        k.line(cx + d * s * 0.5f, cy, cx - d * s * 0.5f, cy + s, 2.2f, kInk);
    }
}
}  // namespace

void draw_yard_back(Kit& k, const YardView& v) {
    k.steel({0, kTopBar.h, kW, kH - kTopBar.h}, 0, {150, 146, 140, 255});
    draw_top_bar(k, v.top);
    k.round_fill({kViewFrame.x - 1, kViewFrame.y - 1, kViewFrame.w + 2, kViewFrame.h + 2}, 5, {10, 10, 10, 255});
    k.round_fill(kViewFrame, 4, {58, 56, 54, 255}, {34, 33, 32, 255});
    k.fill(kView, {20, 20, 22, 255});
    // the yard tag: manila card with a string hole
    const SDL_FRect r{626, 40, 222, 150};
    k.shadow(r, 2, 3, 110);
    k.round_fill(r, 3, {222, 190, 130, 255}, {206, 172, 112, 255});
    k.round_frame(r, 3, {150, 116, 64, 255}, 0.8f);
    k.disc(r.x + 12, r.y + 12, 4, {60, 44, 24, 255});
    k.ring(r.x + 12, r.y + 12, 5.5f, 1, {120, 90, 50, 255});
    const SDL_Color ink{60, 44, 24, 255};
    k.text(Face::type, 10, r.x + 24, r.y + 7, v.tag.tag.empty() ? "YARD TAG" : v.tag.tag, ink);
    if (v.tag.ok) {
        k.text_fit(Face::hand, 18, r.x + 12, r.y + 24, r.w - 24, v.tag.name, kBlue);
        const char* labels[4] = {"Condition", "Fits", "New about", "Price"};
        const std::string* vals[4] = {&v.tag.cond, &v.tag.fits, &v.tag.new_price, &v.tag.price};
        for (int i = 0; i < 4; ++i) {
            const float y = r.y + 52 + float(i) * 17;
            k.text(Face::type, 8, r.x + 12, y + 2, labels[i], ink);
            k.text_fit(Face::hand, i == 3 ? 14 : 12, r.x + r.w - 12, y - 1, r.w - 90, *vals[i], kBlue, Align::right);
        }
        k.fill({r.x + 12, r.y + r.h - 12, r.w - 24, 1.2f}, {120, 90, 50, 200});
        if (!v.tag.extra.empty()) k.text(Face::marker, 9, r.x + 12, r.y + r.h - 26, v.tag.extra, kRed);
    } else {
        k.text(Face::hand, 13, r.x + 12, r.y + 30, "Pick a wreck in the rows,", kBlue);
        k.text(Face::hand, 13, r.x + 12, r.y + 46, "or a part on its shelf.", kBlue);
    }
    draw_board(k, v.board, {626, 196, 222, 160});
    // the tray: the Purchase Bin and the WORKSHOP slot
    const YardPlan& p = v.plan;
    const SDL_FRect tray{kTray.x, kSlotY - 6, p.bin_up.x + p.bin_up.w + 6 - kTray.x, kSlotH + 10};
    k.round_fill({tray.x - 1, tray.y - 1, tray.w + 2, tray.h + 2}, 4, {8, 8, 8, 255});
    k.round_fill(tray, 3, {20, 20, 20, 255}, {12, 12, 12, 255});
    const std::string title = "Purchase Bin";
    const float tw = k.text_w(Face::plate, 10, title) + 22;
    k.round_fill({tray.x, tray.y - 13, tw, 15}, 3, {24, 24, 24, 255});
    k.line(tray.x + tw - 1, tray.y - 12.5f, tray.x + tw + 8, tray.y + 1, 2, {24, 24, 24, 255});
    k.text(Face::plate, 10, tray.x + 8, tray.y - 11.5f, title, kWhite);
    k.slot(p.slot_workshop, "workshop", "WORKSHOP", v.workshop_hot);
}

void draw_yard_front(Kit& k, const YardView& v) {
    for (const auto& b : v.areas) k.plate(b.r, b.label, b.selected ? PlateKind::gold : PlateKind::gray, b.hot, b.down, b.disabled, 7);
    if (!v.head.empty()) {
        const float w = std::min(kView.w - 20, k.text_w(Face::plate, 8, v.head) + 16);
        k.plate({kView.x + 6, kView.y + 26, w, 15}, v.head, PlateKind::gold, false, false, false, 7);
    }
    if (v.arrows) side_arrows(k, v.plan.prev, v.plan.next, v.prev_hot, v.next_hot);
    for (int i = 0; i < 2; ++i) {
        const SDL_FRect r = i == 0 ? v.plan.bin_up : v.plan.bin_down;
        k.plate(r, "", PlateKind::gold, false, false, false);
        const float cx = r.x + r.w / 2, cy = r.y + r.h / 2, s = 4.5f, d = i == 0 ? -1.0f : 1.0f;
        k.line(cx - s, cy - d * s * 0.5f, cx, cy + d * s * 0.5f, 2.2f, kInk);
        k.line(cx, cy + d * s * 0.5f, cx + s, cy - d * s * 0.5f, 2.2f, kInk);
    }
}

void draw_auction_back(Kit& k, const AucView& v) {
    k.steel({0, kTopBar.h, kW, kH - kTopBar.h}, 0, {150, 146, 140, 255});
    draw_top_bar(k, v.top);
    k.round_fill({kViewFrame.x - 1, kViewFrame.y - 1, kViewFrame.w + 2, kViewFrame.h + 2}, 5, {10, 10, 10, 255});
    k.round_fill(kViewFrame, 4, {58, 56, 54, 255}, {34, 33, 32, 255});
    k.fill(kView, {20, 20, 22, 255});
    // the bid card: a dark board with the amount in big green numbers, the clock under it
    const SDL_FRect r = kBidCard;
    k.shadow(r, 2, 3, 110);
    k.round_fill(r, 4, {40, 40, 42, 255}, {22, 22, 24, 255});
    k.round_frame(r, 4, {90, 90, 94, 255}, 0.8f);
    for (float x : {r.x + 5, r.x + r.w - 5}) {
        k.disc(x, r.y + 5, 1.6f, {120, 120, 124, 255});
        k.disc(x, r.y + r.h - 5, 1.6f, {120, 120, 124, 255});
    }
    k.text(Face::plate, 10, r.x + 12, r.y + 9, v.card_title, kGold);
    if (!v.amount.empty()) k.text_fit(Face::label, 34, r.x + r.w / 2, r.y + 26, r.w - 24, v.amount, v.mine ? kGold : kMoney, Align::center);
    else k.text(Face::label, 14, r.x + r.w / 2, r.y + 40, "-", {150, 150, 146, 255}, Align::center);
    k.text_fit(Face::label, 10, r.x + r.w / 2, r.y + 72, r.w - 24, v.line1, {225, 225, 220, 255}, Align::center);
    k.text_fit(Face::label, 9, r.x + r.w / 2, r.y + 87, r.w - 24, v.line2, {190, 190, 186, 255}, Align::center);
    if (v.time_left >= 0) {
        const SDL_FRect bar{r.x + 16, r.y + 106, r.w - 32, 7};
        k.round_fill(bar, 3.5f, {12, 12, 12, 255});
        const float f = std::clamp(v.time_left, 0.0f, 1.0f);
        if (f > 0) k.round_fill({bar.x, bar.y, std::max(7.0f, bar.w * f), bar.h}, 3.5f, f < 0.34f ? kRed : kGold);
    }
    if (!v.call.empty()) k.text_fit(Face::marker, 13, r.x + r.w / 2, r.y + 120, r.w - 24, v.call, kGold, Align::center);
    // the block card: paper with a red band, about the car on the block
    const SDL_FRect b = kBlockCard;
    k.paper(b, false);
    k.fill({b.x, b.y, b.w, 22}, {170, 36, 32, 255});
    k.text(Face::plate, 11, b.x + b.w / 2, b.y + 5, v.block_title, kWhite, Align::center);
    k.text_fit(Face::hand, 14, b.x + 10, b.y + 26, b.w - 20, v.block_name, kInk);
    for (size_t i = 0; i < v.block_rows.size() && i < 4; ++i) {
        const float y = b.y + 50 + float(i) * 17;
        k.text(Face::type, 8, b.x + 10, y + 2, v.block_rows[i].first, {80, 70, 60, 255});
        k.text_fit(Face::hand, 12, b.x + b.w - 10, y - 1, b.w - 90, v.block_rows[i].second, kBlue, Align::right);
    }
}

void draw_auction_front(Kit& k, const AucView& v) {
    // the hall's chairs and crowd are cut at the view's foot by the tray, drawn over them
    k.steel({0, kViewFrame.y + kViewFrame.h + 1, kW, kH - kViewFrame.y - kViewFrame.h - 1}, 0, {150, 146, 140, 255});
    const AucPlan& p = v.plan;
    // the tray: the cars coming up and the WORKSHOP slot
    const SDL_FRect tray{kTray.x, kSlotY - 6, p.strip.x + p.strip.w + 6 - kTray.x, kSlotH + 10};
    k.round_fill({tray.x - 1, tray.y - 1, tray.w + 2, tray.h + 2}, 4, {8, 8, 8, 255});
    k.round_fill(tray, 3, {20, 20, 20, 255}, {12, 12, 12, 255});
    const float tw = k.text_w(Face::plate, 10, v.tray_title) + 22;
    k.round_fill({tray.x, tray.y - 13, tw, 15}, 3, {24, 24, 24, 255});
    k.line(tray.x + tw - 1, tray.y - 12.5f, tray.x + tw + 8, tray.y + 1, 2, {24, 24, 24, 255});
    k.text(Face::plate, 10, tray.x + 8, tray.y - 11.5f, v.tray_title, kWhite);
    if (!v.note.empty()) k.text_fit(Face::label, 8.5f, p.strip.x + p.strip.w, tray.y + 3, p.strip.w * 0.7f, v.note, {200, 200, 196, 255}, Align::right);
    const float cw = (p.strip.w - float(kAucStripCards - 1) * 6) / float(kAucStripCards);
    for (size_t i = 0; i < v.coming.size() && i < size_t(kAucStripCards); ++i) {
        const AucCard& c = v.coming[i];
        const SDL_FRect cr{p.strip.x + float(i) * (cw + 6), p.strip.y + 4, cw, p.strip.h - 6};
        k.round_fill(cr, 3, c.now ? SDL_Color{70, 58, 30, 255} : SDL_Color{38, 38, 38, 255}, c.now ? SDL_Color{50, 42, 22, 255} : SDL_Color{26, 26, 26, 255});
        k.round_frame(cr, 3, c.now ? kGold : SDL_Color{70, 70, 70, 255}, c.now ? 1.4f : 0.8f);
        k.icon("auction", {cr.x + cr.w / 2 - 15, cr.y + 8, 30, 30}, c.now ? 230 : 150);
        k.text_fit(Face::plate, 7.5f, cr.x + cr.w / 2, cr.y + 46, cr.w - 10, c.name, kWhite, Align::center);
        k.text_fit(Face::label, 8.5f, cr.x + cr.w / 2, cr.y + 60, cr.w - 10, c.sub, c.now ? kGold : SDL_Color{170, 170, 166, 255}, Align::center);
    }
    if (v.coming.empty() && !v.tray_empty.empty()) k.text(Face::label, 10, p.strip.x + 10, p.strip.y + 30, v.tray_empty, {170, 170, 166, 255});
    k.slot(p.slot_workshop, "workshop", "WORKSHOP", v.workshop_hot);
    if (!v.head.empty()) {
        const float w = std::min(kView.w - 20, k.text_w(Face::plate, 8, v.head) + 18);
        k.plate({kView.x + 6, kView.y + 6, w, 17}, v.head, PlateKind::gold, false, false, false, 8);
    }
    if (p.bid.w > 0 && !v.bid.label.empty()) k.plate(p.bid, v.bid.label, PlateKind::gold, v.bid.hot, v.bid.down, v.bid.disabled, 11);
    if (!v.badges.empty()) {
        const SDL_FRect bp = p.badge_panel;
        k.round_fill(bp, 8, {20, 20, 20, 150}, {10, 10, 10, 190});
        k.round_frame(bp, 8, {255, 255, 255, 30}, 0.7f);
        for (size_t i = 0; i < v.badges.size() && i < p.badges.size(); ++i) {
            const ButtonView& b = v.badges[i];
            const Badge& g = p.badges[i];
            k.badge(g.cx, g.cy, g.r, b.icon, b.label, b.hot, b.down, b.disabled, b.selected);
        }
    }
}

std::vector<NdHit> auction_hits(const AucView& v) {
    std::vector<NdHit> h;
    for (const auto& b : v.plan.badges)
        if (b.id == "inspect") h.push_back({b.hit, "inspect"});
    return h;
}

void draw_catalog_back(Kit& k, const CatView& v) {
    k.steel({0, kTopBar.h, kW, kH - kTopBar.h}, 0, {150, 146, 140, 255});
    draw_top_bar(k, v.top);
    k.round_fill({kViewFrame.x - 1, kViewFrame.y - 1, kViewFrame.w + 2, kViewFrame.h + 2}, 5, {10, 10, 10, 255});
    k.round_fill(kViewFrame, 4, {58, 56, 54, 255}, {34, 33, 32, 255});
    k.wood(kView);  // the desk the book lies open on
    const SDL_FRect b = v.plan.book;
    k.shadow(b, 4, 6, 120);
    // the order card: what the book is open at
    const SDL_FRect r{626, 40, 222, 104};
    k.paper(r, true);
    k.text(Face::plate, 12, r.x + 12, r.y + 9, "PARTS FOR", kInk);
    k.text(Face::type, 8, r.x + r.w - 12, r.y + 12, v.page, {90, 80, 70, 255}, Align::right);
    k.text_fit(Face::hand, 15, r.x + 12, r.y + 27, r.w - 24, v.car, kBlue);
    k.fill({r.x + 12, r.y + 50, r.w - 24, 1}, {150, 140, 120, 255});
    k.text(Face::type, 8, r.x + 12, r.y + 58, "Section", {90, 80, 70, 255});
    k.text_fit(Face::hand, 12, r.x + r.w - 12, r.y + 55, r.w - 90, v.section, kBlue, Align::right);
    k.text(Face::type, 8, r.x + 12, r.y + 76, "Find", {90, 80, 70, 255});
    k.text_fit(Face::hand, 12, r.x + r.w - 12, r.y + 73, r.w - 90, v.find, kBlue, Align::right);
    draw_condition(k, v.cond, kCondition, false);
    draw_board(k, v.board, kToday);
}

void draw_catalog_front(Kit& k, const CatView& v) {
    const CatPlan& p = v.plan;
    const SDL_FRect tray{kTray.x, kSlotY - 6, p.strip.x + p.strip.w + 6 - kTray.x, kSlotH + 10};
    k.round_fill({tray.x - 1, tray.y - 1, tray.w + 2, tray.h + 2}, 4, {8, 8, 8, 255});
    k.round_fill(tray, 3, {20, 20, 20, 255}, {12, 12, 12, 255});
    const std::string title = "Wishlist";
    const float tw = k.text_w(Face::plate, 10, title) + 22;
    k.round_fill({tray.x, tray.y - 13, tw, 15}, 3, {24, 24, 24, 255});
    k.line(tray.x + tw - 1, tray.y - 12.5f, tray.x + tw + 8, tray.y + 1, 2, {24, 24, 24, 255});
    k.text(Face::plate, 10, tray.x + 8, tray.y - 11.5f, title, kWhite);
    if (v.wish_more > 0)
        k.text(Face::label, 8.5f, p.strip.x + p.strip.w, tray.y + 3,
               std::to_string(v.wish_more) + " more for other models", {200, 200, 196, 255}, Align::right);
    const float cw = (p.strip.w - float(kAucStripCards - 1) * 6) / float(kAucStripCards);
    for (size_t i = 0; i < v.wish.size() && i < size_t(kAucStripCards); ++i) {
        const AucCard& c = v.wish[i];
        const SDL_FRect cr{p.strip.x + float(i) * (cw + 6), p.strip.y + 4, cw, p.strip.h - 6};
        k.round_fill(cr, 3, {38, 38, 38, 255}, {26, 26, 26, 255});
        k.round_frame(cr, 3, c.now ? kGold : SDL_Color{70, 70, 70, 255}, c.now ? 1.4f : 0.8f);
        k.icon("wishlist", {cr.x + cr.w / 2 - 15, cr.y + 8, 30, 30}, 200);
        k.text_fit(Face::plate, 7.5f, cr.x + cr.w / 2, cr.y + 46, cr.w - 10, c.name, kWhite, Align::center);
        k.text_fit(Face::label, 8.5f, cr.x + cr.w / 2, cr.y + 60, cr.w - 10, c.sub, c.now ? kGold : SDL_Color{170, 170, 166, 255}, Align::center);
    }
    if (v.wish.empty()) k.text(Face::label, 10, p.strip.x + 10, p.strip.y + 30, "No parts on your wishlist.", {170, 170, 166, 255});
    k.slot(p.slot_workshop, "workshop", "WORKSHOP", v.workshop_hot);
}


namespace {
// the job box looks: text face, size and color, and how wide the face picture is
struct JobLook { Face face; float size; SDL_Color ink; float W, fs; };
JobLook job_look(int look) {
    switch (look) {
        case 1: return {Face::label, 14, kCream, 470, 112};            // steel note: the 1999 box's shape, words on steel
        case 2: return {Face::type, 18, kInk, 500, 100};              // manila work slip (Fett's pick: big type, not too wide, scrolls)
        case 3: return {Face::chalk, 17, kChalk, 490, 104};           // chalkboard
        case 4: return {Face::label, 15, kCream, 440, 72};            // name row on top, big words under it
        default: return {Face::hand, 20, kCream, 842, 112};           // 5: subtitle strip along the bottom
    }
}
float measure(Kit& k, Face f, float size, float w, const std::string& s) {
    return k.wrap(f, size, -4000, -4000, w, s, {0, 0, 0, 0}, 99, 1.18f);
}
// the words split into lines that fit w (blank lines kept), for the scrolling slip
std::vector<std::string> split_lines(Kit& k, Face f, float size, float w, const std::string& s) {
    std::vector<std::string> out;
    size_t at = 0;
    while (at <= s.size()) {
        const size_t nl = s.find('\n', at);
        const std::string para = s.substr(at, nl == std::string::npos ? std::string::npos : nl - at);
        std::string line, word;
        auto flush_word = [&]() {
            if (word.empty()) return;
            const std::string tryl = line.empty() ? word : line + " " + word;
            if (!line.empty() && k.text_w(f, size, tryl) > w) { out.push_back(line); line = word; }
            else line = tryl;
            word.clear();
        };
        for (char c : para) { if (c == ' ') flush_word(); else word += c; }
        flush_word();
        out.push_back(line);
        if (nl == std::string::npos) break;
        at = nl + 1;
    }
    while (!out.empty() && out.back().empty()) out.pop_back();
    return out;
}
float job_size(const DialogView& v, const JobLook& L) { return v.text_size > 0 ? v.text_size : L.size; }
// where the words go, for a frame laid out by layout_job
SDL_FRect job_words(const DialogView& v) {
    const JobLook L = job_look(v.look);
    const SDL_FRect f = v.frame;
    const float top = f.y + 4 + 22 + 10;
    switch (v.look) {
        case 1: case 3: { const float x = f.x + 12 + L.fs + 8 + 16; return {x, top + 2, f.x + f.w - 14 - x, 0}; }
        case 2: { const float x = f.x + 12 + L.fs + 8 + 14; return {x, top + 10, f.x + f.w - 24 - x, 0}; }
        case 4: return {f.x + 22, top + L.fs + 18, f.w - 44, 0};
        default: { const float x = f.x + 14 + L.fs + 8 + 18; return {x, f.y + 30, f.x + f.w - 150 - x, 0}; }
    }
}
}  // namespace

void layout_job(Kit& k, DialogView& v, float cw, size_t nb, std::vector<SDL_FRect>& rects) {
    const JobLook L = job_look(v.look);
    rects.clear();
    const float bw = v.look == 2 ? 136 : 112, bh = v.look == 2 ? 30 : 24, gap = 14;
    if (v.look == 5) {  // a strip over the bottom of the screen, the buttons stacked on its right
        v.frame = {6, 0, cw - 12, 0};
        const float tw = job_words(v).w;
        const float th = measure(k, L.face, L.size, tw, v.text);
        const float h = std::clamp(th + 44, L.fs + 8 + 28 + 54, 240.0f);
        v.frame = {6, 474 - h, cw - 12, h};
        for (size_t i = 0; i < nb; ++i) rects.push_back({v.frame.x + v.frame.w - 14 - 120, v.frame.y + 30 + float(i) * (bh + 10), 120, bh});
        return;
    }
    v.frame = {0, 0, L.W, 0};
    const float tw = job_words(v).w;
    const float ts = job_size(v, L);
    const float th = v.look == 2 ? float(split_lines(k, L.face, ts, tw, v.text).size()) * ts * 1.18f : measure(k, L.face, L.size, tw, v.text);
    float content;
    if (v.look == 4) content = L.fs + 16 + th + 14;
    else if (v.look == 2) content = std::max(L.fs + 8 + 5 + 19 + 38 + 4, th + 22);
    else content = std::max(L.fs + 8 + 18 + 34, th + 8);
    const float cap = v.look == 2 ? 340.0f : 420.0f;  // the slip stops growing here; its words scroll
    const float H = std::min(cap, 4 + 22 + 10 + content + 12 + bh + 12);
    v.frame = {std::round(cw / 2 - L.W / 2), std::max(40.0f, std::round(244 - H / 2)), L.W, H};
    if (v.look == 2) {
        const SDL_FRect w = job_words(v);
        const float shown = v.frame.y + H - 12 - bh - 14 - w.y;
        v.words = {w.x, w.y, w.w, shown};
        v.scroll_max = std::max(0.0f, th - shown + 4);
    }
    const float by = v.frame.y + H - 12 - bh, total = float(nb) * bw + float(nb ? nb - 1 : 0) * gap;
    for (size_t i = 0; i < nb; ++i) rects.push_back({std::round(cw / 2 - total / 2 + float(i) * (bw + gap)), by, bw, bh});
}

namespace {
void draw_job_look(Kit& k, const DialogView& v) {
    const JobLook L = job_look(v.look);
    const SDL_FRect f = v.frame;
    const SDL_FRect w = job_words(v);
    k.round_fill({0, 0, kW, kH}, 0, {0, 0, 0, Uint8(v.look == 5 ? 40 : 90)});
    k.shadow(f, 6, 8, 150);
    k.round_fill({f.x - 1, f.y - 1, f.w + 2, f.h + 2}, 6, {8, 8, 8, 255});
    if (v.look == 5) k.round_fill(f, 5, {20, 19, 18, 240});
    else k.steel(f, 5, {120, 118, 114, 255});
    // the title band (the strip: a small gold tag)
    if (v.look == 5) {
        k.round_fill({f.x + 8, f.y + 6, 120, 16}, 3, {60, 46, 16, 255});
        k.text_fit(Face::plate, 9, f.x + 14, f.y + 9, 108, "JOB REQUEST", kGold);
    } else {
        k.round_fill({f.x + 4, f.y + 4, f.w - 8, 22}, 4, {22, 22, 22, 255});
        k.text_fit(Face::plate, 12, f.x + 14, f.y + 8, f.w - 28, v.title, kGold);
        for (float x : {f.x + 6, f.x + f.w - 6}) k.disc(x, f.y + f.h - 6, 1.6f, {150, 150, 150, 255});
    }
    const float top = v.look == 5 ? f.y + 28 : f.y + 4 + 22 + 10;
    // the face
    SDL_FRect ph{f.x + 12, top, L.fs + 8, L.fs + 8};
    if (v.look == 4) ph = {f.x + 16, top, L.fs + 6, L.fs + 6};
    if (v.look == 5) ph = {f.x + 14, top, L.fs + 8, L.fs + 8};
    if (v.look == 3) {  // the board behind everything, the face pinned on it
        k.chalkboard({f.x + 8, top - 4, f.w - 16, f.y + f.h - 12 - 24 - 10 - (top - 4)});
    }
    if (v.look == 2) {  // the manila slip under the words
        const SDL_FRect slip{w.x - 10, top, f.x + f.w - 14 - (w.x - 10), f.y + f.h - 12 - 30 - 10 - top};
        k.shadow(slip, 1, 3, 110);
        k.fill(slip, {206, 184, 136, 255});
        k.fill({slip.x, slip.y, slip.w, 3}, {176, 150, 100, 255});
        for (float y = w.y + job_size(v, L) + 2 - std::fmod(v.scroll, job_size(v, L) * 1.18f); y < slip.y + slip.h - 4; y += job_size(v, L) * 1.18f)
            if (y > slip.y + 6) k.fill({slip.x + 6, y, slip.w - 12, 0.6f}, {160, 136, 92, 255});
    }
    k.round_fill(ph, 3, v.look == 3 ? SDL_Color{96, 64, 36, 255} : SDL_Color{12, 12, 12, 255});
    if (v.face) {
        const SDL_FRect in{ph.x + 3, ph.y + 3, ph.w - 6, ph.h - 6};
        SDL_RenderTexture(k.renderer(), v.face, nullptr, &in);
    }
    k.round_frame(ph, 3, v.look == 3 ? SDL_Color{60, 36, 18, 255} : SDL_Color{150, 120, 50, 255}, 1.0f);
    // name, level, pay
    const SDL_Color dim = v.look == 3 ? kChalk : SDL_Color{200, 196, 186, 255};
    if (v.look == 4) {
        const float nx = ph.x + ph.w + 12;
        k.text_fit(Face::plate, 14, nx, ph.y + 6, f.x + f.w - 16 - nx, v.caption, kGold);
        float lx = nx;
        if (!v.difficulty.empty()) { k.text(Face::label, 12, lx, ph.y + 30, "Level " + v.difficulty, dim); lx += k.text_w(Face::label, 12, "Level " + v.difficulty) + 18; }
        if (!v.fee.empty()) k.text(Face::label, 12, lx, ph.y + 30, "Pay " + v.fee, kMoney);
        k.round_fill({f.x + 12, w.y - 8, f.w - 24, f.y + f.h - 12 - 24 - 12 - (w.y - 8)}, 3, {26, 25, 24, 255});
    } else {
        float iy = ph.y + ph.h + 5;
        const float cw = ph.w;
        const bool big = v.look == 2;
        if (!v.caption.empty()) { k.text_fit(v.look == 3 ? Face::chalk : Face::plate, v.look == 3 ? 13 : big ? 13 : 10, ph.x + cw / 2, iy, cw, v.caption, v.look == 3 ? kChalk : kGold, Align::center); iy += big ? 19 : 16; }
        for (const auto& [label, val] : {std::pair<const char*, const std::string*>{"Level", &v.difficulty}, {"Pay", &v.fee}}) {
            if (val->empty()) continue;
            const Face fc = v.look == 3 ? Face::chalk : Face::label;
            const float ls = big ? 14 : 11;
            k.text(fc, ls, ph.x, iy, label, dim);
            k.text_fit(fc, ls, ph.x + cw, iy, cw - (big ? 42 : 34), *val, label[0] == 'P' ? (v.look == 3 ? SDL_Color{170, 230, 160, 255} : kMoney) : dim, Align::right);
            iy += big ? 19 : 15;
        }
    }
    // the words
    float maxh = (v.look == 5 ? f.y + f.h - 8 : f.y + f.h - 12 - (v.look == 2 ? 30 : 24) - 14) - w.y;
    if (v.look == 2) {  // line by line, scrolled smoothly; lines fade out at the slip's top and bottom edges
        const float ts = job_size(v, L), lh = ts * 1.18f;
        const auto lines = split_lines(k, L.face, ts, w.w, v.text);
        const float top = w.y, bot = w.y + maxh;
        for (size_t i = 0; i < lines.size(); ++i) {
            const float y = top + float(i) * lh - v.scroll;
            if (y + lh <= top || y >= bot) continue;
            float a = 1;
            if (y < top) a = std::max(0.0f, 1 - (top - y) / (lh * 0.6f));
            if (y + lh > bot) a = std::min(a, std::max(0.0f, 1 - (y + lh - bot) / (lh * 0.6f)));
            if (a <= 0.02f || lines[i].empty()) continue;
            SDL_Color c = L.ink;
            c.a = Uint8(float(c.a) * a);
            k.text(L.face, ts, w.x, y, lines[i], c);
        }
        if (v.scroll_max > 0) {  // a thin rail on the slip's right edge
            const float rx = f.x + f.w - 20, rh = maxh, kh = std::max(16.0f, rh * rh / (rh + v.scroll_max));
            k.round_fill({rx, top, 3, rh}, 1.5f, {150, 126, 84, 160});
            k.round_fill({rx - 0.5f, top + (rh - kh) * (v.scroll / v.scroll_max), 4, kh}, 2, {90, 70, 40, 230});
        }
    } else
    k.wrap(L.face, L.size, w.x, w.y, w.w, v.text, L.ink, std::max(1, int(maxh / (L.size * 1.18f))), 1.18f);
    for (size_t i = 0; i < v.buttons.size(); ++i) {
        const ButtonView& b = v.buttons[i];
        k.plate(b.r, b.label, i == 0 ? PlateKind::gold : PlateKind::gray, b.hot, b.down, false, std::min(v.look == 2 ? 13.0f : 11.0f, b.r.h * 0.42f));
    }
    if (v.skip.w > 0) {
        const SDL_FRect b{v.skip.x, v.skip.y + 1, 9, 9};
        k.fill(b, kCream);
        k.round_frame(b, 1, kInk, 0.8f);
        if (v.skip_on) k.fill({b.x + 2, b.y + 2, 5, 5}, kInk);
        k.text(Face::label, 9, b.x + 14, b.y - 1, "Don't ask again", kWhite);
    }
}
}  // namespace

void draw_dialog(Kit& k, const DialogView& v) {
    if (v.job && v.look >= 1 && v.look <= 5) { draw_job_look(k, v); return; }
    const SDL_FRect f = v.frame;
    k.round_fill({0, 0, kW, kH}, 0, {0, 0, 0, 90});  // the room dims behind the box
    k.shadow(f, 6, 8, 150);
    k.round_fill({f.x - 1, f.y - 1, f.w + 2, f.h + 2}, 6, {8, 8, 8, 255});
    k.steel(f, 5, {120, 118, 114, 255});
    // the title band
    const float th = std::min(26.0f, f.h * 0.14f);
    k.round_fill({f.x + 4, f.y + 4, f.w - 8, th}, 4, {22, 22, 22, 255});
    k.text_fit(Face::plate, std::min(13.0f, th * 0.55f), f.x + 14, f.y + 4 + th * 0.2f, f.w - 28, v.title, kGold);
    for (float x : {f.x + 6, f.x + f.w - 6}) {
        k.disc(x, f.y + f.h - 6, 1.6f, {150, 150, 150, 255});
    }
    float bottom = f.y + f.h - 8;
    for (const auto& b : v.buttons) bottom = std::min(bottom, b.r.y - 6);
    if (v.skip.w > 0) bottom = std::min(bottom, v.skip.y - 4);
    const float top = f.y + th + 10;
    if (v.job) {
        // the customer's snapshot on the left, their words in a speech bubble, the job's numbers on a slip
        const float pw = std::min(f.w * 0.3f, bottom - top - 40);
        const SDL_FRect ph{f.x + 12, top + 2, pw, pw + 16};
        k.shadow(ph, 1, 3, 110);
        k.fill(ph, kCream);
        if (v.face) {
            const SDL_FRect in{ph.x + 5, ph.y + 5, ph.w - 10, ph.w - 10};
            SDL_RenderTexture(k.renderer(), v.face, nullptr, &in);
        }
        k.disc(ph.x + ph.w / 2, ph.y + 1, 3.5f, kRed);
        if (!v.caption.empty()) k.text_fit(Face::hand, 12, ph.x + ph.w / 2, ph.y + ph.h - 15, ph.w - 8, v.caption, kBlue, Align::center);
        float iy = ph.y + ph.h + 8;
        for (const auto& [label, val] : {std::pair<const char*, const std::string*>{"Level", &v.difficulty}, {"Pay", &v.fee}}) {
            if (val->empty() || iy + 14 > bottom) continue;
            k.text(Face::type, 8, ph.x, iy + 2, label, {230, 226, 214, 255});
            k.text_fit(Face::label, 11, ph.x + ph.w, iy, ph.w - 36, *val, kMoney, Align::right);
            iy += 16;
        }
        const SDL_FRect bub{ph.x + ph.w + 14, top + 2, f.x + f.w - 12 - (ph.x + ph.w + 14), bottom - top - 4};
        k.round_fill(bub, 8, kCream);
        k.poly({{bub.x, bub.y + 26}, {bub.x - 9, bub.y + 32}, {bub.x, bub.y + 38}}, kCream);
        const float hs = v.text.size() < 300 ? 16.0f : v.text.size() < 600 ? 14.0f : 12.0f;
        k.wrap(Face::hand, hs, bub.x + 10, bub.y + 8, bub.w - 20, v.text, kBlue, int((bub.h - 12) / (hs * 1.15f)), 1.12f);
    } else {
        const SDL_FRect pa{f.x + 10, top, f.w - 20, bottom - top};
        k.paper(pa, false);
        const float ts = v.text.size() < 140 ? 15.0f : v.text.size() < 320 ? 13.0f : 11.5f;  // short notes read bigger
        float used = k.wrap(Face::label, ts, pa.x + 10, pa.y + 7, pa.w - 20, v.text, kInk, int((pa.h - 10) / (ts * 1.2f)), 1.15f);
        if (v.input) {
            const SDL_FRect box{pa.x + 10, std::min(pa.y + 12 + used, pa.y + pa.h - 20), pa.w - 20, 16};
            k.fill(box, {255, 255, 255, 255});
            k.round_frame(box, 2, kInk, 0.8f);
            k.text_fit(Face::type, 10, box.x + 4, box.y + 3, box.w - 8, v.typed, kInk);
        }
    }
    if (v.skip.w > 0) {
        const SDL_FRect b{v.skip.x, v.skip.y + 1, 9, 9};
        k.fill(b, kCream);
        k.round_frame(b, 1, kInk, 0.8f);
        if (v.skip_on) k.fill({b.x + 2, b.y + 2, 5, 5}, kInk);
        k.text(Face::label, 9, b.x + 14, b.y - 1, "Don't ask again", kWhite);
    }
    for (size_t i = 0; i < v.buttons.size(); ++i) {
        const ButtonView& b = v.buttons[i];
        k.plate(b.r, b.label, i == 0 ? PlateKind::gold : PlateKind::gray, b.hot, b.down, false, std::min(11.0f, b.r.h * 0.42f));
    }
}

void layout_part_menu(PartMenuView& v, SDL_FPoint at) {
    constexpr float kW = 190, kTitle = 22, kRow = 19;
    const float h = kTitle + kRow * float(v.rows.size()) + 6;
    float x = at.x + 4, y = at.y - 6;
    if (x + kW > 850) x = at.x - kW - 4;
    if (y + h > 476) y = 476 - h;
    if (y < 4) y = 4;
    v.r = {x, y, kW, h};
    for (size_t i = 0; i < v.rows.size(); ++i) v.rows[i].r = {x + 4, y + kTitle + kRow * float(i) + 1, kW - 8, kRow - 2};
}

void draw_part_menu(Kit& k, const PartMenuView& v) {
    const SDL_FRect f = v.r;
    k.shadow(f, 4, 6, 140);
    k.round_fill({f.x - 1, f.y - 1, f.w + 2, f.h + 2}, 4, {8, 8, 8, 255});
    k.steel(f, 3, {110, 108, 104, 255});
    k.round_fill({f.x + 3, f.y + 3, f.w - 6, 17}, 3, {22, 22, 22, 255});
    k.text_fit(Face::plate, 9.5f, f.x + 9, f.y + 6.5f, f.w - 18, v.title, kGold);
    for (size_t i = 0; i < v.rows.size(); ++i) {
        const PartMenuRow& r = v.rows[i];
        if (r.hot && !r.disabled) {
            k.round_fill(r.r, 3, {64, 52, 26, 255});
            k.round_frame(r.r, 3, kGold, 1.2f);
        }
        if (i > 0) k.line(r.r.x + 4, r.r.y - 1, r.r.x + r.r.w - 4, r.r.y - 1, 0.6f, {70, 70, 70, 255});
        const float kw = r.key.empty() ? 0.0f : 30.0f;
        k.text_fit(Face::label, 10.5f, r.r.x + 8, r.r.y + 2.5f, r.r.w - 14 - kw, r.label,
                   r.disabled ? SDL_Color{120, 118, 112, 255} : (r.hot ? kCream : kWhite));
        if (!r.key.empty())
            k.text_fit(Face::label, 8.5f, r.r.x + r.r.w - 6 - kw, r.r.y + 3.5f, kw, r.key, {150, 146, 136, 255}, Align::right);
    }
}

std::string part_menu_hit(const PartMenuView& v, SDL_FPoint c) {
    auto in = [&](SDL_FRect r) { return c.x >= r.x && c.y >= r.y && c.x < r.x + r.w && c.y < r.y + r.h; };
    if (!in(v.r)) return "";
    for (const auto& r : v.rows)
        if (in(r.r)) return r.disabled ? "-" : r.id;
    return "-";
}

namespace {
constexpr SDL_FRect kSiHeader{205, 10, 444, 74}, kSiLeft{34, 94, 512, 362}, kSiRight{562, 94, 258, 362};
bool in_r(SDL_FRect r, SDL_FPoint c) { return c.x >= r.x && c.y >= r.y && c.x < r.x + r.w && c.y < r.y + r.h; }
}  // namespace

static SDL_FRect rack_slot(size_t i) {  // the rack's ten pockets, five a row
    constexpr float kCardW = 90, kCardH = 106, kGapX = 8, kGapY = 8;
    const float x0 = kSiLeft.x + (kSiLeft.w - (5 * kCardW + 4 * kGapX)) / 2, y0 = kSiLeft.y + 34;
    return {x0 + float(i % 5) * (kCardW + kGapX), y0 + float(i / 5) * (kCardH + kGapY), kCardW, kCardH};
}

void layout_signin(SignInView& v) {
    for (size_t i = 0; i < v.cards.size(); ++i) {
        TimeCardView& c = v.cards[i];
        c.r = rack_slot(i);
        c.sandbox_r = {c.r.x + 8, c.r.y + c.r.h - 15, c.r.w - 16, 12};
    }
    const float by = kSiLeft.y + kSiLeft.h - 38;
    v.punch.r = {kSiLeft.x + 12, by, 170, 28};
    v.cont.r = {kSiLeft.x + 192, by, 150, 28};
    v.del.r = {kSiLeft.x + kSiLeft.w - 12 - 140, by, 140, 28};
    for (size_t i = 0; i < v.side.size(); ++i) v.side[i].r = {kSiRight.x + 26, 262 + float(i) * 28, kSiRight.w - 52, 23};
    v.overhauled.r = {kSiRight.x + 26, kSiRight.y + kSiRight.h - 34, (kSiRight.w - 58) / 2, 22};
    v.classic.r = {v.overhauled.r.x + v.overhauled.r.w + 6, v.overhauled.r.y, v.overhauled.r.w, 22};
}

void draw_signin(Kit& k, const SignInView& v) {
    k.steel({0, 0, 854, 480}, 0, {70, 68, 66, 255});
    // the header plate: the crest wordmark on steel
    k.panel(kSiHeader);
    if (!k.fit_icon("logo_header", {kSiHeader.x + 22, kSiHeader.y + 10, kSiHeader.w - 44, 38}, Align::center))
        k.text_fit(Face::plate, 22, kSiHeader.x + kSiHeader.w / 2, kSiHeader.y + 14, kSiHeader.w - 40, "GEARHEAD GARAGE: OVERHAULED", kGold, Align::center);
    k.text(Face::label, 9.5f, kSiHeader.x + kSiHeader.w / 2, kSiHeader.y + 54, "THE VIRTUAL CAR MECHANIC", kSteelText, Align::center);
    // the time card rack
    const SDL_FRect L = kSiLeft;
    k.shadow(L, 5, 7, 130);
    k.panel(L);
    k.round_fill({L.x + 5, L.y + 5, L.w - 10, 22}, 3, {20, 20, 20, 255});
    k.text(Face::plate, 12, L.x + 14, L.y + 9.5f, "TIME CARDS", kGold);
    k.text(Face::label, 9.5f, L.x + L.w - 14, L.y + 10, "Pick your mechanic", kWhite, Align::right);
    for (size_t i = 0; i < 10; ++i) {  // the empty pockets of the rack
        const SDL_FRect r = rack_slot(i);
        k.inset({r.x - 3, r.y + r.h * 0.5f, r.w + 6, r.h * 0.5f + 4}, 2);
    }
    for (const TimeCardView& c : v.cards) {
        const SDL_FRect r = c.r;
        if (c.empty) {
            const SDL_Color dash = c.hot ? kGold : SDL_Color{170, 166, 156, 255};
            for (float x = r.x; x < r.x + r.w; x += 8) {
                k.fill({x, r.y, std::min(4.0f, r.x + r.w - x), 1.2f}, dash);
                k.fill({x, r.y + r.h - 1.2f, std::min(4.0f, r.x + r.w - x), 1.2f}, dash);
            }
            for (float y = r.y; y < r.y + r.h; y += 8) {
                k.fill({r.x, y, 1.2f, std::min(4.0f, r.y + r.h - y)}, dash);
                k.fill({r.x + r.w - 1.2f, y, 1.2f, std::min(4.0f, r.y + r.h - y)}, dash);
            }
            k.text(Face::plate, 20, r.x + r.w / 2, r.y + 30, "+", dash, Align::center);
            k.text_fit(Face::plate, 8.5f, r.x + r.w / 2, r.y + 58, r.w - 10, "NEW MECHANIC", dash, Align::center);
            continue;
        }
        if (c.selected) k.round_fill({r.x - 3, r.y - 3, r.w + 6, r.h + 6}, 3, kGold);
        k.shadow(r, 2, 3, 100);
        k.fill(r, kPaper);
        k.fill({r.x, r.y, r.w, 13}, c.selected ? kRed : SDL_Color{118, 116, 112, 255});
        k.text(Face::plate, 7.5f, r.x + r.w / 2, r.y + 3, "TIME CARD", kWhite, Align::center);
        if (c.hot && !c.selected) k.frame(r, kGold, 1.2f);
        k.text_fit(Face::hand, 15, r.x + 6, r.y + 16, r.w - 12, c.name, c.gold ? SDL_Color{170, 120, 20, 255} : kBlue);
        const std::pair<const char*, const std::string*> rows[] = {{"Skill", &c.skill}, {"Time", &c.time}, {"Cars", &c.cars}, {"Cash", &c.cash}};
        float y = r.y + 36;
        for (const auto& [lab, val] : rows) {
            k.text(Face::label, 7, r.x + 5, y + 2, lab, {110, 100, 84, 255});
            k.text_fit(Face::hand, 10, r.x + r.w - 5, y, r.w - 34, *val, kBlue, Align::right);
            k.line(r.x + 4, y + 12, r.x + r.w - 4, y + 12, 0.5f, {200, 188, 164, 255});
            y += 13;
        }
        if (c.sandbox) k.plate(c.sandbox_r, "SANDBOX", PlateKind::gray, c.sandbox_hot, false, false, 6.5f);
        else k.text(Face::label, 6, r.x + r.w / 2, r.y + r.h - 11, "IN   OUT   IN   OUT", {190, 60, 50, 255}, Align::center);
    }
    // the chosen mechanic's shop
    const SDL_FRect sh{L.x + 12, L.y + L.h - 96, L.w - 24, 52};
    k.round_fill(sh, 3, {16, 16, 16, 255});
    k.round_frame(sh, 3, {90, 74, 30, 255}, 1);
    if (!v.shop_title.empty()) {
        k.text_fit(Face::plate, 10, sh.x + 10, sh.y + 6, sh.w - 20, v.shop_title, kGold);
        for (size_t i = 0; i < v.shop_lines.size() && i < 2; ++i)
            k.text_fit(Face::label, 9.5f, sh.x + 10, sh.y + 21 + float(i) * 13, sh.w - 20, v.shop_lines[i], kWhite);
    } else {
        k.text(Face::label, 10, sh.x + sh.w / 2, sh.y + 20, "Make a new mechanic to start.", kWhite, Align::center);
    }
    k.plate(v.punch.r, "PUNCH IN", PlateKind::gold, v.punch.hot, v.punch.down, v.punch.disabled, 12);
    if (!v.cont.label.empty()) k.plate(v.cont.r, v.cont.label, PlateKind::gray, v.cont.hot, v.cont.down, false, 9);
    k.plate(v.del.r, "DELETE", PlateKind::gray, v.del.hot, v.del.down, v.del.disabled, 10);
    // the red board: clock, slot, the doors out
    const SDL_FRect R = kSiRight;
    k.shadow(R, 5, 7, 130);
    k.round_fill(R, 4, {176, 36, 30, 255}, {140, 26, 22, 255});
    k.round_frame(R, 4, {70, 12, 10, 255}, 1.5f);
    for (float bx : {R.x + 7, R.x + R.w - 7}) for (float by : {R.y + 7, R.y + R.h - 7}) k.bolt(bx, by);
    const float cx = R.x + R.w / 2, cy = R.y + 78, rad = 58;
    k.disc(cx, cy + 2, rad + 5, {60, 10, 8, 120});
    k.disc(cx, cy, rad + 4, {200, 202, 206, 255});
    k.disc(cx, cy, rad, kCream);
    for (int i = 1; i <= 12; ++i) {
        const float a = float(i) * 0.5235988f;
        k.text(Face::label, 11, cx + std::sin(a) * (rad - 12), cy - std::cos(a) * (rad - 12) - 6.5f, std::to_string(i), kInk, Align::center);
    }
    const float h = std::fmod(v.hours, 12.0f), mi = std::fmod(v.hours * 60.0f, 60.0f);
    const float ha = h * 0.5235988f, ma = mi * 0.1047198f;
    k.line(cx, cy, cx + std::sin(ha) * rad * 0.5f, cy - std::cos(ha) * rad * 0.5f, 3, kInk);
    k.line(cx, cy, cx + std::sin(ma) * rad * 0.78f, cy - std::cos(ma) * rad * 0.78f, 2, kInk);
    k.disc(cx, cy, 3.5f, kRed);
    const SDL_FRect slot{cx - 52, R.y + 146, 104, 16};
    k.fill(slot, {14, 14, 14, 255});
    k.text(Face::plate, 7.5f, cx, slot.y + 4, "INSERT CARD", kGold, Align::center);
    for (const ButtonView& b : v.side) k.plate(b.r, b.label, PlateKind::gray, b.hot, b.down, b.disabled, 9);
    k.text(Face::label, 8, cx, v.overhauled.r.y - 12, "GAME", {250, 220, 210, 255}, Align::center);
    k.plate(v.overhauled.r, "OVERHAULED", v.overhauled.selected ? PlateKind::gold : PlateKind::dark, v.overhauled.hot, false, false, 8);
    k.plate(v.classic.r, "CLASSIC", v.classic.selected ? PlateKind::gold : PlateKind::dark, v.classic.hot, false, false, 8);
    if (!v.footer.empty()) k.text(Face::label, 8, 846, 466, v.footer, {200, 200, 200, 255}, Align::right);
}

std::string signin_hit(const SignInView& v, SDL_FPoint c) {
    for (const TimeCardView& t : v.cards) {
        if (t.sandbox && in_r(t.sandbox_r, c)) return "sandbox:" + std::to_string(t.slot);
        if (in_r(t.r, c)) return (t.empty ? "new:" : "card:") + std::to_string(t.slot);
    }
    if (in_r(v.punch.r, c) && !v.punch.disabled) return "punch";
    if (!v.cont.label.empty() && in_r(v.cont.r, c)) return "continue";
    if (in_r(v.del.r, c) && !v.del.disabled) return "delete";
    for (const ButtonView& b : v.side) if (in_r(b.r, c) && !b.disabled) return b.id;
    if (in_r(v.overhauled.r, c)) return "overhauled";
    if (in_r(v.classic.r, c)) return "classic";
    return "";
}

namespace {
constexpr SDL_FRect kLlBoard{140, 38, 574, 438}, kLlPaper{152, 66, 550, 400};
constexpr float kLlRowY = 118, kLlRowH = 29;
}  // namespace

void layout_lot_list(LotListView& v) {
    for (size_t i = 0; i < v.rows.size(); ++i) v.rows[i].r = {kLlPaper.x + 10, kLlRowY + float(i) * kLlRowH, kLlPaper.w - 20, kLlRowH - 1};
    const float by = kLlPaper.y + kLlPaper.h - 34;
    v.buy.r = {kLlPaper.x + kLlPaper.w - 12 - 230, by, 230, 24};
    v.close.r = {kLlPaper.x + 12, by, 96, 24};
    v.up.r = {kLlPaper.x + 116, by, 44, 24};
    v.down.r = {kLlPaper.x + 166, by, 44, 24};
}

void draw_lot_list(Kit& k, const LotListView& v) {
    k.fill({0, 0, 854, 480}, {0, 0, 0, 90});
    const SDL_FRect b = kLlBoard;
    k.shadow(b, 6, 8, 150);
    k.round_fill(b, 8, {150, 100, 58, 255}, {120, 78, 42, 255});
    k.round_frame(b, 8, {80, 50, 26, 255}, 1.5f);
    k.paper(kLlPaper, false);
    const SDL_FRect clip{b.x + b.w / 2 - 62, b.y - 6, 124, 34};
    k.round_fill(clip, 5, {200, 202, 206, 255}, {150, 152, 158, 255});
    k.round_frame(clip, 5, {90, 92, 96, 255}, 1);
    k.disc(clip.x + clip.w / 2, clip.y + 14, 6, {50, 50, 54, 255});
    const SDL_FRect P = kLlPaper;
    k.text(Face::plate, 15, P.x + 12, P.y + 12, "YOUR LOT", kInk);
    k.text(Face::label, 10, P.x + P.w - 12, P.y + 16, v.spaces, {90, 80, 64, 255}, Align::right);
    const float cx[4] = {P.x + 14, P.x + 292, P.x + 392, P.x + 456};
    k.text(Face::label, 8.5f, cx[0], kLlRowY - 14, "Car", {110, 100, 84, 255});
    k.text(Face::label, 8.5f, cx[1], kLlRowY - 14, "Condition", {110, 100, 84, 255});
    k.text(Face::label, 8.5f, cx[2], kLlRowY - 14, "Worth", {110, 100, 84, 255});
    k.line(P.x + 10, kLlRowY - 2, P.x + P.w - 10, kLlRowY - 2, 1, kInk);
    for (size_t i = 0; i < v.rows.size(); ++i) {
        const LotListRowView& r = v.rows[i];
        if (r.hot) k.round_fill(r.r, 2, {233, 181, 59, 120});
        else if (r.current) k.round_fill(r.r, 2, {233, 181, 59, 60});
        else if (i % 2 == 1) k.fill(r.r, {0, 0, 0, 12});
        const float ty = r.r.y + 7;
        k.text_fit(Face::type, 11, cx[0], ty, cx[1] - cx[0] - 10, r.name, kInk);
        const SDL_Color bc = r.condition >= 70 ? kGreen : r.condition >= 40 ? kAmber : kRed;
        k.bar({cx[1], r.r.y + 9, 60, 7}, float(r.condition) / 100.0f, bc);
        k.text(Face::label, 8.5f, cx[1] + 66, ty + 1, std::to_string(r.condition) + "%", {90, 80, 64, 255});
        std::string w = std::to_string(r.worth);
        for (int j = int(w.size()) - 3; j > 0; j -= 3) w.insert(size_t(j), ",");
        k.text(Face::label, 12, cx[2], ty - 1, "$" + w, {30, 120, 50, 255});
        if (!r.status.empty())
            k.text_fit(Face::hand, 12, cx[3], ty - 2, P.x + P.w - 14 - cx[3], r.status, r.status[0] == 'B' ? kRed : kBlue);
    }
    k.plate(v.close.r, "CLOSE", PlateKind::gray, v.close.hot, false, false, 10);
    if (!v.up.disabled || !v.down.disabled) {
        k.plate(v.up.r, "UP", PlateKind::gray, v.up.hot, false, v.up.disabled, 8);
        k.plate(v.down.r, "DOWN", PlateKind::gray, v.down.hot, false, v.down.disabled, 8);
    }
    if (!v.buy.label.empty()) k.plate(v.buy.r, v.buy.label, PlateKind::gold, v.buy.hot, false, false, 9.5f);
}

std::string lot_list_hit(const LotListView& v, SDL_FPoint c) {
    for (const auto& r : v.rows) if (in_r(r.r, c)) return "row:" + std::to_string(r.index);
    if (!v.buy.label.empty() && in_r(v.buy.r, c)) return "buy";
    if (in_r(v.close.r, c)) return "close";
    if (!v.up.disabled && in_r(v.up.r, c)) return "up";
    if (!v.down.disabled && in_r(v.down.r, c)) return "down";
    return in_r(kLlBoard, c) ? "-" : "";
}

void draw_tags(Kit& k, const std::vector<TagView>& tags) {
    constexpr float kW = 196, kH = 40, kGap = 6;
    for (size_t i = 0; i < tags.size(); ++i) {
        const TagView& t = tags[i];
        const float e = t.slide <= 0 ? 0 : t.slide >= 1 ? 1 : 1 - (1 - t.slide) * (1 - t.slide);
        const SDL_FRect r{854 + 4 - (kW + 4) * e, 40 + float(i) * (kH + kGap), kW, kH};
        if (e <= 0) continue;
        k.shadow(r, 3, 5, 110);
        k.tag(r);
        k.fit_icon(t.icon, {r.x + 16, r.y + 7, 26, 26}, Align::center);
        k.text_fit(Face::plate, 8.5f, r.x + 48, r.y + 6, r.w - 58, t.place, kInk);
        k.text_fit(Face::hand, 11, r.x + 48, r.y + 19, r.w - 58, t.line, kBlue);
    }
}

void layout_history(HistoryView& v) {
    const SDL_FRect f = kHistoryFrame;
    v.close.r = {f.x + f.w - 104, f.y + f.h - 34, 92, 24};
    v.close.label = "CLOSE";
    v.up.r = {f.x + 12, f.y + f.h - 34, 70, 24};
    v.up.label = "NEWER";
    v.down.r = {f.x + 88, f.y + f.h - 34, 70, 24};
    v.down.label = "OLDER";
    v.up.disabled = v.first <= 0;
    v.down.disabled = v.first + kHistoryRows >= int(v.rows.size());
}

void draw_history(Kit& k, const HistoryView& v) {
    const SDL_FRect f = kHistoryFrame;
    k.fill({0, 0, 854, 480}, {0, 0, 0, 110});
    k.shadow(f, 6, 8, 150);
    k.round_fill({f.x - 1, f.y - 1, f.w + 2, f.h + 2}, 6, {8, 8, 8, 255});
    k.steel(f, 5, {120, 118, 114, 255});
    k.round_fill({f.x + 4, f.y + 4, f.w - 8, 24}, 4, {22, 22, 22, 255});
    k.text(Face::plate, 13, f.x + 14, f.y + 9, "MESSAGES", kGold);
    const SDL_FRect body{f.x + 8, f.y + 32, f.w - 16, f.h - 76};
    k.paper(body, false);
    if (v.rows.empty()) {
        k.text(Face::hand, 14, body.x + body.w / 2, body.y + body.h / 2 - 8, "No messages yet.", kBlue, Align::center);
    } else {
        const float rh = (body.h - 8) / float(kHistoryRows);
        for (int i = 0; i < kHistoryRows; ++i) {
            const int at = v.first + i;
            if (at >= int(v.rows.size())) break;
            const HistoryRow& r = v.rows[size_t(at)];
            const float y = body.y + 4 + rh * float(i);
            if (i > 0) k.line(body.x + 10, y, body.x + body.w - 10, y, 0.7f, {190, 178, 150, 255});
            k.text_fit(Face::label, 8.5f, body.x + 12, y + 5, 120, r.when, {120, 100, 70, 255});
            k.text_fit(Face::plate, 9.5f, body.x + 136, y + 4, body.w - 148, r.title, kInk);
            k.wrap(Face::hand, 11, body.x + 136, y + 17, body.w - 150, r.text, kBlue, 2, 1.05f);
        }
    }
    for (const ButtonView* b : {&v.up, &v.down})
        k.plate(b->r, b->label, PlateKind::gray, b->hot, b->down, b->disabled, 9);
    k.plate(v.close.r, v.close.label, PlateKind::gold, v.close.hot, v.close.down, false, 10);
}

void draw_binder(Kit& k, float dx) {
    k.steel({0, 0, 854, 480}, 0, {90, 88, 84, 255});
    const SDL_FRect cover{dx + 8, 40, 624, 436};
    k.shadow(cover, 8, 10, 150);
    k.round_fill(cover, 10, {44, 74, 150, 255}, {30, 54, 118, 255});
    k.round_frame(cover, 10, {18, 30, 70, 255}, 2);
    k.round_fill({cover.x + 6, cover.y + 6, cover.w - 12, cover.h - 12}, 7, {38, 66, 138, 255}, {28, 50, 112, 255});
    k.text(Face::plate, 13, dx + 22, 50, "SHOP MANUAL", kGold);
    for (const SDL_FRect pg : {SDL_FRect{dx + 52, 92, 262, 358}, SDL_FRect{dx + 326, 92, 262, 358}}) {
        k.shadow(pg, 2, 4, 90);
        k.fill(pg, kPaper);
        k.frame(pg, {200, 188, 160, 255}, 1);
    }
    for (int i = 0; i < 7; ++i) {  // the rings
        const float y = 110 + float(i) * 52;
        k.round_fill({dx + 306, y - 4, 28, 8}, 4, {200, 202, 206, 255}, {120, 122, 128, 255});
        k.disc(dx + 309, y, 2.2f, {60, 60, 60, 255});
        k.disc(dx + 331, y, 2.2f, {60, 60, 60, 255});
    }
}

void draw_menu_panel(Kit& k, SDL_FRect f, const std::string& title) {
    k.shadow(f, 6, 8, 150);
    k.round_fill({f.x - 1, f.y - 1, f.w + 2, f.h + 2}, 6, {8, 8, 8, 255});
    k.steel(f, 5, {120, 118, 114, 255});
    k.round_fill({f.x + 4, f.y + 4, f.w - 8, 24}, 4, {22, 22, 22, 255});
    std::string t = title;
    for (auto& c : t) c = char(std::toupper(static_cast<unsigned char>(c)));
    k.text(Face::plate, 13, f.x + 14, f.y + 9, t, kGold);
    k.paper({f.x + 8, f.y + 32, f.w - 16, f.h - 40}, false);
}

void draw_pause(Kit& k, SDL_FRect f, const std::vector<ButtonView>& bs) {
    k.shadow(f, 6, 8, 150);
    k.round_fill({f.x - 1, f.y - 1, f.w + 2, f.h + 2}, 6, {8, 8, 8, 255});
    k.steel(f, 5, {120, 118, 114, 255});
    k.round_fill({f.x + 4, f.y + 4, f.w - 8, 24}, 4, {22, 22, 22, 255});
    k.text(Face::plate, 13, f.x + 14, f.y + 9, "PAUSED", kGold);
    for (size_t i = 0; i < bs.size(); ++i)
        k.plate(bs[i].r, bs[i].label, i == 0 ? PlateKind::gold : PlateKind::gray, bs[i].hot, bs[i].down, false, std::min(11.0f, bs[i].r.h * 0.42f));
    for (float x : {f.x + 6, f.x + f.w - 6}) k.disc(x, f.y + f.h - 6, 1.6f, {150, 150, 150, 255});
}

void draw_settings(Kit& k, const SettingsView& v) {
    const SDL_FRect f = v.frame;
    k.shadow(f, 6, 8, 150);
    k.round_fill({f.x - 1, f.y - 1, f.w + 2, f.h + 2}, 6, {8, 8, 8, 255});
    k.steel(f, 5, {120, 118, 114, 255});
    k.round_fill({f.x + 4, f.y + 4, f.w - 8, 24}, 4, {22, 22, 22, 255});
    k.text(Face::plate, 13, f.x + 14, f.y + 9, "SETTINGS", kGold);
    for (const auto& t : v.tabs) k.plate(t.r, t.label, t.selected ? PlateKind::gold : PlateKind::gray, t.hot, t.down, false, std::min(8.0f, t.r.h * 0.45f));
    if (!v.rows.empty()) {
        const float top = v.rows.front().minus.y - 3, bot = v.rows.back().minus.y + v.rows.back().minus.h + 3;
        k.paper({f.x + 10, top, f.w - 20, bot - top}, false);
    }
    for (const auto& r : v.rows) {
        const float cy = r.minus.y + r.minus.h / 2;
        if (r.cursor) k.round_fill({f.x + 14, r.minus.y + 1, f.w - 28, r.minus.h - 2}, 2, {233, 181, 59, 110});
        k.text_fit(Face::label, 10.5f, f.x + 22, cy - 6.5f, r.minus.x - f.x - 28, r.label, kInk);
        const SDL_FRect a{r.minus.x + 4, r.minus.y + 2, 18, r.minus.h - 4};
        const SDL_FRect b{r.plus.x + r.plus.w - 22, r.plus.y + 2, 18, r.plus.h - 4};
        k.plate(a, "<", PlateKind::gold, false, r.minus_down, false, 9);
        k.plate(b, ">", PlateKind::gold, false, r.plus_down, false, 9);
        k.text_fit(Face::hand, 12, (a.x + a.w + b.x) / 2, cy - 8, b.x - a.x - a.w - 8, r.value, kBlue, Align::center);
    }
    if (!v.find.empty()) k.text_fit(Face::label, 10, f.x + 16, f.y + f.h - 66, f.w - 32, v.find, kWhite);
    for (size_t i = 0; i < v.buttons.size(); ++i) {
        const ButtonView& b = v.buttons[i];
        k.plate(b.r, b.label, b.label == "OK" ? PlateKind::gold : PlateKind::gray, b.hot, b.down, false, std::min(11.0f, b.r.h * 0.42f));
    }
}

void draw_captured(Kit& k, const std::vector<ButtonView>& bs) {
    for (const auto& b : bs) k.plate(b.r, b.label, b.selected ? PlateKind::gold : PlateKind::gray, b.hot, false, b.disabled, std::min(8.0f, b.r.h * 0.5f));
}

}  // namespace gh::nd

namespace gh::nd {

namespace {
constexpr float kDialX[4] = {40, 98, 156, 213}, kDialY = 434, kDialR = 19;
constexpr SDL_FPoint kSnap{508, 434};
constexpr float kSnapR = 25;
constexpr SDL_FRect kStrip{552, 400, 290, 72};
}  // namespace

SDL_FRect photo_dial_rect(int i) { return {kDialX[i] - 27, kPhotoBarY + 6, 54, 82}; }

void layout_photo(PhotoView& v) {
    for (size_t i = 0; i < v.weather.size(); ++i) v.weather[i].r = {267 + float(i) * 46, 410, 42, 15};
    for (size_t i = 0; i < v.film.size(); ++i) v.film[i].r = {267 + float(i) * 46, 444, 42, 15};
    v.snap.r = {kSnap.x - kSnapR, kSnap.y - kSnapR, kSnapR * 2, kSnapR * 2};
}

void draw_photo(Kit& k, const PhotoView& v) {
    if (v.bar) {
        // viewfinder: thirds and corners
        const SDL_Color faint{255, 255, 255, 40}, corner{255, 255, 255, 200};
        for (int i = 1; i < 3; ++i) {
            k.fill({854.0f * float(i) / 3, 0, 0.6f, kPhotoBarY}, faint);
            k.fill({0, kPhotoBarY * float(i) / 3, 854, 0.6f}, faint);
        }
        const float x0 = 27, y0 = 26, x1 = 827, y1 = 378, L = 30;
        for (const auto& [cx, cy, sx, sy] : {std::tuple{x0, y0, 1.f, 1.f}, {x1, y0, -1.f, 1.f}, {x0, y1, 1.f, -1.f}, {x1, y1, -1.f, -1.f}}) {
            k.fill({sx > 0 ? cx : cx - L, cy - (sy > 0 ? 0 : 1.2f), L, 1.2f}, corner);
            k.fill({cx - (sx > 0 ? 0 : 1.2f), sy > 0 ? cy : cy - L, 1.2f, L}, corner);
        }
        // the tag
        const float tw = 74 + k.text_w(Face::label, 10, v.place + "  ·  " + v.day);
        const SDL_FRect tag{13, 11, tw, 22};
        k.round_fill(tag, 4, {20, 20, 20, 215});
        k.text(Face::plate, 11, tag.x + 8, tag.y + 4.5f, "PHOTO", kGold);
        k.text(Face::label, 10, tag.x + 66, tag.y + 5, v.place + "  ·  " + v.day, kWhite);
        // hints over the bar's right end
        const char* hints[2][5][2] = {{{"Click", "Snap"}, {"Right-drag", "Turn"}, {"Wheel", "Move in"}, {"Tab", "Hide bar"}, {"P / Esc", "Back"}},
                                      {{"A", "Snap"}, {"B", "Back"}, {"Y", "Hide bar"}, {"Stick", "Turn"}, {"", ""}}};
        float w = 0;
        for (const auto& h : hints[v.pad ? 1 : 0])
            if (*h[0]) w += k.text_w(Face::plate, 6.5f, h[0]) + 10 + 4 + k.text_w(Face::label, 9, h[1]) + 12;
        float x = 845 - w;
        for (const auto& h : hints[v.pad ? 1 : 0]) {
            if (!*h[0]) continue;
            const float kw = k.text_w(Face::plate, 6.5f, h[0]) + 10;
            k.round_fill({x - 3, 374, kw + 6 + k.text_w(Face::label, 9, h[1]) + 6, 14}, 7, {0, 0, 0, 110});
            k.round_fill({x, 375.5f, kw, 11}, 5, {226, 222, 214, 255});
            k.text(Face::plate, 6.5f, x + kw / 2, 377.1f, h[0], kInk, Align::center);
            k.text(Face::label, 9, x + kw + 4, 375.5f, h[1], kWhite);
            x += kw + 4 + k.text_w(Face::label, 9, h[1]) + 12;
        }
        // the bar
        const SDL_FRect bar{0, kPhotoBarY, 854, 480 - kPhotoBarY};
        k.steel(bar, 0);
        k.fill({0, kPhotoBarY, 854, 1.5f}, kGold);
        for (int i = 0; i < 4; ++i) {
            const PhotoDial& d = v.dials[i];
            const float cx = kDialX[i], cy = kDialY;
            const SDL_Color txt = d.disabled ? SDL_Color{120, 120, 120, 255} : kWhite;
            k.text(Face::label, 9, cx, kPhotoBarY + 9, d.value, txt, Align::center);
            k.disc(cx, cy, kDialR + 1.5f, {14, 14, 14, 255});
            k.disc(cx, cy, kDialR, {44, 42, 40, 255});
            k.ring(cx, cy, kDialR, 1.4f, d.disabled ? SDL_Color{90, 84, 70, 255} : SDL_Color{170, 132, 50, 255});
            for (int t = 0; t <= 10; ++t) {  // ticks over 270 degrees
                const float a = (-225.0f + 27.0f * float(t)) * 3.14159265f / 180.0f;
                const float r0 = kDialR - (t % 5 == 0 ? 5 : 3);
                k.line(cx + std::cos(a) * r0, cy + std::sin(a) * r0, cx + std::cos(a) * (kDialR - 1.5f), cy + std::sin(a) * (kDialR - 1.5f), 0.9f, {200, 196, 188, 200});
            }
            const float a = (-225.0f + 270.0f * std::clamp(d.frac, 0.0f, 1.0f)) * 3.14159265f / 180.0f;
            k.line(cx, cy, cx + std::cos(a) * (kDialR - 4), cy + std::sin(a) * (kDialR - 4), 2.2f, d.disabled ? SDL_Color{130, 120, 100, 255} : kGold);
            k.disc(cx, cy, 3.2f, {20, 20, 20, 255});
            k.disc(cx, cy, 2.2f, d.disabled ? SDL_Color{130, 120, 100, 255} : kGold);
            k.text(Face::plate, 7.5f, cx, cy + kDialR + 4, d.name, d.disabled ? SDL_Color{110, 106, 98, 255} : kGold, Align::center);
        }
        k.text(Face::label, 9, 267, 399, "Weather", kWhite);
        for (const auto& b : v.weather) k.plate(b.r, b.label, b.selected ? PlateKind::gold : PlateKind::gray, b.hot, b.down, b.disabled, 7);
        k.text(Face::label, 9, 267, 432, "Film", kWhite);
        for (const auto& b : v.film) k.plate(b.r, b.label, b.selected ? PlateKind::gold : PlateKind::gray, b.hot, b.down, false, 7);
        // SNAP
        k.disc(kSnap.x, kSnap.y, kSnapR + 2, {14, 14, 14, 255});
        k.ring(kSnap.x, kSnap.y, kSnapR, 3, kGold);
        k.disc(kSnap.x, kSnap.y, kSnapR - 5, v.snap.hot ? SDL_Color{230, 70, 58, 255} : SDL_Color{200, 46, 38, 255});
        k.text(Face::plate, 10, kSnap.x, kSnap.y - 6.5f, "SNAP", kCream, Align::center);
        // the film strip of saved shots
        k.text(Face::label, 8.5f, kStrip.x + 4, kPhotoBarY + 4, "Saved shots", kWhite);
        const SDL_FRect st{kStrip.x, kStrip.y + 10, kStrip.w, kStrip.h - 12};
        k.fill(st, {18, 18, 18, 255});
        for (float hx = st.x + 3; hx < st.x + st.w - 4; hx += 9) {
            k.fill({hx, st.y + 2, 4, 3}, {70, 66, 60, 255});
            k.fill({hx, st.y + st.h - 5, 4, 3}, {70, 66, 60, 255});
        }
        for (int i = 0; i < 4; ++i) {
            const SDL_FRect f{st.x + 4 + float(i) * 71.5f, st.y + 8, 67, st.h - 16};
            k.fill(f, {40, 40, 40, 255});
            if (size_t(i) < v.shots.size()) k.image(v.shots[size_t(i)], f);
            if (i == 0 && !v.shots.empty()) k.frame({f.x - 1, f.y - 1, f.w + 2, f.h + 2}, kGold, 1.2f);
        }
    }
    if (v.flash) k.fill({0, 0, 854, 480}, {255, 255, 255, 200});
}

std::string photo_hit(const PhotoView& v, SDL_FPoint c) {
    if (!v.bar) return {};
    for (int i = 0; i < 4; ++i)
        if (in_r(photo_dial_rect(i), c)) return v.dials[i].disabled ? "-" : std::string("dial:") + char('0' + i) + (c.x < kDialX[i] ? ":-" : ":+");
    for (size_t i = 0; i < v.weather.size(); ++i)
        if (in_r(v.weather[i].r, c)) return v.weather[i].disabled ? "-" : "weather:" + std::to_string(i);
    for (size_t i = 0; i < v.film.size(); ++i)
        if (in_r(v.film[i].r, c)) return "film:" + std::to_string(i);
    const float dx = c.x - kSnap.x, dy = c.y - kSnap.y;
    if (dx * dx + dy * dy <= kSnapR * kSnapR) return "snap";
    return c.y >= kPhotoBarY ? "-" : "";
}

}  // namespace gh::nd
