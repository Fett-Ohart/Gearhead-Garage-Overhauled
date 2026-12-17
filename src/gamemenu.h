// The Esc menu (Resume / Settings / Quit) and the settings panel. Not in the original game: drawn with
// its own art (the sign-in and dialog frames, the unused Overlays/SignIn/SetUP "SETTINGS" button, the
// dialog buttons and fonts) so it looks like part of it. Two looks, like the dialog boxes: the blue
// sign-in look and the yellow in-game look.
#pragma once
#include <SDL3/SDL.h>

#include <set>
#include <string>
#include <utility>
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
// extra: the monitor's own modes (pixels), offered too (4K, ultrawide...)
std::vector<SDL_Point> window_sizes(int max_w, int max_h, int cur_w, int cur_h, const std::vector<SDL_Point>& extra = {});

class GameMenu {
public:
    enum class Look { signin, game };
    enum class Page { closed, menu, settings, changes, keys, saves, records, setup };
    struct Spot {
        std::string id;  // menu: resume, settings, quit; settings: <row>- / <row>+ / ok
        SDL_FRect rect{};
    };

    void open_menu(Look l);
    void open_settings(Look l);  // straight to the panel (the sign-in screen's SETTINGS button)
    // The first-launch box: Overhauled or Classic, the current one marked. Clicking one (or Enter on the marked
    // one) sets Settings::original_game and game_chosen, closes the box and returns "game". Esc does nothing.
    void open_setup(Look l, const Settings& s);
    void close() { page_ = Page::closed; pressed_.clear(); }
    bool open() const { return page_ != Page::closed; }
    Page page() const { return page_; }
    Look look() const { return look_; }
    void set_window_sizes(std::vector<SDL_Point> s) { sizes_ = std::move(s); }
    // UI styles in the pack (skins/index.json): id and name, for the "UI Style" row (Classic is always first).
    void set_styles(std::vector<std::pair<std::string, std::string>> s) { styles_ = std::move(s); }
    // Styles still locked (Settings "Style Unlocks" on): shown with "(Locked)", the Steel look is used meanwhile.
    void set_locked_styles(std::set<std::string> s) { locked_ = std::move(s); }
    // Story extras opened by any mechanic: accents "barn_red", "gold", "camo"; pointer "spark".
    void set_style_extras(std::set<std::string> s) { extras_ = std::move(s); }
    bool style_page() const { return page_ == Page::settings && style_page_; }
    // Saves page (Esc menu, a mechanic signed in, Enhanced): the copies to show. Empty = no Saves button.
    void set_saves(std::vector<SaveInfo> s) { saves_ = std::move(s); }

