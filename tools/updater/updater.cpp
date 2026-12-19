// Gearhead Garage: Overhauled updater: a small old-style window that shows the patch notes, applies the update with a
// progress bar and plays a quiet tune. The look (art, fonts, colors, layout, music) comes from skin.json inside the
// patch, so a new look is a data change. With --apply / --undo / --info it runs without a window.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <nlohmann/json.hpp>
#include <thread>

#include "online.h"
#include "patch.h"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_ONLY_JPEG
#include "stb_image.h"
#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"
#define STB_VORBIS_HEADER_ONLY
#include "stb_vorbis.c"

#ifdef _WIN32
#include <windows.h>
#endif

using json = nlohmann::json;
namespace fs = std::filesystem;

// ------------------------------------------------------------------------------------------------ small helpers
static std::string self_path() {
#ifdef _WIN32
    wchar_t buf[32768];
    DWORD n = GetModuleFileNameW(nullptr, buf, 32768);
    return ghp::u8s(fs::path(std::wstring(buf, n)));
#else
    std::error_code ec;
    return ghp::u8s(fs::read_symlink("/proc/self/exe", ec));
#endif
}

struct Col { Uint8 r = 0, g = 0, b = 0, a = 0; bool set = false; };
static Col col(const json& j, const char* k, const char* def = nullptr) {
    std::string s = j.contains(k) && j[k].is_string() ? j[k].get<std::string>() : (def ? def : "");
    Col c;
    if (s.size() >= 7 && s[0] == '#') {
        unsigned v = (unsigned)strtoul(s.c_str() + 1, nullptr, 16);
        if (s.size() >= 9) { c.r = v >> 24; c.g = v >> 16; c.b = v >> 8; c.a = v; }
        else { c.r = v >> 16; c.g = v >> 8; c.b = v; c.a = 255; }
        c.set = true;
    }
    return c;
}
struct R { float x = 0, y = 0, w = 0, h = 0; bool in(float px, float py) const { return px >= x && py >= y && px < x + w && py < y + h; } };
static R rect(const json& j, const char* k = "rect") {
    R r;
    if (j.contains(k) && j[k].is_array() && j[k].size() == 4) { r.x = j[k][0]; r.y = j[k][1]; r.w = j[k][2]; r.h = j[k][3]; }
    return r;
}
static std::string sub(std::string s, const std::map<std::string, std::string>& v) {
    for (auto& [k, val] : v) {
        std::string key = "{" + k + "}";
        for (size_t i; (i = s.find(key)) != std::string::npos;) s.replace(i, key.size(), val);
    }
    return s;
}
static std::vector<uint32_t> cps(const std::string& s) {
    std::vector<uint32_t> o;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        uint32_t cp = c;
        int n = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4;
        if (n > 1) cp = c & (0xFF >> (n + 1));
        for (int k = 1; k < n && i + k < s.size(); k++) cp = cp << 6 | (s[i + k] & 0x3F);
        o.push_back(cp);
        i += n;
    }
    return o;
}

// ------------------------------------------------------------------------------------------------ fonts
struct Font {
    std::string ttf;   // file bytes (kept alive for stbtt)
    float px = 16;     // design size
    float baked = 0;   // pixel size it is baked at
    SDL_Texture* tex = nullptr;
    int tw = 1024, th = 1024;
    std::map<uint32_t, stbtt_packedchar> ch;
    float ascent = 0, line = 0;  // in baked pixels
    void bake(SDL_Renderer* ren, float scale) {
        if (tex && std::fabs(baked - px * scale) < 0.01f) return;
        if (tex) SDL_DestroyTexture(tex);
        baked = px * scale;
        static const int ranges[][2] = {{32, 127}, {160, 256}, {0x2013, 0x2015}, {0x2018, 0x201A}, {0x201C, 0x201E},
                                        {0x2022, 0x2023}, {0x2026, 0x2027}, {0x2190, 0x2194}, {0x2605, 0x2606}};
        stbtt_fontinfo fi;
        stbtt_InitFont(&fi, (const unsigned char*)ttf.data(), 0);
        std::vector<unsigned char> bmp;
        for (tw = th = 512;; tw *= 2, th *= 2) {
            bmp.assign((size_t)tw * th, 0);
            stbtt_pack_context pc;
            stbtt_PackBegin(&pc, bmp.data(), tw, th, 0, 1, nullptr);
            stbtt_PackSetOversampling(&pc, 1, 1);  // 1:1 glyphs drawn on whole pixels: crisp, not smeared
            bool ok = true;
            ch.clear();
            for (auto& r : ranges) {
                std::vector<stbtt_packedchar> pcs(r[1] - r[0]);
                if (!stbtt_PackFontRange(&pc, (const unsigned char*)ttf.data(), 0, baked, r[0], r[1] - r[0], pcs.data())) { ok = false; break; }
                for (int i = r[0]; i < r[1]; i++)
                    if (i < 128 || stbtt_FindGlyphIndex(&fi, i)) ch[i] = pcs[i - r[0]];  // fonts without a glyph get a stand-in
            }
            stbtt_PackEnd(&pc);
            if (ok || tw >= 4096) break;
        }
        int a, d, g;
        stbtt_GetFontVMetrics(&fi, &a, &d, &g);
        float sc = stbtt_ScaleForPixelHeight(&fi, baked);
        ascent = a * sc;
        line = (a - d + g) * sc;
        std::vector<Uint32> rgba((size_t)tw * th);
        for (size_t i = 0; i < rgba.size(); i++) rgba[i] = (Uint32)bmp[i] << 24 | 0xFFFFFF;
        SDL_Surface* s = SDL_CreateSurfaceFrom(tw, th, SDL_PIXELFORMAT_ARGB8888, rgba.data(), tw * 4);
        tex = SDL_CreateTextureFromSurface(ren, s);
        SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_NEAREST);
        SDL_DestroySurface(s);
    }
    // characters the font lacks become plain stand-ins (an arrow becomes "->")
    std::vector<uint32_t> glyphs(const std::string& s) const {
        std::vector<uint32_t> o;
        for (uint32_t c : cps(s)) {
            if (ch.count(c)) { o.push_back(c); continue; }
            const char* alt = c == 0x2192 ? "->" : c == 0x2190 ? "<-" : c == 0x2022 ? "*" : (c == 0x2013 || c == 0x2014) ? "-"
                            : (c == 0x2018 || c == 0x2019) ? "'" : (c == 0x201C || c == 0x201D) ? "\"" : c == 0x2026 ? "..." : c == 0xA0 ? " " : "?";
            for (const char* p = alt; *p; p++) o.push_back((unsigned char)*p);
        }
        return o;
    }
    float width(const std::string& s) const {  // baked pixels
        float w = 0;
        for (uint32_t c : glyphs(s)) { auto it = ch.find(c); if (it == ch.end()) it = ch.find('?'); if (it != ch.end()) w += it->second.xadvance; }
        return w;
    }
};

