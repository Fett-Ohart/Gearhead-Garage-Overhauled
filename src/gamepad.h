// Controller (couch mode, New Design F4 + remap F8): a game controller drives the game's own pointer and keys.
// Left stick moves the pointer, right stick turns the view, triggers zoom. Buttons do the actions below, one
// scheme everywhere (A main action, B back, X second action, Y info, LB/RB tabs, View = map, Start = menu);
// each button can be given another action in Settings > Keys (settings "pad.<button> = <action>").
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace gh {
struct Settings;

namespace pad {

// The buttons the player can give actions to, in Settings order.
struct Button {
    const char* id;     // "a", "b", ... (the settings name)
    const char* label;  // "A", "B", "LB", "View" ...
    SDL_GamepadButton sdl;
    const char* action; // the default action
};
const std::vector<Button>& buttons();
const Button* find(SDL_GamepadButton b);
const Button* find(const std::string& id);

// What a button can do: id and the words Settings shows.
struct Action { const char* id; const char* label; };
const std::vector<Action>& actions();
std::string action_label(const std::string& id);

// The action a button does with these settings (its default unless changed).
std::string action_for(const Settings& s, const Button& b);
// Settings > Keys: step a button's action to the next (dir > 0) or previous one.
void step(Settings& s, const Button& b, int dir);

// A stick value -1..1 with a dead zone and a curve (fine control near the middle).
float shape(Sint16 raw);

// The hint strip at the bottom of the screen while the controller is in use: "A Select   B Back ..."
std::string hints(const Settings& s);

}  // namespace pad
}  // namespace gh
