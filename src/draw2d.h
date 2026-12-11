// 2D drawing of the original screens at any window size.
// Everything is placed in the original 640x480 coordinates. The view is fitted into the window keeping
// its 4:3 shape (bars on the sides for wide screens), and drawn at the window's full resolution, so
// higher-resolution art added later shows its extra detail.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <unordered_map>

#include "assets.h"

namespace gh {

enum class ScaleMode { Sharp, Smooth, Pixel };  // Sharp = crisp pixel-art scaling (default)

class Draw2D {
public:
    static constexpr int kWidth = 640, kHeight = 480;  // the original game's screen size

    Draw2D(SDL_Renderer* r, const AssetPack& pack) : r_(r), pack_(pack) {}
    ~Draw2D();
    Draw2D(const Draw2D&) = delete;
    Draw2D& operator=(const Draw2D&) = delete;

    void set_scale_mode(ScaleMode m);
    void release();  // frees all textures; call before destroying the renderer
    void begin_frame();
    // Draws an image from the pack with its top-left corner at (x, y) in 640x480 coordinates.
    // key_black: treat pure black as transparent (the original pointers and overlays use it).
    bool draw(const std::string& rel, float x, float y, bool key_black = false);
    // Draws part of an image: src rectangle in image pixels, placed at (x, y).
    bool draw_part(const std::string& rel, SDL_FRect src, float x, float y, bool key_black = false);
    void end_frame();

    // Converts a window pixel position to 640x480 coordinates (outside the view gives values outside 0..639/479).
    SDL_FPoint window_to_view(float wx, float wy) const;
    const std::string& error() const { return error_; }

private:
    SDL_Texture* texture(const std::string& rel, bool key_black);
    SDL_Renderer* r_;
    const AssetPack& pack_;
    ScaleMode mode_ = ScaleMode::Sharp;
    std::unordered_map<std::string, SDL_Texture*> cache_;
    std::string error_;
};

// Parses "sharp", "smooth" or "pixel"; returns false for anything else.
bool parse_scale_mode(const std::string& s, ScaleMode& out);

}  // namespace gh
