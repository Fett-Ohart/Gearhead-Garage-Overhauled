#include "gamemenu.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

#include "changes.h"
#include "draw2d.h"
#include "font.h"
#include "gamepad.h"
#include "keys.h"
#include "settings.h"

namespace gh {

namespace {

bool inside(const SDL_FRect& r, float x, float y) { return x >= r.x && y >= r.y && x < r.x + r.w && y < r.y + r.h; }

const char* kSignInDir = "gfx/Gfx24/overlays/signin/";
const char* kDialogDir = "gfx/Gfx24/overlays/dialog/";

// The two frames and where their borders are (title band on top).
struct FrameArt {
    const char* rel;
    SDL_FPoint size;
    SDL_FRect inset;  // left, top, right, bottom
};
FrameArt frame_art(GameMenu::Look l) {
    if (l == GameMenu::Look::signin) return {"gfx/Gfx24/overlays/signin/frame.png", {241, 180}, {28, 34, 28, 8}};
    return {"gfx/Gfx24/overlays/dialog/frame.png", {247, 171}, {36, 32, 12, 12}};
}

constexpr float kPanelW = 360, kPanelH = 446, kLine = 19;
constexpr float kRowLine = 13.1f;  // the Style Options page's lines
constexpr float kRowH = 18, kTabH = 18;  // settings tabs: their rows (a tab holds at most 13) and the tab plates
constexpr int kListRows = 8;  // Changes list lines shown at once
constexpr int kKeyRows = 13;  // Keys page lines shown at once

struct Line {
    const char* row;    // nullptr for a heading
    const char* label;
};
const Line kLines[] = {  // each heading starts a tab (Look, Sound, Game, Keys, Access)
    {nullptr, "Look"},    {"size", "Resolution"}, {"screen", "Display"}, {"scale", "Scaling"}, {"vsync", "VSync"}, {"fps", "Frame Cap"},
    {"art", "Artwork"},   {"style", "UI Style"}, {"layout", "Layout"}, {"bay", "Workshop"}, {"lot", "Car Lot"}, {"stage", "Auction"},
    {"styleopts", "Style Options"}, {"wide", "Wide Screen"}, {"bin", "Parts Bin"},
    {nullptr, "Sound"},   {"sound", "Sound Effects"}, {"music", "Music"}, {"voices", "Customer Voices"}, {"voicespeed", "Voice Speed"},
    {nullptr, "Game"},    {"game", "Game"}, {"changes", "Changes List"}, {"away", "Pause When Away"}, {"ask", "Ask Again"},
    {"holidays", "Holiday Events"}, {"timers", "Job Timers"},
    {nullptr, "Keys"},  {"keys", "Keys"}, {"drag", "Drag Lock"}, {"pad", "Controller"},
    {"pad_a", "Pad A"}, {"pad_b", "Pad B"}, {"pad_x", "Pad X"}, {"pad_y", "Pad Y"}, {"pad_lb", "Pad LB"}, {"pad_rb", "Pad RB"},
    {"pad_view", "Pad View"}, {"pad_start", "Pad Start"}, {"pad_up", "Pad D-pad Up"}, {"pad_down", "Pad D-pad Down"},
    {"pad_left", "Pad D-pad Left"}, {"pad_right", "Pad D-pad Right"}, {"pad_ls", "Pad Left Stick"}, {"pad_rs", "Pad Right Stick"},
    {nullptr, "Access"},  {"text", "Text Size"}, {"jobtext", "Job Box Text"}, {"colors", "Condition Colors"}, {"tips", "Tooltips"}, {"glow", "Attach Glow"},
};
constexpr int kTabs = 5;
constexpr int kMaxRows = 17;  // rows that fit between the tabs and the search line

std::string lower(std::string v) {
    for (auto& c : v) c = char(std::tolower(static_cast<unsigned char>(c)));
    return v;
}

// The Style Options page (from the Settings row): the UI style and its extras, with a preview picture.
const Line kStyleLines[] = {
    {nullptr, "UI Style"}, {"style", "UI Style"}, {"accent", "Accent Color"}, {"click", "Click Sound"},
    {"pointer", "Pointer"}, {"unlocks", "Style Unlocks"}, {"popups", "Pop-up Boxes"},
};
constexpr float kPreviewW = 200, kPreviewH = 150;

const char* kScales[] = {"sharp", "smooth", "pixel"};

std::string cap(std::string s) {
    if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0])));
    return s;
}

std::string menu_label(const std::string& id) { return id == "records" ? "Records" : cap(id); }
constexpr float kRecW = 520;  // the Records page is wider, for three photos side by side
constexpr float kThumbW = 144, kThumbH = 108, kThumbGap = 12;
constexpr float kSaveRow = 36;
constexpr float kSetupW = 400, kSetupH = 170, kSetupPlateW = 164, kSetupPlateH = 96;
const char* const kSetupIds[2] = {"enhanced", "original"};
const char* const kSetupNames[2] = {"Overhauled", "Classic"};  // the two modes as players see them (Settings::original_game)
const char* const kSetupLines[2] = {"New cars, bikes and much more", "The game as it first came out"};
// Changes texts end with "Original: <how the 1999 game did it>"; players know that mode as Classic.
std::string classic_words(std::string t) {
    for (size_t at = 0; (at = t.find("Original: ", at)) != std::string::npos; at += 9) t.replace(at, 10, "Classic: ");
    return t;
}
std::string save_label(const std::string& id) {
    return (id.rfind("auto", 0) == 0 ? "Autosave " : "Slot ") + id.substr(4);
}

}  // namespace

void draw_frame9(Draw2D& d, const std::string& rel, SDL_FPoint img, SDL_FRect in, SDL_FRect dst) {
    // in.x = left, in.y = top, in.w = right, in.h = bottom
    const float sx[4] = {0, in.x, img.x - in.w, img.x};
    const float sy[4] = {0, in.y, img.y - in.h, img.y};
    const float dx[4] = {dst.x, dst.x + in.x, dst.x + dst.w - in.w, dst.x + dst.w};
    const float dy[4] = {dst.y, dst.y + in.y, dst.y + dst.h - in.h, dst.y + dst.h};
    for (int j = 0; j < 3; ++j)
        for (int i = 0; i < 3; ++i) {
            SDL_FRect src{sx[i], sy[j], sx[i + 1] - sx[i], sy[j + 1] - sy[j]};
            SDL_FRect to{dx[i], dy[j], dx[i + 1] - dx[i], dy[j + 1] - dy[j]};
            if (src.w > 0 && src.h > 0 && to.w > 0 && to.h > 0) d.draw_part_fit(rel, src, to);
        }
}

std::vector<SDL_Point> window_sizes(int max_w, int max_h, int cur_w, int cur_h, const std::vector<SDL_Point>& extra) {
    static const SDL_Point common[] = {{640, 480},   {800, 600},   {1024, 768},  {1280, 720},  {1280, 960},
                                       {1366, 768},  {1440, 1080}, {1600, 900},  {1600, 1200}, {1920, 1080},
                                       {1920, 1440}, {2560, 1440}, {2560, 1920}, {3840, 2160}};
    std::vector<SDL_Point> out;
    for (auto p : common)
        if (max_w <= 0 || (p.x <= max_w && p.y <= max_h)) out.push_back(p);
    for (auto p : extra)
        if (p.x >= 640 && p.y >= 480 && std::none_of(out.begin(), out.end(), [&](SDL_Point q) { return q.x == p.x && q.y == p.y; }))
            out.push_back(p);
    if (out.empty()) out.push_back({640, 480});
    bool have = std::any_of(out.begin(), out.end(), [&](SDL_Point p) { return p.x == cur_w && p.y == cur_h; });
    if (!have && cur_w > 0 && cur_h > 0) out.push_back({cur_w, cur_h});
    std::sort(out.begin(), out.end(), [](SDL_Point a, SDL_Point b) { return a.x * a.y != b.x * b.y ? a.x * a.y < b.x * b.y : a.x < b.x; });
    return out;
}

// The lines the settings page shows: the Style Options page, the rows a search finds (every tab), or one tab's.
std::vector<Line> GameMenu_lines(bool style_page, int tab, const std::string& find) {
    std::vector<Line> out;
    if (style_page) {
        for (const auto& l : kStyleLines)
            if (l.row) out.push_back(l);
        return out;
    }
    int t = -1;
    const std::string want = lower(find);
    for (const auto& l : kLines) {
        if (!l.row) { ++t; continue; }
        if (!want.empty() ? lower(l.label).find(want) != std::string::npos || lower(l.row).find(want) != std::string::npos : t == tab)
            if (out.size() < size_t(kMaxRows)) out.push_back(l);
    }
    return out;
}

std::string GameMenu::row_label(const std::string& row) const {
    for (const auto& l : kLines)
        if (l.row && row == l.row) return l.label;
    return row;
}

std::vector<std::string> GameMenu::rows() const {
    std::vector<std::string> v;
    for (const auto& l : GameMenu_lines(style_page_, tab_, find_))
        if (l.row) v.push_back(l.row);
    return v;
}

std::vector<std::string> GameMenu::tab_names() {
    std::vector<std::string> v;
    for (const auto& l : kLines)
        if (!l.row) v.push_back(l.label);
    return v;
}

std::vector<std::string> accent_names() {
    return {"", "red", "orange", "yellow", "green", "teal", "blue", "purple", "pink", "white", "barn_red", "gold", "camo"};
}

std::string accent_label(const std::string& a) {
    if (a.empty()) return "Style";
    if (a == "barn_red") return "Barn Red";
    return cap(a);
}

void GameMenu::open_menu(Look l) {
    look_ = l;
    page_ = Page::menu;
    from_menu_ = false;
    pressed_.clear();
}

