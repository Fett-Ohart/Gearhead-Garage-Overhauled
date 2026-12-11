#include "draw2d.h"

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
        if (t) SDL_DestroyTexture(t);
    cache_.clear();
}

void Draw2D::set_scale_mode(ScaleMode m) {
    mode_ = m;
    for (auto& [k, t] : cache_) SDL_SetTextureScaleMode(t, sdl_mode(m));
}

SDL_Texture* Draw2D::texture(const std::string& rel, bool key_black) {
    std::string key = (key_black ? "k:" : "n:") + rel;
    if (auto it = cache_.find(key); it != cache_.end()) return it->second;
    auto img = pack_.load_image(rel);
    if (!img) {
        error_ = pack_.error();
        SDL_Log("missing art: %s", error_.c_str());  // logged once; the failure is cached
        cache_[key] = nullptr;
        return nullptr;
    }
    if (key_black) {
        for (size_t i = 0; i < img->rgba.size(); i += 4)
            if (img->rgba[i] == 0 && img->rgba[i + 1] == 0 && img->rgba[i + 2] == 0) img->rgba[i + 3] = 0;
    }
    SDL_Texture* t = SDL_CreateTexture(r_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STATIC, img->width, img->height);
    if (!t || !SDL_UpdateTexture(t, nullptr, img->rgba.data(), img->width * 4)) {
        error_ = std::string("texture for ") + rel + ": " + SDL_GetError();
        if (t) SDL_DestroyTexture(t);
        cache_[key] = nullptr;
        return nullptr;
    }
    SDL_SetTextureBlendMode(t, key_black ? SDL_BLENDMODE_BLEND : SDL_BLENDMODE_NONE);
    SDL_SetTextureScaleMode(t, sdl_mode(mode_));
    cache_[key] = t;
    return t;
}

void Draw2D::begin_frame() {
    SDL_SetRenderLogicalPresentation(r_, kWidth, kHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);
    SDL_SetRenderDrawColor(r_, 0, 0, 0, 255);
    SDL_RenderClear(r_);
}

bool Draw2D::draw(const std::string& rel, float x, float y, bool key_black) {
    SDL_Texture* t = texture(rel, key_black);
    if (!t) return false;
    SDL_FRect dst{x, y, float(t->w), float(t->h)};
    return SDL_RenderTexture(r_, t, nullptr, &dst);
}

bool Draw2D::draw_part(const std::string& rel, SDL_FRect src, float x, float y, bool key_black) {
    SDL_Texture* t = texture(rel, key_black);
    if (!t) return false;
    SDL_FRect dst{x, y, src.w, src.h};
    return SDL_RenderTexture(r_, t, &src, &dst);
}

void Draw2D::end_frame() {}

SDL_FPoint Draw2D::window_to_view(float wx, float wy) const {
    SDL_FPoint p{0, 0};
    SDL_RenderCoordinatesFromWindow(r_, wx, wy, &p.x, &p.y);
    return p;
}

}  // namespace gh
