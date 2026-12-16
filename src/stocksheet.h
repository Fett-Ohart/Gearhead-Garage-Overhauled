// Enhanced StoreRoom stock sheet (K1/K2/K3): the clipboard that lists what is on the StoreRoom shelves. Opened from
// the clipboard on the Workshop wall, the STORE square or the Y key (also at the JunkYard, Catalog and Auction, K6).
// Layout only (640x480 units, a pop-up in the middle); main.cpp fills the rows and draws it.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace gh {

struct StockRow {
    size_t index = 0;      // into Mechanic::store
    std::string name;      // part name
    std::string model;     // "1967 Ford Mustang" (short)
    int car_id = -1;
    int condition = 0;     // 0..100
    int worth = 0;         // dollars
    int tab = 0;           // 1 engine, 2 body, 3 running gear
    bool mine = false;     // fits one of the player's own vehicles
    bool here = false;     // fits the vehicle on the workshop floor
    bool keep = false;     // keep-safe (pin or keep?)
    bool big = false;      // needs a low shelf
    std::string note;      // Wishlist tab: where a starred part turned up ("" not found yet)
};

// Tabs along the top of the sheet: All, Engine, Body, Running Gear, Fits My Cars, Wishlist, Notes.
enum class StockTab { all, engine, body, running, mine, wish, notes };
constexpr int kStockTabs = 7;
const char* stock_tab_name(int i);

constexpr int kStockRows = 9;       // rows shown at once; the wheel scrolls the rest
constexpr float kStockRowH = 18;

SDL_FRect stock_board();            // the clipboard (brown board)
SDL_FRect stock_paper();            // the sheet on it
SDL_FRect stock_tab_rect(int i);    // tab i along the top of the sheet
SDL_FRect stock_row_rect(int i);    // row i on screen
SDL_FRect stock_card();             // the part card under the rows (the picked row)
// Buttons on the part card and along the footer.
enum class StockBtn { take, repair, scrap, pile, keep, buy, low_minus, low_plus, clean, close, walk, plan, spares, sort, count };
SDL_FRect stock_btn_rect(StockBtn b);
// D3: the sort orders the Sort plate cycles through (0 = by vehicle, the vehicle on the floor first).
constexpr int kStockSorts = 5;
const char* stock_sort_name(int i);
// Vehicle tabs on the right edge (K3): one per project shelf, at most kStockProjects.
constexpr int kStockProjects = 6;
SDL_FRect stock_project_rect(int i);

// What is under a point: a row (>= 0, scroll counted in), or one of these.
constexpr int kStockNone = -1, kStockOutside = -2;
struct StockHit {
    int row = kStockNone;        // row index (in the filtered list) or kStockNone / kStockOutside
    int tab = -1;                // a top tab
    int project = -1;            // a vehicle tab
    int btn = -1;                // a StockBtn
};
StockHit stock_at(int rows, int scroll, float x, float y, int projects);
int stock_max_scroll(int rows);

}  // namespace gh
