// Updated car lot (L3): the Lot List card, every car on the lot with its condition and worth; a row takes you
// to that car. Layout only (640x480 units, drawn as a pop-up in the middle); main.cpp fills the rows.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace gh {

struct LotListRow {
    int num = 0;           // career number (the Number box)
    std::string name;      // "1967 Ford Mustang"
    int condition = 0;     // 0..100
    int worth = 0;         // dollars
    int status = 0;        // 0 nothing, 1 For Sale, 2 a buyer is waiting
};

constexpr int kLotListRows = 10;     // rows shown at once; the wheel scrolls the rest
constexpr float kLotListRowH = 19;

// The card for n rows (gold edge included), centered in 640x480.
SDL_FRect lot_list_card(int n);
// Row i on screen (0..kLotListRows-1) of a card for n rows.
SDL_FRect lot_list_row(int n, int i);
// The footer's button (Buy 4 More Spaces, the bigger lot) along the card's bottom right.
SDL_FRect lot_list_buy_rect(int n);
// The lot index under a point (scroll counted in), -1 inside the card but on no row, -2 outside the card,
// -3 on the footer's button.
int lot_list_at(int n, int scroll, float x, float y);
int lot_list_max_scroll(int n);
const char* lot_list_status(int status);

}  // namespace gh
