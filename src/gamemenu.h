// The Esc menu (Resume / Settings / Quit) and the settings panel. Not in the original game: drawn with
// its own art (the sign-in and dialog frames, the unused Overlays/SignIn/SetUP "SETTINGS" button, the
// dialog buttons and fonts) so it looks like part of it. Two looks, like the dialog boxes: the blue
// sign-in look and the yellow in-game look.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

#include "saves.h"

namespace gh {

class Draw2D;
struct Fonts;
struct Settings;

// Draws a frame image stretched to any size: the corners stay as they are, the edges and the middle
// stretch. inset = {left, top, right, bottom} in image pixels; img = the image's own size.
void draw_frame9(Draw2D& d, const std::string& rel, SDL_FPoint img, SDL_FRect inset, SDL_FRect dst);

// Window sizes to offer: common 4:3 and wide sizes that fit in max_w x max_h, plus the current size.
std::vector<SDL_Point> window_sizes(int max_w, int max_h, int cur_w, int cur_h);

class GameMenu {
public:
    enum class Look { signin, game };
    enum class Page { closed, menu, settings, changes, keys, saves };
    struct Spot {
        std::string id;  // menu: resume, settings, quit; settings: <row>- / <row>+ / ok
        SDL_FRect rect{};
    };

    void open_menu(Look l);
    void open_settings(Look l);  // straight to the panel (the sign-in screen's SETTINGS button)
    void close() { page_ = Page::closed; pressed_.clear(); }
    bool open() const { return page_ != Page::closed; }
    Page page() const { return page_; }
    Look look() const { return look_; }
    void set_window_sizes(std::vector<SDL_Point> s) { sizes_ = std::move(s); }
    // Saves page (Esc menu, a mechanic signed in, Enhanced): the copies to show. Empty = no Saves button.
    void set_saves(std::vector<SaveInfo> s) { saves_ = std::move(s); }

    // Saves page results: "save:<id>", "load:<id>" (the caller does it, then calls set_saves again).
    // Input in 640x480 coordinates. Each returns what happened: "" nothing; "resume", "quit"; "settings"
    // (panel opened), "back" (panel closed); or the setting that changed: size, screen, scale, vsync,
    // sound, music, art. Settings are changed in s; the caller applies and saves them.
    void mouse_down(float x, float y);
    std::string mouse_up(float x, float y, Settings& s);
    std::string key(SDL_Keycode k, Settings& s);  // Esc = back / resume, Enter = OK, arrows step the chosen row
    bool waiting_for_key() const { return page_ == Page::keys && waiting_key_; }  // every key goes to the menu
    void wheel(float dy);                         // scrolls the Changes list

    void draw(Draw2D& d, const Fonts& f, const Settings& s) const;

    SDL_FRect frame() const;
    std::vector<Spot> spots() const;  // where the clickable things are on the open page
    static const std::vector<std::string>& rows();  // settings rows, top to bottom
    std::string value_text(const std::string& row, const Settings& s) const;
    std::string change(const std::string& row, int dir, Settings& s) const;  // steps a setting; returns row or ""

private:
    std::string choose(const std::string& id, Settings& s);
    Page page_ = Page::closed;
    Look look_ = Look::game;
    bool from_menu_ = false;
    int cursor_ = 0;          // row the arrow keys change
    int pick_ = 0, scroll_ = 0;  // Changes and Keys lists: the chosen line and the first one shown
    bool waiting_key_ = false;   // Keys page: the next key pressed goes on the chosen line
    std::vector<SaveInfo> saves_;
    std::string confirm_;        // Saves page: the button asking "Sure?" (a load, or a save over a used slot)
    std::string pressed_;     // spot the mouse went down on
    std::vector<SDL_Point> sizes_;
};

}  // namespace gh
