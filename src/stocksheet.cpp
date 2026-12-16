#include "stocksheet.h"

#include <algorithm>

namespace gh {

namespace {
constexpr float kTabX = 84, kTabY = 76, kTabH = 16;
constexpr float kTabW[kStockTabs] = {34, 52, 42, 86, 86, 60, 48};
constexpr float kRowX = 84, kRowY = 110, kRowW = 464;
bool in(const SDL_FRect& r, float x, float y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }
}  // namespace

const char* stock_tab_name(int i) {
    static const char* names[kStockTabs] = {"All", "Engine", "Body", "Running Gear", "Fits My Cars", "Wishlist", "Notes"};
    return i >= 0 && i < kStockTabs ? names[i] : "";
}

const char* stock_sort_name(int i) {
    static const char* names[kStockSorts] = {"Sort: By Vehicle", "Sort: By Name", "Sort: Best First", "Sort: Most Worth", "Sort: Newest"};
    return i >= 0 && i < kStockSorts ? names[i] : names[0];
}

SDL_FRect stock_board() { return {64, 24, 512, 440}; }
SDL_FRect stock_paper() { return {76, 46, 488, 408}; }

SDL_FRect stock_tab_rect(int i) {
    float x = kTabX;
    for (int k = 0; k < i && k < kStockTabs; ++k) x += kTabW[k] + 4;
    return {x, kTabY, kTabW[std::clamp(i, 0, kStockTabs - 1)], kTabH};
}

SDL_FRect stock_row_rect(int i) { return {kRowX, kRowY + float(i) * kStockRowH, kRowW, kStockRowH}; }

SDL_FRect stock_card() { return {kRowX, kRowY + kStockRows * kStockRowH + 6, kRowW, 104}; }

SDL_FRect stock_btn_rect(StockBtn b) {
    const SDL_FRect c = stock_card();
    const float bx = c.x + c.w - 112, by = c.y + 4;
    switch (b) {
        case StockBtn::take: return {bx, by, 108, 18};
        case StockBtn::repair: return {bx, by + 20, 108, 18};
        case StockBtn::scrap: return {bx, by + 40, 108, 18};
        case StockBtn::pile: return {bx, by + 60, 108, 18};
        case StockBtn::keep: return {bx, by + 80, 108, 18};
        case StockBtn::buy: return {84, 426, 170, 20};
        case StockBtn::low_minus: return {300, 426, 18, 20};
        case StockBtn::low_plus: return {380, 426, 18, 20};
        case StockBtn::clean: return {444, 404, 104, 18};
        case StockBtn::close: return {488, 426, 60, 20};
        case StockBtn::walk: return {406, 426, 76, 20};
        case StockBtn::plan: return {84, 404, 100, 18};
        case StockBtn::spares: return {190, 404, 104, 18};
        case StockBtn::sort: return {236, 50, 132, 16};
        default: return {0, 0, 0, 0};
    }
}

SDL_FRect stock_project_rect(int i) { return {576, 54 + float(i) * 50, 52, 46}; }

int stock_max_scroll(int rows) { return std::max(0, rows - kStockRows); }

StockHit stock_at(int rows, int scroll, float x, float y, int projects) {
    StockHit h;
    for (int b = 0; b < int(StockBtn::count); ++b)
        if (in(stock_btn_rect(StockBtn(b)), x, y)) { h.btn = b; return h; }
    for (int i = 0; i < kStockTabs; ++i)
        if (in(stock_tab_rect(i), x, y)) { h.tab = i; return h; }
    for (int i = 0; i < std::min(projects, kStockProjects); ++i)
        if (in(stock_project_rect(i), x, y)) { h.project = i; return h; }
    for (int i = 0; i < kStockRows; ++i)
        if (in(stock_row_rect(i), x, y)) {
            const int k = scroll + i;
            h.row = k < rows ? k : kStockNone;
            return h;
        }
    h.row = in(stock_board(), x, y) ? kStockNone : kStockOutside;
    return h;
}

}  // namespace gh
