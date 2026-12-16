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

}  // namespace gh::nd