std::vector<std::string> GameMenu::menu_ids() const {
    std::vector<std::string> v{"resume", "settings"};
    if (!saves_.empty()) v.push_back("saves");
    if (records_on_) v.push_back("records");
    if (manual_on_) v.push_back("manual");
    v.push_back("keys");  // the keyboard and mouse picture
    v.push_back("quit");
    return v;
}

void GameMenu::open_records(Look l) {
    look_ = l;
    page_ = Page::records;
    from_menu_ = false;
    photo_big_ = -1;
    pressed_.clear();
}

void GameMenu::open_settings(Look l) {
    look_ = l;
    page_ = Page::settings;
    style_page_ = false;
    tab_ = 0;
    find_.clear();
    from_menu_ = false;
    cursor_ = 0;
    pressed_.clear();
}

void GameMenu::open_setup(Look l, const Settings& s) {
    look_ = l;
    page_ = Page::setup;
    from_menu_ = false;
    cursor_ = s.original_game ? 1 : 0;
    pressed_.clear();
}

SDL_FRect GameMenu::frame() const {
    if (page_ == Page::setup) {
        const float h = kSetupH + (manual_on_ ? 22 : 0);  // room for the Manual tick
        return {float(int((640 - kSetupW) / 2)), float(int((480 - h) / 2)), kSetupW, h};
    }
    SDL_FPoint sz = page_ == Page::settings || page_ == Page::changes || page_ == Page::keys || page_ == Page::saves
                        ? SDL_FPoint{kPanelW, kPanelH} : frame_art(look_).size;
    if (page_ == Page::records) sz = {kRecW, kPanelH};
    if (page_ == Page::menu) sz.y += float(menu_ids().size() - 3) * (look_ == Look::signin ? 36 : 38);  // room for Saves, Records
    return {float(int((640 - sz.x) / 2)), float(int((480 - sz.y) / 2)), sz.x, sz.y};
}

std::vector<GameMenu::Spot> GameMenu::spots() const {
    std::vector<Spot> out;
    SDL_FRect f = frame();
    if (page_ == Page::setup) {
        const float gap = 24, x0 = std::round(f.x + (f.w - 2 * kSetupPlateW - gap) / 2);
        for (int i = 0; i < 2; ++i) out.push_back({kSetupIds[i], {x0 + float(i) * (kSetupPlateW + gap), f.y + 50, kSetupPlateW, kSetupPlateH}});
        if (manual_on_) out.push_back({"manual_tick", {x0, f.y + 50 + kSetupPlateH + 10, 2 * kSetupPlateW + gap, 16}});
    } else if (page_ == Page::menu) {
        const bool si = look_ == Look::signin;
        float bw = si ? 140 : 108, bh = si ? 26 : 30, gap = si ? 10 : 8;
        float y = f.y + (si ? 46 : 42);
        for (const auto& id : menu_ids()) {
            out.push_back({id, {std::round(f.x + (f.w - bw) / 2), y, bw, bh}});
            y += bh + gap;
        }
    } else if (page_ == Page::records) {
        // Achievements is the long word: its bookmark gets half again the room of the others
        const float tw = std::floor((f.w - 60 - 4 * float(kRecordTabs - 1)) / (float(kRecordTabs) + 0.7f));
        float tx = f.x + 30;
        for (int t = 0; t < kRecordTabs; ++t) {
            const float w = t == kBadgesTab ? std::floor(tw * 1.5f) : t == kCollectTab ? std::floor(tw * 1.2f) : tw;
            out.push_back({"tab" + std::to_string(t), {tx, f.y + 36, w, 20}});
            tx += w + 4;
        }
        if (rtab_ == kTitlesTab) {
            for (int i = 0; i < kTitlesPerPage; ++i) {
                const size_t at = size_t(title_page_ * kTitlesPerPage + i);
                if (at >= records_.titles.size()) break;
                out.push_back({"title" + std::to_string(at), {f.x + 18, f.y + 62 + float(i) * 70, f.w - 36, 66}});
            }
            out.push_back({"tprev", {f.x + f.w / 2 - 110, f.y + 350, 22, 20}});
            out.push_back({"tnext", {f.x + f.w / 2 + 88, f.y + 350, 22, 20}});
        }
        if (rtab_ == kMoneyTab && records_.money.size() > 1) {
            out.push_back({"mprev", {f.x + f.w / 2 - 110, f.y + 350, 22, 20}});
            out.push_back({"mnext", {f.x + f.w / 2 + 88, f.y + 350, 22, 20}});
        }
        if (rtab_ == kCollectTab) {
            out.push_back({"cprev", {f.x + f.w / 2 - 110, f.y + 350, 22, 20}});
            out.push_back({"cnext", {f.x + f.w / 2 + 88, f.y + 350, 22, 20}});
        }
        if (rtab_ == kBadgesTab) {
            out.push_back({"bprev", {f.x + f.w / 2 - 110, f.y + 350, 22, 20}});
            out.push_back({"bnext", {f.x + f.w / 2 + 88, f.y + 350, 22, 20}});
        }
        if (rtab_ == kPhotosTab) {
            const int n = int(records_.photos.size());
            if (photo_big_ >= 0) {
                out.push_back({"big", {std::round(f.x + (f.w - 400) / 2), f.y + 66, 400, 300}});
            } else {
                const float x0 = std::round(f.x + (f.w - 3 * kThumbW - 2 * kThumbGap) / 2);
                for (int i = 0; i < kPhotosPerPage; ++i) {
                    const int at = photo_page_ * kPhotosPerPage + i;
                    if (at >= n) break;
                    out.push_back({"photo" + std::to_string(at), {x0 + float(i % 3) * (kThumbW + kThumbGap),
                                   f.y + 66 + float(i / 3) * (kThumbH + 26), kThumbW, kThumbH}});
                }
                out.push_back({"prev", {f.x + f.w / 2 - 110, f.y + 330, 22, 20}});
                out.push_back({"next", {f.x + f.w / 2 + 88, f.y + 330, 22, 20}});
            }
        }
        SDL_FPoint b = look_ == Look::signin ? SDL_FPoint{90, 26} : SDL_FPoint{108, 30};
        out.push_back({"ok", {std::round(f.x + (f.w - b.x) / 2), f.y + f.h - b.y - 10, b.x, b.y}});
    } else if (page_ == Page::saves) {
        for (size_t i = 0; i < saves_.size(); ++i) {
            const float y = f.y + 44 + float(i) * kSaveRow + (i >= size_t(kAutoSaves) ? 10 : 0);
            if (saves_[i].exists) out.push_back({"load:" + saves_[i].id, {f.x + f.w - 112, y + 6, 44, 22}});
            if (saves_[i].id.rfind("slot", 0) == 0) out.push_back({"save:" + saves_[i].id, {f.x + f.w - 62, y + 6, 44, 22}});
        }
        SDL_FPoint b = look_ == Look::signin ? SDL_FPoint{90, 26} : SDL_FPoint{108, 30};
        out.push_back({"folder", {f.x + 18, f.y + f.h - 32, 56, 22}});  // opens the save folder (gap check P4)
        out.push_back({"ok", {std::round(f.x + (f.w - b.x) / 2), f.y + f.h - b.y - 10, b.x, b.y}});
    } else if (page_ == Page::changes) {
        const int n = int(changes().size());
        for (int i = 0; i < kListRows && scroll_ + i < n; ++i)
            out.push_back({"line" + std::to_string(scroll_ + i), {f.x + 18, f.y + 40 + float(i) * kLine, f.w - 58, kLine}});
        out.push_back({"up", {f.x + f.w - 36, f.y + 40, 18, 18}});
        out.push_back({"down", {f.x + f.w - 36, f.y + 40 + kListRows * kLine - 18, 18, 18}});
        SDL_FPoint b = look_ == Look::signin ? SDL_FPoint{90, 26} : SDL_FPoint{108, 30};
        out.push_back({"ok", {std::round(f.x + (f.w - b.x) / 2), f.y + f.h - b.y - 10, b.x, b.y}});
    } else if (page_ == Page::keys) {
        const int n = int(key_actions().size());
        for (int i = 0; i < kKeyRows && scroll_ + i < n; ++i)
            out.push_back({"line" + std::to_string(scroll_ + i), {f.x + 18, f.y + 40 + float(i) * kLine, f.w - 58, kLine}});
        out.push_back({"up", {f.x + f.w - 36, f.y + 40, 18, 18}});
        out.push_back({"down", {f.x + f.w - 36, f.y + 40 + kKeyRows * kLine - 18, 18, 18}});
        SDL_FPoint b = look_ == Look::signin ? SDL_FPoint{90, 26} : SDL_FPoint{108, 30};
        out.push_back({"picture", {std::round(f.x + f.w / 2 - b.x * 1.5f - 10), f.y + f.h - b.y - 10, b.x, b.y}});
        out.push_back({"reset", {std::round(f.x + f.w / 2 - b.x / 2), f.y + f.h - b.y - 10, b.x, b.y}});
        out.push_back({"ok", {std::round(f.x + f.w / 2 + b.x / 2 + 10), f.y + f.h - b.y - 10, b.x, b.y}});
    } else if (page_ == Page::settings) {
        float y = f.y + 40;
        if (!style_page_) {  // the tabs along the top
            const float tw = std::floor((f.w - 36) / kTabs);
            for (int t = 0; t < kTabs; ++t) out.push_back({"tab:" + std::to_string(t), {f.x + 18 + float(t) * tw, y, tw - 2, kTabH}});
            y += kTabH + 8;
        } else {
            y += kRowLine;  // the Style Options page's heading
        }
        const float rh = style_page_ ? kRowLine : kRowH;
        for (const auto& l : GameMenu_lines(style_page_, tab_, find_)) {
            out.push_back({std::string(l.row) + "-", {f.x + 168, y, 28, rh}});
            out.push_back({std::string(l.row) + "+", {f.x + 198, y, 156, rh}});  // the value and the right arrow
            y += rh;
        }
        SDL_FPoint b = look_ == Look::signin ? SDL_FPoint{90, 26} : SDL_FPoint{108, 30};
        if (style_page_) {
            out.push_back({"ok", {std::round(f.x + (f.w - b.x) / 2), f.y + f.h - b.y - 10, b.x, b.y}});
        } else {  // Reset (this tab's settings back to how they came) beside OK
            if (find_.empty()) out.push_back({"reset", {std::round(f.x + f.w / 2 - b.x - 8), f.y + f.h - b.y - 10, b.x, b.y}});
            out.push_back({"ok", {std::round(find_.empty() ? f.x + f.w / 2 + 8 : f.x + (f.w - b.x) / 2), f.y + f.h - b.y - 10, b.x, b.y}});
        }
    }
    return out;
}

