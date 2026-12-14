#include "keys.h"

#include <algorithm>

#include "settings.h"

namespace gh {

const std::vector<KeyAction>& key_actions() {
    static const std::vector<KeyAction> a = {
        {"tab_complete", "Complete Tab", SDLK_1},
        {"tab_engine", "Engine Tab", SDLK_2},
        {"tab_body", "Body Tab", SDLK_3},
        {"tab_gear", "Running Gear Tab", SDLK_4},
        {"tab_interior", "Interior Tab", SDLK_5},  // Enhanced: cars, semis, campers and RVs
        {"workshop", "Workshop", SDLK_W},
        {"catalog", "Catalog", SDLK_B},
        {"carlot", "Car Lot", SDLK_L},
        {"junkyard", "Junkyard", SDLK_J},
        {"auction", "Auction", SDLK_A},
        {"jobhelp", "Get A Job or Job Help", SDLK_H},
        {"condition", "Show Condition", SDLK_C},
        {"photo", "Photo Mode", SDLK_P},
        {"photo_take", "Take Photo", SDLK_SPACE},
        {"view_front", "Front View", SDLK_F5},
        {"view_side", "Side View", SDLK_F6},
        {"view_top", "Top View", SDLK_F7},
        {"view_low", "Low View", SDLK_F8},
        {"view_reset", "Start View", SDLK_HOME},
        {"records", "Garage Records", SDLK_R},
        {"manual", "Shop Manual", SDLK_M},
        {"logbook", "Vehicle Logbook", SDLK_K},  // Enhanced (C4)
        {"stock_sheet", "StoreRoom Stock Sheet", SDLK_Y},  // Enhanced StoreRoom (stocksheet.h)
        {"bay_prev", "Previous Bay", SDLK_LEFTBRACKET},
        {"bay_next", "Next Bay", SDLK_RIGHTBRACKET},
    };
    return a;
}

namespace {
const KeyAction* find_action(const std::string& id) {
    for (const auto& a : key_actions())
        if (id == a.id) return &a;
    return nullptr;
}
}  // namespace

SDL_Keycode bound_key(const Settings& s, const std::string& id) {
    if (auto it = s.keys.find(id); it != s.keys.end()) return SDL_Keycode(it->second);
    const KeyAction* a = find_action(id);
    return a ? a->def : SDLK_UNKNOWN;
}

std::string key_action(const Settings& s, SDL_Keycode k) {
    if (k == SDLK_UNKNOWN) return {};
    for (const auto& a : key_actions())
        if (bound_key(s, a.id) == k) return a.id;
    return {};
}

void bind_key(Settings& s, const std::string& id, SDL_Keycode k) {
    const KeyAction* a = find_action(id);
    if (!a || !bindable(k)) return;
    const SDL_Keycode old = bound_key(s, id);
    for (const auto& o : key_actions())
        if (id != o.id && bound_key(s, o.id) == k) {  // swap
            if (old == o.def) s.keys.erase(o.id);
            else s.keys[o.id] = unsigned(old);
        }
    if (k == a->def) s.keys.erase(id);
    else s.keys[id] = unsigned(k);
}

void reset_keys(Settings& s) { s.keys.clear(); }

std::string key_name(SDL_Keycode k) {
    if (k == SDLK_UNKNOWN) return "None";
    const char* n = SDL_GetKeyName(k);
    return n && *n ? n : "None";
}

bool bindable(SDL_Keycode k) {
    switch (k) {
        case SDLK_UNKNOWN: case SDLK_ESCAPE: case SDLK_F1: case SDLK_F2: case SDLK_F3: case SDLK_F4: case SDLK_F11:
        case SDLK_LEFT: case SDLK_RIGHT: case SDLK_UP: case SDLK_DOWN: case SDLK_PAGEUP: case SDLK_PAGEDOWN:
        case SDLK_RETURN: case SDLK_KP_ENTER:
            return false;
        default:
            return true;
    }
}

}  // namespace gh