    // Garage Records (Esc menu, a mechanic signed in, Enhanced): the Stats lines and the photo files.
    struct Records {
        std::vector<std::pair<std::string, std::string>> stats;
        std::vector<std::string> photos;  // full paths, oldest first
        struct BadgeRow {
            std::string name, goal, date, image;  // image: pack path; secret ones not earned show ??? and no goal
            bool earned = false;
        };
        std::vector<BadgeRow> badges;
        struct TitleRow {  // Titles tab: how each was earned, Rare / Secret tags and a note for those
            std::string name, how, date, note;
            bool rare = false, secret = false, shown = false;  // shown: the one on the sign-in screen
        };
        std::vector<TitleRow> titles;
        std::string secrets;  // "3 of 15 secrets" under the badges
        // Money (economy B3): one sheet a game week, newest first: what came in, what went out, the week's net.
        struct MoneyWeek {
            std::string title;  // "Week 12 (this week)"
            std::vector<std::pair<std::string, std::string>> in, out;
            std::string net;
        };
        std::vector<MoneyWeek> money;
        // Collection (U15): everything there is to unlock, what is open, and how to get the rest
        struct CollectRow {
            std::string group, name, hint;
            bool open = false;
        };
        std::vector<CollectRow> collection;
    };
    void set_records(Records r, bool on) {
        records_ = std::move(r);
        records_on_ = on;
        const int pages = (int(records_.photos.size()) + kPhotosPerPage - 1) / kPhotosPerPage;
        if (photo_page_ >= pages) photo_page_ = pages > 0 ? pages - 1 : 0;
        if (photo_big_ >= int(records_.photos.size())) photo_big_ = -1;
        const int bpages = (int(records_.badges.size()) + kBadgesPerPage - 1) / kBadgesPerPage;
        if (badge_page_ >= bpages) badge_page_ = bpages > 0 ? bpages - 1 : 0;
        const int tpages = (int(records_.titles.size()) + kTitlesPerPage - 1) / kTitlesPerPage;
        if (title_page_ >= tpages) title_page_ = tpages > 0 ? tpages - 1 : 0;
        if (money_page_ >= int(records_.money.size())) money_page_ = 0;
        const int cpages = (int(records_.collection.size()) + kCollectPerPage - 1) / kCollectPerPage;
        if (collect_page_ >= cpages) collect_page_ = cpages > 0 ? cpages - 1 : 0;
    }
    void open_records(Look l);  // straight to the Records page (its key)
    // Shop Manual button (Enhanced): the menu closes and choosing it returns "manual"; the caller opens it.
    void set_manual(bool on) { manual_on_ = on; }
    // First-launch box: its "Open the Shop Manual after this" tick (off unless ticked). True once, after
    // Enhanced was chosen with it ticked.
    bool take_manual_request() { const bool r = manual_after_; manual_after_ = false; return r; }
    int records_tab() const { return rtab_; }
    int photo_shown() const { return photo_big_; }
    static constexpr int kPhotosPerPage = 6, kBadgesPerPage = 8, kTitlesPerPage = 4, kCollectPerPage = 13;
    // Titles: a click on a title returns "title:<name>" (wear it) or "title:" (it was worn: back to the best earned).
    enum RecordsTab { kStatsTab, kBadgesTab, kPhotosTab, kTitlesTab, kMoneyTab, kCollectTab, kRecordTabs };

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
    const std::string& pressed() const { return pressed_; }
    // New Design: draw() leaves out the frame, the title and the plate buttons; bare_buttons() lists those
    // buttons (as drawn last) for the kit to draw as plates.
    struct BareButton { std::string id, label; SDL_FRect rect{}; bool down = false; };
    void set_bare(bool on) const { bare_ = on; }
    const std::vector<BareButton>& bare_buttons() const { return bare_buttons_; }
    std::string title() const;
    int cursor() const { return cursor_; }
    std::string row_label(const std::string& row) const;  // "Window Size" for "size"   // the spot the mouse went down on (other looks)
    std::vector<Spot> spots() const;  // where the clickable things are on the open page
    std::vector<std::string> rows() const;  // settings rows shown (the tab's, a search's, or the Style Options page's)
    static std::vector<std::string> tab_names();  // Look, Sound, Game, Keys, Access
    int tab() const { return tab_; }
    const std::string& find() const { return find_; }  // letters typed on the settings page: rows from every tab
    void reset_tab(int tab, Settings& s) const;  // that tab's settings back to the defaults (window size, game mode stay)
    std::string value_text(const std::string& row, const Settings& s) const;
    std::string change(const std::string& row, int dir, Settings& s) const;  // steps a setting; returns row or ""

private:
    std::string choose(const std::string& id, Settings& s);
    Page page_ = Page::closed;
    Look look_ = Look::game;
    bool from_menu_ = false;
    int cursor_ = 0;          // row the arrow keys change
    int tab_ = 0;             // settings tab shown
    std::string find_;        // settings search
    int pick_ = 0, scroll_ = 0;  // Changes and Keys lists: the chosen line and the first one shown
    bool waiting_key_ = false;   // Keys page: the next key pressed goes on the chosen line
    std::vector<SaveInfo> saves_;
    Records records_;
    mutable bool bare_ = false;
    mutable std::vector<BareButton> bare_buttons_;
    bool records_on_ = false;
    bool manual_on_ = false;
    bool setup_manual_ = false, manual_after_ = false;
    int rtab_ = 0;            // Records: RecordsTab
    int badge_page_ = 0;      // Achievements: the page shown
    int title_page_ = 0;      // Titles: the page shown
    int money_page_ = 0;      // Money: the week shown (0 this week)
    int collect_page_ = 0;    // Collection: the page shown
    int photo_page_ = 0, photo_big_ = -1;  // Photos: the page shown, the photo shown large (-1 none)
    std::vector<std::string> menu_ids() const;  // the Esc menu's buttons, top to bottom
    std::string confirm_;        // Saves page: the button asking "Sure?" (a load, or a save over a used slot)
    std::string pressed_;     // spot the mouse went down on
    std::vector<SDL_Point> sizes_;
    std::vector<std::pair<std::string, std::string>> styles_;
    std::set<std::string> locked_, extras_;
    bool style_page_ = false;  // the settings panel shows the Style Options page
};

}  // namespace gh
