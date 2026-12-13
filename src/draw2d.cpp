#include "draw2d.h"

#include <algorithm>
#include <cstdlib>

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

Draw2D::Tex Draw2D::texture(const std::string& rel, Key keying) {
    const bool key_black = keying == Key::black;
    std::string key = (keying == Key::black ? "k:" : keying == Key::corner ? "c:" : "n:") + rel;
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;
    Tex out;
    std::optional<Image> img;
    bool hd = false;
    if (upscaled_ && pack_.exists("hd/" + rel)) {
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
        // Fade out pixels near the strip's background colour (its top-left pixel).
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
    SDL_SetTextureBlendMode(t, keying != Key::none ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    // Upscaled art is mostly shrunk to fit, where smooth filtering looks best.
    SDL_SetTextureScaleMode(t, sdl_mode(mode_));
    out.t = t;
    cache_[key] = out;
    return out;
}

void Draw2D::begin_frame() {
    SDL_SetRenderLogicalPresentation(r_, kWidth, kHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 255);
    SDL_RenderClear(r_);
}

bool Draw2D::draw(const std::string& rel, float x, float y, Key key) {
    Tex t = texture(rel, key);
    if (!t.t) return false;
    SDL_FRect dst{x, y, float(t.t->w) / t.scale, float(t.t->h) / t.scale};
    return SDL_RenderTexture(r_, t.t, nullptr, &dst);
}

bool Draw2D::draw_part(const std::string& rel, SDL_FRect src, float x, float y, Key key) {
    Tex t = texture(rel, key);
    if (!t.t) return false;
    SDL_FRect dst{x, y, src.w, src.h};
    SDL_FRect s{src.x * t.scale, src.y * t.scale, src.w * t.scale, src.h * t.scale};
    return SDL_RenderTexture(r_, t.t, &s, &dst);
}

bool Draw2D::draw_part_fit(const std::string& rel, SDL_FRect src, SDL_FRect dst) {
    Tex t = texture(rel, Key::none);
    if (!t.t) return false;
    SDL_FRect s{src.x * t.scale, src.y * t.scale, src.w * t.scale, src.h * t.scale};
    return SDL_RenderTexture(r_, t.t, &s, &dst);
}

bool Draw2D::draw_fit(const std::string& rel, float x, float y, float w, float h) {
    Tex t = texture(rel, Key::none);
    if (!t.t) return false;
    SDL_FRect dst{x, y, w, h};
    return SDL_RenderTexture(r_, t.t, nullptr, &dst);
}

void Draw2D::end_frame() {}

void Draw2D::fill_rect(SDL_FRect r, SDL_Color c) {
    SDL_SetRenderDrawBlendMode(r_, c.a < 255 ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    SDL_SetRenderDrawColor(r_, c.r, c.g, c.b, c.a);
    SDL_RenderFillRect(r_, &r);
}

void Draw2D::frame_rect(SDL_FRect r, SDL_Color c) {
    // Four 1-pixel bars rather than SDL_RenderRect, so the outline scales with the window like the art.
    fill_rect({r.x, r.y, r.w, 1}, c);
    fill_rect({r.x, r.y + r.h - 1, r.w, 1}, c);
    fill_rect({r.x, r.y, 1, r.h}, c);
    fill_rect({r.x + r.w - 1, r.y, 1, r.h}, c);
}

SDL_FPoint Draw2D::window_to_view(float wx, float wy) const {
    SDL_FPoint p{0, 0};
    SDL_RenderCoordinatesFromWindow(r_, wx, wy, &p.x, &p.y);
    return p;
}

}  // namespace gh