// ------------------------------------------------------------------------------------------------ the app
struct App {
    ghp::Payload pay;
    json skin;
    std::map<std::string, std::string> files;  // ui files from the patch
    SDL_Window* win = nullptr;
    SDL_Renderer* ren = nullptr;
    float W = 640, H = 400, S = 1;  // design size, design->pixel scale
    std::map<std::string, Font> fonts;
    std::map<std::string, SDL_Texture*> tex;
    // state
    enum St { Ready, NoGame, Wrong, UpToDate, Working, Done, Failed, Undone, Checking, NoUpdate, Offline } st = Ready;
    // what the window shows: this patch's notes and versions, or (online) every step of the plan
    std::string notes_text, to_ver, from_txt;
    bool online = false;
    ghp::Plan plan;
    bool plan_ok = false;
    std::string plan_err;
    int step_i = 0, step_n = 1;
    bool allow_check = true;  // off for pictures (--shot) and the text mode
    bool undoing = false, undo_armed = false;
    std::vector<fs::path> games;
    fs::path game;
    std::string have, status;
    ghp::Progress prog;
    std::thread worker;
    std::atomic<bool> work_done{false};
    ghp::Report rep;
    double work_t0 = 0, shown = 0;  // shown progress (paced to at least min_seconds)
    float notes_scroll = 0, notes_max = 0;
    bool drag_thumb = false;
    float mx = -1, my = -1;
    bool mdown = false;
    std::string hot, pressed;
    bool muted = false;
    SDL_AudioStream* music = nullptr;
    SDL_AudioStream* sfx = nullptr;
    std::vector<short> music_pcm;
    int music_rate = 44100;
    float music_vol = 0.25f;
    std::string prefs_file;

    const std::string* file(const std::string& name) {
        auto it = files.find(name);
        if (it != files.end()) return &it->second;
        auto b = pay.m.ui.find(name);
        if (b == pay.m.ui.end()) return nullptr;
        std::string data, err;
        if (!pay.read_blob(b->second, data, err)) return nullptr;
        return &(files[name] = std::move(data));
    }

