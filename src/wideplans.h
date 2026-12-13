// Where each screen takes the extra room on a wide window (layout.h). Numbers are 640x480 units; the room
// is filled with the screen's own art columns so it looks like the original, only wider.
#pragma once
#include <string>

#include "layout.h"

namespace gh {

// The plan for a screen, or nullptr (the screen stays 640 wide in the middle, garage wall beside it).
// junkyard_bin: the Purchase Bin box as one grow rectangle (B4 uses the whole black box).
const WidePlan* wide_plan(const std::string& screen);

// The Purchase Bin / Parts Bin boxes as the art draws them.
constexpr SDL_FRect kWorkshopBin{5, 370, 380, 105};
constexpr SDL_FRect kJunkyardBin{5, 370, 595, 105};
constexpr SDL_Rect kWorkshopView{5, 85, 380, 257};
constexpr SDL_FRect kWorkshopTallView{5, 85, 380, 374};  // Parts Bin "Fold Away", folded: down to its tab

}  // namespace gh
