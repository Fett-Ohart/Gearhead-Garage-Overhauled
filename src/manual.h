// The Shop Manual: the in-game play guide (Enhanced only; the Original switch hides it). Not in the original
// game, which shipped its help as web pages next to the program (Help/index.htm). Opened only when the
// player asks: the Esc menu, its key (M), the sign-in MANUAL plate or the first-launch tick.
//
// It looks like the Catalog's open book (catalog.png), chapter tabs down both sides, TURN PAGE. Each spread
// is one page: Basics with a picture on the left, In More Depth with a clip on the right. The first spread
// of a tab lists what is in it.
// Pages, tabs and pictures come from the pack (manual/manual.json, built from data/manual). Stills are PNGs
// in the pack; a clip is a folder of numbered PNG frames (manual/clips/<id>/000.png ...).
#pragma once
#include <SDL3/SDL.h>

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

namespace gh {

class Draw2D;
struct Fonts;
class BitmapFont;

struct ManualCallout {  // a numbered marker on a picture, in the picture's own 0..1 coordinates
    float x = 0, y = 0;
    int n = 1;
};

struct ManualMedia {
    std::string file;    // still: pack path of a PNG; clip: pack folder holding 000.png, 001.png ...
    std::string caption;
    int frames = 0;      // clip frames (0 = a still)
    int ms = 100;        // clip: time per frame
    std::vector<ManualCallout> callouts;
    bool empty() const { return file.empty(); }
    std::string frame_path(uint64_t now_ms) const;  // the clip frame to show now, or the still
};

// A row on a live page (filled by the game from the save, e.g. the customers you have met).
// Parts Glossary pictures (L2): data/manual/parts/<slug>.png, kGlossaryFrames square frames side by side.
constexpr int kGlossaryFrames = 24;
std::string glossary_slug(const std::string& part_name);  // "Fuel Pump (Mech.)" -> "fuel_pump_mech"

struct ManualEntry {
    std::string face;                // pack path of a picture (drawn small), "" = none
    std::string name;
    std::vector<std::string> lines;  // short lines under the name (one or two fit)
    int face_frames = 0;             // > 1: the picture is a strip of that many square frames, played in a loop
};

struct ManualPage {
    std::string id, tab, section, title;
    std::vector<std::string> basics, depth;  // paragraphs
    ManualMedia pic, clip;
    std::vector<std::string> see;            // page ids
    std::vector<std::string> screens;        // screens this page is the one to open at (first match wins)
    std::vector<std::string> words;          // extra search words
    std::string unlock;                      // "" = always; else a condition the game answers (spoilers)
    std::string live;                        // "" = plain; else rows from set_live(live, ...) on the right page
    std::string live_empty = "Nobody yet.";  // shown when the live list is empty
    bool extra = false;                      // made by the game (set_extra_pages), not from manual.json
};

struct ManualTab {
    std::string id, label;  // label: the letters down the tab
    std::string title;      // heading of its contents page
    SDL_Color color{150, 190, 140, 255};
    bool left = false;      // which side of the book
    std::vector<std::string> sections;  // in order; a page's section must be one of them
};

class Manual {
public:
    // New Design: draw() leaves out the Catalog book art, the title, the close plate and the TURN PAGE arrows;
    // the kit draws the binder behind and those plates (bare_spot gives their places, 640 units).
    void set_bare(bool on) const { bare_ = on; }
    const std::string& pressed_spot() const { return pressed_; }
    static SDL_FRect bare_spot(const std::string& id);  // "close", "prev", "next"
    struct Spot {
        std::string id;  // close, prev, next, tab:<id>, page:<id>, see:<id>, find, back, mark, marked, pic, clip, big
        SDL_FRect rect{};
    };

    // Reads manual.json. Pages with an unknown tab or section, or duplicate ids, are refused with a reason.
    bool load(const nlohmann::json& j, std::string* why = nullptr);
    const std::vector<ManualPage>& pages() const { return pages_; }
    const std::vector<ManualTab>& tabs() const { return tabs_; }
    const ManualPage* find_page(const std::string& id) const;
    // Build check (F4): Changes list title -> the page that explains it ("none" = nothing to learn, e.g. cleaner
    // sound). Every Changes entry must be listed (tests), so new features get a page or a decision.
    const std::vector<std::pair<std::string, std::string>>& covers() const { return covers_; }

    // Spoiler guard: pages whose unlock the game says is not met yet are left out of everything.
    void set_unlocked(std::function<bool(const std::string&)> f) { unlocked_ = std::move(f); }
    // A live page shows only once the game gives it rows (set_live).
    bool visible(const ManualPage& p) const {
        return (p.unlock.empty() || (unlocked_ && unlocked_(p.unlock))) && (p.live.empty() || has_live(p.live));
    }
    bool has_live(const std::string& name) const {
        for (const auto& l : live_) if (l.first == name && l.second) return true;
        return false;
    }

