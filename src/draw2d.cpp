#include "draw2d.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>

namespace gh {

namespace {
SDL_ScaleMode sdl_mode(ScaleMode m) {
    switch (m) {
        case ScaleMode::Smooth: return SDL_SCALEMODE_LINEAR;
        case ScaleMode::Pixel: return SDL_SCALEMODE_NEAREST;
        default: return SDL_SCALEMODE_PIXELART;
    }
}
}  // namespace

bool parse_scale_mode(const std::string& s, ScaleMode& out) {
    if (s == "sharp") out = ScaleMode::Sharp;
    else if (s == "smooth") out = ScaleMode::Smooth;
    else if (s == "pixel") out = ScaleMode::Pixel;
    else return false;
    return true;
}

Draw2D::~Draw2D() { release(); }

void Draw2D::release() {
    for (auto& [k, t] : cache_)
        if (t.t) SDL_DestroyTexture(t.t);
    cache_.clear();
    for (auto& [k, t] : files_)
        if (t) SDL_DestroyTexture(t);
    files_.clear();
}

bool Draw2D::draw_file(const std::string& path, SDL_FRect dst) {
    SDL_Texture* t = nullptr;
    auto it = std::find_if(files_.begin(), files_.end(), [&](const auto& e) { return e.first == path; });
    if (it != files_.end()) {
        t = it->second;
    } else {
        if (SDL_Surface* s = SDL_LoadPNG(path.c_str())) {
            t = SDL_CreateTextureFromSurface(r_, s);
            SDL_DestroySurface(s);
            if (t) SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
        }
        constexpr size_t kKeep = 16;
        if (files_.size() >= kKeep) {
            if (files_.front().second) SDL_DestroyTexture(files_.front().second);
            files_.erase(files_.begin());
        }
        files_.emplace_back(path, t);
    }
    dst = place(dst);
    return t && SDL_RenderTexture(r_, t, nullptr, &dst);
}

void Draw2D::forget_file(const std::string& path) {
    for (auto it = files_.begin(); it != files_.end(); ++it)
        if (it->first == path) {
            if (it->second) SDL_DestroyTexture(it->second);
            files_.erase(it);
            return;
        }
}

void Draw2D::set_scale_mode(ScaleMode m) {
    mode_ = m;
    for (auto& [k, t] : cache_)
        if (t.t) SDL_SetTextureScaleMode(t.t, sdl_mode(m));
}

void Draw2D::set_upscaled(bool on) {
    if (on == upscaled_) return;
    upscaled_ = on;
    release();  // reload everything from the other set
}

void Draw2D::set_skin(const std::string& id) {
    if (id == skin_) return;
    skin_ = id;
    release();
}

void Draw2D::set_accent(SDL_Color from, bool to_on, SDL_Color to, bool camo) {
    const bool same = to_on == accent_on_ && camo == accent_camo_ && (!to_on ||
        (from.r == accent_from_.r && from.g == accent_from_.g && from.b == accent_from_.b &&
         to.r == accent_to_.r && to.g == accent_to_.g && to.b == accent_to_.b));
    if (same) return;
    accent_on_ = to_on;
    accent_camo_ = camo;
    accent_from_ = from;
    accent_to_ = to;
    if (!skin_.empty()) release();
}

namespace {
void hue_sat(float r, float g, float b, float& h, float& s, float& mx) {
    mx = std::max({r, g, b});
    const float mn = std::min({r, g, b}), d = mx - mn;
    s = mx > 0 ? d / mx : 0;
    if (d <= 0) { h = 0; return; }
    if (mx == r) h = std::fmod((g - b) / d + 6.0f, 6.0f);
    else if (mx == g) h = (b - r) / d + 2;
    else h = (r - g) / d + 4;
    h *= 60;
}
}  // namespace

void Draw2D::apply_accent(Image& img, float scale) const {
    float fh = 0, fs = 0, fm = 0;
    hue_sat(accent_from_.r / 255.f, accent_from_.g / 255.f, accent_from_.b / 255.f, fh, fs, fm);
    if (fs < 0.15f || fm <= 0) return;  // a gray accent can't be told from the panels
    static const SDL_Color camo[] = {{86, 98, 52, 255}, {120, 108, 70, 255}, {54, 66, 38, 255}, {150, 140, 96, 255}};
    for (int y = 0; y < img.height; ++y)
        for (int x = 0; x < img.width; ++x) {
            uint8_t* p = &img.rgba[(size_t(y) * size_t(img.width) + size_t(x)) * 4];
            if (p[3] == 0) continue;
            float h = 0, s = 0, m = 0;
            hue_sat(p[0] / 255.f, p[1] / 255.f, p[2] / 255.f, h, s, m);
            float dh = std::fabs(h - fh);
            dh = std::min(dh, 360 - dh);
            if (dh > 16 || s < fs * 0.55f || m < 0.12f) continue;
            const float k = std::min(1.6f, m / fm);
            SDL_Color t = accent_to_;
            if (accent_camo_) {  // blotches about 12 screen units across
                const int cx = int(float(x) / scale / 12), cy = int(float(y) / scale / 9);
                const unsigned hsh = unsigned(cx * 73856093) ^ unsigned((cy + (cx & 1)) * 19349663);
                t = camo[(hsh >> 3) % 4];
            }
            p[0] = uint8_t(std::min(255.f, t.r * k));
            p[1] = uint8_t(std::min(255.f, t.g * k));
            p[2] = uint8_t(std::min(255.f, t.b * k));
        }
}

Draw2D::Tex Draw2D::texture(const std::string& rel_in, Key keying) {
    // "!<path>": the art without the UI style (Style Options pointer: Classic)
    const bool no_skin = !rel_in.empty() && rel_in[0] == '!';
    const std::string rel = no_skin ? rel_in.substr(1) : rel_in;
    const bool key_black = keying == Key::black;
    // Person pictures (faces/people/..., and the old 1999 customer pictures under jobs/) may be drawn live instead
    const bool person_art = rel.rfind("faces/", 0) == 0 || rel.rfind("jobs/", 0) == 0 || rel.rfind("hd/faces/", 0) == 0 ||
                            rel.rfind("hd/jobs/", 0) == 0 || rel.rfind("mechanics/", 0) == 0;
    SDL_Texture* live = live_art && person_art ? live_art(rel, frame_) : nullptr;
    if (person_art) {  // GH_FACE_AUDIT: log each person picture once, and whether it was drawn live (felt)
        static const bool audit = std::getenv("GH_FACE_AUDIT") != nullptr;
        static std::map<std::string, bool> seen;
        if (audit) {
            auto [it, fresh] = seen.emplace(rel, live != nullptr);
            if (fresh || (live && !it->second)) { it->second = it->second || live; SDL_Log("FACEAUDIT %s %s", live ? "felt" : "flat", rel.c_str()); }
        }
    }
    if (live) {
            float tw = 0, th = 0;
            SDL_GetTextureSize(live, &tw, &th);
            const auto orig = pack_.image_size(rel);
            return Tex{live, orig && orig->first > 0 ? tw / float(orig->first) : 2.0f};
        }
    std::string key = (keying == Key::black ? "k:" : keying == Key::corner ? "c:" : "n:") + rel_in;
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;
    Tex out;
    std::optional<Image> img;
    bool hd = false;
    if (!no_skin && !skin_.empty() && pack_.exists("skins/" + skin_ + "/" + rel)) {  // the UI style's own art (4x, alpha)
        img = pack_.load_image("skins/" + skin_ + "/" + rel);
        hd = img.has_value();
        if (img && accent_on_ && rel.find("/pointers/") == std::string::npos) apply_accent(*img, 4);
    }
    if (!img && upscaled_ && pack_.exists("hd/" + rel)) {
        img = pack_.load_image("hd/" + rel);
        hd = img.has_value();
    }
    if (!img) img = pack_.load_image(rel);
    if (!img) {
        error_ = pack_.error();
        SDL_Log("missing art: %s", error_.c_str());  // logged once; the failure is cached
        cache_[key] = out;
        return out;
    }
    if (hd) {
        // Upscaled art: its size must be a whole multiple of the original's. Black-key art already
        // carries its own soft alpha edge (made by tools/upscale_art.py), so it is not keyed again.
        auto orig = pack_.image_size(rel);
        if (orig && orig->first > 0 && img->width % orig->first == 0 && img->height % orig->second == 0 &&
            img->width / orig->first == img->height / orig->second) {
            out.scale = float(img->width / orig->first);  // NOLINT(bugprone-integer-division): exact multiple, checked above
        } else {
            SDL_Log("upscaled art %s has an odd size, using the original", rel.c_str());
            hd = false;
            img = pack_.load_image(rel);
            if (!img) { cache_[key] = out; return out; }
        }
    }
    if (key_black && !hd) {
        for (size_t i = 0; i < img->rgba.size(); i += 4)
            if (img->rgba[i] == 0 && img->rgba[i + 1] == 0 && img->rgba[i + 2] == 0) img->rgba[i + 3] = 0;
    }
    if (keying == Key::corner && !img->rgba.empty()) {
        // Fade out pixels near the strip's background color (its top-left pixel).
        const int br = img->rgba[0], bg = img->rgba[1], bb = img->rgba[2];
        for (size_t i = 0; i < img->rgba.size(); i += 4) {
            int d = std::abs(img->rgba[i] - br) + std::abs(img->rgba[i + 1] - bg) + std::abs(img->rgba[i + 2] - bb);
            img->rgba[i + 3] = uint8_t(std::min(255, d * 255 / 240));
        }
    }
    SDL_Texture* t = SDL_CreateTexture(r_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, img->width, img->height);
    if (!t || !SDL_UpdateTexture(t, nullptr, img->rgba.data(), img->width * 4)) {
        error_ = std::string("texture for ") + rel + ": " + SDL_GetError();
        if (t) SDL_DestroyTexture(t);
        cache_[key] = Tex{};
        return Tex{};
    }
    // A UI style's art carries its own alpha (icons drawn over the screen with see-through edges).
    const bool skinned = !no_skin && !skin_.empty() && pack_.exists("skins/" + skin_ + "/" + rel);
    SDL_SetTextureBlendMode(t, keying != Key::none || skinned ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    // Upscaled art is mostly shrunk to fit, where smooth filtering looks best.
    SDL_SetTextureScaleMode(t, sdl_mode(mode_));
    out.t = t;
    cache_[key] = out;
    return out;
}

void Draw2D::begin_frame() {
    ++frame_;
    SDL_SetRenderLogicalPresentation(r_, layout.width(), kHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 255);
    SDL_RenderClear(r_);
}

Draw2D::Tex Draw2D::wide_texture(const std::string& rel) {
    const std::string key = "w:" + rel;
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;
    Tex out;
    const std::string path = "skins/" + skin_ + "/wide/" + rel;
    std::optional<Image> img;
    if (!skin_.empty() && pack_.exists(path)) img = pack_.load_image(path);
    if (img && accent_on_) apply_accent(*img, 4);
    auto orig = pack_.image_size(rel);
    if (img && orig && orig->second > 0 && img->height % orig->second == 0) {
        if (SDL_Texture* t = SDL_CreateTexture(r_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, img->width, img->height)) {
            if (SDL_UpdateTexture(t, nullptr, img->rgba.data(), img->width * 4)) {
                SDL_SetTextureBlendMode(t, SDL_BLENDMODE_NONE);
                SDL_SetTextureScaleMode(t, sdl_mode(mode_));
                out.t = t;
                out.scale = float(img->height / orig->second);  // NOLINT(bugprone-integer-division): exact, checked
            } else {
                SDL_DestroyTexture(t);
            }
        }
    }
    cache_[key] = out;
    return out;
}

void Draw2D::draw_wall(SDL_FRect c) {
    Tex t = texture("gfx/Gfx24/carlot.png", Key::none);
    if (!t.t || c.w <= 0) return;
    const SDL_FRect src{8, 104, 62, 232};  // plain block wall left of the lot view
    SDL_Rect clip{};
    const bool had = SDL_RenderClipEnabled(r_);
    SDL_Rect old{};
    if (had) SDL_GetRenderClipRect(r_, &old);
    // Clip in output pixels is awkward with logical presentation, so tiles are cut to fit instead.
    int row = 0;
    for (float y = c.y; y < c.y + c.h; y += src.h, ++row) {
        int col = 0;
        for (float x = c.x; x < c.x + c.w; x += src.w, ++col) {
            const float w = std::min(src.w, c.x + c.w - x), h = std::min(src.h, c.y + c.h - y);
            const bool fx = col % 2, fy = row % 2;
            SDL_FRect s{(fx ? src.x + src.w - w : src.x) * t.scale, (fy ? src.y + src.h - h : src.y) * t.scale, w * t.scale, h * t.scale};
            SDL_FRect d{x, y, w, h};
            SDL_FlipMode flip = SDL_FlipMode((fx ? SDL_FLIP_HORIZONTAL : 0) | (fy ? SDL_FLIP_VERTICAL : 0));
            SDL_RenderTextureRotated(r_, t.t, &s, &d, 0, nullptr, flip);
        }
    }
    (void)clip;
}

void Draw2D::draw_background(const std::string& rel) {
    Tex t = texture(rel, Key::none);
    if (!t.t) return;
    const float iw = float(t.t->w) / t.scale, ih = float(t.t->h) / t.scale;
    const WidePlan* plan = layout.plan();
    if (!raw_ && !layout.grouped() && iw >= 600 && layout.skin_wide()) {
        if (Tex w = wide_texture(rel); w.t) {  // the style's own 16:9 design, across the whole canvas
            SDL_FRect d{0, 0, float(layout.width()), float(kHeight)};
            SDL_RenderTexture(r_, w.t, nullptr, &d);
            return;
        }
    }
    if (raw_ || layout.extra() == 0 || layout.grouped() || iw < 600) { draw(rel, 0, 0); return; }
    if (!plan || layout.skinned()) {
        const float dx = layout.centre_dx();
        draw_wall({0, 0, dx, float(kHeight)});
        draw_wall({dx + iw, 0, float(layout.width()) - dx - iw, float(kHeight)});
        SDL_FRect d{dx, 0, iw, ih};
        SDL_RenderTexture(r_, t.t, nullptr, &d);
        return;
    }
    auto seg = [&](float sx, float sw, float y0, float h, float dx, bool flip) {
        if (sw <= 0) return;
        SDL_FRect s{sx * t.scale, y0 * t.scale, sw * t.scale, h * t.scale}, d{dx, y0, sw, h};
        SDL_RenderTextureRotated(r_, t.t, &s, &d, 0, nullptr, flip ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
    };
    for (const auto& b : plan->bands) {
        const float h = b.y1 - b.y0;
        const std::vector<float> w = layout.widths(b);
        float xs = 0, xd = 0;
        for (size_t i = 0; i < b.ins.size(); ++i) {
            const WideInsert& in = b.ins[i];
            seg(xs, in.x - xs, b.y0, h, xd, false);
            xd += in.x - xs;
            const float sw = in.sx1 - in.sx0;
            bool flip = false;
            for (float f = 0; f < w[i] && sw > 0; f += sw, flip = !flip) {
                const float part = std::min(sw, w[i] - f);
                seg(flip ? in.sx1 - part : in.sx0, part, b.y0, h, xd + f, flip);
            }
            xd += w[i];
            xs = in.x;
        }
        seg(xs, iw - xs, b.y0, h, xd, false);
    }
}

bool Draw2D::draw(const std::string& rel, float x, float y, Key key) {
    Tex t = texture(rel, key);
    if (!t.t) return false;
    const float z = zoom();
    const float w = float(t.t->w) / t.scale, h = float(t.t->h) / t.scale;
    const SDL_FPoint p = place_pt(x, y + h / 2);
    SDL_FRect dst{p.x, p.y - h * z / 2, w * z, h * z};
    return SDL_RenderTexture(r_, t.t, nullptr, &dst);
}

bool Draw2D::draw_anchored(const std::string& rel, float ax, float ay, float ox, float oy, Key key, const SDL_FRect* area) {
    Tex t = texture(rel, key);
    if (!t.t) return false;
    const float z = zoom();
    const float w = float(t.t->w) / t.scale, h = float(t.t->h) / t.scale;
    const SDL_FPoint p = area ? place_in(*area, ax, ay) : place_pt(ax, ay);
    SDL_FRect dst{p.x - ox * z, p.y - oy * z, w * z, h * z};
    return SDL_RenderTexture(r_, t.t, nullptr, &dst);
}

bool Draw2D::draw_part(const std::string& rel, SDL_FRect src, float x, float y, Key key) {
    Tex t = texture(rel, key);
    if (!t.t) return false;
    if (!raw_ && !layout.grouped() && layout.skinned() && float(t.t->w) / t.scale >= 600 && float(t.t->h) / t.scale >= 470) {
        // A piece of a screen's art (a button's up or down look) in a UI style with its own layout: the
        // piece is cut where the style drew it, and shown where the layout puts the button.
        Tex a = t;
        if (layout.skin_wide())
            if (Tex w = wide_texture(rel); w.t) a = w;
        const SDL_FRect d = layout.design({x, y, src.w, src.h});
        const SDL_FRect s{d.x * a.scale, d.y * a.scale, d.w * a.scale, d.h * a.scale};
        const SDL_FRect dst = layout.map_rect({x, y, src.w, src.h});
        return SDL_RenderTexture(r_, a.t, &s, &dst);
    }
    const float z = zoom();
    const SDL_FPoint p = place_pt(x, y + src.h / 2);
    SDL_FRect dst{p.x, p.y - src.h * z / 2, src.w * z, src.h * z};
    SDL_FRect s{src.x * t.scale, src.y * t.scale, src.w * t.scale, src.h * t.scale};
    return SDL_RenderTexture(r_, t.t, &s, &dst);
}

bool Draw2D::draw_part_scaled(const std::string& rel, SDL_FRect src, float x, float y, float k, Key key) {
    if (k == 1.0f) return draw_part(rel, src, x, y, key);
    Tex t = texture(rel, key);
    if (!t.t) return false;
    const float w = src.w * k, h = src.h * k, z = zoom();
    const SDL_FPoint p = place_pt(x, y + h / 2);
    SDL_FRect dst{p.x, p.y - h * z / 2, w * z, h * z};
    SDL_FRect s{src.x * t.scale, src.y * t.scale, src.w * t.scale, src.h * t.scale};
    return SDL_RenderTexture(r_, t.t, &s, &dst);
}

bool Draw2D::draw_part_fit(const std::string& rel, SDL_FRect src, SDL_FRect dst) {
    Tex t = texture(rel, Key::none);
    if (!t.t) return false;
    SDL_FRect s{src.x * t.scale, src.y * t.scale, src.w * t.scale, src.h * t.scale};
    dst = place(dst);
    return SDL_RenderTexture(r_, t.t, &s, &dst);
}

bool Draw2D::draw_fit(const std::string& rel, float x, float y, float w, float h) {
    Tex t = texture(rel, Key::none);
    if (!t.t) return false;
    SDL_FRect dst = place({x, y, w, h});
    return SDL_RenderTexture(r_, t.t, nullptr, &dst);
}

void Draw2D::end_frame() {}

void Draw2D::fill_rect(SDL_FRect r, SDL_Color c) {
    SDL_SetRenderDrawBlendMode(r_, c.a < 255 ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(r_, c.r, c.g, c.b, c.a);
    r = place(r);
    SDL_RenderFillRect(r_, &r);
}

void Draw2D::frame_rect(SDL_FRect r, SDL_Color c) {
    // Four 1-pixel bars rather than SDL_RenderRect, so the outline scales with the window like the art.
    r = place(r);
    RawScope raw(*this);
    fill_rect({r.x, r.y, r.w, 1}, c);
    fill_rect({r.x, r.y + r.h - 1, r.w, 1}, c);
    fill_rect({r.x, r.y, 1, r.h}, c);
    fill_rect({r.x + r.w - 1, r.y, 1, r.h}, c);
}

SDL_FPoint Draw2D::window_to_canvas(float wx, float wy) const {
    SDL_FPoint p{0, 0};
    SDL_RenderCoordinatesFromWindow(r_, wx, wy, &p.x, &p.y);
    return p;
}

SDL_FPoint Draw2D::window_to_view(float wx, float wy) const {
    return layout.to_classic(window_to_canvas(wx, wy));
}

}  // namespace gh