std::string GameMenu::value_text(const std::string& row, const Settings& s) const {
    if (row == "size") return std::to_string(s.width) + " x " + std::to_string(s.height);
    if (row == "screen") return !s.fullscreen ? "Windowed" : s.exclusive ? "Fullscreen" : "Borderless";
    if (row == "scale") return cap(s.scale);
    if (row == "vsync") return s.vsync ? "On" : "Off";
    if (row == "fps") return s.fps_cap > 0 ? std::to_string(s.fps_cap) + " fps" : "Off";
    if (row == "sound") return std::to_string(s.sound_volume);
    if (row == "music") return std::to_string(s.music_volume);
    if (row == "voices") return s.voice_volume > 0 ? std::to_string(s.voice_volume) : "Off";
    if (row == "voicespeed") return std::to_string(s.voice_speed) + "%";
    if (row == "art") return s.art == "original" ? "Original" : "Upscaled";
    if (row == "bay") return s.workshop == "gray" ? "Classic Gray" : "Bay";
    if (row == "lot") return s.carlot == "classic" ? "Classic" : "Updated";
    if (row == "stage") return s.auction == "classic" ? "Classic" : "Updated";
    if (row == "style") {
        if (s.ui_style == "classic") return "Classic";
        for (const auto& st : styles_)
            if (st.first == s.ui_style) return st.second;
        return "Classic";
    }
    if (row == "unlocks") return s.style_unlocks ? "On" : "Off";
    if (row == "styleopts") return "Change";
    if (row == "accent") return accent_label(s.accent_for(s.ui_style));
    if (row == "click") return s.style_click ? "Style" : "Original";
    if (row == "pointer") return s.ui_pointer == "classic" ? "Classic" : s.ui_pointer == "spark" ? "Spark Plug" : "Style";
    if (row == "wide") return s.wide_screen ? "On" : "Off";
    if (row == "layout") return s.layout == "new" ? "New Design" : "Enhanced Screens";
    if (row == "popups") return s.big_popups ? "Big" : "Classic";
    if (row == "bin") return s.parts_bin == "tall" ? "Fold Away" : "Classic";
    if (row == "game") return s.original_game ? "Classic" : "Overhauled";
    if (row == "changes") return "View";
    if (row == "keys") return "Change";
    if (row == "away") return s.pause_unfocused ? "On" : "Off";
    if (row == "text") return s.big_text ? "Large" : s.large_text ? "Large Hints" : "Normal";
    if (row == "colors") return s.colorblind ? "Color Blind" : "Original";
    if (row == "ask") return s.no_ask.empty() ? "Always" : "Reset";
    if (row == "tips") return s.tooltips ? "On" : "Off";
    if (row == "drag") return s.drag_lock ? "On" : "Off";
    if (row == "pad") return s.controller ? "On" : "Off";
    if (row.rfind("pad_", 0) == 0)
        if (const pad::Button* b = pad::find(row.substr(4))) return pad::action_label(pad::action_for(s, *b));
    if (row == "jobtext") return s.job_text == "small" ? "Small" : s.job_text == "large" ? "Large" : s.job_text == "huge" ? "Extra Large" : "Normal";
    if (row == "holidays") return s.holidays == "off" ? "Off" : s.holidays == "lines" ? "Lines Only" : "Full";
    if (row == "glow") return s.attach_glow ? "On" : "Off";
    if (row == "timers") return s.job_timers == "relaxed" ? "Relaxed" : s.job_timers == "off" ? "Off" : "Normal";
    return {};
}

std::string GameMenu::change(const std::string& row, int dir, Settings& s) const {
    if (row == "size") {
        if (sizes_.empty()) return {};
        int n = int(sizes_.size()), at = -1;
        for (int i = 0; i < n; ++i)
            if (sizes_[size_t(i)].x == s.width && sizes_[size_t(i)].y == s.height) at = i;
        if (at < 0) {  // not in the list: go to the nearest one in that direction
            at = dir > 0 ? 0 : n - 1;
            for (int i = 0; i < n; ++i) {
                long a = long(sizes_[size_t(i)].x) * sizes_[size_t(i)].y, c = long(s.width) * s.height;
                if (dir > 0 && a > c) { at = i; break; }
                if (dir < 0 && a < c) at = i;
            }
        } else {
            at = (at + (dir > 0 ? 1 : n - 1)) % n;
        }
        s.width = sizes_[size_t(at)].x;
        s.height = sizes_[size_t(at)].y;
    } else if (row == "screen") {  // Windowed, Borderless (the desktop's resolution), Fullscreen (the chosen one)
        const int at = (!s.fullscreen ? 0 : s.exclusive ? 2 : 1) + (dir > 0 ? 1 : 2);
        s.fullscreen = at % 3 != 0;
        s.exclusive = at % 3 == 2;
    } else if (row == "scale") {
        int at = 0;
        for (int i = 0; i < 3; ++i)
            if (s.scale == kScales[i]) at = i;
        s.scale = kScales[(at + (dir > 0 ? 1 : 2)) % 3];
    } else if (row == "vsync") {
        s.vsync = !s.vsync;
    } else if (row == "fps") {
        static const int caps[] = {0, 60, 75, 120, 144, 240};
        const int n = 6;
        int at = -1;
        for (int i = 0; i < n; ++i)
            if (caps[i] == s.fps_cap) at = i;
        if (at < 0) {  // a value typed into settings.ini: go to the nearest step that way
            at = dir > 0 ? 0 : n - 1;
            for (int i = 1; i < n; ++i) {
                if (dir > 0 && caps[i] > s.fps_cap) { at = i; break; }
                if (dir < 0 && caps[i] < s.fps_cap) at = i;
            }
            if (dir < 0 && s.fps_cap < caps[1]) at = 0;
        } else {
            at = (at + (dir > 0 ? 1 : n - 1)) % n;
        }
        s.fps_cap = caps[at];
    } else if (row == "voicespeed") {
        const int nv = std::clamp(s.voice_speed + (dir > 0 ? 10 : -10), 50, 150);
        if (nv == s.voice_speed) return {};
        s.voice_speed = nv;
    } else if (row == "sound" || row == "music" || row == "voices") {
        int& v = row == "sound" ? s.sound_volume : row == "music" ? s.music_volume : s.voice_volume;
        int nv = std::clamp((v + 5) / 10 * 10 + (dir > 0 ? 10 : -10), 0, 100);
        if (nv == v) return {};
        v = nv;
    } else if (row == "art") {
        s.art = s.art == "original" ? "upscaled" : "original";
    } else if (row == "bay") {
        s.workshop = s.workshop == "gray" ? "bay" : "gray";
    } else if (row == "lot") {
        s.carlot = s.carlot == "classic" ? "updated" : "classic";
    } else if (row == "stage") {
        s.auction = s.auction == "classic" ? "updated" : "classic";
    } else if (row == "style") {
        std::vector<std::string> ids{"classic"};
        for (const auto& st : styles_) ids.push_back(st.first);
        int at = 0;
        for (size_t i = 0; i < ids.size(); ++i) if (ids[i] == s.ui_style) at = int(i);
        const int n = int(ids.size());
        s.ui_style = ids[size_t((at + (dir > 0 ? 1 : n - 1)) % n)];
    } else if (row == "unlocks") {
        s.style_unlocks = !s.style_unlocks;
    } else if (row == "styleopts") {
        return {};  // opened by choose() / Enter
    } else if (row == "accent") {
        if (s.ui_style == "classic") return {};
        std::vector<std::string> opts;
        for (const auto& a : accent_names())
            if (a != "barn_red" && a != "gold" && a != "camo" ? true : extras_.count(a) > 0) opts.push_back(a);
        int at = 0;
        const std::string cur = s.accent_for(s.ui_style);
        for (size_t i = 0; i < opts.size(); ++i) if (opts[i] == cur) at = int(i);
        const int n = int(opts.size());
        s.set_accent(s.ui_style, opts[size_t((at + (dir > 0 ? 1 : n - 1)) % n)]);
    } else if (row == "click") {
        s.style_click = !s.style_click;
    } else if (row == "pointer") {
        std::vector<std::string> opts{"style", "classic"};
        if (extras_.count("spark")) opts.push_back("spark");
        int at = 0;
        for (size_t i = 0; i < opts.size(); ++i) if (opts[i] == s.ui_pointer) at = int(i);
        const int n = int(opts.size());
        s.ui_pointer = opts[size_t((at + (dir > 0 ? 1 : n - 1)) % n)];
    } else if (row == "wide") {
        s.wide_screen = !s.wide_screen;
    } else if (row == "layout") {
        s.layout = s.layout == "new" ? "screens" : "new";
    } else if (row == "popups") {
        s.big_popups = !s.big_popups;
    } else if (row == "bin") {
        s.parts_bin = s.parts_bin == "tall" ? "classic" : "tall";
    } else if (row == "game") {
        s.original_game = !s.original_game;
    } else if (row == "away") {
        s.pause_unfocused = !s.pause_unfocused;
    } else if (row == "text") {  // Normal, Large Hints (the small white text in the bigger font), Large (all text)
        const int at = s.big_text ? 2 : s.large_text ? 1 : 0;
        const int to = (at + (dir > 0 ? 1 : 2)) % 3;
        s.large_text = to == 1;
        s.big_text = to == 2;
    } else if (row == "colors") {
        s.colorblind = !s.colorblind;
    } else if (row == "tips") {
        s.tooltips = !s.tooltips;
    } else if (row == "drag") {
        s.drag_lock = !s.drag_lock;
    } else if (row == "pad") {
        s.controller = !s.controller;
    } else if (row.rfind("pad_", 0) == 0) {
        if (const pad::Button* b = pad::find(row.substr(4))) pad::step(s, *b, dir);
    } else if (row == "jobtext") {  // Small, Normal, Large, Extra Large
        static const char* const kJob[] = {"small", "normal", "large", "huge"};
        int at = 1;
        for (int i = 0; i < 4; ++i) if (s.job_text == kJob[i]) at = i;
        s.job_text = kJob[(at + (dir > 0 ? 1 : 3)) % 4];
    } else if (row == "holidays") {  // Full, Lines Only, Off
        static const char* order[] = {"full", "lines", "off"};
        int at = s.holidays == "lines" ? 1 : s.holidays == "off" ? 2 : 0;
        s.holidays = order[(at + (dir > 0 ? 1 : 2)) % 3];
    } else if (row == "glow") {
        s.attach_glow = !s.attach_glow;
    } else if (row == "timers") {  // Normal, Relaxed, Off
        static const char* order[] = {"normal", "relaxed", "off"};
        int at = s.job_timers == "relaxed" ? 1 : s.job_timers == "off" ? 2 : 0;
        s.job_timers = order[(at + (dir > 0 ? 1 : 2)) % 3];
    } else if (row == "ask") {
        if (s.no_ask.empty()) return {};
        s.no_ask.clear();
    } else {
        return {};
    }
    return row;
}