    // Pages the game makes (G3: owner's manual pages of the player's own vehicles). Each replaces the last set;
    // a page whose tab or section is unknown, or whose id is taken, is left out. A picture may be a file on disk.
    void set_extra_pages(std::vector<ManualPage> extra);

    // Live pages: rows the game makes when the page is shown (the right page lists them, TURN PAGE steps
    // through more than fit).
    void set_live(const std::string& name, std::function<std::vector<ManualEntry>()> f);
    std::vector<ManualEntry> live_rows(const ManualPage& p) const;
    int live_at() const { return live_at_; }
    static constexpr float kLiveRow = 40;

    // Opens at the page for the screen the player is on (or the tab's contents), else where they were.
    void open(const std::string& screen);
    void open_page(const std::string& page_id);
    void close();
    bool is_open() const { return open_; }

    // Input, in 640x480 coordinates. mouse_up returns what happened: "" nothing, "close", "turn" (page
    // changed), "mark" (bookmarks changed: read marks()), "find" (typing started), "big", "scroll".
    void mouse_down(float x, float y);
    std::string mouse_up(float x, float y);
    std::string key(SDL_Keycode k);       // Esc closes (or ends typing / the big view), arrows / PageUp/Down turn
    void text(const std::string& utf8);   // typed letters go into the Find box while it is active
    void wheel(float dy);
    bool typing() const { return typing_; }
    void set_fonts(const Fonts* f) { fonts_ = f; }  // for laying out text (spots under See also)
    void set_pack_root(std::string r) { pack_root_ = std::move(r); }  // clip frames are read from disk, not kept loaded

    void draw(Draw2D& d, const Fonts& f, uint64_t now_ms) const;
    std::vector<Spot> spots() const;

    // Bookmarks (Settings keeps them across mechanics).
    const std::vector<std::string>& marks() const { return marks_; }
    void set_marks(std::vector<std::string> m) { marks_ = std::move(m); }

    // What is shown (for tests and the caller).
    const std::string& page_id() const { return page_; }  // "" = a tab's contents (book) or search results
    const std::string& tab_id() const { return tab_; }
    const std::string& find_text() const { return find_; }
    bool big_open() const { return big_ >= 0; }

    std::vector<const ManualPage*> tab_pages(const std::string& tab) const;  // visible ones, in order
    std::vector<const ManualPage*> search(const std::string& words) const;    // visible pages holding all words
    std::vector<const ManualPage*> marked() const;

    // Every page's text fits its place (checked by the tests and the build). why: the first
    // that doesn't.
    bool fits(const Fonts& f, std::string* why = nullptr) const;

    // Layout constants (640x480).
    static constexpr float kPicW = 200, kPicH = 150;

private:
    struct Line {
        std::string text;
        float x = 0, y = 0;
        int font = 0;      // 0 dialog (body), 1 tiny_black (captions), 2 tiny_white on a dark tag
        std::string link;  // see:<id> when it is a link
    };
    struct Layout {
        std::vector<Line> lines;
        SDL_FRect pic{}, clip{};
        struct Face { std::string file; SDL_FRect r; int frames = 0; };
        std::vector<Face> faces;  // live rows' pictures
        int live_shown = 0, live_total = 0;
        float bottom = 0, limit = 0;  // lowest point used, lowest allowed
        bool over = false;
    };
    Layout layout_book(const ManualPage& p, const Fonts& f) const;
    void go_page(const std::string& id, bool remember = true);
    void go_tab(const std::string& id, bool remember = true);
    void turn(int by);
    std::string list_title() const;
    std::vector<const ManualPage*> list_rows() const;  // contents / results / marked shown as a list
    std::string choose(const std::string& id);

    std::vector<ManualPage> pages_;
    std::vector<ManualTab> tabs_;
    std::vector<std::pair<std::string, std::string>> covers_;
    std::function<bool(const std::string&)> unlocked_;
    std::vector<std::pair<std::string, std::function<std::vector<ManualEntry>()>>> live_;
    int live_at_ = 0;            // first live row shown
    // Contents / results / marked lists that run past one spread: the first row shown, for the list named by
    // list_for_ (tab, search words, marked); another list starts at its top.
    int list_at_ = 0;
    std::string list_for_;
    std::vector<int> list_back_;
    std::string list_key() const;
    int list_from() const { return list_for_ == list_key() ? list_at_ : 0; }
    std::vector<Spot> list_spots(int from, int* shown) const;
    std::vector<int> live_back_; // where the spreads before started (TURN PAGE back)
    const Fonts* fonts_ = nullptr;
    std::string pack_root_;
    bool open_ = false;
    std::string tab_, page_;     // where we are
    bool show_marked_ = false;   // the list shows the marked pages
    std::string find_;
    bool typing_ = false;
    int big_ = -1;               // 0 = the picture, 1 = the clip shown large
    std::vector<std::pair<std::string, std::string>> history_;  // (tab, page) to go Back to
    std::vector<std::string> marks_;
    std::string pressed_;
    mutable bool bare_ = false;
};

}  // namespace gh
