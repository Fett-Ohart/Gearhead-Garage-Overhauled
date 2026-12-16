#include "gamepad.h"

#include <algorithm>
#include <cmath>

#include "settings.h"

namespace gh::pad {

const std::vector<Button>& buttons() {
    static const std::vector<Button> b = {
        {"a", "A", SDL_GAMEPAD_BUTTON_SOUTH, "click"},
        {"b", "B", SDL_GAMEPAD_BUTTON_EAST, "back"},
        {"x", "X", SDL_GAMEPAD_BUTTON_WEST, "second"},
        {"y", "Y", SDL_GAMEPAD_BUTTON_NORTH, "condition"},
        {"lb", "LB", SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, "tab_prev"},
        {"rb", "RB", SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, "tab_next"},
        {"view", "View", SDL_GAMEPAD_BUTTON_BACK, "map"},
        {"start", "Start", SDL_GAMEPAD_BUTTON_START, "menu"},
        {"up", "D-pad Up", SDL_GAMEPAD_BUTTON_DPAD_UP, "scroll_up"},
        {"down", "D-pad Down", SDL_GAMEPAD_BUTTON_DPAD_DOWN, "scroll_down"},
        {"left", "D-pad Left", SDL_GAMEPAD_BUTTON_DPAD_LEFT, "bay_prev"},
        {"right", "D-pad Right", SDL_GAMEPAD_BUTTON_DPAD_RIGHT, "bay_next"},
        {"ls", "Left Stick Press", SDL_GAMEPAD_BUTTON_LEFT_STICK, "jobhelp"},
        {"rs", "Right Stick Press", SDL_GAMEPAD_BUTTON_RIGHT_STICK, "view_reset"},
    };
    return b;
}

const Button* find(SDL_GamepadButton sb) {
    for (const auto& b : buttons()) if (b.sdl == sb) return &b;
    return nullptr;
}

const Button* find(const std::string& id) {
    for (const auto& b : buttons()) if (id == b.id) return &b;
    return nullptr;
}

const std::vector<Action>& actions() {
    static const std::vector<Action> a = {
        {"click", "Select"},          {"back", "Back"},               {"second", "Right Click"},
        {"condition", "Condition"},   {"tab_prev", "Previous Tab"},   {"tab_next", "Next Tab"},
        {"map", "Town Map"},          {"menu", "Menu"},               {"scroll_up", "Scroll Up"},
        {"scroll_down", "Scroll Down"}, {"bay_prev", "Previous Bay"}, {"bay_next", "Next Bay"},
        {"jobhelp", "Job Help"},      {"view_reset", "Start View"},   {"photo", "Photo Mode"},
        {"manual", "Shop Manual"},    {"records", "Records"},         {"logbook", "Logbook"},
        {"none", "Nothing"},
    };
    return a;
}

std::string action_label(const std::string& id) {
    for (const auto& a : actions()) if (id == a.id) return a.label;
    return id;
}

std::string action_for(const Settings& s, const Button& b) {
    auto it = s.pad.find(b.id);
    if (it == s.pad.end()) return b.action;
    for (const auto& a : actions()) if (it->second == a.id) return it->second;
    return b.action;  // an unknown action in the file: the default
}

void step(Settings& s, const Button& b, int dir) {
    const auto& as = actions();
    const std::string cur = action_for(s, b);
    int at = 0;
    for (size_t i = 0; i < as.size(); ++i) if (cur == as[i].id) at = int(i);
    const int n = int(as.size());
    const std::string next = as[size_t(((at + (dir > 0 ? 1 : -1)) % n + n) % n)].id;
    if (next == b.action) s.pad.erase(b.id);
    else s.pad[b.id] = next;
}

float shape(Sint16 raw) {
    const float v = std::clamp(float(raw) / 32767.0f, -1.0f, 1.0f);
    constexpr float dead = 0.18f;
    const float m = std::fabs(v);
    if (m < dead) return 0;
    const float t = (m - dead) / (1 - dead);
    return std::copysign(t * t, v);
}

std::string hints(const Settings& s) {
    std::string out;
    for (const char* id : {"a", "b", "x", "y", "lb", "view", "start"}) {
        const Button* b = find(std::string(id));
        if (!b) continue;
        const std::string a = action_for(s, *b);
        if (a == "none") continue;
        if (!out.empty()) out += "   ";
        out += std::string(b->label) + " " + action_label(a);
    }
    return out;
}

}  // namespace gh::pad
