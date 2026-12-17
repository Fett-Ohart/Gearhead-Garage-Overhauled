// 2D drawing of the original screens at any window size.
// Everything is placed in the original 640x480 coordinates. The view is fitted into the window keeping
// its 4:3 shape (bars on the sides for wide screens), and drawn at the window's full resolution, so
// higher-resolution art added later shows its extra detail.
#pragma once
#include <SDL3/SDL.h>

#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>
#include <unordered_map>

#include "assets.h"
#include "layout.h"

namespace gh {

enum class ScaleMode { Sharp, Smooth, Pixel };  // Sharp = crisp pixel-art scaling (default)

// Which color of an image is see-through: none, pure black (pointers, overlays), or the color of its
// top-left pixel, faded by distance (fonts with dark letters on a light strip).
enum class Key { none, black, corner };

class Draw2D {
public:
    static constexpr int kWidth = 640, kHeight = 480;  // the original game's screen size

    Draw2D(SDL_Renderer* r, const AssetPack& pack) : r_(r), pack_(pack) {}
    ~Draw2D();
    Draw2D(const Draw2D&) = delete;
    Draw2D& operator=(const Draw2D&) = delete;

    void set_scale_mode(ScaleMode m);
    // Use upscaled art (hd/<path> in the pack, any whole-number size) where it exists. Drawing positions
    // and sizes stay in the original image's pixels, so screens look the same, only sharper.
    void set_upscaled(bool on);
    bool upscaled() const { return upscaled_; }
    // UI style (Enhanced, Settings "UI Style"): skins/<id>/<path> in the pack (made at 4x, with alpha) is used in
    // place of the original art where it exists. "" = the original art.
    void set_skin(const std::string& id);
    // Style Options accent: the style's own accent color (from) shown as another (to: an RGB, or camo when
    // camo is true). Off when to_on is false. Changing it reloads the style's art.
    void set_accent(SDL_Color from, bool to_on, SDL_Color to, bool camo);
    const std::string& skin() const { return skin_; }
    // The sign-in look's blue (marks, ink) and its light shade (pressed plates), or the UI style's accent tones.
    SDL_Color signin_ink() const { return skin_.empty() ? SDL_Color{106, 112, 204, 255} : SDL_Color{176, 134, 24, 255}; }
    SDL_Color signin_light() const { return skin_.empty() ? SDL_Color{196, 202, 238, 255} : SDL_Color{240, 214, 140, 255}; }
    void release();  // frees all textures; call before destroying the renderer
    void begin_frame();
    // Pictures drawn live instead of from the pack (Overhauled felt faces for faces/people/...): given the
    // picture's path and the frame number, a texture of the same shape, or nullptr for the pack's picture.
    std::function<SDL_Texture*(const std::string& rel, uint64_t frame)> live_art;
    // Draws an image from the pack with its top-left corner at (x, y) in 640x480 coordinates.
    // key_black: treat pure black as transparent (the original pointers and overlays use it).
    bool draw(const std::string& rel, float x, float y, bool key_black = false) {
        return draw(rel, x, y, key_black ? Key::black : Key::none);
    }
    bool draw(const std::string& rel, float x, float y, Key key);
    // Draws an image so its pixel (ox, oy) sits on the point (ax, ay): pointers and arrows stay on their spot
    // when the layout moves a screen's regions by different amounts.
    bool draw_anchored(const std::string& rel, float ax, float ay, float ox, float oy, Key key, const SDL_FRect* area = nullptr);
    // Draws part of an image: src rectangle in image pixels, placed at (x, y).
    bool draw_part(const std::string& rel, SDL_FRect src, float x, float y, bool key_black = false) {
        return draw_part(rel, src, x, y, key_black ? Key::black : Key::none);
    }
    bool draw_part(const std::string& rel, SDL_FRect src, float x, float y, Key key);
    // The same piece drawn k times its size, its top-left at (x, y) (Large text).
    bool draw_part_scaled(const std::string& rel, SDL_FRect src, float x, float y, float k, Key key);
    // Draws part of an image (src in image pixels) stretched into dst.
    bool draw_part_fit(const std::string& rel, SDL_FRect src, SDL_FRect dst);
    // Draws a whole image stretched into the rectangle (x, y, w, h).
    bool draw_fit(const std::string& rel, float x, float y, float w, float h);
    // The loaded texture of an image (upscaled one when that's on), or nullptr; owned by Draw2D.
    SDL_Texture* image(const std::string& rel) { return texture(rel, Key::none).t; }
    // Plain shapes for our own screens (the car editor), in 640x480 coordinates.
    void fill_rect(SDL_FRect r, SDL_Color c);
    // Draws a PNG from disk (not the pack: the player's own photos) stretched into dst. A few recent
    // pictures are kept loaded; a file that can't be read draws nothing and returns false.
    bool draw_file(const std::string& path, SDL_FRect dst);
    void forget_file(const std::string& path);  // the file changed on disk: load it again next time
    void frame_rect(SDL_FRect r, SDL_Color c);  // 1 pixel outline
    void end_frame();