    void load_skin() {
        const std::string* s = file("skin.json");
        if (s) skin = json::parse(*s, nullptr, false);
        if (!s || skin.is_discarded()) skin = json::object();
        if (skin.contains("size")) { W = skin["size"][0]; H = skin["size"][1]; }
        const json fl = skin.value("fonts", json::object());
        for (auto& [k, v] : fl.items()) {
            const std::string* t = file(v.value("file", ""));
            if (!t) continue;
            Font f;
            f.ttf = *t;
            f.px = v.value("px", 16.0f);
            fonts[k] = std::move(f);
        }
    }
    SDL_Texture* image(const std::string& name) {
        auto it = tex.find(name);
        if (it != tex.end()) return it->second;
        SDL_Texture* t = nullptr;
        if (const std::string* d = file(name)) {
            int w, h, n;
            unsigned char* px = stbi_load_from_memory((const unsigned char*)d->data(), (int)d->size(), &w, &h, &n, 4);
            if (px) {
                SDL_Surface* s = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_ABGR8888, px, w * 4);
                t = SDL_CreateTextureFromSurface(ren, s);
                SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
                SDL_DestroySurface(s);
                stbi_image_free(px);
            }
        }
        return tex[name] = t;
    }
    Font* font(const std::string& k) {
        auto it = fonts.find(k);
        if (it == fonts.end()) it = fonts.begin();
        if (it == fonts.end()) return nullptr;
        it->second.bake(ren, S);
        return &it->second;
    }

    // ---- drawing (design coordinates)
    SDL_FRect px(R r) const {  // whole pixels, so lines and bevels stay sharp at any display scale
        float x0 = std::round(r.x * S), y0 = std::round(r.y * S);
        return {x0, y0, std::round((r.x + r.w) * S) - x0, std::round((r.y + r.h) * S) - y0};
    }
    void fill(R r, Col c) { if (!c.set) return; SDL_SetRenderDrawColor(ren, c.r, c.g, c.b, c.a); SDL_FRect f = px(r); SDL_RenderFillRect(ren, &f); }
    void frame(R r, Col c, float t = 1) {
        if (!c.set) return;
        fill({r.x, r.y, r.w, t}, c); fill({r.x, r.y + r.h - t, r.w, t}, c);
        fill({r.x, r.y, t, r.h}, c); fill({r.x + r.w - t, r.y, t, r.h}, c);
    }
    void bevel(R r, bool sunk, Col light, Col dark) {
        Col a = sunk ? dark : light, b = sunk ? light : dark;
        fill({r.x, r.y, r.w, 1}, a); fill({r.x, r.y, 1, r.h}, a);
        fill({r.x, r.y + r.h - 1, r.w, 1}, b); fill({r.x + r.w - 1, r.y, 1, r.h}, b);
    }
    void blit(const std::string& name, R r, float alpha = 1, const SDL_FRect* src = nullptr) {
        SDL_Texture* t = image(name);
        if (!t) return;
        SDL_SetTextureAlphaModFloat(t, alpha);
        SDL_FRect d = px(r);
        SDL_RenderTexture(ren, t, src, &d);
    }
    // text at design x,y (top of line); returns width in design units
    float text(const std::string& fk, const std::string& s, float x, float y, Col c, Col shadow = {}) {
        Font* f = font(fk);
        if (!f || !c.set) return 0;
        if (shadow.set) text(fk, s, x + 1, y + 1, shadow);
        SDL_SetTextureColorMod(f->tex, c.r, c.g, c.b);
        SDL_SetTextureAlphaMod(f->tex, c.a);
        float cx = std::round(x * S), cy = std::round(y * S + f->ascent);
        for (uint32_t cp : f->glyphs(s)) {
            auto it = f->ch.find(cp);
            if (it == f->ch.end()) it = f->ch.find('?');
            if (it == f->ch.end()) continue;
            stbtt_aligned_quad q;
            float qx = cx, qy = cy;
            stbtt_GetPackedQuad(&it->second, f->tw, f->th, 0, &qx, &qy, &q, 1);
            SDL_FRect src{q.s0 * f->tw, q.t0 * f->th, (q.s1 - q.s0) * f->tw, (q.t1 - q.t0) * f->th};
            SDL_FRect dst{q.x0, q.y0, q.x1 - q.x0, q.y1 - q.y0};
            SDL_RenderTexture(ren, f->tex, &src, &dst);
            cx = qx;
        }
        return (cx - x * S) / S;
    }
    float tw(const std::string& fk, const std::string& s) { Font* f = font(fk); return f ? f->width(s) / S : 0; }
    float lh(const std::string& fk) { Font* f = font(fk); return f ? f->line / S : 16; }
    void text_in(const json& e, const std::string& s, R r) {
        std::string fk = e.value("font", "body");
        std::string al = e.value("align", "left");
        float w = tw(fk, s), x = r.x;
        if (al == "center") x = r.x + (r.w - w) / 2;
        if (al == "right") x = r.x + r.w - w;
        float y = r.y + (r.h - lh(fk)) / 2;
        text(fk, s, x, y, col(e, "color", "#000000"), col(e, "shadow"));
    }
    std::vector<std::string> wrap(const std::string& fk, const std::string& s, float maxw) {
        std::vector<std::string> out;
        std::string line, word;
        auto flush_word = [&]() {
            if (word.empty()) return;
            std::string t = line.empty() ? word : line + " " + word;
            if (tw(fk, t) > maxw && !line.empty()) { out.push_back(line); line = word; }
            else line = t;
            word.clear();
        };
        for (char c : s) {
            if (c == ' ') flush_word();
            else word += c;
        }
        flush_word();
        out.push_back(line);
        return out;
    }

    std::map<std::string, std::string> vars() {
        std::string from;
        from = from_txt;
        return {{"game", pay.m.game}, {"to", to_ver.empty() ? "?" : to_ver}, {"from", from}, {"have", have.empty() ? "?" : have},
                {"title", pay.m.title}, {"date", pay.m.date}, {"pct", std::to_string((int)std::lround(shown * 100))}};
    }

    void draw_notes() {
        json n = skin.value("notes", json::object());
        R r = rect(n);
        if (r.w <= 0) return;
        fill(r, col(n, "bg"));
        frame(r, col(n, "border"));
        if (n.value("bevel", false)) bevel(r, true, col(n, "light", "#ffffff"), col(n, "dark", "#808080"));
        float pad = n.value("pad", 8.0f);
        float sbw = n.value("scrollbar", 10.0f);
        R in{r.x + pad, r.y + pad, r.w - pad * 2 - sbw, r.h - pad * 2};
        std::string bf = n.value("font", "body"), hf = n.value("head_font", bf);
        Col c = col(n, "color", "#000000"), hc = col(n, "head_color", "#000000"), bc = col(n, "bullet_color");
        if (!bc.set) bc = hc;
        std::string bullet = n.value("bullet", "\xE2\x80\xA2");
        SDL_Rect clip{(int)(r.x * S), (int)((r.y + 2) * S), (int)(r.w * S), (int)((r.h - 4) * S)};
        SDL_SetRenderClipRect(ren, &clip);
        float y = in.y - notes_scroll;
        std::string notes = notes_text;
        size_t i = 0;
        while (i <= notes.size()) {
            size_t j = notes.find('\n', i);
            if (j == std::string::npos) j = notes.size();
            std::string ln = notes.substr(i, j - i);
            i = j + 1;
            if (!ln.empty() && ln.back() == '\r') ln.pop_back();
            if (ln.rfind("# ", 0) == 0 || ln.rfind("## ", 0) == 0) {
                std::string h = ln.substr(ln.find(' ') + 1);
                if (y > in.y - notes_scroll) y += 4;
                for (auto& l : wrap(hf, h, in.w)) { text(hf, l, in.x, y, hc); y += lh(hf); }
                y += 2;
            } else if (ln.rfind("- ", 0) == 0 || ln.rfind("* ", 0) == 0) {
                float bw = tw(bf, bullet + " ");
                text(bf, bullet, in.x + 2, y, bc);
                for (auto& l : wrap(bf, ln.substr(2), in.w - bw - 2)) { text(bf, l, in.x + 2 + bw, y, c); y += lh(bf); }
            } else if (ln.empty()) {
                y += lh(bf) * 0.5f;
            } else {
                for (auto& l : wrap(bf, ln, in.w)) { text(bf, l, in.x, y, c); y += lh(bf); }
            }
        }
        SDL_SetRenderClipRect(ren, nullptr);
        float content = y + notes_scroll - in.y;
        notes_max = std::max(0.0f, content - in.h);
        notes_scroll = std::clamp(notes_scroll, 0.0f, notes_max);
        if (sbw > 0 && notes_max > 0) {
            R track{r.x + r.w - sbw - 2, r.y + 2, sbw, r.h - 4};
            fill(track, col(n, "track"));
            float th = notes_max > 0 ? std::max(18.0f, track.h * in.h / content) : track.h;
            float ty = notes_max > 0 ? track.y + (track.h - th) * notes_scroll / notes_max : track.y;
            R thumb{track.x, ty, track.w, th};
            fill(thumb, col(n, "thumb", "#c0c0c0"));
            if (n.value("bevel", false)) bevel(thumb, false, col(n, "light", "#ffffff"), col(n, "dark", "#808080"));
        }
    }

    void draw_progress(double t) {
        json p = skin.value("progress", json::object());
        R r = rect(p);
        if (r.w <= 0) return;
        std::string style = p.value("style", "blocks");
        Col fillc = col(p, "fill", "#000080"), back = col(p, "back"), border = col(p, "border");
        float f = (float)std::clamp(shown, 0.0, 1.0);
        if (style == "gauge") {
            // tach gauge: arc from 225 deg to -45 deg, ticks, needle. The rect holds the dial.
            if (p.contains("image")) blit(p["image"], r);
            float cx = r.x + r.w / 2, cy = r.y + r.h * p.value("cy", 0.62f), rad = std::min(r.w, r.h) * p.value("radius", 0.42f);
            Col tick = col(p, "tick", "#ffffff");
            for (int k = 0; k <= 10; k++) {
                float a = (225 - 270 * k / 10.0f) * (float)M_PI / 180;
                float r0 = rad * (k % 5 == 0 ? 0.78f : 0.86f);
                SDL_SetRenderDrawColor(ren, tick.r, tick.g, tick.b, 255);
                for (float o = -0.6f; o <= 0.6f; o += 0.6f)
                    SDL_RenderLine(ren, (cx + cosf(a) * r0) * S + o, (cy - sinf(a) * r0) * S, (cx + cosf(a) * rad) * S + o, (cy - sinf(a) * rad) * S);
            }
            float wob = (st == Working) ? 0.01f * sinf((float)t * 40) : 0;
            float a = (225 - 270 * std::clamp(f + wob, 0.0f, 1.0f)) * (float)M_PI / 180;
            Col nc = col(p, "needle", "#e02020");
            SDL_SetRenderDrawColor(ren, nc.r, nc.g, nc.b, 255);
            for (float o = -1.5f; o <= 1.5f; o += 0.5f)
                SDL_RenderLine(ren, cx * S + o * sinf(a), cy * S + o * cosf(a), (cx + cosf(a) * rad * 0.9f) * S, (cy - sinf(a) * rad * 0.9f) * S);
            fill({cx - 4, cy - 4, 8, 8}, col(p, "hub", "#202020"));
            if (p.contains("label")) {
                json l = p["label"];
                text_in(l, sub(l.value("text", "{pct}"), vars()), rect(l));
            }
            return;
        }
        fill(r, back);
        if (p.value("bevel", false)) bevel(r, true, col(p, "light", "#ffffff"), col(p, "dark", "#808080"));
        frame(r, border);
        float pad = p.value("pad", 2.0f);
        R in{r.x + pad, r.y + pad, r.w - pad * 2, r.h - pad * 2};
        if (style == "blocks") {
            float bw = p.value("block", 9.0f), gap = p.value("gap", 2.0f);
            int n = (int)((in.w + gap) / (bw + gap));
            int lit = (int)std::floor(f * n + 0.0001f);
            for (int k = 0; k < lit; k++) fill({in.x + k * (bw + gap), in.y, bw, in.h}, fillc);
        } else if (style == "door") {
            // a roller door rises to show the art behind it: "behind" image, then "door" image moved up
            if (p.contains("behind")) blit(p["behind"], in);
            SDL_Rect clip{(int)(in.x * S), (int)(in.y * S), (int)(in.w * S), (int)(in.h * S)};
            SDL_SetRenderClipRect(ren, &clip);
            R d{in.x, in.y - in.h * f * 0.92f, in.w, in.h};
            if (p.contains("door")) blit(p["door"], d);
            else {
                for (float y = d.y; y < d.y + d.h; y += 6) { fill({d.x, y, d.w, 5}, fillc); fill({d.x, y + 5, d.w, 1}, border); }
            }
            SDL_SetRenderClipRect(ren, nullptr);
        } else {  // bar: smooth fill, optional moving stripes and an image fill
            R fr{in.x, in.y, in.w * f, in.h};
            if (p.contains("image")) {
                SDL_Texture* tt = image(p["image"]);
                float iw = 0, ih = 0;
                if (tt) SDL_GetTextureSize(tt, &iw, &ih);
                SDL_FRect src{0, 0, iw * f, ih};
                blit(p["image"], fr, 1, &src);
            } else fill(fr, fillc);
            Col sc = col(p, "stripes");
            if (sc.set && f > 0) {
                SDL_Rect clip{(int)(fr.x * S), (int)(fr.y * S), (int)(fr.w * S), (int)(fr.h * S)};
                SDL_SetRenderClipRect(ren, &clip);
                SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
                SDL_SetRenderDrawColor(ren, sc.r, sc.g, sc.b, sc.a);
                float sh = (st == Working) ? fmodf((float)t * 24, 16) : 0;
                for (float x = fr.x - fr.h - 16 + sh; x < fr.x + fr.w; x += 16)
                    for (float k = 0; k < 6; k += 0.5f)
                        SDL_RenderLine(ren, (x + k) * S, (fr.y + fr.h) * S, (x + k + fr.h) * S, fr.y * S);
                SDL_SetRenderClipRect(ren, nullptr);
            }
            if (p.contains("cap") && f > 0) {  // e.g. a little car or wrench riding the bar end
                R c = rect(p, "cap_rect");
                blit(p["cap"], {fr.x + fr.w - c.w / 2, r.y + c.y, c.w, c.h});
            }
        }
        if (p.contains("label")) {
            json l = p["label"];
            text_in(l, sub(l.value("text", "{pct}%"), vars()), rect(l).w > 0 ? rect(l) : r);
        }
    }

    std::string label_for(const std::string& id) {
        json b = skin.value("buttons", json::object()).value(id, json::object());
        auto L = [&](const char* k, const char* def) { return b.value(k, std::string(def)); };
        if (id == "main") {
            switch (st) {
                case Ready: return L("label_update", "UPDATE");
                case NoGame: return L("label_find", "FIND GAME...");
                case Wrong: return L("label_find", "FIND GAME...");
                case UpToDate: return undo_armed ? L("label_undo_sure", "SURE? UNDO") : L("label_undo", "UNDO UPDATE");
                case Working: return L("label_working", "WORKING...");
                case Done: return pay.m.ui.count("play") || play_cmd().size() ? L("label_play", "PLAY") : L("label_done", "DONE");
                case Failed: return L("label_retry", "TRY AGAIN");
                case Undone: return L("label_redo", "UPDATE");
                case Checking: return L("label_checking", "CHECKING...");
                case NoUpdate: return L("label_recheck", "CHECK AGAIN");
                case Offline: return L("label_retry", "TRY AGAIN");
            }
        }
        if (id == "quit") return st == Done ? L("label_close", "CLOSE") : L("label", "QUIT");
        if (id == "music") return muted ? L("label_off", "MUSIC OFF") : L("label_on", "MUSIC ON");
        return L("label", "");
    }
    bool enabled(const std::string& id) {
        if (id == "main" && st == UpToDate && !ghp::can_undo(pay, game)) return false;  // no backup here: nothing to undo
        return !(id == "main" && (st == Working || st == Checking));
    }

    void draw_button(const std::string& id, const json& b) {
        R r = rect(b);
        if (r.w <= 0) return;
        bool en = enabled(id), hv = en && hot == id, dn = hv && pressed == id && mdown;
        std::string img = b.value(dn ? "image_down" : hv ? "image_hover" : "image", b.value("image", std::string()));
        if (!img.empty()) blit(img, r, en ? 1.0f : 0.55f);
        else {
            Col f = col(b, dn ? "fill_down" : hv ? "fill_hover" : "fill");
            if (!f.set) f = col(b, "fill");
            fill(r, f);
            if (b.value("bevel", false)) {
                Col l = col(b, "light", "#ffffff"), d = col(b, "dark", "#808080");
                bevel(r, dn, l, d);
                bevel({r.x + 1, r.y + 1, r.w - 2, r.h - 2}, dn, dn ? d : col(b, "light2", "#dfdfdf"), dn ? l : col(b, "dark2", "#404040"));
            }
            frame(r, col(b, "border"), b.value("border_w", 1.0f));
        }
        if (id == "music" && b.contains("icon_on")) {
            blit(muted ? b.value("icon_off", b["icon_on"].get<std::string>()) : b["icon_on"].get<std::string>(), r, en ? 1 : .5f);
            return;
        }
        json lt = b;
        if (!en) lt["color"] = b.value("color_disabled", std::string("#808080"));
        else if (hv && b.contains("color_hover")) lt["color"] = b["color_hover"];
        R tr = r;
        if (dn) { tr.x += 1; tr.y += 1; }
        lt["align"] = b.value("align", std::string("center"));
        lt["font"] = b.value("font", std::string("button"));
        text_in(lt, label_for(id), tr);
    }

    std::string status_text() {
        json s = skin.value("status", json::object());
        auto L = [&](const char* k, const std::string& def) { return sub(s.value(k, def), vars()); };
        switch (st) {
            case Ready: return L("ready", "Your game: {have}. Click UPDATE to install {to}.");
            case NoGame: return L("nogame", "Can't find the game. Put this file in the game folder, or click FIND GAME.");
            case Wrong: return status;
            case UpToDate: return L("uptodate", "Already up to date ({to}).");
            case Working: return undoing ? L("undoing", "Putting {have} back...") : L("working", "Installing {to}... ") + prog.current;
            case Done: return undoing ? status : L("done", "All done! Your game is now {to}.") + (rep.replaced_changed ? "  (" + std::to_string(rep.replaced_changed) + (rep.replaced_changed == 1 ? " changed file replaced)" : " changed files replaced)") : "");
            case Failed: return status;
            case Undone: return status;
            case Checking: return L("checking", "Checking GitHub for updates...");
            case NoUpdate: return L("noupdate", "You have the newest version ({have}).");
            case Offline: return status;
        }
        return "";
    }

    void draw(double t) {
        int ow, oh;
        SDL_GetCurrentRenderOutputSize(ren, &ow, &oh);
        S = ow / W;
        Col bg = col(skin, "bg_color", "#c0c0c0");
        SDL_SetRenderDrawColor(ren, bg.r, bg.g, bg.b, 255);
        SDL_RenderClear(ren);
        SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
        for (auto& im : skin.value("images", json::array())) {
            std::string when = im.value("when", "");
            if (!when.empty() && !((when == "done" && st == Done) || (when == "working" && st == Working) || (when == "idle" && st != Working && st != Done))) continue;
            if (im.contains("file")) blit(im["file"], rect(im), im.value("alpha", 1.0f));
            else { fill(rect(im), col(im, "fill")); frame(rect(im), col(im, "border"), im.value("border_w", 1.0f));
                   if (im.value("bevel", false)) bevel(rect(im), im.value("sunk", false), col(im, "light", "#ffffff"), col(im, "dark", "#808080")); }
        }
        for (auto& tx : skin.value("texts", json::array())) text_in(tx, sub(tx.value("text", ""), vars()), rect(tx));
        draw_notes();
        draw_progress(t);
        json s = skin.value("status", json::object());
        if (rect(s).w > 0) {
            json s2 = s;
            text_in(s2, status_text(), rect(s));
        }
        const json bl = skin.value("buttons", json::object());
        for (auto& [id, b] : bl.items()) draw_button(id, b);
    }

    // ---- audio
    void prefs_load() {
        char* p = SDL_GetPrefPath("gearhead-rebuild", "Gearhead Garage");
        if (p) { prefs_file = std::string(p) + "updater.ini"; SDL_free(p); }
        std::ifstream f(ghp::u8(prefs_file));
        std::string l;
        while (std::getline(f, l)) if (l.rfind("muted=", 0) == 0) muted = l[6] == '1';
    }
    void prefs_save() {
        if (prefs_file.empty()) return;
        std::ofstream(ghp::u8(prefs_file)) << "muted=" << (muted ? 1 : 0) << "\n";
    }
    void audio_start() {
        json m = skin.value("music", json::object());
        music_vol = m.value("volume", 0.25f);
        if (const std::string* d = file(m.value("file", ""))) {
            int ch = 0, rate = 0;
            short* out = nullptr;
            int n = stb_vorbis_decode_memory((const unsigned char*)d->data(), (int)d->size(), &ch, &rate, &out);
            if (n > 0) {
                std::vector<short> mono((size_t)n);
                for (int i = 0; i < n; i++) { int s = 0; for (int c = 0; c < ch; c++) s += out[i * ch + c]; mono[i] = (short)(s / ch); }
                music_pcm.swap(mono);
                music_rate = rate;
            }
            free(out);
        }
        if (!music_pcm.empty()) {
            SDL_AudioSpec spec{SDL_AUDIO_S16, 1, music_rate};
            music = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
            if (music) {
                SDL_SetAudioStreamGain(music, muted ? 0 : music_vol);
                SDL_ResumeAudioStreamDevice(music);
            }
        }
    }
    void audio_pump() {
        if (music && SDL_GetAudioStreamQueued(music) < music_rate * 2 * 2)
            SDL_PutAudioStreamData(music, music_pcm.data(), (int)(music_pcm.size() * 2));
    }
    void play_sfx(const std::string& key) {
        if (muted) return;
        json sf = skin.value("sfx", json::object());
        const std::string* d = file(sf.value(key, ""));
        if (!d) return;
        SDL_AudioSpec spec;
        Uint8* buf;
        Uint32 len;
        SDL_IOStream* io = SDL_IOFromConstMem(d->data(), d->size());
        if (!SDL_LoadWAV_IO(io, true, &spec, &buf, &len)) return;
        if (sfx) SDL_DestroyAudioStream(sfx);
        sfx = SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, nullptr, nullptr);
        if (sfx) {
            SDL_SetAudioStreamGain(sfx, sf.value("volume", 0.6f));
            SDL_PutAudioStreamData(sfx, buf, (int)len);
            SDL_ResumeAudioStreamDevice(sfx);
        }
        SDL_free(buf);
    }

    // ---- state
    void pick_game(const fs::path& start) {
        games = ghp::find_game_dirs(start, pay.m.stamp);
        // prefer a folder whose version this patch applies to, then one already updated
        fs::path best;
        std::string bv;
        for (auto& g : games) {
            std::string v = ghp::read_stamp(g, pay.m.stamp);
            bool fits = std::find(pay.m.from.begin(), pay.m.from.end(), v) != pay.m.from.end();
            if (fits || (best.empty() && v == pay.m.to) || best.empty()) { best = g; bv = v; if (fits) break; }
        }
        game = best;
        have = bv;
        refresh();
    }
    void refresh() {
        undo_armed = false;
        if (game.empty()) { st = NoGame; return; }
        have = ghp::read_stamp(game, pay.m.stamp);
        if (online) { if (allow_check) start_check(); else st = Checking; return; }
        if (have == pay.m.to) { st = UpToDate; shown = 1; return; }
        if (std::find(pay.m.from.begin(), pay.m.from.end(), have) == pay.m.from.end()) {
            std::string list = vars()["from"];
            st = Wrong;
            status = "This update is for version " + list + "; the game here is " + (have.empty() ? "unknown" : have) + ".";
            return;
        }
        st = Ready;
        shown = 0;
    }
    void init_texts() {
        online = !pay.m.online_repo.empty();
        notes_text = online ? "" : pay.m.notes;
        to_ver = online ? "" : pay.m.to;
        from_txt.clear();
        for (auto& f : pay.m.from) from_txt += (from_txt.empty() ? "" : ", ") + f;
    }
    // online: ask GitHub, download what's needed (worker thread), then finish_check() in the main loop
    void start_check() {
        if (worker.joinable()) worker.join();
        st = Checking;
        work_done = false;
        prog.frac = 0;
        shown = 0;
        worker = std::thread([this] {
            plan_ok = ghp::plan_online(pay.m.online_repo, game, have, plan, &prog.frac, plan_err);
            work_done = true;
        });
    }
    void finish_check() {
        worker.join();
        shown = 0;
        if (!plan_ok) { st = Offline; status = plan_err; return; }
        if (plan.chain.empty()) { st = NoUpdate; notes_text.clear(); to_ver = have; return; }
        to_ver = plan.to;
        from_txt = have;
        notes_text = plan.notes;
        notes_scroll = 0;
        st = Ready;
    }
    void start_work(bool undo_it, double now) {
        undoing = undo_it;
        st = Working;
        work_done = false;
        prog.frac = 0;
        prog.done_files = 0;
        shown = 0;
        work_t0 = now;
        play_sfx("start");
        if (worker.joinable()) worker.join();
        step_i = 0;
        step_n = online ? (int)plan.chain.size() : 1;
        worker = std::thread([this, undo_it] {
            if (!online) {
                rep = undo_it ? ghp::undo(pay, game, prog) : ghp::apply(pay, game, prog);
            } else {
                // one patch after another; each is all-or-nothing on its own
                std::string done_to;
                for (step_i = 0; step_i < step_n; step_i++) {
                    prog.frac = 0;
                    rep = ghp::apply(plan.chain[step_i], game, prog);
                    if (rep.r != ghp::Result::Ok) {
                        if (!done_to.empty()) rep.msg = "Updated to " + done_to + ", then: " + rep.msg;
                        break;
                    }
                    done_to = plan.chain[step_i].m.to;
                }
                step_i = std::min(step_i, step_n - 1);
            }
            work_done = true;
        });
    }
    void finish_work() {
        worker.join();
        std::string was = have;
        if (rep.r == ghp::Result::Ok) {
            if (undoing) { have = ghp::read_stamp(game, pay.m.stamp); st = Undone; status = rep.msg; }
            else { st = Done; play_sfx("done"); }
        } else if (rep.r == ghp::Result::AlreadyUpToDate) { st = UpToDate; }
        else { st = Failed; status = rep.msg; }
    }
    std::string play_cmd() {
#ifdef _WIN32
        return skin.value("play_windows", std::string(""));
#else
        return skin.value("play_linux", std::string(""));
#endif
    }
    bool launch_game() {
        std::string cmd = play_cmd();
        if (cmd.empty() || game.empty()) return false;
        std::string exe = ghp::u8s(game / ghp::u8(cmd));
        std::error_code ec;
        if (!fs::exists(ghp::u8(exe), ec)) return false;
        std::string wd = ghp::u8s(game);
#ifndef _WIN32
        const char* args[] = {"/bin/sh", exe.c_str(), nullptr};
        if (cmd.size() < 3 || cmd.substr(cmd.size() - 3) != ".sh") { args[0] = exe.c_str(); args[1] = nullptr; }
#else
        const char* args[] = {exe.c_str(), nullptr};
#endif
        SDL_PropertiesID pr = SDL_CreateProperties();
        SDL_SetPointerProperty(pr, SDL_PROP_PROCESS_CREATE_ARGS_POINTER, (void*)args);
        SDL_SetStringProperty(pr, SDL_PROP_PROCESS_CREATE_WORKING_DIRECTORY_STRING, wd.c_str());
        SDL_SetBooleanProperty(pr, SDL_PROP_PROCESS_CREATE_BACKGROUND_BOOLEAN, true);
        SDL_Process* p = SDL_CreateProcessWithProperties(pr);
        SDL_DestroyProperties(pr);
        if (p) SDL_DestroyProcess(p);
        return p != nullptr;
    }
    static void SDLCALL folder_cb(void* ud, const char* const* list, int) {
        App* a = (App*)ud;
        if (!list || !list[0]) return;
        SDL_Event e{};
        e.type = SDL_EVENT_USER;
        e.user.data1 = SDL_strdup(list[0]);
        e.user.data2 = a;
        SDL_PushEvent(&e);
    }
    bool click(const std::string& id, double now) {  // returns false to quit
        if (id == "quit") return false;
        if (id == "music") {
            muted = !muted;
            if (music) SDL_SetAudioStreamGain(music, muted ? 0 : music_vol);
            prefs_save();
            return true;
        }
        if (id != "main") return true;
        switch (st) {
            case Ready: case Undone: start_work(false, now); break;
            case Failed: if (online) refresh(); else start_work(false, now); break;
            case NoUpdate: case Offline: case Checking: refresh(); break;
            case NoGame: case Wrong: SDL_ShowOpenFolderDialog(folder_cb, this, win, nullptr, false); break;
            case UpToDate:
                if (!undo_armed) undo_armed = true;
                else start_work(true, now);
                break;
            case Done:
                if (launch_game()) return false;
                return false;
            case Working: break;
        }
        return true;
    }
    std::string button_at(float x, float y) {
        const json bl = skin.value("buttons", json::object());
        for (auto& [id, b] : bl.items())
            if (rect(b).in(x, y) && enabled(id)) return id;
        return "";
    }
};