std::string GameMenu::choose(const std::string& id, Settings& s) {
    if (page_ == Page::setup) {
        if (id == "manual_tick") { setup_manual_ = !setup_manual_; return "scroll"; }
        if (id != kSetupIds[0] && id != kSetupIds[1]) return {};
        s.original_game = id == kSetupIds[1];
        manual_after_ = setup_manual_ && !s.original_game;  // the Manual is part of Enhanced
        s.game_chosen = true;
        close();
        return "game";
    }
    if (page_ == Page::records) {
        const int n = int(records_.photos.size()), pages = std::max(1, (n + kPhotosPerPage - 1) / kPhotosPerPage);
        if (id == "ok") {
            if (photo_big_ >= 0) { photo_big_ = -1; return "scroll"; }
            if (from_menu_) { page_ = Page::menu; return "back"; }
            close();
            return "back";
        }
        if (id.rfind("tab", 0) == 0) { rtab_ = std::clamp(std::atoi(id.c_str() + 3), 0, kRecordTabs - 1); photo_big_ = -1; return "scroll"; }
        const int bpages = std::max(1, (int(records_.badges.size()) + kBadgesPerPage - 1) / kBadgesPerPage);
        if (id == "bprev") { badge_page_ = (badge_page_ + bpages - 1) % bpages; return "scroll"; }
        if (id == "bnext") { badge_page_ = (badge_page_ + 1) % bpages; return "scroll"; }
        const int tpages = std::max(1, (int(records_.titles.size()) + kTitlesPerPage - 1) / kTitlesPerPage);
        if (id == "tprev") { title_page_ = (title_page_ + tpages - 1) % tpages; return "scroll"; }
        if (id == "tnext") { title_page_ = (title_page_ + 1) % tpages; return "scroll"; }
        const int cpages = std::max(1, (int(records_.collection.size()) + kCollectPerPage - 1) / kCollectPerPage);
        if (id == "cprev") { collect_page_ = (collect_page_ + cpages - 1) % cpages; return "scroll"; }
        if (id == "cnext") { collect_page_ = (collect_page_ + 1) % cpages; return "scroll"; }
        if (id.rfind("title", 0) == 0) {
            const size_t at = size_t(std::atoi(id.c_str() + 5));
            if (at >= records_.titles.size()) return {};
            const auto& t = records_.titles[at];
            return t.shown ? std::string("title:") : "title:" + t.name;
        }
        const int mweeks = std::max(1, int(records_.money.size()));  // Money: older weeks to the right
        if (id == "mnext") { money_page_ = (money_page_ + 1) % mweeks; return "scroll"; }
        if (id == "mprev") { money_page_ = (money_page_ + mweeks - 1) % mweeks; return "scroll"; }
        if (id == "prev") { photo_page_ = (photo_page_ + pages - 1) % pages; return "scroll"; }
        if (id == "next") { photo_page_ = (photo_page_ + 1) % pages; return "scroll"; }
        if (id == "big") { photo_big_ = -1; return "scroll"; }
        if (id.rfind("photo", 0) == 0) { photo_big_ = std::clamp(std::atoi(id.c_str() + 5), 0, std::max(0, n - 1)); return "scroll"; }
        return {};
    }
    if (page_ == Page::saves) {
        if (id == "ok") { page_ = Page::menu; confirm_.clear(); return "back"; }
        if (id == "folder") { confirm_.clear(); return "folder"; }
        const bool load = id.rfind("load:", 0) == 0;
        const std::string sid = id.substr(5);
        bool used = false;
        for (const auto& sv : saves_) if (sv.id == sid) used = sv.exists;
        if ((load || used) && confirm_ != id) { confirm_ = id; return "scroll"; }  // ask once: "Sure?"
        confirm_.clear();
        return id;
    }
    if (page_ == Page::menu) {
        if (id == "resume") { close(); return "resume"; }
        if (id == "saves" && !saves_.empty()) { page_ = Page::saves; confirm_.clear(); return "changes"; }
        if (id == "quit") { close(); return "quit"; }
        if (id == "manual" && manual_on_) { close(); return "manual"; }
        if (id == "keys") { close(); return "keypicture"; }
        if (id == "records" && records_on_) {
            page_ = Page::records;
            from_menu_ = true;
            photo_big_ = -1;
            return "changes";
        }
        if (id == "settings") {
            page_ = Page::settings;
            style_page_ = false;
            from_menu_ = true;
            cursor_ = 0;
            return "settings";
        }
        return {};
    }
    if (page_ == Page::changes) {
        if (id == "ok") { page_ = Page::settings; return "back"; }
        if (id == "up") { wheel(1); return "scroll"; }
        if (id == "down") { wheel(-1); return "scroll"; }
        if (id.rfind("line", 0) == 0) { pick_ = std::atoi(id.c_str() + 4); return "scroll"; }
        return {};
    }
    if (page_ == Page::keys) {
        const int n = int(key_actions().size());
        if (id == "ok") { page_ = Page::settings; waiting_key_ = false; return "back"; }
        if (id == "reset") { reset_keys(s); waiting_key_ = false; return "keys"; }
        if (id == "picture") { waiting_key_ = false; return "keypicture"; }  // the menu stays under the picture
        if (id == "up") { scroll_ = std::max(0, scroll_ - 1); return "scroll"; }
        if (id == "down") { scroll_ = std::clamp(scroll_ + 1, 0, std::max(0, n - kKeyRows)); return "scroll"; }
        if (id.rfind("line", 0) == 0) { pick_ = std::atoi(id.c_str() + 4); waiting_key_ = true; return "scroll"; }
        return {};
    }
    if (id.rfind("tab:", 0) == 0 && !style_page_) {
        tab_ = std::clamp(std::atoi(id.c_str() + 4), 0, kTabs - 1);
        find_.clear();
        cursor_ = 0;
        return "scroll";
    }
    if (id == "reset" && !style_page_) { reset_tab(tab_, s); return "reset"; }
    if (id == "keys+" || id == "keys-") {
        page_ = Page::keys;
        pick_ = scroll_ = 0;
        waiting_key_ = false;
        return "changes";
    }
    if (id == "styleopts+" || id == "styleopts-") {
        style_page_ = true;
        cursor_ = 0;
        return "changes";
    }
    if (id == "changes+" || id == "changes-") {
        page_ = Page::changes;
        pick_ = scroll_ = 0;
        return "changes";
    }
    if (id == "ok" && style_page_) {
        style_page_ = false;
        const auto r0 = rows();
        cursor_ = std::max(0, int(std::find(r0.begin(), r0.end(), "styleopts") - r0.begin()) % std::max(1, int(r0.size())));
        return "back";
    }
    if (id == "ok") {
        if (from_menu_) page_ = Page::menu;
        else close();
        return "back";
    }
    if (id.size() < 2) return {};
    std::string row = id.substr(0, id.size() - 1);
    const auto r = rows();
    auto it = std::find(r.begin(), r.end(), row);
    if (it != r.end()) cursor_ = int(it - r.begin());
    return change(row, id.back() == '+' ? 1 : -1, s);
}

void GameMenu::reset_tab(int tab, Settings& s) const {
    const Settings d;
    switch (tab) {
        case 0:  // Look (the window size and screen stay)
            s.scale = d.scale; s.vsync = d.vsync; s.fps_cap = d.fps_cap; s.art = d.art; s.ui_style = d.ui_style;
            s.workshop = d.workshop; s.carlot = d.carlot; s.auction = d.auction; s.wide_screen = d.wide_screen; s.parts_bin = d.parts_bin; s.layout = d.layout;
            break;
        case 1: s.sound_volume = d.sound_volume; s.music_volume = d.music_volume; s.voice_volume = d.voice_volume; s.voice_speed = d.voice_speed; break;
        case 2:  // Game (Overhauled or Classic stays)
            s.pause_unfocused = d.pause_unfocused; s.no_ask.clear(); s.holidays = d.holidays; s.job_timers = d.job_timers;
            break;
        case 3: reset_keys(s); s.drag_lock = d.drag_lock; s.controller = d.controller; s.pad.clear(); break;
        default: s.large_text = d.large_text; s.big_text = d.big_text; s.job_text = d.job_text; s.colorblind = d.colorblind; s.tooltips = d.tooltips;
                 s.attach_glow = d.attach_glow; break;
    }
}

