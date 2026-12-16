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

void draw_top_bar(Kit& k, const TopBarView& t);
void draw_workshop_back(Kit& k, const WorkshopView& v);
void draw_workshop_front(Kit& k, const WorkshopView& v);
std::vector<NdHit> workshop_hits(const WorkshopView& v);

}  // namespace gh::nd
