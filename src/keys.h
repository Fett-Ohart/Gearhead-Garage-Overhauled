// Keyboard shortcuts (Enhanced comfort, part 13.4): every one can be changed on the Settings > Keys page.
// Bindings that differ from the defaults are kept in settings.ini as "key.<id> = <SDL key name>".
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace gh {

struct Settings;

struct KeyAction {
    const char* id;
    const char* label;
    SDL_Keycode def;
};

const std::vector<KeyAction>& key_actions();                  // in the order the Keys page lists them
SDL_Keycode bound_key(const Settings& s, const std::string& id);  // SDLK_UNKNOWN if unbound
std::string key_action(const Settings& s, SDL_Keycode k);     // the action on this key, or ""
// Puts id on key k. An action that had k gets id's old key, so no two share one. Only differences from
// the defaults are stored.
void bind_key(Settings& s, const std::string& id, SDL_Keycode k);
void reset_keys(Settings& s);
std::string key_name(SDL_Keycode k);                          // "Space", "F5", "1"... ("None" for none)
bool bindable(SDL_Keycode k);  // not Esc, the F1-F4/F11 display keys, the arrows or Page Up/Down

}  // namespace gh