void GameMenu::mouse_down(float x, float y) {
    pressed_.clear();
    for (const auto& sp : spots())
        if (inside(sp.rect, x, y)) pressed_ = sp.id;
}

std::string GameMenu::mouse_up(float x, float y, Settings& s) {
    std::string p = pressed_;
    pressed_.clear();
    if (!open() || p.empty()) return {};
    for (const auto& sp : spots())
        if (sp.id == p && inside(sp.rect, x, y)) return choose(p, s);
    return {};
}

std::string GameMenu::key(SDL_Keycode k, Settings& s) {
    if (!open()) return {};
    if (page_ == Page::setup) {  // a choice has to be made: Esc does nothing here
        if (k == SDLK_LEFT || k == SDLK_RIGHT || k == SDLK_TAB || k == SDLK_UP || k == SDLK_DOWN) {
            cursor_ = 1 - (cursor_ & 1);
            return "scroll";
        }
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_SPACE) return choose(kSetupIds[cursor_ & 1], s);
        return {};
    }
    if (page_ == Page::saves) {
        if (k == SDLK_ESCAPE || k == SDLK_RETURN || k == SDLK_KP_ENTER) return choose("ok", s);
        return {};
    }
    if (page_ == Page::records) {
        const int n = int(records_.photos.size());
        if (k == SDLK_ESCAPE || k == SDLK_RETURN || k == SDLK_KP_ENTER) return choose("ok", s);
        if (k == SDLK_TAB) return choose("tab" + std::to_string((rtab_ + 1) % kRecordTabs), s);
        if (rtab_ == kBadgesTab) {
            if (k == SDLK_LEFT || k == SDLK_PAGEUP) return choose("bprev", s);
            if (k == SDLK_RIGHT || k == SDLK_PAGEDOWN) return choose("bnext", s);
            return {};
        }
        if (rtab_ == kTitlesTab) {
            if (k == SDLK_LEFT || k == SDLK_PAGEUP) return choose("tprev", s);
            if (k == SDLK_RIGHT || k == SDLK_PAGEDOWN) return choose("tnext", s);
            return {};
        }
        if (rtab_ == kCollectTab) {
            if (k == SDLK_LEFT || k == SDLK_PAGEUP) return choose("cprev", s);
            if (k == SDLK_RIGHT || k == SDLK_PAGEDOWN) return choose("cnext", s);
            return {};
        }
        if (rtab_ != kPhotosTab) return {};
        if (photo_big_ >= 0 && (k == SDLK_LEFT || k == SDLK_RIGHT) && n > 0) {  // step through the photos
            photo_big_ = (photo_big_ + (k == SDLK_RIGHT ? 1 : n - 1)) % n;
            photo_page_ = photo_big_ / kPhotosPerPage;
            return "scroll";
        }
        if (k == SDLK_LEFT || k == SDLK_PAGEUP) return choose("prev", s);
        if (k == SDLK_RIGHT || k == SDLK_PAGEDOWN) return choose("next", s);
        return {};
    }
    if (page_ == Page::keys) {
        const int n = int(key_actions().size());
        if (waiting_key_) {  // Esc cancels; keys the game keeps for itself are refused
            waiting_key_ = false;
            if (k == SDLK_ESCAPE || !bindable(k)) return "scroll";
            bind_key(s, key_actions()[size_t(pick_)].id, k);
            return "keys";
        }
        if (k == SDLK_ESCAPE) return choose("ok", s);
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { waiting_key_ = true; return "scroll"; }
        if (k == SDLK_UP) pick_ = std::max(0, pick_ - 1);
        else if (k == SDLK_DOWN) pick_ = std::min(n - 1, pick_ + 1);
        else if (k == SDLK_PAGEUP) pick_ = std::max(0, pick_ - kKeyRows);
        else if (k == SDLK_PAGEDOWN) pick_ = std::min(n - 1, pick_ + kKeyRows);
        else return {};
        if (pick_ < scroll_) scroll_ = pick_;
        if (pick_ >= scroll_ + kKeyRows) scroll_ = pick_ - kKeyRows + 1;
        return "scroll";
    }
    if (page_ == Page::settings && !style_page_) {  // letters find a setting on any tab; Tab steps the tabs
        if (k == SDLK_ESCAPE && !find_.empty()) { find_.clear(); cursor_ = 0; return "scroll"; }
        if (k == SDLK_BACKSPACE) {
            if (find_.empty()) return {};
            find_.pop_back();
            cursor_ = 0;
            return "scroll";
        }
        if (k == SDLK_TAB) return choose("tab:" + std::to_string((tab_ + 1) % kTabs), s);
        if (((k >= SDLK_A && k <= SDLK_Z) || (k >= SDLK_0 && k <= SDLK_9) || (k == SDLK_SPACE && !find_.empty())) && find_.size() < 16) {
            find_ += char(k);
            cursor_ = 0;
            return "scroll";
        }
    }
    if (k == SDLK_ESCAPE) return choose(page_ == Page::menu ? "resume" : "ok", s);
    if (page_ == Page::changes) {
        const int n = int(changes().size());
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) return choose("ok", s);
        if (k == SDLK_UP) pick_ = std::max(0, pick_ - 1);
        else if (k == SDLK_DOWN) pick_ = std::min(n - 1, pick_ + 1);
        else if (k == SDLK_PAGEUP) pick_ = std::max(0, pick_ - kListRows);
        else if (k == SDLK_PAGEDOWN) pick_ = std::min(n - 1, pick_ + kListRows);
        else return {};
        if (pick_ < scroll_) scroll_ = pick_;
        if (pick_ >= scroll_ + kListRows) scroll_ = pick_ - kListRows + 1;
        return "scroll";
    }
    if (page_ == Page::settings && (k == SDLK_RETURN || k == SDLK_KP_ENTER) && cursor_ < int(rows().size()) && rows()[size_t(cursor_)] == "changes")
        return choose("changes+", s);
    if (page_ == Page::settings && (k == SDLK_RETURN || k == SDLK_KP_ENTER) && cursor_ < int(rows().size()) && rows()[size_t(cursor_)] == "styleopts")
        return choose("styleopts+", s);
    if (page_ == Page::settings && (k == SDLK_RETURN || k == SDLK_KP_ENTER) && cursor_ < int(rows().size()) && rows()[size_t(cursor_)] == "keys")
        return choose("keys+", s);
    if (page_ == Page::menu) {
        if (k == SDLK_RETURN || k == SDLK_KP_ENTER) return choose("resume", s);
        return {};
    }
    const auto rs = rows();
    const int n = int(rs.size());
    if (n == 0) return k == SDLK_RETURN || k == SDLK_KP_ENTER ? choose("ok", s) : std::string();
    cursor_ = std::min(cursor_, n - 1);
    switch (k) {
        case SDLK_RETURN: case SDLK_KP_ENTER: return choose("ok", s);
        case SDLK_UP: cursor_ = (cursor_ + n - 1) % n; return {};
        case SDLK_DOWN: cursor_ = (cursor_ + 1) % n; return {};
        case SDLK_LEFT: return change(rs[size_t(cursor_)], -1, s);
        case SDLK_RIGHT: return change(rs[size_t(cursor_)], 1, s);
        default: return {};
    }
}

void GameMenu::wheel(float dy) {
    if (page_ == Page::records && rtab_ == kTitlesTab && dy != 0) {
        Settings unused;
        choose(dy > 0 ? "tprev" : "tnext", unused);
        return;
    }
    if (page_ == Page::records && rtab_ == kCollectTab && dy != 0) {
        Settings unused;
        choose(dy > 0 ? "cprev" : "cnext", unused);
        return;
    }
    if (page_ == Page::records && rtab_ == kBadgesTab && dy != 0) {
        Settings unused;
        choose(dy > 0 ? "bprev" : "bnext", unused);
        return;
    }
    if (page_ == Page::records && rtab_ == kPhotosTab && photo_big_ < 0 && dy != 0) {
        Settings unused;
        choose(dy > 0 ? "prev" : "next", unused);
        return;
    }
    if (page_ == Page::keys) {
        const int n = int(key_actions().size());
        scroll_ = std::clamp(scroll_ + (dy > 0 ? -1 : dy < 0 ? 1 : 0), 0, std::max(0, n - kKeyRows));
        return;
    }
    if (page_ != Page::changes) return;
    const int n = int(changes().size());
    scroll_ = std::clamp(scroll_ + (dy > 0 ? -1 : dy < 0 ? 1 : 0), 0, std::max(0, n - kListRows));
}

std::string GameMenu::title() const {
    return page_ == Page::menu ? "Menu" : page_ == Page::changes ? "Changes" : page_ == Page::keys ? "Keys" : page_ == Page::saves ? "Saves" : page_ == Page::records ? "Garage Records" : page_ == Page::setup ? "Choose Your Game" : style_page_ ? "Style Options" : "Settings";
}