// ------------------------------------------------------------------------------------------------ console mode
static int console(App& a, const std::string& mode, const fs::path& dir) {
    const auto& m = a.pay.m;
    if (mode == "info") {
        printf("%s\nfrom: ", m.title.c_str());
        for (auto& f : m.from) printf("%s ", f.c_str());
        printf("\nto: %s\nfiles: %zu  deletes: %zu  bytes: %llu\n\n%s\n", m.to.c_str(), m.files.size(), m.deletes.size(),
               (unsigned long long)m.total_bytes, m.notes.c_str());
        return 0;
    }
    a.allow_check = false;
    a.pick_game(dir);
    if (a.game.empty()) { fprintf(stderr, "Can't find the game folder (no %s) near %s\n", m.stamp.c_str(), ghp::u8s(dir).c_str()); return 3; }
    ghp::Report r;
    if (a.online) {
        // the in-folder updater: ask GitHub, then apply each step
        printf("Game: %s. Checking GitHub for updates...\n", a.have.c_str());
        std::string err;
        if (!ghp::plan_online(m.online_repo, a.game, a.have, a.plan, nullptr, err)) { fprintf(stderr, "%s\n", err.c_str()); return 5; }
        if (a.plan.chain.empty()) { printf("You have the newest version (%s).\n", a.have.c_str()); return 0; }
        printf("%s\n", a.plan.notes.c_str());
        for (auto& p : a.plan.chain) {
            r = ghp::apply(p, a.game, a.prog);
            for (auto& l : r.log) printf("%s\n", l.c_str());
            printf("%s\n", r.msg.c_str());
            if (r.r != ghp::Result::Ok) break;
        }
    } else {
        r = mode == "undo" ? ghp::undo(a.pay, a.game, a.prog) : ghp::apply(a.pay, a.game, a.prog);
    }
    if (a.online) goto done;
    for (auto& l : r.log) printf("%s\n", l.c_str());
    printf("%s\n", r.msg.c_str());
done:
    switch (r.r) {
        case ghp::Result::Ok: case ghp::Result::AlreadyUpToDate: return 0;
        case ghp::Result::WrongVersion: return 2;
        case ghp::Result::NoGame: return 3;
        case ghp::Result::RolledBack: return 4;
        default: return 1;
    }
}

