#include "lotlist.h"

#include <algorithm>
#include <cmath>

namespace gh {

namespace {
constexpr float kW = 470, kTop = 30, kBottom = 8;
}

SDL_FRect lot_list_card(int n) {
    const int shown = std::clamp(n, 1, kLotListRows);
    const float h = kTop + kLotListRowH * float(shown) + kBottom;
    return {(640 - kW) / 2, std::floor((480 - h) / 2) - 10, kW, h};
}

SDL_FRect lot_list_row(int n, int i) {
    const SDL_FRect c = lot_list_card(n);
    return {c.x + 6, c.y + kTop + kLotListRowH * float(i), c.w - 12, kLotListRowH};
}

int lot_list_max_scroll(int n) { return std::max(0, n - kLotListRows); }

int lot_list_at(int n, int scroll, float x, float y) {
    const SDL_FRect c = lot_list_card(n);
    if (x < c.x || y < c.y || x >= c.x + c.w || y >= c.y + c.h) return -2;
    for (int i = 0; i < std::min(n, kLotListRows); ++i) {
        const SDL_FRect r = lot_list_row(n, i);
        if (x >= r.x && x < r.x + r.w && y >= r.y && y < r.y + r.h) {
            const int k = i + std::clamp(scroll, 0, lot_list_max_scroll(n));
            return k < n ? k : -1;
        }
    }
    return -1;
}

const char* lot_list_status(int status) {
    return status == 2 ? "Buyer Waiting" : status == 1 ? "For Sale" : "";
}

}  // namespace gh
