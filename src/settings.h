// Player settings, kept in settings.ini in the player's folder.
//
// Player folder ("userdir"): if a folder named "userdata" sits next to the program, that is used, so a
// portable folder (USB stick) keeps its settings and saves with it. Otherwise the normal per-user place:
// ~/.local/share/gearhead-rebuild/Gearhead Garage on Linux, %APPDATA% on Windows.
#pragma once
#include <map>
#include <string>
#include <vector>

#include "options.h"

namespace gh {

struct Settings {
    int width = 1280, height = 960;  // window size when not fullscreen
    bool fullscreen = false;
    bool exclusive = false;          // fullscreen at the chosen resolution (else borderless at the desktop's)
    std::string scale = "sharp";     // sharp | smooth | pixel
    bool vsync = true;
    int fps_cap = 0;                 // frames per second limit, 0 = none (the panel offers 60, 75, 120, 144, 240)
    std::string art = "upscaled";    // upscaled | original (F4); upscaled art is used where the pack has it
    bool original_game = false;      // true: every switched change (src/changes.cpp) goes back to the original's way
    bool game_chosen = false;        // the first-launch Enhanced / Original box has been answered (asked once)
    int sound_volume = 100;          // 0..100, sound effects
    int music_volume = 100;          // 0..100, music
    int voice_volume = 60;           // 0..100, the customers' babble voice (Overhauled; 0 = off)
    int voice_speed = 100;           // 50..150 percent, how fast customers babble
    bool pause_unfocused = true;     // the clock and auction stop while the window is in the background
    bool large_text = false;         // the small white text (hints, status line, hover info) in the bigger font
    std::string job_text = "normal"; // New Design Job Request words: small, normal, large or huge (Access: Job Box Text)
    float job_text_size() const { return job_text == "small" ? 15.0f : job_text == "large" ? 21.0f : job_text == "huge" ? 24.0f : 18.0f; }
    bool big_popups = true;          // Enhanced: pop-up boxes wider, as tall as their text, drawn bigger (Style Options)
    bool big_text = false;           // Enhanced: every letter drawn bigger (Text Size: Large), shrunk where room is short
    bool colorblind = false;
    std::string workshop = "bay";    // bay | gray: the Workshop background in Enhanced (gray = the original plain gray)         // Show Condition colors that do not lean on red and green
    std::string carlot = "updated";  // updated | classic: the Car Lot's look in Enhanced (classic = the original lot)
    std::string auction = "updated"; // updated | classic: the Auction stage's look in Enhanced
    std::string ui_style = "steel";  // Enhanced UI style (pack skins/<id>), or "classic" (the original art)
    bool style_click = false;        // Enhanced: buttons click with the UI style's own sound
    std::string ui_pointer = "style";  // Enhanced: style (the style's pointers), classic, or spark (a story reward)
    std::map<std::string, std::string> style_accents;  // per style: accent name (gamemenu accent_names), "" = the style's
    std::string accent_for(const std::string& style) const {
        auto it = style_accents.find(style);
        return it == style_accents.end() ? std::string() : it->second;
    }
    void set_accent(const std::string& style, const std::string& a) {
        if (a.empty()) style_accents.erase(style); else style_accents[style] = a;
    }
    bool style_unlocks = false;      // Enhanced: styles with a goal stay locked until a mechanic meets it (styleunlock.h)
    bool wide_screen = true;         // Enhanced: wide windows get wide screens (layout.h) instead of black bars
    std::string layout = "new";      // Enhanced: new (the New Design, ndlayout.h) | screens (the Enhanced 640 screens)
    std::string parts_bin = "classic";  // classic | tall: Enhanced Workshop, tall = taller viewer, bin folds to its tab
    std::string holidays = "full";   // Holiday Events (Enhanced): full, lines (customer lines only) or off
    bool tooltips = false;           // name, one line and the key when the pointer rests on a button (Enhanced)
    int last_mechanic = -1;          // sign-in row of the mechanic who played last (the CONTINUE plate, Enhanced)
    bool drag_lock = false;          // Enhanced: click a part to pick it up and click again to drop it (no holding)
    bool attach_glow = false;        // Enhanced: while a part is dragged from the Parts Bin, its spot on the vehicle glows
    std::string job_timers = "normal";  // Enhanced: normal | relaxed (deadlines x1.5, slower auction) | off (no deadlines)
    std::vector<std::string> manual_marks;  // Shop Manual pages marked by the player
    std::vector<std::string> secrets;       // Enhanced secrets opened on this computer (naughty.h), for every mechanic
    std::vector<std::string> no_ask; // confirm boxes ticked "Don't ask again": buy, repair, scrap
    std::map<std::string, unsigned> keys;  // shortcut id -> SDL_Keycode, only those changed from the defaults (keys.h)
    bool controller = true;          // a game controller drives the pointer and keys (gamepad.h)
    std::map<std::string, std::string> pad;  // controller button id -> action, only those changed from the defaults

    // "key = value" lines; '#' starts a comment; unknown keys and bad values are skipped and reported.
    static Settings parse(const std::string& text, std::vector<std::string>* problems = nullptr);
    std::string to_text() const;
    bool load(const std::string& path, std::vector<std::string>* problems = nullptr);  // false if no file
    bool save(const std::string& path) const;

    bool updated() const { return !original_game; }  // the rebuild's changes are on
    bool workshop_bay() const { return workshop == "bay" && !original_game; }
    bool lot_updated() const { return carlot == "updated" && !original_game; }
    bool auction_updated() const { return auction == "updated" && !original_game; }
    bool wide() const { return wide_screen; }  // Classic keeps it too (Fett, Dec 16)
    bool new_design() const { return layout == "new" && !original_game; }  // Layout: New Design (Overhauled only)
    bool big_boxes() const { return big_popups && !original_game; }
    float text_scale() const { return big_text && !original_game ? 1.25f : 1.0f; }
    // The UI style in use: "" = the original art (Classic, or Original game).
    std::string skin() const { return original_game || ui_style == "classic" ? std::string() : ui_style; }
    bool bin_tall() const { return parts_bin == "tall" && !original_game; }
    bool upscaled_art() const { return art == "upscaled"; }  // Classic keeps the sharper art too (Artwork / F4 switch it)
    bool glow_on() const { return attach_glow && !original_game; }
    // Job Timers in play: Original mode and Owner mode always play Normal ("normal", "relaxed" or "off").
    std::string timers_for(bool owner_mode) const { return original_game || owner_mode ? std::string("normal") : job_timers; }
    void apply(const Options& o);    // command-line options win over the file
};

// A w x h window on a screen whose usable area is sw x sh (taskbar left out): the width it should shrink to, same
// shape, leaving room for the title bar; 0 when it already fits.
int fit_window(int w, int h, int sw, int sh);
std::string find_userdir(const std::string& override_dir);  // creates it if needed; "" on failure
std::string find_assets(const std::string& override_dir);   // first folder holding a built asset pack
// Camera photos: dir/000.png, 001.png ... the first that doesn't exist yet (0x40d626 tries 0..999); "" if all taken.
// First free NNN.png in dir: the original stops at 1000 photos; Enhanced passes kManyPhotos.
constexpr int kManyPhotos = 1000000;
std::string free_snapshot_name(const std::string& dir, int limit = 1000);

}  // namespace gh
