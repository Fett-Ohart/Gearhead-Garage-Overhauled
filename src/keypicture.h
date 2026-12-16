// The keyboard and mouse picture (Settings > Keys > Picture, the Esc menu's Keys button): a drawn keyboard with
// every shortcut written on its key and a mouse beside it. Built from the live key settings every frame, so a
// changed key or a key any new feature adds shows up by itself. Two looks: Original mode (the 1999 blue-ink
// panel) and Enhanced (the Shop Keys chart). Tabs show the keys one screen uses; click a key to change it;
// press any key to see it light up; Save Picture writes it to the player folder.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <utility>
#include <vector>

namespace gh {

class Draw2D;
struct Fonts;
struct Settings;

// One key on the drawn keyboard: x, y and w in key units (one key = 1).
struct KeyCap {
    SDL_Keycode key;
    const char* cap;
    float x, y, w;
};
const std::vector<KeyCap>& keyboard_layout();
const KeyCap* layout_cap(SDL_Keycode k);  // nullptr if the drawn keyboard has no such key

// What a key does: a shortcut (id = its action) or a key a screen keeps for itself (fixed).
struct KeyUse {
    std::string id, label, short_label, cat;  // cat: place, tab, camera, tool, display, menu, list
    std::vector<int> tabs;                    // picture tabs it works on (kTabAll = everywhere)
    bool fixed = false;
};
// Every key that does something, in Original mode only the shortcuts Original has. Keys not on the drawn
// keyboard are included too (the picture lists them under it), so every binding is always shown.
std::vector<std::pair<SDL_Keycode, std::vector<KeyUse>>> key_uses(const Settings& s, bool original);
bool enhanced_only_key(const std::string& id);  // shortcuts that do nothing in Original mode
const std::vector<std::string>& keypic_tabs();  // All, Workshop, Car Lot, Junkyard, Auction, Catalog, Editors, Photo
constexpr int kTabAll = 0;
int keypic_tab_for_screen(const std::string& screen, bool photo);
bool use_on_tab(const KeyUse& u, int tab);
struct MouseUse { const char* button; std::string what; };
std::vector<MouseUse> mouse_uses(int tab, bool original, bool drag_lock);

class KeyPicture {
public:
    void open(bool original, int tab);
    void close() { open_ = false; waiting_ = SDLK_UNKNOWN; }
    bool is_open() const { return open_; }
    // New Design: the caller draws the steel, the title bar, the paper and the Save/Done plates (bare_paper())
    void set_bare(bool b) { bare_ = b; }
    SDL_FRect bare_paper(float view_w) const { const SDL_FRect f = frame(view_w); return {f.x + 10, f.y + 58, f.w - 20, f.h - 98}; }
    bool waiting() const { return waiting_ != SDLK_UNKNOWN; }  // the next key goes on the clicked key's job
    int tab() const { return tab_; }

    struct Spot { std::string id; SDL_FRect r; };  // id: key:<keycode>, tab:<n>, save, done
    // Laid out for a canvas view_w units wide (the wide-screen canvas, 640 or more).
    std::vector<Spot> spots(float view_w) const;
    SDL_FRect frame(float view_w) const;

    void mouse_move(float x, float y) { hx_ = x; hy_ = y; }
    // Returns "done" (closed), "save" (caller saves the picture), "bound" (a key changed, save settings), or "".
    std::string click(float x, float y, float view_w, Settings& s);
    // A key pressed while the picture is open: Esc closes (or cancels a change), the key for a change binds it,
    // any other key lights up on the picture. Returns "done", "bound" or "".
    std::string key(SDL_Keycode k, Settings& s, Uint64 now_ms);
    void set_saved_note(std::string n, Uint64 now_ms) { note_ = std::move(n); note_until_ = now_ms + 3000; }

    void draw(Draw2D& d, const Fonts& f, const Settings& s, float view_w, Uint64 now_ms) const;

private:
    bool open_ = false, original_ = false, bare_ = false;
    int tab_ = 0;
    float hx_ = -1, hy_ = -1;
    SDL_Keycode waiting_ = SDLK_UNKNOWN;    // key clicked to change
    std::string waiting_id_;
    SDL_Keycode lit_ = SDLK_UNKNOWN;        // live tester: the last key pressed
    Uint64 lit_until_ = 0;
    std::string note_;
    Uint64 note_until_ = 0;
    float unit(float view_w) const;
    SDL_FRect key_rect(const KeyCap& c, float view_w) const;
};

}  // namespace gh
