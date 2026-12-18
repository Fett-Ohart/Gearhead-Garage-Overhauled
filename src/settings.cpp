#include <algorithm>
#include "settings.h"
#include "u8path.h"

#include <SDL3/SDL.h>

#include <charconv>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace gh {

namespace {
std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"), b = s.find_last_not_of(" \t\r\n");
    return a == std::string::npos ? "" : s.substr(a, b - a + 1);
}
bool to_int(const std::string& s, int& out) {
    auto [p, ec] = std::from_chars(s.data(), s.data() + s.size(), out);
    return ec == std::errc() && p == s.data() + s.size();
}
bool to_bool(const std::string& s, bool& out) {
    if (s == "1" || s == "true" || s == "yes" || s == "on") { out = true; return true; }
    if (s == "0" || s == "false" || s == "no" || s == "off") { out = false; return true; }
    return false;
}
std::string exe_dir() {
    const char* b = SDL_GetBasePath();
    return b ? b : "";
}
// The folder the player sees the game in: beside the .AppImage file when run as one (the program itself sits
// in a read-only mount then), otherwise beside the program.
std::string home_dir() {
    if (const char* ai = SDL_getenv("APPIMAGE"); ai && *ai) return u8str(u8path(ai).parent_path());
    return exe_dir();
}
}  // namespace

