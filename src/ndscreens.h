// New Design screens (Enhanced, Layout: New Design): the pieces each screen draws with the kit (ndkit.h) around the
// game's own drawing, from plain data that main.cpp fills in. Back layer = before the 3D view (frames, cards, tray,
// slots, the places rail); front layer = after the view and its overlays (tabs and tool badges sit on the view).
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <utility>
#include <vector>

#include "ndkit.h"
#include "ndlayout.h"

namespace gh::nd {

struct ButtonView {
    std::string id, label, icon;
    SDL_FRect r{};       // canvas
    bool hot = false, down = false, disabled = false, selected = false;
};

struct TopBarView {
    std::string mechanic, date, place;
    float cash = 0;
    bool show_cash = true;
};

struct WorkOrderView {
    bool job = false;          // on a job (else: no job, GET A JOB)
    std::string fee;           // "$350"
    std::string request;       // the customer's words (first lines shown)
    std::string who, car, due; // name, the vehicle, "due in 40 min"
    std::vector<std::pair<std::string, bool>> steps;  // extras/rules as check lines
    SDL_Texture* face = nullptr;  // the customer's picture (owned by Draw2D)
    bool button_hot = false;
};

struct ConditionView {
    bool car = false;
    std::string name;
    std::vector<std::pair<std::string, float>> rows;  // Engine 0..1 ...
    std::string worth, extra;  // "Worth $2,554", "Dyno 226 hp"
    bool show_on = false, show_hot = false, show_disabled = false;
    bool log = false, log_hot = false;  // the LOG plate: the vehicle's logbook (not for job cars)
};

struct TodayView {
    std::string title = "Today";
    std::vector<std::string> lines;
};

struct WorkshopView {
    TopBarView top;
    WorkOrderView order;
    ConditionView cond;
    TodayView today;
    std::vector<ButtonView> tabs, badges, rail;
    std::vector<ButtonView> plates;  // bay plates; icon = the bay's state (working, done, late) or news (a gold dot)
    WorkshopPlan plan;
    bool rail_open = false, edge_hot = false;
    std::string bin_title = "Parts Bin";
    int sell_count = 0, store_used = -1, store_spots = 0;
    std::string store_price;  // the StoreRoom not bought yet: its price under STORE
    std::string slot_hot;     // repair, scrap, sell, store: a dragged part is over it
    std::string hint;         // the one-line hint on the view (what a dragged part will do)
};

// Hit areas of the New Design's own controls (canvas): what a click there does (action names main.cpp knows).
struct NdHit {
    SDL_FRect r{};
    std::string action;  // "rail", "getjob", "condition", "map"
};

// The Car Lot in the New Design
struct LotCarCard {
    std::string name, price;  // "1970 Torino", "$3,200"
    float cond = 0;           // 0..1
    bool selected = false, hot = false, for_sale = false, buyer = false;
};
struct SaleCard {
    std::string title;        // FOR SALE / ON THE LOT / BUYER WAITING
    std::string name, price, sub1, sub2;
    bool red = false;         // the red edge of a car for sale
};
struct LotView {
    TopBarView top;
    SaleCard sale;
    ConditionView cond;
    TodayView info;
    std::vector<ButtonView> badges, plates;
    std::string space;        // "SPACE 3 OF 8"
    LotPlan plan;
    bool prev_hot = false, next_hot = false, arrows = true;
    std::vector<LotCarCard> cars;  // this page of the strip
    int first = 0, total = 0, room = 0;
    bool page_left = false, page_right = false;
    std::string slot_hot;     // workshop, auction
    bool empty = false;
    bool yard = false;        // the Truck Yard: Your Rigs (one card per bay), the overview when no bay is picked
};
void draw_lot_back(Kit& k, const LotView& v);
void draw_lot_front(Kit& k, const LotView& v);
std::vector<NdHit> lot_hits(const LotView& v);  // "car:<i>" (index in the whole lot), "page-", "page+", "auction"

// The JunkYard in the New Design
struct YardTagView {
    bool ok = false;
    std::string tag, name, cond, fits, price, new_price, extra;  // "YARD TAG  ROW B", "Hood", "fair", ...
};
struct YardView {
    TopBarView top;
    YardTagView tag;
    TodayView board;
    YardPlan plan;
    std::vector<ButtonView> areas;
    bool prev_hot = false, next_hot = false, arrows = true, workshop_hot = false;
    std::string head;  // the line at the view's top left (the wreck/area), under the area plates
};
void draw_yard_back(Kit& k, const YardView& v);
void draw_yard_front(Kit& k, const YardView& v);

// The Auction in the New Design
struct AucCard {
    std::string name, sub;    // "1972 Torino", "next" / "est. $2,600"
    bool now = false;         // on the block now
};
struct AucView {
    TopBarView top;
    AucPlan plan;
    std::string head;         // the view's plate: "ON THE BLOCK  ·  FORD ESCORT"
    std::string note;         // what happened to the last car
    std::string card_title;   // CURRENT BID / NO BIDS YET / SOLD
    std::string amount;       // "$2,555" (empty: none)
    std::string line1, line2; // "Asking $2,725", "Your bid $2,555"
    std::string call;         // "Going once..."
    float time_left = -1;     // 0..1, <0 no clock
    bool mine = false;        // the high bid is the player's
    std::string block_title;  // ON THE BLOCK / YOUR CAR
    std::vector<std::pair<std::string, std::string>> block_rows;  // label, value
    std::string block_name;
    ButtonView bid;
    std::vector<ButtonView> badges;
    std::vector<AucCard> coming;  // the tray
    std::string tray_title = "Coming Up";
    std::string tray_empty;
    bool workshop_hot = false;
};
void draw_auction_back(Kit& k, const AucView& v);
void draw_auction_front(Kit& k, const AucView& v);
std::vector<NdHit> auction_hits(const AucView& v);  // "inspect"

// The Catalog in the New Design: the classic book drawn in the view (clipped there), cards round it
struct CatView {
    TopBarView top;
    CatPlan plan;
    std::string car, section, page, find;  // the order card
    ConditionView cond;
    TodayView board;
    std::vector<AucCard> wish;             // wishlist parts of this car (the tray)
    int wish_more = 0;                     // starred parts of other models
    bool workshop_hot = false;
};
void draw_catalog_back(Kit& k, const CatView& v);
void draw_catalog_front(Kit& k, const CatView& v);

// A pop-up box in the New Design (the game's Dialog, drawn on its own places so clicks stay the same)
struct DialogView {
    SDL_FRect frame{};               // canvas
    std::string title, text, caption, difficulty, fee, typed;
    bool job = false, input = false;
    SDL_Texture* face = nullptr;
    std::vector<ButtonView> buttons; // canvas rects
    SDL_FRect skip{};                // "Don't ask again" (w 0: none)
    bool skip_on = false;
    int look = 0;                    // job box look (1-5, pick page); 0 = the old paper bubble
    float text_size = 0;             // job box words (0: the look's own size); Settings Job Box Text
    float scroll = 0;                // job box words scrolled by this much (canvas units, smooth)
    float scroll_max = 0;            // set by layout_job: how far the words can scroll (0: they all fit)
    SDL_FRect words{};               // set by layout_job: where the words show (the wheel scrolls over the box)
};
void draw_dialog(Kit& k, const DialogView& v);
// The job box's own compact layouts: sets v.frame and the button rects (canvas) for v.look 1-5.
void layout_job(Kit& k, DialogView& v, float canvas_w, size_t buttons, std::vector<SDL_FRect>& rects);
// The Settings panel in the New Design (the menu's own places: tabs, rows with < value >, Reset, OK)
struct SettingsRowView { std::string label, value; SDL_FRect minus{}, plus{}; bool cursor = false, minus_down = false, plus_down = false; };
struct SettingsView {
    SDL_FRect frame{};
    std::vector<ButtonView> tabs;
    std::vector<SettingsRowView> rows;
    std::string find;             // the search line
    std::vector<ButtonView> buttons;  // Reset, OK
};
void draw_settings(Kit& k, const SettingsView& v);
// The Esc menu in the New Design: a steel panel, PAUSED, the buttons as plates (the menu's own places)
// The right-click menu on a Parts Bin part (menus mock): a steel card, the part's name, one row per thing to do.
struct PartMenuRow {
    std::string id, label;
    std::string key;  // its key letter, shown at the row's right end