void GameMenu::draw(Draw2D& d, const Fonts& fonts, const Settings& s) const {
    if (!open()) return;
    const bool si = look_ == Look::signin;
    const FrameArt fa = frame_art(look_);
    const SDL_FRect f = frame();
    BitmapFont::audit_cover(f);
    bare_buttons_.clear();
    if (bare_) {  // the New Design drew the panel and its title; it draws these buttons as plates too
    } else if (page_ == Page::settings || page_ == Page::changes || page_ == Page::keys || page_ == Page::saves ||
        page_ == Page::records || page_ == Page::setup || (page_ == Page::menu && menu_ids().size() > 3))
        draw_frame9(d, fa.rel, fa.size, fa.inset, f);
    else d.draw(fa.rel, f.x, f.y);
    // The sign-in look's highlight: the original blue, or the UI style's accent (the style's sign-in paper).
    const SDL_Color hi = d.signin_light();
    const SDL_Color plate_mark = d.signin_ink();
    const BitmapFont& title_font = si ? fonts.signin : fonts.dialog_title;
    const BitmapFont& body = si ? fonts.signin : fonts.dialog;
    if (!bare_) title_font.draw(d, title(), si ? f.x + 26 : f.x + 42, si ? f.y + 7 : f.y + 9);

    // A plain button: the sign-in screen's framed plate, or a dialog button with its word painted over.
    auto button = [&](const Spot& sp, const std::string& label) {
        const bool down = pressed_ == sp.id;
        const SDL_FRect r = sp.rect;
        if (bare_) { bare_buttons_.push_back({sp.id, label, r, down}); return; }
        if (si) {
            d.fill_rect(r, down ? hi : SDL_Color{255, 255, 255, 255});
            d.frame_rect(r, {24, 24, 32, 255});
            d.frame_rect({r.x + 2, r.y + 2, r.w - 4, r.h - 4}, {24, 24, 32, 255});
            float o = down ? 1 : 0;
            body.draw(d, label, std::round(r.x + (r.w - float(body.width(label))) / 2 + o),
                      std::round(r.y + (r.h - float(body.height())) / 2 + o));
            return;
        }
        const std::string art = std::string(kDialogDir) + (down ? "okdn.png" : "okup.png");
        d.draw(art, r.x, r.y);
        const float o = down ? 1 : 0;
        // OK's letters sit in x 42..63; cover them with plain plate from further right.
        d.draw_part(art, {70 + o, 5 + o, 30, 20}, r.x + 38 + o, r.y + 5 + o);
        d.draw_part(art, {8 + o, 5 + o, 30, 20}, r.x + 8 + o, r.y + 5 + o);
        const BitmapFont::Cap keep(1.0f);  // the plate art is a fixed size: Large text keeps its letters as they are
        const BitmapFont& bf = fonts.dialog_title;
        bf.draw(d, label, std::round(r.x + (r.w - float(bf.width(label))) / 2 + o),
                std::round(r.y + (r.h - float(bf.height())) / 2 + o));
    };

    if (page_ == Page::setup) {  // two framed plates like the sign-in buttons: the name, then a line about it
        const auto sp = spots();
        const SDL_Color dark{24, 24, 32, 255};
        for (size_t i = 0; i < sp.size(); ++i) {
            const SDL_FRect r = sp[i].rect;
            if (sp[i].id == "manual_tick") {  // a little box and its words, like a sign-in plate
                const SDL_FRect b{r.x, r.y + 1, 14, 14};
                d.fill_rect(b, {255, 255, 255, 255});
                d.frame_rect(b, dark);
                if (setup_manual_) d.fill_rect({b.x + 3, b.y + 3, 8, 8}, {106, 112, 204, 255});
                body.draw(d, "Open the Shop Manual after this", b.x + 22, std::round(r.y + (r.h - float(body.height())) / 2));
                continue;
            }
            const bool down = pressed_ == sp[i].id, marked = int(i) == (cursor_ & 1);
            const float o = down ? 1 : 0;
            d.fill_rect(r, down || marked ? hi : SDL_Color{255, 255, 255, 255});
            d.frame_rect(r, dark);
            d.frame_rect({r.x + 2, r.y + 2, r.w - 4, r.h - 4}, dark);
            if (marked) d.frame_rect({r.x + 4, r.y + 4, r.w - 8, r.h - 8}, plate_mark);
            const std::string name = kSetupNames[i];
            const float lh = float(body.height()) + 2;
            title_font.draw(d, name, std::round(r.x + (r.w - float(title_font.width(name))) / 2 + o), r.y + 16 + o);
            d.fill_rect({std::round(r.x + 30 + o), r.y + 20 + lh + o, r.w - 60, 1}, dark);
            const auto lines = Fonts::wrap(body, kSetupLines[i], int(r.w - 24));
            float y = r.y + 30 + lh;
            for (const auto& l : lines) {
                body.draw(d, l, std::round(r.x + (r.w - float(body.width(l))) / 2 + o), y + o);
                y += lh;
            }
        }
        return;
    }
    if (page_ == Page::menu) {
        auto sp = spots();
        for (size_t i = 0; i < sp.size(); ++i) {
            if (si && sp[i].id == "settings") {  // the game's own (unused) SETTINGS button art
                d.draw(std::string(kSignInDir) + (pressed_ == sp[i].id ? "setdn.png" : "setup.png"),
                       std::round(sp[i].rect.x + (sp[i].rect.w - 94) / 2), sp[i].rect.y + 3);
                continue;
            }
            button(sp[i], menu_label(sp[i].id));
        }
        return;
    }

    const SDL_Color ink = si ? d.signin_ink() : SDL_Color{40, 30, 10, 255};
    const SDL_Color mark = si ? d.signin_light() : SDL_Color{150, 110, 20, 120};
    // Small arrow made of pixel rows (the sign-in font has no < or >). dir: -1 left, 1 right, -2 up, 2 down.
    auto arrow = [&](float cx, float cy, int dir, bool down) {
        float o = down ? 1 : 0;
        for (int i = 0; i < 5; ++i) {
            float h = float(2 * i + 1);
            if (dir == -2 || dir == 2) {
                float y = dir == -2 ? cy - 2 + float(i) : cy + 2 - float(i);
                d.fill_rect({cx - h / 2 + o, y + o, h, 1}, ink);
                continue;
            }
            float x = dir < 0 ? cx - 2 + float(i) : cx + 2 - float(i);
            d.fill_rect({x + o, cy - h / 2 + o, 1, h}, ink);
        }
    };
    const std::string ok_art = std::string(si ? kSignInDir : kDialogDir) + (pressed_ == "ok" ? "okdn.png" : "okup.png");

    if (page_ == Page::saves) {
        const auto sp = spots();
        auto small = [&](const Spot& b, const std::string& label) {  // a small framed plate
            const bool down = pressed_ == b.id;
            d.frame_rect(b.rect, ink);
            if (down) d.fill_rect({b.rect.x + 1, b.rect.y + 1, b.rect.w - 2, b.rect.h - 2}, mark);
            body.draw(d, label, std::round(b.rect.x + (b.rect.w - float(body.width(label))) / 2),
                      std::round(b.rect.y + (b.rect.h - float(body.height())) / 2));
        };
        for (size_t i = 0; i < saves_.size(); ++i) {
            const SaveInfo& sv = saves_[i];
            const float y = f.y + 44 + float(i) * kSaveRow + (i >= size_t(kAutoSaves) ? 10 : 0);
            if (i == size_t(kAutoSaves)) d.fill_rect({f.x + 18, y - 6, f.w - 36, 1}, ink);
            body.draw(d, save_label(sv.id), f.x + 22, y + 2);
            if (sv.exists) {
                char cash[32];
                std::snprintf(cash, sizeof cash, "$%d", int(std::lround(sv.cash)));
                body.draw(d, body.fit(sv.when.empty() ? "Saved" : sv.when, 120), f.x + 126, y + 2);
                body.draw(d, cash, f.x + 126, y + 3 + float(body.height()));
            } else {
                body.draw(d, "Empty", f.x + 126, y + 2);
            }
            for (const auto& b : sp) {
                if (b.id == "load:" + sv.id) small(b, confirm_ == b.id ? "Sure" : "Load");
                if (b.id == "save:" + sv.id) small(b, confirm_ == b.id ? "Sure" : "Save");
            }
        }
        for (const auto& b : sp) if (b.id == "folder") small(b, "Folder");
        const Spot ok = sp.back();
        if (bare_) bare_buttons_.push_back({ok.id, "OK", ok.rect, pressed_ == ok.id});
        else d.draw(ok_art, ok.rect.x, ok.rect.y);
        return;
    }
    if (page_ == Page::records) {
        const auto sp = spots();
        static const char* kTabs[] = {"Stats", "Achievements", "Photos", "Titles", "Money", "Collection"};
        for (const auto& b : sp) {  // bookmarks: the chosen one filled in
            if (b.id.rfind("tab", 0) != 0) continue;
            const int t = std::atoi(b.id.c_str() + 3);
            if (t == rtab_ || pressed_ == b.id) d.fill_rect({b.rect.x + 1, b.rect.y + 1, b.rect.w - 2, b.rect.h - 2}, mark);
            d.frame_rect(b.rect, ink);
            // a word wider than its bookmark (big text, the narrow New Design panel) drops to the small letters
            const BitmapFont& tf = float(body.width(kTabs[t])) > b.rect.w - 4 ? fonts.tiny_black : body;
            tf.draw(d, kTabs[t], std::round(b.rect.x + (b.rect.w - float(tf.width(kTabs[t]))) / 2),
                    std::round(b.rect.y + (b.rect.h - float(tf.height())) / 2));
        }
        d.fill_rect({f.x + 18, f.y + 56, f.w - 36, 1}, ink);
        if (rtab_ == kBadgesTab) {  // ten a page: the medal, its name, its goal (or ???), the date earned
            const auto& bl = records_.badges;
            int got = 0;
            for (const auto& b : bl) got += b.earned ? 1 : 0;
            const std::string count = std::to_string(got) + " of " + std::to_string(bl.size()) + " earned";
            body.draw(d, count, f.x + 22, f.y + 353);  // the bottom line: earned on the left, secrets on the right
            if (!records_.secrets.empty()) {
                const std::string sl = body.fit(records_.secrets, int(f.w / 2 - 130));
                body.draw(d, sl, std::round(f.x + f.w - 22 - float(body.width(sl))), f.y + 353);
            }
            const float colw = (f.w - 60) / 2;
            for (int i = 0; i < kBadgesPerPage; ++i) {
                const size_t at = size_t(badge_page_ * kBadgesPerPage + i);
                if (at >= bl.size()) break;
                const auto& b = bl[at];
                const float x = f.x + 22 + (i % 2) * (colw + 16), y = f.y + 64 + float(i / 2) * 70;
                d.draw(b.image, x, y + 6, true);
                const float tx = x + 46, tw = colw - 46, lh = float(body.height()) + 1;
                body.draw(d, body.fit(b.name, int(tw)), tx, y + 2);
                float ly = y + 2 + lh;
                int lines = 0;
                for (const auto& l : Fonts::wrap(body, b.goal, int(tw))) {
                    if (++lines > (b.earned ? 2 : 3)) break;
                    body.draw(d, l, tx, ly);
                    ly += lh;
                }
                if (b.earned) body.draw(d, body.fit("Earned " + b.date, int(tw)), tx, ly);  // right under its goal
            }
            for (const auto& b : sp)
                if (b.id == "bprev" || b.id == "bnext") arrow(b.rect.x + 11, b.rect.y + 10, b.id == "bprev" ? -1 : 1, pressed_ == b.id);
            const int bpages = std::max(1, (int(bl.size()) + kBadgesPerPage - 1) / kBadgesPerPage);
            const std::string pg = "Page " + std::to_string(badge_page_ + 1) + " of " + std::to_string(bpages);
            body.draw(d, pg, std::round(f.x + (f.w - float(body.width(pg))) / 2), f.y + 353);
        } else if (rtab_ == kTitlesTab) {  // every title earned: how, when, Rare / Secret with a note; a click wears it
            const auto& tl = records_.titles;
            if (tl.empty()) {
                const std::string t = "No titles yet";
                body.draw(d, t, std::round(f.x + (f.w - float(body.width(t))) / 2), f.y + 180);
            }
            const float lh = float(body.height()) + 1;
            for (const auto& b : sp) {
                if (b.id.rfind("title", 0) != 0 || b.id == "tprev" || b.id == "tnext") continue;
                const auto& t = tl[size_t(std::atoi(b.id.c_str() + 5))];
                if (t.shown || pressed_ == b.id) d.fill_rect({b.rect.x + 1, b.rect.y + 1, b.rect.w - 2, b.rect.h - 2}, mark);
                d.frame_rect(b.rect, ink);
                const float x = b.rect.x + 8, w = b.rect.w - 16;
                std::string tag = t.rare && t.secret ? "Rare, Secret" : t.rare ? "Rare" : t.secret ? "Secret" : "";
                if (t.shown) tag = tag.empty() ? "Showing" : tag + ", Showing";
                const float tagw = tag.empty() ? 0 : float(body.width(tag));
                float y = b.rect.y + 4;
                body.draw(d, body.fit(t.name, int(w - tagw - 10)), x, y);
                if (!tag.empty()) body.draw(d, tag, std::round(x + w - tagw), y);
                y += lh;
                body.draw(d, body.fit(t.how + (t.date.empty() ? "" : ", " + t.date), int(w)), x, y);
                y += lh;
                if (!t.note.empty()) body.draw(d, body.fit(t.note, int(w)), x, y);
            }
            for (const auto& b : sp)
                if (b.id == "tprev" || b.id == "tnext") arrow(b.rect.x + 11, b.rect.y + 10, b.id == "tprev" ? -1 : 1, pressed_ == b.id);
            const int tpages = std::max(1, (int(tl.size()) + kTitlesPerPage - 1) / kTitlesPerPage);
            const std::string pg = "Page " + std::to_string(title_page_ + 1) + " of " + std::to_string(tpages);
            body.draw(d, pg, std::round(f.x + (f.w - float(body.width(pg))) / 2), f.y + 353);
        } else if (rtab_ == kMoneyTab) {  // economy B3: this week's In and Out, older weeks with the arrows
            const auto& mw = records_.money;
            if (mw.empty()) {
                const std::string t = "No money in or out yet";
                body.draw(d, t, std::round(f.x + (f.w - float(body.width(t))) / 2), f.y + 180);
            } else {
                const auto& wk = mw[size_t(std::clamp(money_page_, 0, int(mw.size()) - 1))];
                body.draw(d, wk.title, std::round(f.x + (f.w - float(body.width(wk.title))) / 2), f.y + 64);
                const float colw = (f.w - 60) / 2;
                auto column = [&](const char* head, const std::vector<std::pair<std::string, std::string>>& rows, float x) {
                    body.draw(d, head, x, f.y + 88);
                    d.fill_rect({x, f.y + 88 + kLine, colw, 1}, ink);
                    for (size_t i = 0; i < rows.size() && i < 11; ++i) {
                        const float y = f.y + 94 + kLine + float(i) * kLine;
                        if (i % 2 == 1) d.fill_rect({x - 4, y, colw + 8, kLine}, mark);
                        const float ty = std::round(y + (kLine - float(body.height())) / 2);
                        const std::string v = body.fit(rows[i].second, int(colw / 2));
                        body.draw(d, body.fit(rows[i].first, int(colw) - body.width(v) - 8), x, ty);
                        body.draw(d, v, std::round(x + colw - float(body.width(v))), ty);
                    }
                };
                column("In", wk.in, f.x + 22);
                column("Out", wk.out, f.x + 22 + colw + 16);
                const std::string net = "This week: " + wk.net;
                body.draw(d, net, std::round(f.x + (f.w - float(body.width(net))) / 2), f.y + 326);
                for (const auto& b : sp)
                    if (b.id == "mprev" || b.id == "mnext") arrow(b.rect.x + 11, b.rect.y + 10, b.id == "mprev" ? -1 : 1, pressed_ == b.id);
                if (mw.size() > 1) {
                    const std::string pg = "Week " + std::to_string(money_page_ + 1) + " of " + std::to_string(mw.size()) + " shown";
                    body.draw(d, pg, std::round(f.x + (f.w - float(body.width(pg))) / 2), f.y + 353);
                }
            }
        } else if (rtab_ == kCollectTab) {  // U15: group, name, Open or how to get it
            const auto& cl = records_.collection;
            int got = 0;
            for (const auto& c : cl) got += c.open ? 1 : 0;
            const std::string count = std::to_string(got) + " of " + std::to_string(cl.size()) + " open";
            body.draw(d, count, f.x + 22, f.y + 353);
            const float gw = 74, nw = 176, x = f.x + 22, w = f.w - 44;
            for (int i = 0; i < kCollectPerPage; ++i) {
                const size_t at = size_t(collect_page_ * kCollectPerPage + i);
                if (at >= cl.size()) break;
                const auto& c = cl[at];
                const float y = f.y + 64 + float(i) * (kLine + 2);
                if (i % 2 == 1) d.fill_rect({x - 4, y, w + 8, kLine}, mark);
                const float ty = std::round(y + (kLine - float(body.height())) / 2);
                body.draw(d, body.fit(c.group, int(gw - 6)), x, ty);
                body.draw(d, body.fit(c.name, int(nw - 6)), x + gw, ty);
                const std::string h = body.fit(c.open ? std::string("Open") : c.hint, int(w - gw - nw));
                body.draw(d, h, std::round(x + w - float(body.width(h))), ty);
            }
            for (const auto& b : sp)
                if (b.id == "cprev" || b.id == "cnext") arrow(b.rect.x + 11, b.rect.y + 10, b.id == "cprev" ? -1 : 1, pressed_ == b.id);
            const int cpages = std::max(1, (int(cl.size()) + kCollectPerPage - 1) / kCollectPerPage);
            const std::string pg = "Page " + std::to_string(collect_page_ + 1) + " of " + std::to_string(cpages);
            body.draw(d, pg, std::round(f.x + (f.w - float(body.width(pg))) / 2), f.y + 353);
        } else if (rtab_ == kStatsTab) {  // two columns of label ... value
            const auto& st = records_.stats;
            const size_t half = (st.size() + 1) / 2;
            const float colw = (f.w - 60) / 2;
            // rows close up as more stats arrive, to stay clear of OK (down to the letters' own height)
            // too many for the page font: the small print, as the Manual's
            const bool crowded = float(half) * kLine > f.h - 118;
            const BitmapFont& sf = crowded && !si ? fonts.tiny_black : body;
            const float step = std::max(float(sf.height()) + 3, std::min(kLine + 9, (f.h - 118) / float(std::max<size_t>(half, 1))));
            for (size_t i = 0; i < st.size(); ++i) {
                const float x = f.x + 22 + (i < half ? 0 : colw + 16);
                const float y = f.y + 70 + float(i < half ? i : i - half) * step;
                if ((i < half ? i : i - half) % 2 == 1) d.fill_rect({x - 4, y, colw + 8, std::min(kLine, step)}, mark);
                const float ty = std::round(y + (std::min(kLine, step) - float(sf.height())) / 2);
                const std::string v = sf.fit(st[i].second, int(colw / 2));
                sf.draw(d, sf.fit(st[i].first, int(colw) - sf.width(v) - 8), x, ty);
                sf.draw(d, v, std::round(x + colw - float(sf.width(v))), ty);
            }
        } else {
            const int n = int(records_.photos.size());
            if (n == 0) {
                const std::string t = "No photos yet";
                body.draw(d, t, std::round(f.x + (f.w - float(body.width(t))) / 2), f.y + 180);
            }
            for (const auto& b : sp) {
                if (b.id == "big") {
                    d.fill_rect(b.rect, {0, 0, 0, 255});
                    d.draw_file(records_.photos[size_t(photo_big_)], b.rect);
                    d.frame_rect(b.rect, ink);
                    const std::string cap = "Photo " + std::to_string(photo_big_ + 1) + " of " + std::to_string(n);
                    body.draw(d, cap, std::round(f.x + (f.w - float(body.width(cap))) / 2), b.rect.y + b.rect.h + 6);
                } else if (b.id.rfind("photo", 0) == 0) {
                    const int at = std::atoi(b.id.c_str() + 5);
                    d.fill_rect(b.rect, {0, 0, 0, 255});
                    if (!d.draw_file(records_.photos[size_t(at)], b.rect)) d.fill_rect(b.rect, {77, 74, 77, 255});
                    d.frame_rect(b.rect, ink);
                    if (pressed_ == b.id) d.frame_rect({b.rect.x + 1, b.rect.y + 1, b.rect.w - 2, b.rect.h - 2}, ink);
                    const std::string cap = "Photo " + std::to_string(at + 1);
                    body.draw(d, cap, std::round(b.rect.x + (b.rect.w - float(body.width(cap))) / 2), b.rect.y + b.rect.h + 4);
                } else if (b.id == "prev" || b.id == "next") {
                    arrow(b.rect.x + 11, b.rect.y + 10, b.id == "prev" ? -1 : 1, pressed_ == b.id);
                }
            }
            if (photo_big_ < 0 && n > 0) {
                const int pages = std::max(1, (n + kPhotosPerPage - 1) / kPhotosPerPage);
                const std::string pg = "Page " + std::to_string(photo_page_ + 1) + " of " + std::to_string(pages);
                body.draw(d, pg, std::round(f.x + (f.w - float(body.width(pg))) / 2), f.y + 333);
            }
        }
        const Spot ok = sp.back();
        if (bare_) bare_buttons_.push_back({ok.id, "OK", ok.rect, pressed_ == ok.id});
        else d.draw(ok_art, ok.rect.x, ok.rect.y);
        return;
    }
    if (page_ == Page::keys) {
        const auto& list = key_actions();
        const int n = int(list.size());
        const SDL_FRect box{f.x + 16, f.y + 38, f.w - 32, kKeyRows * kLine + 4};
        d.frame_rect(box, ink);
        for (int i = 0; i < kKeyRows && scroll_ + i < n; ++i) {
            const KeyAction& a = list[size_t(scroll_ + i)];
            const float y = f.y + 40 + float(i) * kLine;
            if (scroll_ + i == pick_) d.fill_rect({f.x + 18, y, f.w - 58, kLine}, mark);
            const float ty = std::round(y + (kLine - float(body.height())) / 2);
            const std::string kn = waiting_key_ && scroll_ + i == pick_ ? "Press a key" : key_name(bound_key(s, a.id));
            body.draw(d, body.fit_large(a.label, int(f.w) - 76 - std::min(110, body.width(kn))), f.x + 24, ty);
            body.draw(d, body.fit(kn, 110), std::round(f.x + f.w - 44 - float(std::min(110, body.width(kn)))), ty);
        }
        const float bx = f.x + f.w - 36, by = f.y + 40, bh = kKeyRows * kLine;
        d.fill_rect({bx, by, 1, bh}, ink);
        arrow(bx + 9, by + 9, -2, pressed_ == "up");
        arrow(bx + 9, by + bh - 9, 2, pressed_ == "down");
        if (n > kKeyRows) {
            float track = bh - 40, th = std::max(10.0f, track * float(kKeyRows) / float(n));
            float ty = by + 20 + (track - th) * float(scroll_) / float(n - kKeyRows);
            d.fill_rect({bx + 5, ty, 9, th}, ink);
        }
        auto sp = spots();
        button(sp[sp.size() - 3], "Picture");
        button(sp[sp.size() - 2], "Reset");
        const Spot ok = sp.back();
        if (bare_) bare_buttons_.push_back({ok.id, "OK", ok.rect, pressed_ == ok.id});
        else d.draw(ok_art, ok.rect.x, ok.rect.y);
        return;
    }
    if (page_ == Page::changes) {
        const auto& list = changes();
        const int n = int(list.size());
        const SDL_FRect box{f.x + 16, f.y + 38, f.w - 32, kListRows * kLine + 4};
        d.frame_rect(box, ink);
        for (int i = 0; i < kListRows && scroll_ + i < n; ++i) {
            const Change& c = list[size_t(scroll_ + i)];
            const float y = f.y + 40 + float(i) * kLine;
            if (scroll_ + i == pick_) d.fill_rect({f.x + 18, y, f.w - 58, kLine}, mark);
            const float ty = std::round(y + (kLine - float(body.height())) / 2);
            const char* tag = c.switched ? "Overhauled" : "Added";
            body.draw(d, body.fit(c.name, int(f.w) - 82 - body.width("Overhauled")), f.x + 24, ty);
            body.draw(d, tag, std::round(f.x + f.w - 44 - float(body.width(tag))), ty);
        }
        // Scroll bar: arrows at the ends, a thumb for the part shown.
        const float bx = f.x + f.w - 36, by = f.y + 40, bh = kListRows * kLine;
        d.fill_rect({bx, by, 1, bh}, ink);
        arrow(bx + 9, by + 9, -2, pressed_ == "up");
        arrow(bx + 9, by + bh - 9, 2, pressed_ == "down");
        if (n > kListRows) {
            float track = bh - 40, th = std::max(10.0f, track * float(kListRows) / float(n));
            float ty = by + 20 + (track - th) * float(scroll_) / float(n - kListRows);
            d.fill_rect({bx + 5, ty, 9, th}, ink);
        }
        // The chosen line, explained.
        float y = box.y + box.h + 8;
        if (pick_ >= 0 && pick_ < n)
            for (const auto& l : Fonts::wrap(body, classic_words(list[size_t(pick_)].about), int(f.w) - 40)) {
                if (y + float(body.height()) > f.y + f.h - 46) break;
                body.draw(d, l, f.x + 20, y);
                y += float(body.height()) + 2;
            }
        const Spot ok = spots().back();
        if (bare_) bare_buttons_.push_back({ok.id, "OK", ok.rect, pressed_ == ok.id});
        else d.draw(ok_art, ok.rect.x, ok.rect.y);
        return;
    }
    float y = f.y + 40;
    int row_i = 0;
    const BitmapFont::Cap cap(1.1f);  // Large text a little bigger only
    const float rh = style_page_ ? kRowLine : kRowH;
    if (style_page_) {
        body.draw(d, "UI Style", f.x + 18, std::round(y + (kRowLine - float(body.height())) / 2));
        d.fill_rect({f.x + 24 + float(body.width("UI Style")), std::round(y + kRowLine / 2), f.w - 42 - float(body.width("UI Style")), 1}, ink);
        y += kRowLine;
    } else {  // the tabs: the one shown filled; none while a search shows rows from every tab
        const auto names = tab_names();
        const auto sp = spots();
        for (int t = 0; t < kTabs && t < int(sp.size()); ++t) {
            const SDL_FRect r = sp[size_t(t)].rect;
            const bool on = find_.empty() && t == tab_;
            d.frame_rect(r, ink);
            if (on) d.fill_rect({r.x + 1, r.y + 1, r.w - 2, r.h - 2}, mark);
            const std::string nm = body.fit(names[size_t(t)], int(r.w) - 4);
            body.draw(d, nm, std::round(r.x + (r.w - float(body.width(nm))) / 2), std::round(r.y + (r.h - float(body.height())) / 2));
        }
        y += kTabH + 8;
    }
    const auto lines = GameMenu_lines(style_page_, tab_, find_);
    if (lines.empty()) body.draw(d, "No setting by that name", f.x + 30, std::round(y + (rh - float(body.height())) / 2));
    for (const auto& l : lines) {
        if (row_i == cursor_) d.fill_rect({f.x + 24, y + 1, f.w - 32, rh - 2}, mark);
        const bool locked = std::string(l.row) == "style" && s.style_unlocks && locked_.count(s.ui_style);
        body.draw(d, body.fit_large(locked ? std::string(l.label) + " (Locked)" : std::string(l.label), 138), f.x + 30,
                  std::round(y + (rh - float(body.height())) / 2));
        std::string v = body.fit(value_text(l.row, s), 156);
        body.draw(d, v, std::round(f.x + 262 - float(body.width(v)) / 2), std::round(y + (rh - float(body.height())) / 2));
        arrow(f.x + 178, y + rh / 2, -1, pressed_ == std::string(l.row) + "-");
        arrow(f.x + 346, y + rh / 2, 1, pressed_ == std::string(l.row) + "+");
        ++row_i;
        y += rh;
    }
    if (!style_page_) {  // the search line: type to find a setting on any tab
        const float fy = f.y + f.h - 70;
        const std::string line = find_.empty() ? "Type to find a setting" : "Find: " + find_ + "_";
        body.draw(d, body.fit(line, int(f.w) - 48), f.x + 24, fy);
        auto sp = spots();
        if (find_.empty()) button(sp[sp.size() - 2], "Reset");
    }
    if (style_page_) {  // the style chosen, as a small picture of its workshop
        const SDL_FRect pr{std::round(f.x + (f.w - kPreviewW) / 2), std::round(y + 12), kPreviewW, kPreviewH};
        d.fill_rect({pr.x - 2, pr.y - 2, pr.w + 4, pr.h + 4}, ink);
        if (s.ui_style == "classic" || !d.draw_fit("skins/" + s.ui_style + "/preview.png", pr.x, pr.y, pr.w, pr.h))
            d.draw_fit("gfx/Gfx24/workshopup.png", pr.x, pr.y, pr.w, pr.h);
    }
    const Spot ok = spots().back();
    if (bare_) bare_buttons_.push_back({ok.id, "OK", ok.rect, pressed_ == ok.id});
    else d.draw(std::string(si ? kSignInDir : kDialogDir) + (pressed_ == "ok" ? "okdn.png" : "okup.png"), ok.rect.x, ok.rect.y);
}

}  // namespace gh