Settings Settings::parse(const std::string& text, std::vector<std::string>* problems) {
    Settings s;
    std::stringstream in(text);
    std::string line;
    int n = 0;
    auto bad = [&](const std::string& what) {
        if (problems) problems->push_back("line " + std::to_string(n) + ": " + what);
    };
    while (std::getline(in, line)) {
        ++n;
        if (auto h = line.find('#'); h != std::string::npos && !(h > 0 && line.find('=') < h && line.find_first_not_of(" \t", line.find('=') + 1) == h))
            line.resize(h);  // a comment; but "key.x = #" keeps the # key as its value
        line = trim(line);
        if (line.empty()) continue;
        auto eq = line.find('=');
        if (eq == std::string::npos) { bad("no '='"); continue; }
        std::string k = trim(line.substr(0, eq)), v = trim(line.substr(eq + 1));
        int i = 0;
        bool b = false;
        if (k == "width" || k == "height") {
            if (!to_int(v, i) || i < 320 || i > 16384) { bad("bad " + k); continue; }
            (k == "width" ? s.width : s.height) = i;
        } else if (k == "fullscreen") {
            if (!to_bool(v, b)) { bad("bad fullscreen"); continue; }
            s.fullscreen = b;
        } else if (k == "fullscreen_mode") {
            s.exclusive = v == "exclusive";
        } else if (k == "vsync") {
            if (!to_bool(v, b)) { bad("bad vsync"); continue; }
            s.vsync = b;
        } else if (k == "fps_cap") {
            if (!to_int(v, i) || (i != 0 && (i < 20 || i > 1000))) { bad("bad fps_cap"); continue; }
            s.fps_cap = i;
        } else if (k == "original_game") {
            if (!to_bool(v, b)) { bad("bad original_game"); continue; }
            s.original_game = b;
        } else if (k == "game_chosen") {
            if (!to_bool(v, b)) { bad("bad game_chosen"); continue; }
            s.game_chosen = b;
        } else if (k == "art") {
            if (v != "upscaled" && v != "original") { bad("bad art"); continue; }
            s.art = v;
        } else if (k == "voice_volume") {
            if (!to_int(v, i) || i < 0 || i > 100) { bad("bad voice_volume"); continue; }
            s.voice_volume = i;
        } else if (k == "voice_speed") {
            if (!to_int(v, i) || i < 50 || i > 150) { bad("bad voice_speed"); continue; }
            s.voice_speed = i;
        } else if (k == "sound_volume" || k == "music_volume") {
            if (!to_int(v, i) || i < 0 || i > 100) { bad("bad " + k); continue; }
            (k == "sound_volume" ? s.sound_volume : s.music_volume) = i;
        } else if (k == "workshop") {
            if (v == "grey") v = "gray";  // settings saved before the American spelling
            if (v != "bay" && v != "gray") { bad("bad workshop"); continue; }
            s.workshop = v;
        } else if (k == "carlot" || k == "auction") {
            if (v != "updated" && v != "classic") { bad("bad " + k); continue; }
            (k == "carlot" ? s.carlot : s.auction) = v;
        } else if (k == "style_click") {
            if (!to_bool(v, b)) { bad("bad style_click"); continue; }
            s.style_click = b;
        } else if (k == "ui_pointer") {
            if (v != "style" && v != "classic" && v != "spark") { bad("bad ui_pointer"); continue; }
            s.ui_pointer = v;
        } else if (k == "style_accent") {  // steel:red,comic:blue
            s.style_accents.clear();
            size_t at = 0;
            while (at <= v.size()) {
                size_t e = v.find(',', at);
                if (e == std::string::npos) e = v.size();
                const std::string pair = v.substr(at, e - at);
                const size_t c2 = pair.find(':');
                bool ok = c2 != std::string::npos && c2 > 0 && c2 + 1 < pair.size() && pair.size() <= 48;
                for (char ch : pair) ok = ok && ((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9') || ch == '_' || ch == ':');
                if (ok) s.style_accents[pair.substr(0, c2)] = pair.substr(c2 + 1);
                else if (!pair.empty()) bad("bad style_accent");
                at = e + 1;
            }
        } else if (k == "style_unlocks") {
            if (!to_bool(v, b)) { bad("bad style_unlocks"); continue; }
            s.style_unlocks = b;
        } else if (k == "layout") {
            if (v != "new" && v != "screens") { bad("bad layout"); continue; }
            s.layout = v;
        } else if (k == "wide_screen") {
            if (!to_bool(v, b)) { bad("bad wide_screen"); continue; }
            s.wide_screen = b;
        } else if (k == "ui_style") {
            bool ok = !v.empty() && v.size() <= 32;
            for (char c : v) ok = ok && ((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_');
            if (!ok) { bad("bad ui_style"); continue; }
            s.ui_style = v;
        } else if (k == "parts_bin") {
            if (v != "classic" && v != "tall") { bad("bad parts_bin"); continue; }
            s.parts_bin = v;
        } else if (k == "scale") {
            if (v != "sharp" && v != "smooth" && v != "pixel") { bad("bad scale"); continue; }
            s.scale = v;
        } else if (k == "big_popups") {
            if (!to_bool(v, b)) { bad("bad big_popups"); continue; }
            s.big_popups = b;
        } else if (k == "big_text") {
            if (!to_bool(v, b)) { bad("bad big_text"); continue; }
            s.big_text = b;
        } else if (k == "pause_unfocused" || k == "large_text" || k == "colorblind") {
            if (!to_bool(v, b)) { bad("bad " + k); continue; }
            (k == "pause_unfocused" ? s.pause_unfocused : k == "large_text" ? s.large_text : s.colorblind) = b;
        } else if (k == "job_text") {
            if (v != "small" && v != "normal" && v != "large" && v != "huge") { bad("bad job_text"); continue; }
            s.job_text = v;
        } else if (k == "holidays") {
            if (v != "full" && v != "lines" && v != "off") { bad("bad holidays"); continue; }
            s.holidays = v;
        } else if (k == "tooltips") {
            if (!to_bool(v, b)) { bad("bad tooltips"); continue; }
            s.tooltips = b;
        } else if (k == "controller") {
            if (!to_bool(v, b)) { bad("bad controller"); continue; }
            s.controller = b;
        } else if (k == "drag_lock") {
            if (!to_bool(v, b)) { bad("bad drag_lock"); continue; }
            s.drag_lock = b;
        } else if (k == "last_mechanic") {
            char* end = nullptr;
            const long n = std::strtol(v.c_str(), &end, 10);
            if (v.empty() || *end || n < -1 || n > 99) { bad("bad last_mechanic"); continue; }
            s.last_mechanic = int(n);
        } else if (k == "attach_glow") {
            if (!to_bool(v, b)) { bad("bad attach_glow"); continue; }
            s.attach_glow = b;
        } else if (k == "job_timers") {
            if (v != "normal" && v != "relaxed" && v != "off") { bad("bad job_timers"); continue; }
            s.job_timers = v;
        } else if (k == "secrets") {
            s.secrets.clear();
            std::string item;
            for (size_t i = 0; i <= v.size(); ++i) {
                if (i == v.size() || v[i] == ',') {
                    if (!item.empty() && s.secrets.size() < 64 &&
                        std::find(s.secrets.begin(), s.secrets.end(), item) == s.secrets.end())
                        s.secrets.push_back(item);
                    item.clear();
                } else if (v[i] != ' ') {
                    item += v[i];
                }
            }
        } else if (k == "manual_marks") {
            s.manual_marks.clear();
            std::string item;
            for (size_t i = 0; i <= v.size(); ++i) {
                if (i == v.size() || v[i] == ',') {
                    if (!item.empty() && s.manual_marks.size() < 100) s.manual_marks.push_back(item);
                    item.clear();
                } else if (v[i] != ' ') {
                    item += v[i];
                }
            }
        } else if (k == "no_ask") {
            s.no_ask.clear();
            std::string item;
            for (size_t i = 0; i <= v.size(); ++i) {
                if (i == v.size() || v[i] == ',') {
                    if (item == "buy" || item == "repair" || item == "scrap") s.no_ask.push_back(item);
                    item.clear();
                } else if (v[i] != ' ') {
                    item += v[i];
                }
            }
        } else if (k.rfind("pad.", 0) == 0 && k.size() > 4) {
            s.pad[k.substr(4)] = v;
        } else if (k.rfind("key.", 0) == 0 && k.size() > 4) {
            const SDL_Keycode kc = SDL_GetKeyFromName(v.c_str());
            if (kc == SDLK_UNKNOWN) { bad("bad " + k); continue; }
            s.keys[k.substr(4)] = unsigned(kc);
        } else {
            bad("unknown setting '" + k + "'");
        }
    }
    return s;
}

std::string Settings::to_text() const {
    std::ostringstream o;
    o << "# Gearhead Garage settings\n"
      << "# Window size when not fullscreen (F11 switches)\n"
      << "width = " << width << "\nheight = " << height << "\n"
      << "fullscreen = " << (fullscreen ? "true" : "false") << "\n"
      << "# borderless (the desktop's resolution) or exclusive (the resolution above)\n"
      << "fullscreen_mode = " << (exclusive ? "exclusive" : "borderless") << "\n"
      << "# sharp, smooth or pixel (F1, F2, F3)\n"
      << "scale = " << scale << "\n"
      << "vsync = " << (vsync ? "true" : "false") << "\n"
      << "# frame rate limit, 0 = none\n"
      << "fps_cap = " << fps_cap << "\n"
      << "# upscaled or original (F4)\n"
      << "art = " << art << "\n"
      << "# true: play it the way the original game did (see the Changes list in the settings panel)\n"
      << "original_game = " << (original_game ? "true" : "false") << "\n"
      << "# false: ask Overhauled or Classic when the game starts\n"
      << "game_chosen = " << (game_chosen ? "true" : "false") << "\n"
      << "# 0 (off) to 100\n"
      << "sound_volume = " << sound_volume << "\nmusic_volume = " << music_volume << "\n"
      << "voice_volume = " << voice_volume << "\nvoice_speed = " << voice_speed << "\n";
    o << "# comfort: pause while the window is in the background, bigger small text, color-blind condition colors\n"
      << "pause_unfocused = " << (pause_unfocused ? "true" : "false") << "\n"
      << "large_text = " << (large_text ? "true" : "false") << "\n"
      << "# true: every letter bigger (Text Size: Large)\n"
      << "big_text = " << (big_text ? "true" : "false") << "\n"
      << "big_popups = " << (big_popups ? "true" : "false") << "\n"
      << "colorblind = " << (colorblind ? "true" : "false") << "\n"
      << "# Workshop background: bay (a small garage) or gray (the original plain gray)\n"
      << "workshop = " << workshop << "\n"
      << "# Car Lot and Auction looks: updated or classic (the original's)\n"
      << "carlot = " << carlot << "\nauction = " << auction << "\n"
      << "# Enhanced layout: new (the New Design) or screens (the Enhanced 640 screens)\n"
      << "layout = " << layout << "\n"
      << "# wide windows: wide screens (true) or the 640x480 screens with bars (false)\n"
      << "wide_screen = " << (wide_screen ? "true" : "false") << "\n"
      << "# Workshop Parts Bin: classic, or tall (bigger viewer, the bin opens from its tab)\n"
      << "parts_bin = " << parts_bin << "\n"
      << "# tooltips on buttons and tools\n"
      << "tooltips = " << (tooltips ? "true" : "false") << "\n"
      << "# the spot a dragged part goes on glows (true)\n"
      << "attach_glow = " << (attach_glow ? "true" : "false") << "\n"
      << "# job deadlines and auction pace: normal, relaxed (deadlines x1.5, slower bidding) or off (no deadlines)\n"
      << "job_timers = " << job_timers << "\n"
      << "# UI style (Enhanced): classic (the original art) or a style from the pack's skins folder\n"
      << "ui_style = " << ui_style << "\n"
      << "# styles open only once a mechanic meets their goal (true), or all open (false)\n"
      << "style_unlocks = " << (style_unlocks ? "true" : "false") << "\n"
      << "# Style Options: the style's click sound (true), the pointer (style, classic, spark), accents per style\n"
      << "style_click = " << (style_click ? "true" : "false") << "\nui_pointer = " << ui_pointer << "\n";
    if (!style_accents.empty()) {
        o << "style_accent = ";
        bool first = true;
        for (const auto& [k2, v2] : style_accents) { o << (first ? "" : ",") << k2 << ":" << v2; first = false; }
        o << "\n";
    }
    o << "";
    if (holidays != "full") o << "holidays = " << holidays << "\n";
    if (job_text != "normal") o << "# New Design Job Request words: small, normal, large, huge\njob_text = " << job_text << "\n";
    if (drag_lock) o << "drag_lock = true\n";
    if (!controller) o << "controller = false\n";
    if (last_mechanic >= 0) o << "last_mechanic = " << last_mechanic << "\n";
    if (!secrets.empty()) {
        o << "secrets = ";
        for (size_t i = 0; i < secrets.size(); ++i) o << (i ? "," : "") << secrets[i];
        o << "\n";
    }
    if (!manual_marks.empty()) {
        o << "# pages marked in the Shop Manual\nmanual_marks = ";
        for (size_t i = 0; i < manual_marks.size(); ++i) o << (i ? "," : "") << manual_marks[i];
        o << "\n";
    }
    if (!no_ask.empty()) {
        o << "# boxes not asked any more (buy, repair, scrap)\nno_ask = ";
        for (size_t i = 0; i < no_ask.size(); ++i) o << (i ? "," : "") << no_ask[i];
        o << "\n";
    }
    if (!keys.empty()) {
        o << "# shortcuts changed on the Keys page\n";
        for (const auto& [id, kc] : keys) o << "key." << id << " = " << SDL_GetKeyName(SDL_Keycode(kc)) << "\n";
    }
    if (!pad.empty()) {  // controller buttons remapped (written even when no keyboard shortcut changed)
        o << "# controller buttons changed on the Keys page\n";
        for (const auto& [id, a] : pad) o << "pad." << id << " = " << a << "\n";
    }
    return o.str();
}

bool Settings::load(const std::string& path, std::vector<std::string>* problems) {
    std::ifstream f(u8path(path));
    if (!f) return false;
    std::stringstream ss;
    ss << f.rdbuf();
    *this = parse(ss.str(), problems);
    return true;
}

bool Settings::save(const std::string& path) const {
    std::string tmp = path + ".tmp";
    {
        std::ofstream f(u8path(tmp), std::ios::trunc);
        if (!f) return false;
        f << to_text();
        if (!f) return false;
    }
    std::error_code ec;
    fs::rename(u8path(tmp), u8path(path), ec);  // replace in one step so a crash never leaves half a file
    return !ec;
}

void Settings::apply(const Options& o) {
    if (o.size_set) { width = o.width; height = o.height; }
    if (o.fullscreen_set) fullscreen = o.fullscreen;
    if (o.scale_set) scale = o.scale;
}

int fit_window(int w, int h, int sw, int sh) {
    const int maxw = sw, maxh = sh - 40;  // the title bar sits above the usable area's top
    if (w <= 0 || h <= 0 || maxw <= 0 || maxh <= 0 || (w <= maxw && h <= maxh)) return 0;
    const double k = std::min(double(maxw) / w, double(maxh) / h);
    return std::max(320, int(w * k));
}

static bool can_write(const std::filesystem::path& dir) {
    std::error_code ec;
    const fs::path probe = dir / ".write-test";
    bool ok = false;
    {
        SDL_IOStream* io = SDL_IOFromFile(u8str(probe).c_str(), "wb");
        if (io) { ok = SDL_WriteIO(io, "ok", 2) == 2; ok = SDL_CloseIO(io) && ok; }
    }
    fs::remove(probe, ec);
    return ok;
}

std::string find_userdir(const std::string& override_dir) {
    std::error_code ec;
    if (!override_dir.empty()) {
        fs::create_directories(u8path(override_dir), ec);
        return fs::is_directory(u8path(override_dir), ec) ? override_dir : "";
    }
    fs::path portable = u8path(home_dir()) / "userdata";
    if (fs::is_directory(portable, ec) && can_write(portable)) return u8str(portable);
    // a game folder that can't be written (Program Files, /opt, a read-only drive) saves in the player's own folder
    char* pref = SDL_GetPrefPath("gearhead-rebuild", "Gearhead Garage");
    if (!pref) return "";
    std::string out = pref;
    SDL_free(pref);
    return out;
}

std::string find_assets(const std::string& override_dir) {
    std::error_code ec;
    std::vector<fs::path> tries;
    if (!override_dir.empty()) tries.push_back(u8path(override_dir));
    fs::path exe = u8path(exe_dir());
    tries.push_back(u8path(home_dir()) / "assets");
    tries.push_back(exe / "assets");
    tries.push_back(exe / ".." / "assets");
    tries.push_back("assets/out");
    tries.push_back("assets");
    for (auto& t : tries)
        if (fs::is_regular_file(t / "MANIFEST.txt", ec)) return u8str(t.lexically_normal());
    return override_dir.empty() ? "assets" : override_dir;
}

std::string free_snapshot_name(const std::string& dir, int limit) {
    std::error_code ec;
    for (int n = 0; n < limit; ++n) {
        char name[16];
        SDL_snprintf(name, sizeof name, "%03d.png", n);  // 000-999 like the original, then 1000, 1001...
        fs::path p = u8path(dir) / name;
        if (!fs::exists(p, ec)) return u8str(p);
    }
    return "";
}

}  // namespace gh
