#include "keypicture.h"

#include <algorithm>
#include <cmath>
#include <map>

#include "draw2d.h"
#include "font.h"
#include "keys.h"
#include "settings.h"

namespace gh {

namespace {
enum Tab { tAll, tWorkshop, tLot, tJunk, tAuction, tCatalog, tEditors, tPhoto, tCount };

struct ActionInfo { const char* id; const char* short_label; const char* cat; std::vector<int> tabs; };
// Where each shortcut works and how it is written on its key. A shortcut missing here still shows (its own
// label, every tab), so a new key never drops off the picture.
const std::vector<ActionInfo>& action_info() {
    static const std::vector<int> places{tWorkshop, tLot, tJunk, tAuction, tCatalog};
    static const std::vector<ActionInfo> v = {
        {"tab_complete", "Complete", "tab", {tWorkshop}},
        {"tab_engine", "Engine", "tab", {tWorkshop}},
        {"tab_body", "Body", "tab", {tWorkshop}},
        {"tab_gear", "Running Gear", "tab", {tWorkshop}},
        {"tab_interior", "Interior", "tab", {tWorkshop}},
        {"workshop", "Workshop", "place", places},
        {"catalog", "Catalog", "place", places},
        {"carlot", "Car Lot", "place", places},
        {"junkyard", "Junkyard", "place", places},
        {"auction", "Auction", "place", places},
        {"jobhelp", "Job / Help", "tool", {tWorkshop}},
        {"condition", "Condition", "tool", {tWorkshop}},
        {"photo", "Photo", "tool", {tWorkshop, tLot, tPhoto}},
        {"photo_take", "Take Photo", "tool", {tPhoto}},
        {"view_front", "Front", "camera", {tWorkshop, tLot, tAuction, tPhoto}},
        {"view_side", "Side", "camera", {tWorkshop, tLot, tAuction, tPhoto}},
        {"view_top", "Top", "camera", {tWorkshop, tLot, tAuction, tPhoto}},
        {"view_low", "Low", "camera", {tWorkshop, tLot, tAuction, tPhoto}},
        {"view_reset", "Start View", "camera", {tWorkshop, tLot, tAuction, tPhoto}},
        {"records", "Records", "tool", places},
        {"manual", "Manual", "tool", {tAll}},
        {"logbook", "Logbook", "tool", {tWorkshop, tLot}},
        {"stock_sheet", "Stock Sheet", "tool", {tWorkshop, tJunk, tCatalog, tAuction}},
        {"bay_prev", "Prev Bay", "tool", {tWorkshop}},
        {"bay_next", "Next Bay", "tool", {tWorkshop}},
        {"keysheet", "Keys (hold)", "tool", {tAll}},
    };
    return v;
}
const ActionInfo* info_for(const std::string& id) {
    for (const auto& a : action_info()) if (id == a.id) return &a;
    return nullptr;
}

KeyUse fixed_use(const FixedKey& f) {
    KeyUse u;
    u.fixed = true;
    u.id = std::string("fixed:") + (*f.screen ? f.screen : "all");
    u.label = f.label;
    const std::string scr = f.screen;
    switch (f.key) {
        case SDLK_ESCAPE: u.short_label = "Menu / Back"; u.cat = "menu"; u.tabs = {tAll}; break;
        case SDLK_F1: u.short_label = "Sharp"; u.cat = "display"; u.tabs = {tAll}; break;
        case SDLK_F2: u.short_label = "Smooth"; u.cat = "display"; u.tabs = {tAll}; break;
        case SDLK_F3: u.short_label = "Pixel"; u.cat = "display"; u.tabs = {tAll}; break;
        case SDLK_F4: u.short_label = "Art"; u.cat = "display"; u.tabs = {tAll}; break;
        case SDLK_F11: u.short_label = "Full Screen"; u.cat = "display"; u.tabs = {tAll}; break;
        case SDLK_LEFT: case SDLK_RIGHT: case SDLK_UP: case SDLK_DOWN:
            u.short_label = "Turn"; u.cat = "camera"; u.tabs = {tWorkshop, tLot, tAuction, tEditors, tPhoto}; break;
        case SDLK_PAGEUP: case SDLK_PAGEDOWN: u.short_label = "Scroll"; u.cat = "list"; u.tabs = {tAll}; break;
        default:
            u.cat = "list";
            if (scr == "catalog") { u.short_label = "Find"; u.tabs = {tCatalog}; }
            else if (scr == "modeler" || scr == "editor") { u.short_label = "Delete"; u.tabs = {tEditors}; }
            else { u.short_label = f.label; u.tabs = {tAll}; }
    }
    return u;
}
}  // namespace

const std::vector<KeyCap>& keyboard_layout() {
    static const std::vector<KeyCap> v = [] {
        std::vector<KeyCap> out;
        auto row = [&](float y, float x, std::initializer_list<std::tuple<SDL_Keycode, const char*, float>> keys) {
            for (const auto& [k, c, w] : keys) {
                if (k != SDLK_UNKNOWN) out.push_back({k, c, x, y, w});
                x += w;
            }
        };
        const SDL_Keycode gap = SDLK_UNKNOWN;
        row(0, 0, {{SDLK_ESCAPE, "Esc", 1}, {gap, "", 1}, {SDLK_F1, "F1", 1}, {SDLK_F2, "F2", 1}, {SDLK_F3, "F3", 1},
                   {SDLK_F4, "F4", 1}, {gap, "", .5f}, {SDLK_F5, "F5", 1}, {SDLK_F6, "F6", 1}, {SDLK_F7, "F7", 1},
                   {SDLK_F8, "F8", 1}, {gap, "", .5f}, {SDLK_F9, "F9", 1}, {SDLK_F10, "F10", 1}, {SDLK_F11, "F11", 1},
                   {SDLK_F12, "F12", 1}});
        row(1.25f, 0, {{SDLK_GRAVE, "`", 1}, {SDLK_1, "1", 1}, {SDLK_2, "2", 1}, {SDLK_3, "3", 1}, {SDLK_4, "4", 1},
                       {SDLK_5, "5", 1}, {SDLK_6, "6", 1}, {SDLK_7, "7", 1}, {SDLK_8, "8", 1}, {SDLK_9, "9", 1},
                       {SDLK_0, "0", 1}, {SDLK_MINUS, "-", 1}, {SDLK_EQUALS, "=", 1}, {SDLK_BACKSPACE, "Backspace", 2}});
        row(2.25f, 0, {{SDLK_TAB, "Tab", 1.5f}, {SDLK_Q, "Q", 1}, {SDLK_W, "W", 1}, {SDLK_E, "E", 1}, {SDLK_R, "R", 1},
                       {SDLK_T, "T", 1}, {SDLK_Y, "Y", 1}, {SDLK_U, "U", 1}, {SDLK_I, "I", 1}, {SDLK_O, "O", 1},
                       {SDLK_P, "P", 1}, {SDLK_LEFTBRACKET, "L Br", 1}, {SDLK_RIGHTBRACKET, "R Br", 1},
                       {SDLK_BACKSLASH, "\\", 1.5f}});
        row(3.25f, 0, {{SDLK_CAPSLOCK, "Caps", 1.75f}, {SDLK_A, "A", 1}, {SDLK_S, "S", 1}, {SDLK_D, "D", 1},
                       {SDLK_F, "F", 1}, {SDLK_G, "G", 1}, {SDLK_H, "H", 1}, {SDLK_J, "J", 1}, {SDLK_K, "K", 1},
                       {SDLK_L, "L", 1}, {SDLK_SEMICOLON, ";", 1}, {SDLK_APOSTROPHE, "'", 1}, {SDLK_RETURN, "Enter", 2.25f}});
        row(4.25f, 0, {{SDLK_LSHIFT, "Shift", 2.25f}, {SDLK_Z, "Z", 1}, {SDLK_X, "X", 1}, {SDLK_C, "C", 1},
                       {SDLK_V, "V", 1}, {SDLK_B, "B", 1}, {SDLK_N, "N", 1}, {SDLK_M, "M", 1}, {SDLK_COMMA, ",", 1},
                       {SDLK_PERIOD, ".", 1}, {SDLK_SLASH, "/", 1}, {SDLK_RSHIFT, "Shift", 2.75f}});
        row(5.25f, 0, {{SDLK_LCTRL, "Ctrl", 1.25f}, {SDLK_LGUI, "Win", 1.25f}, {SDLK_LALT, "Alt", 1.25f},
                       {SDLK_SPACE, "Space", 6.25f}, {SDLK_RALT, "Alt", 1.25f}, {SDLK_RGUI, "Win", 1.25f},
                       {SDLK_APPLICATION, "Menu", 1.25f}, {SDLK_RCTRL, "Ctrl", 1.25f}});
        row(0, 15.25f, {{SDLK_PRINTSCREEN, "PrtSc", 1}, {SDLK_SCROLLLOCK, "ScrLk", 1}, {SDLK_PAUSE, "Pause", 1}});
        row(1.25f, 15.25f, {{SDLK_INSERT, "Ins", 1}, {SDLK_HOME, "Home", 1}, {SDLK_PAGEUP, "PgUp", 1}});
        row(2.25f, 15.25f, {{SDLK_DELETE, "Del", 1}, {SDLK_END, "End", 1}, {SDLK_PAGEDOWN, "PgDn", 1}});
        row(4.25f, 16.25f, {{SDLK_UP, "Up", 1}});
        row(5.25f, 15.25f, {{SDLK_LEFT, "Left", 1}, {SDLK_DOWN, "Down", 1}, {SDLK_RIGHT, "Right", 1}});
        return out;
    }();
    return v;
}

const KeyCap* layout_cap(SDL_Keycode k) {
    for (const auto& c : keyboard_layout()) if (c.key == k) return &c;
    return nullptr;
}

bool enhanced_only_key(const std::string& id) {
    return id == "tab_interior" || id == "records" || id == "logbook" || id == "stock_sheet" || id == "manual" ||
           id == "keysheet" || id == "bay_prev" || id == "bay_next";
}

std::vector<std::pair<SDL_Keycode, std::vector<KeyUse>>> key_uses(const Settings& s, bool original) {
    std::vector<std::pair<SDL_Keycode, std::vector<KeyUse>>> out;
    auto add = [&](SDL_Keycode k, KeyUse u) {
        for (auto& [kk, v] : out) if (kk == k) { v.push_back(std::move(u)); return; }
        out.push_back({k, {std::move(u)}});
    };
    for (const auto& a : key_actions()) {
        if (original && enhanced_only_key(a.id)) continue;
        const SDL_Keycode k = bound_key(s, a.id);
        if (k == SDLK_UNKNOWN) continue;
        KeyUse u;
        u.id = a.id;
        u.label = a.label;
        if (const ActionInfo* i = info_for(a.id)) { u.short_label = i->short_label; u.cat = i->cat; u.tabs = i->tabs; }
        else { u.short_label = a.label; u.cat = "tool"; u.tabs = {tAll}; }
        add(k, std::move(u));
    }
    for (const auto& f : fixed_keys()) {
        add(f.key, fixed_use(f));
        // one line in the fixed list stands for a pair or set of keys
        if (f.key == SDLK_PAGEUP) add(SDLK_PAGEDOWN, fixed_use(f));
        if (f.key == SDLK_LEFT)
            for (SDL_Keycode k : {SDLK_RIGHT, SDLK_UP, SDLK_DOWN}) add(k, fixed_use(f));
    }
    return out;
}

const std::vector<std::string>& keypic_tabs() {
    static const std::vector<std::string> v{"All", "Workshop", "Car Lot", "Junkyard", "Auction", "Catalog", "Editors", "Photo"};
    return v;
}

int keypic_tab_for_screen(const std::string& screen, bool photo) {
    if (photo) return tPhoto;
    if (screen == "workshop") return tWorkshop;
    if (screen == "carlot") return tLot;
    if (screen == "junkyard") return tJunk;
    if (screen == "auction") return tAuction;
    if (screen == "catalog") return tCatalog;
    if (screen == "editor" || screen == "modeler") return tEditors;
    return tAll;
}

bool use_on_tab(const KeyUse& u, int tab) {
    if (tab == tAll) return true;
    for (int t : u.tabs) if (t == tAll || t == tab) return true;
    return false;
}

std::vector<MouseUse> mouse_uses(int tab, bool original, bool drag_lock) {
    if (tab == tPhoto) return {{"Left", "Take the photo"}, {"Right", "Hold to turn the view"}, {"Middle", "Nothing"}, {"Wheel", "Zoom in and out"}};
    if (original && tab != tEditors)
        return {{"Left", "Click; drag parts to the car, Repair or Junk"}, {"Right", "Nothing (Original mode)"},
                {"Middle", "Nothing"}, {"Wheel", "Scroll lists"}};
    if (tab == tEditors) return {{"Left", "Click; drag pieces and bolts"}, {"Right", "Hold to turn the view"}, {"Middle", "Nothing"}, {"Wheel", "Zoom in and out"}};
    std::string left = drag_lock ? "Click a part to pick it up, click again to drop it" : "Click; drag parts to the car, Repair or Junk";
    std::string right = drag_lock ? "Hold to turn the view; lets go of a held part" : "Hold to turn the view";
    if (tab == tWorkshop || tab == tAll) return {{"Left", left}, {"Right", right}, {"Middle", "Zoom to the part under the pointer"}, {"Wheel", "Zoom in and out; scroll lists"}};
    if (tab == tLot) return {{"Left", "Click a car or a button"}, {"Right", "Hold to turn the view"}, {"Middle", "Zoom to the part under the pointer"}, {"Wheel", "Zoom in and out"}};
    if (tab == tCatalog) return {{"Left", "Click; drag the page corner"}, {"Right", "Nothing"}, {"Middle", "Nothing"}, {"Wheel", "Scroll lists"}};
    return {{"Left", "Click"}, {"Right", "Hold to turn the view"}, {"Middle", "Nothing"}, {"Wheel", "Zoom in and out; scroll lists"}};
}

// ---------------------------------------------------------------- the picture

void KeyPicture::open(bool original, int tab) {
    open_ = true;
    original_ = original;
    tab_ = std::clamp(tab, 0, tCount - 1);
    waiting_ = SDLK_UNKNOWN;
    lit_ = SDLK_UNKNOWN;
    note_.clear();
}

namespace {
constexpr float kKeysW = 18.25f, kKeysH = 6.25f, kBottom = 118;  // kBottom: the legend, tester line and mouse under the keys
}

namespace {
float frame_w(float view_w) { return std::min(view_w - 12, 900.0f); }
float unit_for(float w) { return std::floor(std::min((w - 28) / kKeysW, (470 - 62 - 6 - kBottom - 34) / kKeysH) * 4) / 4; }
}

SDL_FRect KeyPicture::frame(float view_w) const {
    const float w = frame_w(view_w), h = std::min(470.0f, 62 + kKeysH * unit_for(w) + 6 + kBottom + 34);
    return {std::round((view_w - w) / 2), std::round((480 - h) / 2), w, h};
}

float KeyPicture::unit(float view_w) const { return unit_for(frame_w(view_w)); }

SDL_FRect KeyPicture::key_rect(const KeyCap& c, float view_w) const {
    const SDL_FRect f = frame(view_w);
    const float u = unit(view_w), x0 = std::round(f.x + (f.w - kKeysW * u) / 2), y0 = f.y + 62;
    return {x0 + c.x * u + 1, y0 + c.y * u + 1, c.w * u - 2, u - 2};
}

std::vector<KeyPicture::Spot> KeyPicture::spots(float view_w) const {
    std::vector<Spot> out;
    const SDL_FRect f = frame(view_w);
    for (const auto& c : keyboard_layout()) out.push_back({"key:" + std::to_string(unsigned(c.key)), key_rect(c, view_w)});
    const float tw = std::floor((f.w - 28) / float(tCount));
    for (int t = 0; t < tCount; ++t) out.push_back({"tab:" + std::to_string(t), {f.x + 14 + float(t) * tw, f.y + 36, tw - 4, 18}});
    out.push_back({"save", {f.x + f.w - 214, f.y + f.h - 30, 100, 22}});
    out.push_back({"done", {f.x + f.w - 106, f.y + f.h - 30, 92, 22}});
    return out;
}

std::string KeyPicture::click(float x, float y, float view_w, Settings& s) {
    (void)s;
    for (const auto& sp : spots(view_w)) {
        if (x < sp.r.x || y < sp.r.y || x >= sp.r.x + sp.r.w || y >= sp.r.y + sp.r.h) continue;
        if (sp.id == "done") { close(); return "done"; }
        if (sp.id == "save") return "save";
        if (sp.id.rfind("tab:", 0) == 0) { tab_ = std::atoi(sp.id.c_str() + 4); waiting_ = SDLK_UNKNOWN; return ""; }
        if (sp.id.rfind("key:", 0) == 0) {  // click a key to change it: the first shortcut on it
            const SDL_Keycode k = SDL_Keycode(std::strtoul(sp.id.c_str() + 4, nullptr, 10));
            waiting_ = SDLK_UNKNOWN;
            waiting_id_.clear();
            for (const auto& [kk, uses] : key_uses(s, original_))
                if (kk == k)
                    for (const auto& u : uses)
                        if (!u.fixed) { waiting_ = k; waiting_id_ = u.id; return ""; }
            if (!waiting()) { note_ = "That key isn't one you can change"; note_until_ = SDL_GetTicks() + 2500; }
            return "";
        }
    }
    return "";
}

std::string KeyPicture::key(SDL_Keycode k, Settings& s, Uint64 now_ms) {
    if (waiting()) {
        const std::string id = waiting_id_;
        waiting_ = SDLK_UNKNOWN;
        waiting_id_.clear();
        if (k == SDLK_ESCAPE) return "";
        if (!bindable(k)) { note_ = key_name(k) + " is kept by the game"; note_until_ = now_ms + 2500; return ""; }
        bind_key(s, id, k);
        lit_ = k;
        lit_until_ = now_ms + 1500;
        return "bound";
    }
    if (k == SDLK_ESCAPE) { close(); return "done"; }
    lit_ = k;
    lit_until_ = now_ms + 1500;
    return "";
}

namespace {
SDL_Color cat_color(const std::string& c) {
    if (c == "place") return {226, 170, 40, 255};
    if (c == "tab") return {90, 160, 220, 255};
    if (c == "camera") return {110, 180, 100, 255};
    if (c == "tool") return {214, 104, 64, 255};
    if (c == "display") return {164, 124, 206, 255};
    if (c == "menu") return {190, 190, 190, 255};
    return {140, 140, 140, 255};
}
const char* cat_name(const std::string& c) {
    if (c == "place") return "Places";
    if (c == "tab") return "Workshop tabs";
    if (c == "camera") return "Camera";
    if (c == "tool") return "Tools";
    if (c == "display") return "Display";
    if (c == "menu") return "Menu";
    return "Lists and editors";
}
}  // namespace

void KeyPicture::draw(Draw2D& d, const Fonts& fonts, const Settings& s, float view_w, Uint64 now_ms) const {
    if (!open_) return;
    const SDL_FRect f = frame(view_w);
    const bool orig = original_;
    // the two looks: Original = the 1999 blue-ink panel; Enhanced = the Shop Keys chart (steel plate, paper)
    const SDL_Color ink = orig ? SDL_Color{78, 78, 92, 255} : SDL_Color{52, 42, 30, 255};
    const SDL_Color blue = {104, 112, 222, 255}, gold = {238, 190, 50, 255};
    const SDL_Color paper = orig ? SDL_Color{246, 246, 253, 255} : SDL_Color{238, 228, 200, 255};
    const SDL_Color line = orig ? blue : SDL_Color{120, 100, 70, 255};
    BitmapFont::audit_cover(f);
    if (!bare_ || orig) d.fill_rect({0, 0, view_w, 480}, {0, 0, 0, 110});
    if (bare_ && !orig) {
        // the New Design steel and paper are already down
    } else if (orig) {
        d.fill_rect(f, paper);
        for (int i = 0; i < 2; ++i) d.frame_rect({f.x + float(i), f.y + float(i), f.w - 2 * float(i), f.h - 2 * float(i)}, blue);
    } else {
        d.fill_rect(f, {58, 60, 64, 255});
        for (int i = 0; i < int(f.h); i += 3) d.fill_rect({f.x, f.y + float(i), f.w, 1}, {66, 68, 72, 255});
        d.frame_rect(f, {20, 20, 22, 255});
        for (SDL_FPoint b : {SDL_FPoint{f.x + 6, f.y + 6}, {f.x + f.w - 9, f.y + 6}, {f.x + 6, f.y + f.h - 9}, {f.x + f.w - 9, f.y + f.h - 9}})
            d.fill_rect({b.x, b.y, 3, 3}, {150, 150, 154, 255});
        d.fill_rect({f.x + 10, f.y + 58, f.w - 20, f.h - 98}, paper);
        d.frame_rect({f.x + 10, f.y + 58, f.w - 20, f.h - 98}, line);
    }
    const BitmapFont& title = orig ? fonts.signin : fonts.dialog_title;
    if (!bare_ || orig) title.draw(d, orig ? "KEYBOARD AND MOUSE" : "Shop Keys", f.x + 14, f.y + 10);
    const BitmapFont& tiny = orig ? fonts.tiny_black : fonts.tiny_black;
    const BitmapFont& tinyw = fonts.tiny_white;
    if (!orig && !bare_) tinyw.draw(d, "every key and mouse button, from your own settings", f.x + 16 + float(title.width("Shop Keys")) + 10, f.y + 16);

    // tabs
    const auto sp = spots(view_w);
    for (const auto& t : sp) {
        if (t.id.rfind("tab:", 0) != 0) continue;
        const int i = std::atoi(t.id.c_str() + 4);
        const bool on = i == tab_;
        if (bare_ && !orig) continue;  // plates, drawn by the caller
        if (orig) {
            d.fill_rect(t.r, on ? SDL_Color{216, 218, 248, 255} : SDL_Color{255, 255, 255, 255});
            d.frame_rect(t.r, on ? blue : SDL_Color{170, 170, 186, 255});
        } else {
            d.fill_rect(t.r, on ? gold : SDL_Color{150, 152, 156, 255});
            d.frame_rect(t.r, {24, 22, 20, 255});
        }
        const std::string& n = keypic_tabs()[size_t(i)];
        const std::string nm = tiny.fit(n, int(t.r.w) - 4);
        tiny.draw(d, nm, std::round(t.r.x + (t.r.w - float(tiny.width(nm))) / 2), std::round(t.r.y + (t.r.h - float(tiny.height())) / 2));
    }

    // keys
    const auto uses = key_uses(s, orig);
    auto uses_of = [&](SDL_Keycode k) -> std::vector<const KeyUse*> {
        std::vector<const KeyUse*> v;
        for (const auto& [kk, us] : uses) if (kk == k) for (const auto& u : us) if (use_on_tab(u, tab_)) v.push_back(&u);
        return v;
    };
    std::string hover_text;
    SDL_FRect hover_r{};
    for (const auto& c : keyboard_layout()) {
        const SDL_FRect r = key_rect(c, view_w);
        const auto us = uses_of(c.key);
        const bool on = !us.empty();
        if (orig) {
            d.fill_rect(r, on ? SDL_Color{216, 218, 248, 255} : SDL_Color{255, 255, 255, 255});
            d.frame_rect(r, on ? blue : SDL_Color{180, 180, 196, 255});
        } else {
            d.fill_rect({r.x + 1, r.y + 2, r.w, r.h}, {0, 0, 0, 50});
            d.fill_rect(r, on ? SDL_Color{250, 244, 226, 255} : SDL_Color{226, 216, 190, 255});
            d.frame_rect(r, on ? line : SDL_Color{176, 162, 130, 255});
            if (on) d.fill_rect({r.x + 1, r.y + r.h - 3, r.w - 2, 2}, cat_color(us.front()->cat));
        }
        if (lit_ == c.key && now_ms < lit_until_) {
            for (int i = 0; i < 2; ++i) d.frame_rect({r.x - 1 - float(i), r.y - 1 - float(i), r.w + 2 + 2 * float(i), r.h + 2 + 2 * float(i)}, gold);
        }
        if (waiting_ == c.key) d.frame_rect({r.x - 2, r.y - 2, r.w + 4, r.h + 4}, orig ? blue : gold);
        {
            BitmapFont::Cap cap(0.8f);
            const std::string ct = tiny.fit(c.cap, int(r.w) - 4);
            tiny.draw(d, ct, r.x + 2, r.y + 1);
            if (!on) {  // faded: a wash of the key's own color over its letters
                const SDL_Color wash = orig ? SDL_Color{255, 255, 255, 150} : SDL_Color{226, 216, 190, 150};
                d.fill_rect({r.x + 1, r.y + 1, r.w - 2, r.h - 2}, wash);
            }
        }
        if (on) {
            std::string lab = us.front()->short_label;
            if (us.size() > 1 && us[1]->short_label != lab) lab += " +";
            const int lw = int(r.w) - 3;
            float k = 0.7f;  // smaller letters for a word too long for its key
            {
                BitmapFont::Cap c0(k);
                for (const auto& w : Fonts::wrap(tiny, lab, 1)) if (tiny.width(w) > lw) k = 0.58f;
            }
            BitmapFont::Cap cap(k);
            auto ls = Fonts::wrap(tiny, lab, lw);
            if (ls.size() > 2) ls.resize(2);
            const float lh = float(tiny.height());
            float ly = std::round(r.y + r.h - 4 - lh * float(ls.size()));
            for (const auto& l : ls) { tiny.draw(d, tiny.fit(l, lw), r.x + 2, ly); ly += lh; }
        }
        if (hx_ >= r.x && hy_ >= r.y && hx_ < r.x + r.w && hy_ < r.y + r.h) {
            hover_r = r;
            hover_text = key_name(c.key) + ":  ";
            if (us.empty()) hover_text += tab_ == tAll ? "nothing" : "nothing on this screen";
            for (size_t i = 0; i < us.size(); ++i) hover_text += (i ? ";  " : "") + us[i]->label;
            if (on && !us.front()->fixed) hover_text += "   (click to change)";
        }
    }

    // keys a binding put somewhere the drawn keyboard has no room for (number pad and such)
    const SDL_FRect kb0 = key_rect(keyboard_layout().front(), view_w);
    const float u = unit(view_w);
    float y = kb0.y - 1 + kKeysH * u + 6;
    const float bottom_y = y, text_w = kKeysW * u * 0.5f;
    {
        std::string other;
        for (const auto& [k, us] : uses) {
            if (layout_cap(k)) continue;
            for (const auto& uu : us) if (use_on_tab(uu, tab_)) { other += (other.empty() ? "" : ",  ") + key_name(k) + " " + uu.short_label; break; }
        }
        if (!other.empty()) {
            for (const auto& l : Fonts::wrap(tiny, "Other keys:  " + other, int(text_w))) { tiny.draw(d, l, kb0.x, y); y += float(tiny.height()) + 1; }
            y += 2;
        }
    }
    // legend
    if (!orig) {
        float x = kb0.x;
        for (const char* c : {"place", "tab", "camera", "tool", "display", "menu", "list"}) {
            const float w = 13 + float(tiny.width(cat_name(c)));
            if (x + w > kb0.x + text_w) { x = kb0.x; y += float(tiny.height()) + 3; }
            d.fill_rect({x, y + 2, 10, 6}, cat_color(c));
            tiny.draw(d, cat_name(c), x + 13, y);
            x += w + 12;
        }
        y += float(tiny.height()) + 6;
    } else {
        for (const auto& l : Fonts::wrap(tiny, "KEYS IN BLUE DO SOMETHING. CLICK ONE TO CHANGE IT.", int(text_w))) { tiny.draw(d, l, kb0.x, y); y += float(tiny.height()) + 1; }
        y += 5;
    }
    // what the pressed key did (live tester), a change in progress, or a note
    std::string status;
    if (waiting()) {
        for (const auto& a : key_actions()) if (waiting_id_ == a.id) status = std::string("Press the new key for ") + a.label + "  (Esc: keep it)";
    } else if (!note_.empty() && now_ms < note_until_) status = note_;
    else if (lit_ != SDLK_UNKNOWN && now_ms < lit_until_) {
        status = "You pressed " + key_name(lit_) + ":  ";
        std::string what;
        for (const auto& [kk, us] : uses)
            if (kk == lit_) for (const auto& uu : us) if (use_on_tab(uu, tab_)) { what += (what.empty() ? "" : ";  ") + uu.label; }
        status += what.empty() ? "nothing here" : what;
    } else status = "Press any key to see what it does";
    for (const auto& l : Fonts::wrap(tiny, status, int(text_w))) { tiny.draw(d, l, kb0.x, y); y += float(tiny.height()) + 1; }

    // mouse
    const float mx = kb0.x + text_w + 16, mw = 64, mcx = mx + mw / 2;
    const float mt = bottom_y + 2, mh = 92;
    const SDL_Color mbody = orig ? SDL_Color{255, 255, 255, 255} : SDL_Color{242, 234, 212, 255};
    for (int i = 0; i <= int(mh); ++i) {  // an oval drawn line by line
        const float t = (float(i) / mh) * 2 - 1;
        const float half = 0.5f * mw * std::sqrt(std::max(0.0f, 1 - t * t)) * (t > 0 ? 1 - 0.08f * t : 1);
        d.fill_rect({std::round(mcx - half - 1), mt + float(i), std::round(2 * half + 2), 1}, line);
        d.fill_rect({std::round(mcx - half), mt + float(i), std::round(2 * half), 1}, mbody);
    }
    const float split = mt + mh * 0.42f;
    d.fill_rect({mcx - mw * 0.48f, split, mw * 0.96f, 1}, line);
    d.fill_rect({mcx, mt, 1, split - mt}, line);
    d.frame_rect({mcx - 3, mt + mh * 0.12f, 7, mh * 0.18f}, line);
    const auto mus = mouse_uses(tab_, orig, s.drag_lock);
    const SDL_FPoint badge[4] = {{mcx - mw * 0.25f, mt + mh * 0.24f}, {mcx + mw * 0.25f, mt + mh * 0.24f}, {mcx, mt + mh * 0.36f}, {mcx + 10, mt + mh * 0.09f}};
    for (int i = 0; i < 4; ++i) {
        d.fill_rect({badge[i].x - 4, badge[i].y - 4, 9, 9}, orig ? blue : gold);
        tiny.draw(d, std::to_string(i + 1), badge[i].x - 2, badge[i].y - 4);
    }
    // the four buttons in two columns right of the mouse
    const float cx0 = mx + mw + 14, colw = std::floor((kb0.x + kKeysW * u - cx0) / 2);
    for (int i = 0; i < 4 && i < int(mus.size()); ++i) {
        const float cx = cx0 + float(i % 2) * colw;
        float ty = mt + float(i / 2) * 50;
        d.fill_rect({cx, ty, 9, 9}, orig ? blue : gold);
        tiny.draw(d, std::to_string(i + 1), cx + 2, ty);
        tiny.draw(d, std::string(mus[size_t(i)].button) + (std::string(mus[size_t(i)].button) == "Wheel" ? "" : " button"), cx + 13, ty);
        ty += float(tiny.height()) + 2;
        BitmapFont::Cap cap(0.85f);
        for (const auto& l : Fonts::wrap(tiny, mus[size_t(i)].what, int(colw - 18))) { tiny.draw(d, l, cx + 13, ty); ty += float(tiny.height()) + 1; }
    }

    // buttons
    for (const auto& b : sp) {
        if (b.id != "save" && b.id != "done") continue;
        if (bare_ && !orig) continue;  // drawn as plates by the caller
        if (orig) { d.fill_rect(b.r, {255, 255, 255, 255}); d.frame_rect(b.r, ink); }
        else { d.fill_rect(b.r, gold); d.frame_rect(b.r, {24, 22, 20, 255}); }
        const std::string t = b.id == "save" ? (orig ? "SAVE PICTURE" : "Save Picture") : (orig ? "OK" : "Done");
        tiny.draw(d, t, std::round(b.r.x + (b.r.w - float(tiny.width(t))) / 2), std::round(b.r.y + (b.r.h - float(tiny.height())) / 2));
    }
    (orig ? tiny : tinyw).draw(d, "Settings > Keys has the full list", f.x + 14, f.y + f.h - 24);

    // hover tag last, over everything
    if (!hover_text.empty()) {
        const BitmapFont& hf = orig ? tiny : tinyw;
        const int tw = std::min(int(f.w) - 40, hf.width(hover_text) + 12);
        float hx = std::clamp(hover_r.x, f.x + 6, f.x + f.w - float(tw) - 6), hy = hover_r.y + hover_r.h + 4;
        d.fill_rect({hx, hy, float(tw), float(tiny.height()) + 8}, orig ? SDL_Color{255, 255, 255, 250} : SDL_Color{30, 26, 22, 245});
        d.frame_rect({hx, hy, float(tw), float(tiny.height()) + 8}, orig ? blue : gold);
        hf.draw(d, hf.fit(hover_text, tw - 10), hx + 6, hy + 4);
    }
}

}  // namespace gh
