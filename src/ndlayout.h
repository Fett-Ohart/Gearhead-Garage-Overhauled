// The New Design's layouts (Enhanced, Settings "Layout: New Design"): where each screen's pieces go on the 854x480
// design canvas (the Workbench, R1, as Fett approved it on the screens page). The game's screen code keeps drawing and
// hit-testing in its 640x480 places; a layout here moves those places (layout.h SkinScreen moves) into the new design,
// and the New Design's own pieces (ndkit.h) are drawn around them. Places the new design doesn't use go off screen.
// Everything here is plain geometry, so tests can check it.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "layout.h"

namespace gh::nd {

constexpr float kW = 854, kH = 480;  // the design canvas (16:9)
constexpr SDL_FRect kGone{-4000, -4000, 10, 10};  // where unused places go

// The Workbench frame shared by the Workshop, Car Lot, JunkYard, Auction and Catalog
constexpr SDL_FRect kTopBar{0, 0, kW, 32};
constexpr SDL_FRect kViewFrame{4, 36, 614, 321};
constexpr SDL_FRect kView{8, 40, 606, 313};        // the 3D view (the Workshop's 640 view is made the same shape)
constexpr SDL_FRect kRightCol{623, 36, 226, 321};  // the cards column right of the view
constexpr SDL_FRect kTray{4, 361, 668, 115};       // the Parts Bin tray (and the other screens' trays)
constexpr SDL_FRect kEdgeTab{846, 196, 8, 76};     // the gold tab on the right edge: the places rail
constexpr SDL_FRect kRail{742, 40, 102, 314.5f};   // the places rail, slid out over the cards
constexpr float kSlotW = 52, kSlotGap = 4, kSlotY = 374, kSlotH = 101;
constexpr SDL_FRect kWorkOrder{626, 40, 222, 104};
constexpr SDL_FRect kCondition{626, 150, 222, 112};
constexpr SDL_FRect kToday{626, 268, 222, 88};

// The Workshop's 640 places in the New Design: the 3D view is made as wide as the design's (380 x 196, the
// design's shape) so everything drawn inside it keeps its shape, only bigger.
constexpr SDL_Rect kWorkshopView640{5, 85, 380, 196};
// New Design only drop squares (off the 640 screen, moved into the tray slots): STORE and SELL PILE.
constexpr SDL_FRect kStoreSlot640{700, 372, 46, 101};
constexpr SDL_FRect kSellSlot640{760, 372, 46, 101};
constexpr SDL_FRect kAssembled640{293, 85, 92, 22};  // ASSEMBLED, the view's top right (main.cpp)

struct Badge {
    std::string id;     // the screen button (impact_wrench, camera...) or a New Design action ("dyno")
    float cx = 0, cy = 0, r = 17;
    SDL_FRect hit{};     // canvas rectangle that clicks it (the badge and its name)
};

struct WorkshopState {
    std::vector<std::string> tools;  // visible tool buttons, left to right (their 640 rects come with them)
    std::vector<SDL_FRect> tool_rects;  // each tool's 640 rect
    bool rail_open = false;
    std::vector<SDL_FRect> rail;  // the visible place buttons' 640 rects, top to bottom (gap before index rail_gap)
    int rail_gap = -1;
    bool store = false;  // the StoreRoom's STORE slot is shown
    bool sell = true;    // the SELL PILE slot is shown
    std::vector<SDL_FRect> plates;  // shop growth's bay plates (BAY 1.., PLANS, CREW, LIFT, OFFICE), their 640 rects
};

struct WorkshopPlan {
    SkinScreen moves;
    std::vector<Badge> badges;
    SDL_FRect badge_panel{};
    SDL_FRect cells{};                 // where the Parts Bin's parts show (canvas)
    SDL_FRect slot_store{}, slot_repair{}, slot_scrap{}, slot_sell{};  // empty w = not shown
    SDL_FRect bin_up{}, bin_down{};
    std::vector<SDL_FRect> plates;     // where the bay plates show (canvas), under the tabs
    std::vector<SDL_FRect> rail;       // where the place buttons show when the rail is out (canvas)
};

// The 640 view of the Workshop in the New Design (the bin and tools are unchanged; see kWorkshopView640).
WorkshopPlan workshop_plan(const WorkshopState& st);

// The Car Lot (and later the other places): the 640 view is made the design's shape and moved over kView; the
// lot's buttons become badges (Photo, For Sale, Lot List, Hitch) and plates (Truck Yard, Showroom) on the view.
constexpr SDL_Rect kPlaceView640{40, 92, 560, 289};
struct LotState {
    SDL_FRect prev{}, next{}, back{};           // the arrows and Go Back To Workshop (640)
    std::vector<std::string> badge_ids;         // shown badges, left to right
    std::vector<SDL_FRect> badge_rects;         // their 640 rects
    std::vector<SDL_FRect> plates;              // view-top plates (Truck Yard, Showroom, Put On Show), 640
};
struct LotPlan {
    SkinScreen moves;
    std::vector<Badge> badges;
    SDL_FRect badge_panel{};
    SDL_FRect prev{}, next{};                   // the arrows on the view's sides (canvas)
    std::vector<SDL_FRect> plates;              // canvas
    SDL_FRect strip{};                          // the lot strip in the tray
    SDL_FRect strip_left{}, strip_right{};      // its page arrows
    SDL_FRect slot_workshop{}, slot_auction{};
};
LotPlan lot_plan(const LotState& st);
constexpr int kLotStripCards = 6;               // lot cars shown in the tray at once

// The JunkYard: the view like the lot's, the area signs as plates on the view, the Purchase Bin in the tray.
struct YardState {
    SDL_FRect prev{}, next{}, back{}, bin_up{}, bin_down{}, bin{};  // 640
    std::vector<SDL_FRect> areas;                                  // the area signs (640)
};
struct YardPlan {
    SkinScreen moves;
    SDL_FRect prev{}, next{};
    std::vector<SDL_FRect> areas;   // canvas
    SDL_FRect cells{}, bin_up{}, bin_down{}, slot_workshop{};
};
YardPlan yard_plan(const YardState& st);

// The Auction: the hall in the view, Inspect and Skip Car as badges on it, the bid card and BID plate on the right,
// the cars coming up as cards in the tray, WORKSHOP in its slot.
struct AucState {
    SDL_FRect back{}, bid{}, skip{};  // 640 (empty w: hidden)
    SDL_FRect hall{};                 // the auction's own 3D view (640): it and the hall under it fill the design's view
    bool inspect = false;             // Inspect shows (a New Design badge, not a screen button)
};
struct AucPlan {
    SkinScreen moves;
    std::vector<Badge> badges;        // "inspect", "skip_car"
    SDL_FRect badge_panel{};
    SDL_FRect bid{};                  // the BID plate under the bid card (canvas)
    SDL_FRect slot_workshop{};
    SDL_FRect strip{};                // the Coming Up cards in the tray
};
AucPlan auction_plan(const AucState& st);
constexpr int kAucStripCards = 5;
// The Catalog: the book (its 640 place, tabs and Find strip) at one scale in the view, on the desk.
struct CatPlan {
    SkinScreen moves;
    SDL_FRect book{};                 // where the book shows (canvas)
    SDL_FRect slot_workshop{};
    SDL_FRect strip{};                // the wishlist cards in the tray
};
constexpr SDL_FRect kCatalogBook640{12, 86, 624, 386};
CatPlan catalog_plan(SDL_FRect back640);
constexpr SDL_FRect kBidCard{626, 40, 222, 150};
constexpr SDL_FRect kBlockCard{626, 232, 222, 124};

// Where a tool badge sits: i of n along the bottom left of the view.
Badge badge_at(int i, const std::string& id);

}  // namespace gh::nd