    // Converts a window pixel position to 640x480 coordinates (outside the view gives values outside 0..639/479).
    SDL_FPoint window_to_view(float wx, float wy) const;
    // Window pixel position -> canvas units (wide screens: 640..854 across, before mapping back).
    SDL_FPoint window_to_canvas(float wx, float wy) const;

    // Wide screens (layout.h). Every draw call above places things through it; while raw() is on (RawScope),
    // positions are canvas units and nothing moves.
    Layout layout;
    struct RawScope {
        Draw2D& d;
        bool was;
        explicit RawScope(Draw2D& dd) : d(dd), was(dd.raw_) { dd.raw_ = true; }
        ~RawScope() { d.raw_ = was; }
    };
    bool raw() const { return raw_; }
    SDL_FRect place(SDL_FRect r) const { return raw_ ? r : layout.map_rect(r); }
    float place_x(float x, float y) const { return raw_ ? x : layout.map_x(x, y); }
    SDL_FPoint place_pt(float x, float y) const { return raw_ ? SDL_FPoint{x, y} : layout.map_pt(x, y); }
    // A point inside an area (a 3D view), placed the way the whole area is: small things moved out of the area
    // by the layout (badges, buttons drawn over the view) don't drag a bolt or arrow along with them.
    SDL_FPoint place_in(SDL_FRect area, float x, float y) const {
        if (raw_ || area.w <= 0 || area.h <= 0) return place_pt(x, y);
        const SDL_FRect r = place(area);
        return {r.x + (x - area.x) * r.w / area.w, r.y + (y - area.y) * r.h / area.h};
    }
    float zoom() const { return raw_ ? 1.0f : layout.zoom(); }  // big pop-up boxes: sizes drawn this much bigger
    // The screen's 640x480 background, widened by its plan (or centered, garage wall beside it).
    void draw_background(const std::string& rel);
    // Garage wall (the car lot's plain block wall art, tiled) in a canvas rectangle.
    void draw_wall(SDL_FRect canvas_rect);
    const std::string& error() const { return error_; }

private:
    struct Tex {
        SDL_Texture* t = nullptr;
        float scale = 1;  // texture pixels per original pixel
    };
    Tex texture(const std::string& rel, Key key);
    Tex wide_texture(const std::string& rel);  // the UI style's 16:9 design of a screen (skins/<id>/wide/<rel>)
    SDL_Renderer* r_;
    bool raw_ = false;
    bool upscaled_ = false;
    std::string skin_;
    bool accent_on_ = false, accent_camo_ = false;
    SDL_Color accent_from_{}, accent_to_{};
    void apply_accent(Image& img, float scale) const;
    const AssetPack& pack_;
    ScaleMode mode_ = ScaleMode::Sharp;
    std::unordered_map<std::string, Tex> cache_;
    std::vector<std::pair<std::string, SDL_Texture*>> files_;  // draw_file pictures, newest last (nullptr = unreadable)
    std::string error_;
    uint64_t frame_ = 0;
};

// Parses "sharp", "smooth" or "pixel"; returns false for anything else.
bool parse_scale_mode(const std::string& s, ScaleMode& out);

}  // namespace gh
