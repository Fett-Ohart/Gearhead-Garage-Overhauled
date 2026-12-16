// Wide screens (Enhanced, Settings "Wide Screen"): the game's screens are laid out in 640x480, as the
// original. On a wider window the canvas grows to 768 (16:10) or 854 (16:9) units across, and each screen
// says where the extra room goes: per horizontal band of the screen, the x positions where room is put in
// (filled with the screen's own art, taken from the columns named), plus the rectangles that grow with it
// (the 3D view, the Parts Bin). Everything else keeps its size and moves with the room put in left of it.
// Screens without a wide plan sit in the middle, with garage wall beside them.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace gh {

struct WideInsert {
    float x = 0;          // where the room goes in (640x480 units)
    float w = 0;          // how much, on a 16:9 screen (214 in all per band); scaled for 16:10
    float sx0 = 0, sx1 = 0;  // the art columns that fill it (tiled, mirrored)
};
struct WideBand {
    float y0 = 0, y1 = 480;
    std::vector<WideInsert> ins;
};
// A UI style with its own layout (skins/<id>/layout.json): per screen, rectangles of the 640x480 screen
// moved (and sized) somewhere else. "moves" for the 640 canvas; "wide" for a 16:9 design 854 across
// (squeezed to fit 16:10). The style draws its art for that layout; clicks map back through the moves.
struct SkinMove {
    SDL_FRect from{}, to{};
};
struct SkinScreen {
    std::vector<SkinMove> moves, wide;
    bool strict = false;  // New Design: a point in none of the moves' new places hits nothing (no 640 place shows through)
};

struct WidePlan {
    std::vector<WideBand> bands;
    std::vector<SDL_FRect> grow;  // rectangles that stretch across the room (points inside move evenly)
};

class Layout {
public:
    static constexpr int kFull = 214;  // the extra room on a 16:9 screen (854 = 640 * 16/9 * 3/4)

    // Picks the canvas for a window of this size: 640 (4:3 or narrower, or wide screens off), 768 or 854.
    static int extra_for(int window_w, int window_h, bool wide_on);
    void set_extra(int e) { extra_ = e; }
    int extra() const { return extra_; }
    int width() const { return 640 + extra_; }
    // The current screen's plan, or nullptr: the screen sits in the middle.
    void use(const WidePlan* p) { plan_ = p; }
    const WidePlan* plan() const { return plan_; }
    // The UI style's layout for the current screen, or nullptr (the screen's own layout).
    void use_skin(const SkinScreen* s) { skin_ = s; }
    // True while the style's layout is in use (it has moves for this canvas, or 640 moves shown centered).
    bool skinned() const;
    // True while the style's own 16:9 design is shown (its art drawn across the whole canvas).
    bool skin_wide() const { return extra_ > 0 && skin_ && !skin_->wide.empty() && stack_.empty(); }
    // 640x480 rectangle -> the style's design (art) coordinates, before any wide-screen stretch.
    SDL_FRect design(SDL_FRect r) const;
    SDL_FPoint design_pt(float x, float y) const;
    bool wide() const { return extra_ > 0; }

    // 640x480 position -> canvas position.
    float map_x(float x, float y) const { return map_pt(x, y).x; }
    SDL_FPoint map_pt(float x, float y) const;
    // A rectangle: moved, or stretched when it spans a place where room is put in (or is a grow rectangle).
    SDL_FRect map_rect(SDL_FRect r) const;
    // Canvas -> 640x480; points inside the put-in room come back far outside the screen (nothing there).
    SDL_FPoint to_classic(SDL_FPoint c) const;
    // While pushed, everything moves by dx instead (pop-up boxes, cards and texts stay in one piece).
    void push(float dx, float dy = 0) { stack_.push_back({dx, dy, 1, 0, 0}); }
    // Inside a push: everything also drawn k times bigger around (cx, cy) (Enhanced: big pop-up boxes).
    void push_zoom(float k, float cx, float cy) {
        const Shift top = stack_.empty() ? Shift{0, 0, 1, 0, 0} : stack_.back();
        // compose: first this zoom, then the shift below it
        const float nk = top.k * k;
        const float ox = top.k * (cx - cx * k - top.cx) + top.cx + top.dx;  // where the point 0 lands
        const float oy = top.k * (cy - cy * k - top.cy) + top.cy + top.dy;
        stack_.push_back({ox, oy, nk, 0, 0});
    }
    void pop() { if (!stack_.empty()) stack_.pop_back(); }
    bool grouped() const { return !stack_.empty(); }
    float zoom() const { return stack_.empty() ? 1.0f : stack_.back().k; }  // sizes are drawn this many times bigger
    // Positions while a pop-up box is up: everything moves by half the extra room (the middle).
    float centre_dx() const { return float(extra_) / 2; }
    // The room put in for each insert of a band at the current extra (adds up to extra()).
    std::vector<float> widths(const WideBand& b) const;
    const WideBand* band_at(float y) const;

private:
    float piece(const WideBand& b, float x, bool right_edge) const;  // x plus the room put in left of it
    const SDL_FRect* grow_at(float x, float y) const;
    float wide_x(float x, float y) const;  // the wide plan's x for a 640x480 point
    const std::vector<SkinMove>* moves() const;
    float skin_k() const { return float(width()) / float(640 + kFull); }
    int extra_ = 0;
    const WidePlan* plan_ = nullptr;
    const SkinScreen* skin_ = nullptr;
    struct Shift {
        float dx, dy, k, cx, cy;  // a point p lands at (p - c) * k + c + d
    };
    std::vector<Shift> stack_;
};

}  // namespace gh
