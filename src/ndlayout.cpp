#include "ndlayout.h"

#include <algorithm>

namespace gh::nd {

namespace {

SDL_FRect scaled(SDL_FRect from, float x, float y, float k) { return {x, y, from.w * k, from.h * k}; }

}  // namespace

Badge badge_at(int i, const std::string& id) {
    Badge b;
    b.id = id;
    b.r = 17;
    b.cx = kView.x + 37 + float(i) * 66;
    b.cy = kView.y + kView.h - 44;
    b.hit = {b.cx - 30, b.cy - b.r - 3, 60, 2 * b.r + 22};
    return b;
}

WorkshopPlan workshop_plan(const WorkshopState& st) {
    WorkshopPlan p;
    auto& mv = p.moves.wide;
    p.moves.strict = true;
    auto move = [&](SDL_FRect from, SDL_FRect to) { mv.push_back({from, to}); };

    // tool badges first (their 640 rects sit beside the view, nothing else overlaps them)
    for (size_t i = 0; i < st.tools.size() && i < st.tool_rects.size(); ++i) {
        p.badges.push_back(badge_at(int(i), st.tools[i]));
        move(st.tool_rects[i], p.badges.back().hit);
    }
    // bay plates on a row under the tabs, ASSEMBLED smaller at the view's top right
    for (size_t i = 0; i < st.plates.size(); ++i) {
        const SDL_FRect to{kView.x + 6 + float(i) * 50, kView.y + 29, 46, 15};
        p.plates.push_back(to);
        move(st.plates[i], to);
    }
    move(kAssembled640, {kView.x + kView.w - 80, kView.y + 6, 74, 17.7f});
    if (!p.badges.empty()) {
        const Badge& last = p.badges.back();
        p.badge_panel = {kView.x + 4, last.cy - last.r - 9, last.cx + 33 - kView.x - 4, 2 * last.r + 33};
    }
    // the tray: slots from the right edge leftward (SELL PILE, SCRAP, REPAIR, STORE), the parts left of them

    float x = kW - 5 - kSlotW;
    auto next_slot = [&]() { SDL_FRect r{x, kSlotY, kSlotW, kSlotH}; x -= kSlotW + kSlotGap; return r; };
    if (st.sell) p.slot_sell = next_slot();
    p.slot_scrap = next_slot();
    p.slot_repair = next_slot();
    if (st.store) p.slot_store = next_slot();
    move({412, 370, 93, 50}, p.slot_repair);   // main.cpp repair_rect
    move({412, 425, 93, 50}, p.slot_scrap);    // scrap_rect
    move(kStoreSlot640, st.store ? p.slot_store : kGone);
    move(kSellSlot640, st.sell ? p.slot_sell : kGone);
    const float cells_r = x + kSlotW - 8;  // right end of the tray box
    p.bin_up = {cells_r - 20, kSlotY + 16, 18, 40};
    p.bin_down = {cells_r - 20, kSlotY + 60, 18, 40};
    move({389, 370, 22, 33}, p.bin_up);
    move({389, 442, 22, 33}, p.bin_down);
    p.cells = {kTray.x + 8, kSlotY + 16, p.bin_up.x - 6 - kTray.x - 8, kSlotH - 18};
    move({5, 370, 380, 105}, p.cells);  // the Parts Bin (wideplans.h kWorkshopBin)
    move({205, 358, 100, 11}, {p.bin_up.x - 120, kSlotY + 2, 100, 11});  // Sort: (sort_rect)
    // the tabs along the top of the view, the view, the places rail
    const float kt = 0.62f;
    move({0, 42, 640, 40}, scaled({0, 42, 640, 40}, kView.x + 4, kView.y + 4, kt));
    const SDL_FRect v640{float(kWorkshopView640.x), float(kWorkshopView640.y), float(kWorkshopView640.w), float(kWorkshopView640.h)};
    move(v640, kView);
    // the places rail: each visible place button gets a plate, a little gap between jobs and travel
    {
        const float h = 28, gap = 6;
        float y = kRail.y + 8;
        for (size_t i = 0; i < st.rail.size(); ++i) {
            if (int(i) == st.rail_gap) y += 10;
            const SDL_FRect to{kRail.x + 4, y, kRail.w - 8, h};
            p.rail.push_back(to);
            move(st.rail[i], st.rail_open ? to : kGone);
            y += h + gap;
        }
    }
    move({520, 88, 120, 392}, kGone);  // the rest of the old side column (Show Condition is on the condition card)
    // the old top bar, the Fold Away tab and the rest of the 640 screen are not used
    move({0, 0, 640, 42}, kGone);
    return p;
}

LotPlan lot_plan(const LotState& st) {
    LotPlan p;
    auto& mv = p.moves.wide;
    p.moves.strict = true;
    auto move = [&](SDL_FRect from, SDL_FRect to) { mv.push_back({from, to}); };
    for (size_t i = 0; i < st.badge_ids.size() && i < st.badge_rects.size(); ++i) {
        Badge b = badge_at(int(i), st.badge_ids[i]);
        move(st.badge_rects[i], b.hit);
        p.badges.push_back(b);
    }
    if (!p.badges.empty()) {
        const Badge& last = p.badges.back();
        p.badge_panel = {kView.x + 4, last.cy - last.r - 9, last.cx + 33 - kView.x - 4, 2 * last.r + 33};
    }
    p.prev = {kView.x + 6, kView.y + kView.h / 2 - 22, 22, 44};
    p.next = {kView.x + kView.w - 28, kView.y + kView.h / 2 - 22, 22, 44};
    move(st.prev, p.prev);
    move(st.next, p.next);
    float x = kView.x + 96;  // after the SPACE n OF m plate
    for (const auto& r : st.plates) {
        const SDL_FRect to{x, kView.y + 6, std::max(70.0f, r.w * 0.9f), 16};
        p.plates.push_back(to);
        move(r, to);
        x += to.w + 6;
    }
    // the tray: the lot strip, then WORKSHOP and AUCTION slots at the right
    float sx = kW - 5 - kSlotW;
    p.slot_auction = {sx, kSlotY, kSlotW, kSlotH};
    sx -= kSlotW + kSlotGap;
    p.slot_workshop = {sx, kSlotY, kSlotW, kSlotH};
    move(st.back, p.slot_workshop);
    const float right = sx - 8;
    p.strip_left = {kTray.x + 6, kSlotY + 30, 16, 44};
    p.strip_right = {right - 20, kSlotY + 30, 16, 44};
    p.strip = {p.strip_left.x + p.strip_left.w + 4, kSlotY + 14, p.strip_right.x - 4 - (p.strip_left.x + p.strip_left.w + 4), kSlotH - 14};
    const SDL_FRect v640{float(kPlaceView640.x), float(kPlaceView640.y), float(kPlaceView640.w), float(kPlaceView640.h)};
    move(v640, kView);
    // the rest of the old screen (the title line, the four boxes, the sides) is not used
    move({0, 0, 640, 92}, kGone);
    move({0, 381, 640, 99}, kGone);
    move({0, 92, 40, 289}, kGone);
    move({600, 92, 40, 289}, kGone);
    return p;
}

YardPlan yard_plan(const YardState& st) {
    YardPlan p;
    auto& mv = p.moves.wide;
    p.moves.strict = true;
    auto move = [&](SDL_FRect from, SDL_FRect to) { mv.push_back({from, to}); };
    p.prev = {kView.x + 6, kView.y + kView.h / 2 - 22, 22, 44};
    p.next = {kView.x + kView.w - 28, kView.y + kView.h / 2 - 22, 22, 44};
    move(st.prev, p.prev);
    move(st.next, p.next);
    float x = kView.x + 6;
    for (const auto& r : st.areas) {
        const SDL_FRect to{x, kView.y + 6, 92, 16};
        p.areas.push_back(to);
        move(r, to);
        x += to.w + 6;
    }
    p.slot_workshop = {kW - 5 - kSlotW, kSlotY, kSlotW, kSlotH};
    move(st.back, p.slot_workshop);
    const float right = p.slot_workshop.x - 8;
    p.bin_up = {right - 20, kSlotY + 16, 18, 40};
    p.bin_down = {right - 20, kSlotY + 60, 18, 40};
    move(st.bin_up, p.bin_up);
    move(st.bin_down, p.bin_down);
    p.cells = {kTray.x + 8, kSlotY + 16, p.bin_up.x - 6 - kTray.x - 8, kSlotH - 18};
    move(st.bin, p.cells);
    const SDL_FRect v640{float(kPlaceView640.x), float(kPlaceView640.y), float(kPlaceView640.w), float(kPlaceView640.h)};
    move(v640, kView);
    move({0, 0, 640, 92}, kGone);
    move({0, 381, 640, 99}, kGone);
    move({0, 92, 40, 289}, kGone);
    move({600, 92, 40, 289}, kGone);
    return p;
}

AucPlan auction_plan(const AucState& st) {
    AucPlan p;
    auto& mv = p.moves.wide;
    p.moves.strict = true;
    auto move = [&](SDL_FRect from, SDL_FRect to) { mv.push_back({from, to}); };
    int n = 0;
    if (st.inspect) p.badges.push_back(badge_at(n++, "inspect"));
    if (st.skip.w > 0) {
        p.badges.push_back(badge_at(n++, "skip_car"));
        move(st.skip, p.badges.back().hit);
    }
    if (!p.badges.empty()) {
        const Badge& last = p.badges.back();
        p.badge_panel = {kView.x + 4, last.cy - last.r - 9, last.cx + 33 - kView.x - 4, 2 * last.r + 33};
    }
    p.bid = {kBidCard.x, kBidCard.y + kBidCard.h + 6, kBidCard.w, 30};
    if (st.bid.w > 0) move(st.bid, p.bid);
    p.slot_workshop = {kW - 5 - kSlotW, kSlotY, kSlotW, kSlotH};
    move(st.back, p.slot_workshop);
    p.strip = {kTray.x + 8, kSlotY + 14, p.slot_workshop.x - 14 - kTray.x - 8, kSlotH - 16};
    // the stage view and the painted hall with its chairs under it, at one scale, cut to the design view's shape
    const SDL_FRect h = st.hall;
    const SDL_FRect from{h.x, h.y, h.w, h.w * kView.h / kView.w};
    move(from, kView);
    move({0, 0, 640, from.y}, kGone);
    move({0, from.y + from.h, 640, 480 - from.y - from.h}, kGone);
    move({0, from.y, from.x, from.h}, kGone);
    move({from.x + from.w, from.y, 640 - from.x - from.w, from.h}, kGone);
    return p;
}

CatPlan catalog_plan(SDL_FRect back640) {
    CatPlan p;
    auto& mv = p.moves.wide;
    p.moves.strict = true;
    auto move = [&](SDL_FRect from, SDL_FRect to) { mv.push_back({from, to}); };
    p.slot_workshop = {kW - 5 - kSlotW, kSlotY, kSlotW, kSlotH};
    move(back640, p.slot_workshop);
    const SDL_FRect f = kCatalogBook640;
    const float k = std::min((kView.w - 8) / f.w, (kView.h - 4) / f.h);
    p.book = {kView.x + (kView.w - f.w * k) / 2, kView.y + (kView.h - f.h * k) / 2, f.w * k, f.h * k};
    move(f, p.book);
    move({0, 0, 640, f.y}, kGone);
    move({0, f.y + f.h, 640, 480 - f.y - f.h}, kGone);
    move({0, f.y, f.x, f.h}, kGone);
    move({f.x + f.w, f.y, 640 - f.x - f.w, f.h}, kGone);
    p.strip = {kTray.x + 8, kSlotY + 14, p.slot_workshop.x - 14 - kTray.x - 8, kSlotH - 16};
    return p;
}

}  // namespace gh::nd
