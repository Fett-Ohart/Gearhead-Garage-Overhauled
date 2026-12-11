// Screens and buttons, laid out from data/ui/screens.json (positions taken from the game code).
// Button logic follows the original: a button shows its "down" art while the mouse is held on it and
// acts when released on it; disabled buttons show their disabled art and ignore the mouse.
#pragma once
#include <SDL3/SDL.h>

#include <map>
#include <string>
#include <vector>

#include "assets.h"

namespace gh {

class Draw2D;

struct Button {
    std::string id, label, action, group;
    bool hotspot = true;            // true: rect cut from the screen's up/dn art; false: own images at pos
    SDL_Rect rect{};                // in 640x480 coordinates (x, y, w, h)
    std::vector<std::string> images;  // image buttons: up, down, disabled
    std::string sound;              // its own click sound; empty = the screen set's click_sound
    bool disabled = false;
    bool hidden = false;            // not drawn and not clickable (tools that don't apply to this tab)
    bool selected = false;          // for buttons in a group (tabs): the chosen one stays down
};

struct Screen {
    std::string name, background, up, dn;
    SDL_Rect view3d{};              // where the 3D scene shows (w = 0: none)
    std::string scene;              // 3D backdrop shown there (scenes/<name>), empty = plain background
    std::string sky;                // image drawn behind the 3D view (the original's Scenes\\Clouds.jpg), empty = none
    std::vector<Button> buttons;
};

class Ui {
public:
    bool load(const AssetPack& pack, const std::string& rel = "ui/screens.json");
    const std::string& error() const { return error_; }

    bool show(const std::string& screen);  // switch screen; false if unknown
    const Screen& current() const { return screens_.at(current_); }
    const std::string& current_name() const { return current_; }
    const std::string& click_sound() const { return click_sound_; }
    std::vector<std::string> screen_names() const;

    // Mouse input in 640x480 coordinates. mouse_up returns the action of a clicked button, or "".
    void mouse_move(float x, float y);
    void mouse_down(float x, float y);
    std::string mouse_up(float x, float y);

    // Which art a button shows now: 0 up, 1 down, 2 disabled.
    int state(const Button& b) const;
    void draw(Draw2D& d) const;

    Button* find(const std::string& id);

private:
    int hit(float x, float y) const;  // index of the button under the point, or -1
    std::map<std::string, Screen> screens_;
    std::string current_, click_sound_, error_;
    int pressed_ = -1;   // button the mouse went down on
    bool inside_ = false;  // mouse still on the pressed button
};

}  // namespace gh