    SDL_FRect r{};
    bool hot = false, disabled = false;
};
struct PartMenuView {
    SDL_FRect r{};
    std::string title;
    std::vector<PartMenuRow> rows;
};
// Places the card at the pointer (kept on the canvas) and the rows inside it.
void layout_part_menu(PartMenuView& v, SDL_FPoint at);
void draw_part_menu(Kit& k, const PartMenuView& v);
std::string part_menu_hit(const PartMenuView& v, SDL_FPoint c);  // a row's id, "" outside the card, "-" on the card but no row

// Sign-in (part 5): time cards in a rack, the selected mechanic's shop, PUNCH IN; the red board with the clock.
struct TimeCardView {
    int slot = -1;
    bool empty = false;  // the NEW MECHANIC card
    std::string name, skill, time, cars, cash;
    bool selected = false, hot = false, gold = false, sandbox = false, sandbox_hot = false;
    SDL_FRect r{}, sandbox_r{};
};
struct SignInView {
    std::vector<TimeCardView> cards;
    std::string shop_title;
    std::vector<std::string> shop_lines;
    ButtonView punch, del, cont;
    std::vector<ButtonView> side;  // SETTINGS, SHOP MANUAL, EDITORS, CREDITS, QUIT (id = the button's action)
    ButtonView overhauled, classic;
    float hours = 0;  // the clock: hours since midnight (fraction)
    std::string footer;
};
void layout_signin(SignInView& v);
void draw_signin(Kit& k, const SignInView& v);
// "card:N", "new:N", "sandbox:N", "punch", "delete", "continue", "overhauled", "classic", a side button's id, "" nothing
std::string signin_hit(const SignInView& v, SDL_FPoint c);

// The Lot List as a clipboard (part 5): a row per lot car, GO TO by clicking it, the bigger lot, CLOSE.
struct LotListRowView {
    int index = 0;  // in the lot
    std::string name, status;
    int condition = 0, worth = 0;
    bool current = false, hot = false;
    SDL_FRect r{};
};
struct LotListView {
    std::vector<LotListRowView> rows;  // the ones shown
    std::string spaces;                // "8 of 12 spaces"
    ButtonView buy, close, up, down;   // buy.label empty: no more spaces to buy
};
constexpr int kLotListShown = 10;
void layout_lot_list(LotListView& v);
void draw_lot_list(Kit& k, const LotListView& v);
std::string lot_list_hit(const LotListView& v, SDL_FPoint c);  // "row:N", "buy", "close", "up", "down", "-" (the board), "" outside

// Paper tags (news) that slide in on the right edge: the place, its icon, one line. slide 0 = out, 1 = fully in.
struct TagView {
    std::string place, icon, line;
    float slide = 1;
};
void draw_tags(Kit& k, const std::vector<TagView>& tags);

// Message history (gap check C7): every box and tag of this session, newest first. Opened from the Today board.
struct HistoryRow {
    std::string when, title, text;
};
struct HistoryView {
    std::vector<HistoryRow> rows;
    int first = 0;  // the top row shown
    ButtonView up, down, close;
};
constexpr SDL_FRect kHistoryFrame{167, 52, 520, 392};
constexpr int kHistoryRows = 6;
void layout_history(HistoryView& v);
void draw_history(Kit& k, const HistoryView& v);

// The Shop Manual as a ring binder (640 book units + dx): blue cover, two paper pages, rings down the middle.
void draw_binder(Kit& k, float dx);

// Records, Saves, Changes, Keys: the steel panel with its title and a paper body; the page's own words go on top.
void draw_menu_panel(Kit& k, SDL_FRect frame, const std::string& title);

void draw_pause(Kit& k, SDL_FRect frame, const std::vector<ButtonView>& buttons);

// Card buttons the old screen code draws, as plates (canvas rects)
void draw_captured(Kit& k, const std::vector<ButtonView>& b);

void draw_condition(Kit& k, const ConditionView& c, SDL_FRect r, bool show_button);
void draw_board(Kit& k, const TodayView& t, SDL_FRect r);
void draw_top_bar(Kit& k, const TopBarView& t);
void draw_workshop_back(Kit& k, const WorkshopView& v);
void draw_workshop_front(Kit& k, const WorkshopView& v);
std::vector<NdHit> workshop_hits(const WorkshopView& v);

// Photo mode (New Design): the view over the whole canvas, a camera bar along the bottom (dials, weather and film
// plates, SNAP, the newest saved shots), a tag top left and viewfinder corners. Hidden with Tab.
struct PhotoDial {
    std::string name, value;
    float frac = 0;  // needle 0..1
    bool disabled = false;
};
struct PhotoView {
    std::string place, day;
    PhotoDial dials[4];
    std::vector<ButtonView> weather, film;  // selected = on; disabled weather off indoors
    ButtonView snap;
    std::vector<SDL_Texture*> shots;  // newest first, up to 4
    bool bar = true, pad = false, flash = false;
};
constexpr float kPhotoBarY = 392;
void layout_photo(PhotoView& v);
void draw_photo(Kit& k, const PhotoView& v);
// "dial:N:-" / "dial:N:+", "weather:N", "film:N", "snap", "-" (on the bar), or "" (the view)
std::string photo_hit(const PhotoView& v, SDL_FPoint c);
SDL_FRect photo_dial_rect(int i);

}  // namespace gh::nd