int main(int argc, char** argv) {
    std::string carrier, mode, shot, shot_state = "ready";
    fs::path dir;
    double shot_frac = 0.6, shot_scale = 2;
    bool have_dir = false;
    for (int i = 1; i < argc; i++) {
        std::string s = argv[i];
        auto next = [&]() { return i + 1 < argc ? std::string(argv[++i]) : std::string(); };
        if (s == "--payload") carrier = next();
        else if (s == "--dir") { dir = ghp::u8(next()); have_dir = true; }
        else if (s == "--apply" || s == "--undo" || s == "--info") mode = s.substr(2);
        else if (s == "--shot") shot = next();
        else if (s == "--state") shot_state = next();
        else if (s == "--frac") shot_frac = atof(next().c_str());
        else if (s == "--scale") shot_scale = atof(next().c_str());
        else if (s == "--help" || s == "-h") {
            printf("Gearhead Garage: Overhauled updater\n  (no args)  open the update window\n  --apply    install without a window\n"
                   "  --undo     put the previous version back\n  --info     show what this update contains\n  --dir D    the game folder\n");
            return 0;
        }
    }
    if (carrier.empty()) carrier = self_path();
    App a;
    std::string err;
    if (!ghp::open_payload(carrier, a.pay, err)) {
        if (mode.empty() && shot.empty()) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Updater", err.c_str(), nullptr);
        fprintf(stderr, "%s\n", err.c_str());
        return 1;
    }
    a.init_texts();
    for (const auto& [name, blob] : a.pay.m.ui) a.file(name);  // read now: the carrier may be replaced by the update itself
    ghp::self_exe = ghp::u8(carrier);
    {
        std::error_code ec;
        fs::path old = ghp::self_exe;
        old += ".old";
        fs::remove(old, ec);  // left by a self-update on Windows
    }
    if (!have_dir) {
        dir = ghp::u8(carrier).parent_path();
        if (dir.empty()) dir = fs::current_path();
    }
    if (!mode.empty()) return console(a, mode, dir);

    if (!shot.empty()) SDL_SetHint(SDL_HINT_VIDEO_DRIVER, "offscreen");
    if (!SDL_Init(SDL_INIT_VIDEO | (shot.empty() ? SDL_INIT_AUDIO : 0))) {
        // no display (ssh, console): fall back to the text mode
        fprintf(stderr, "No window available (%s); installing in text mode.\n", SDL_GetError());
        return console(a, "apply", dir);
    }
    a.load_skin();
    float scale = shot.empty() ? std::max(1.0f, SDL_GetDisplayContentScale(SDL_GetPrimaryDisplay())) : (float)shot_scale;
    std::string wt = a.pay.m.title;
    a.win = SDL_CreateWindow(wt.c_str(), (int)(a.W * scale), (int)(a.H * scale),
                             SDL_WINDOW_HIGH_PIXEL_DENSITY | (shot.empty() ? 0 : SDL_WINDOW_HIDDEN));
    // native pixels on scaled Wayland screens (no blurry stretch by the desktop): there window sizes count in
    // points, so shrink by the pixel density to keep the same size on screen
    if (a.win && shot.empty()) {
        float dens = SDL_GetWindowPixelDensity(a.win);
        if (dens > 1.01f) SDL_SetWindowSize(a.win, (int)(a.W * scale / dens + 0.5f), (int)(a.H * scale / dens + 0.5f));
    }
    a.ren = a.win ? SDL_CreateRenderer(a.win, shot.empty() ? nullptr : "software") : nullptr;
    if (!a.ren) {
        fprintf(stderr, "Can't open a window (%s); installing in text mode.\n", SDL_GetError());
        return console(a, "apply", dir);
    }
    if (const std::string* ico = a.file(a.skin.value("icon", "icon.png"))) {
        int w, h, n;
        unsigned char* px = stbi_load_from_memory((const unsigned char*)ico->data(), (int)ico->size(), &w, &h, &n, 4);
        if (px) {
            SDL_Surface* s = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_ABGR8888, px, w * 4);
            SDL_SetWindowIcon(a.win, s);
            SDL_DestroySurface(s);
            stbi_image_free(px);
        }
    }
    SDL_SetRenderVSync(a.ren, 1);
    if (!shot.empty()) a.allow_check = false;
    a.pick_game(dir);

    if (!shot.empty()) {  // render one state to a picture (for mockups and tests)
        static const std::map<std::string, App::St> sm = {{"ready", App::Ready}, {"nogame", App::NoGame}, {"wrong", App::Wrong},
            {"uptodate", App::UpToDate}, {"working", App::Working}, {"done", App::Done}, {"failed", App::Failed},
            {"checking", App::Checking}, {"noupdate", App::NoUpdate}, {"offline", App::Offline}};
        if (sm.count(shot_state)) a.st = sm.at(shot_state);
        if (a.have.empty()) a.have = a.pay.m.from.empty() ? "1.0" : a.pay.m.from[0];
        if (a.st == App::Working) { a.shown = shot_frac; a.prog.current = a.pay.m.files.empty() ? "" : a.pay.m.files[a.pay.m.files.size() / 2].path; }
        if (a.st == App::Done || a.st == App::UpToDate) a.shown = 1;
        if (a.st == App::Failed) a.status = "Can't replace gearhead.exe. Close the game and try again. Nothing was changed.";
        if (a.st == App::Wrong) a.status = "This update is for version 1.0; the game here is 0.9.";
        if (a.st == App::Offline) a.status = "Can't reach GitHub. Check the internet connection and try again.";
        if (a.st == App::Checking) a.shown = shot_frac;
        a.hot = shot_state == "ready" ? "main" : "";
        a.draw(1.0);
        SDL_Surface* s = SDL_RenderReadPixels(a.ren, nullptr);
        bool ok = s && SDL_SaveBMP(s, shot.c_str());
        if (s) SDL_DestroySurface(s);
        SDL_Quit();
        return ok ? 0 : 1;
    }

    a.prefs_load();
    a.audio_start();
    bool run = true;
    Uint64 t0 = SDL_GetTicks();
    double min_s = a.skin.value("min_seconds", 2.5);
    // test hook: GHP_TEST_AUTOCLICK=1 presses the main button after half a second and quits when the work ends
    const char* autoclick = getenv("GHP_TEST_AUTOCLICK");
    bool clicked = false;
    int exit_code = 0;
    while (run) {
        double now = (SDL_GetTicks() - t0) / 1000.0;
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_EVENT_QUIT) { if (a.st != App::Working) run = false; }
            else if (e.type == SDL_EVENT_MOUSE_MOTION) {
                a.mx = e.motion.x * SDL_GetWindowPixelDensity(a.win) / a.S;
                a.my = e.motion.y * SDL_GetWindowPixelDensity(a.win) / a.S;
                a.hot = a.button_at(a.mx, a.my);
                if (a.drag_thumb && a.notes_max > 0) {
                    R r = rect(a.skin.value("notes", json::object()));
                    a.notes_scroll = std::clamp((a.my - r.y) / r.h, 0.0f, 1.0f) * a.notes_max;
                }
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
                a.mdown = true;
                a.pressed = a.hot;
                R r = rect(a.skin.value("notes", json::object()));
                float sbw = a.skin.value("notes", json::object()).value("scrollbar", 10.0f);
                if (r.in(a.mx, a.my) && a.mx > r.x + r.w - sbw - 4) a.drag_thumb = true;
            } else if (e.type == SDL_EVENT_MOUSE_BUTTON_UP && e.button.button == SDL_BUTTON_LEFT) {
                if (!a.pressed.empty() && a.pressed == a.hot) run = a.click(a.pressed, now);
                a.mdown = false;
                a.drag_thumb = false;
                a.pressed.clear();
            } else if (e.type == SDL_EVENT_MOUSE_WHEEL) {
                a.notes_scroll -= e.wheel.y * 30;
            } else if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {  // held keys don't confirm twice
                if (e.key.key == SDLK_ESCAPE && a.st != App::Working) run = false;
                if (e.key.key == SDLK_RETURN && a.enabled("main")) run = a.click("main", now);
                if (e.key.key == SDLK_M) a.click("music", now);
                if (e.key.key == SDLK_DOWN || e.key.key == SDLK_PAGEDOWN) a.notes_scroll += e.key.key == SDLK_DOWN ? 20 : 150;
                if (e.key.key == SDLK_UP || e.key.key == SDLK_PAGEUP) a.notes_scroll -= e.key.key == SDLK_UP ? 20 : 150;
            } else if (e.type == SDL_EVENT_USER && e.user.data2 == &a) {
                char* d = (char*)e.user.data1;
                a.pick_game(ghp::u8(d));
                if (a.st == App::NoGame) a.status = "No game in that folder.";
                SDL_free(d);
            }
        }
        if (a.st == App::Checking) {
            a.shown = a.prog.frac.load();
            if (a.work_done) a.finish_check();
        }
        if (a.st == App::Working) {
            // the bar never runs ahead of the real work, and takes at least min_seconds, like the old updaters
            double paced = std::min(1.0, (now - a.work_t0) / min_s);
            double real = a.work_done ? 1.0 : (a.step_i + a.prog.frac.load()) / a.step_n;
            a.shown = std::min(paced, real);
            if (a.work_done && a.shown >= 1.0) a.finish_work();
        }
        if (autoclick) {
            if (!clicked && now > 0.5 && a.st != App::Checking) { clicked = true; a.click("main", now); }
            if (clicked && (a.st == App::Done || a.st == App::Failed || a.st == App::UpToDate || a.st == App::Wrong || a.st == App::NoGame)) {
                exit_code = a.st == App::Done ? 0 : 1;
                run = false;
            }
            if (now > 30) { exit_code = 9; run = false; }
        }
        a.audio_pump();
        a.draw(now);
        SDL_RenderPresent(a.ren);
    }
    if (a.worker.joinable()) a.worker.join();
    SDL_Quit();
    return exit_code;
}
