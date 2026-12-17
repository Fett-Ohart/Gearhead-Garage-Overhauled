// The New Design kit (Enhanced, Settings "Layout: New Design"): the warm workbench look Fett picked (Workbench R1 +
// Diorama wall map R10). Real typefaces (stb_truetype, OFL fonts in the pack's ui/nd/fonts) drawn at the window's
// own resolution, and the kit's pieces: worn steel panels with bolts, mustard and gray plates, paper cards,
// a chalkboard, round tool badges with their name on an arc, the tray slots, and the icons (ui/nd/icons,
// tools/newdesign/make_icons.py). Everything is placed in canvas units (the 854x480 design canvas).
#pragma once
#include <SDL3/SDL.h>

#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>

namespace gh {

class AssetPack;

namespace nd {

enum class Face { plate, label, hand, type, chalk, marker, kCount };
enum class Align { left, center, right };
enum class PlateKind { gold, gray, dark, red };

// Warm kit colors
constexpr SDL_Color kGold{233, 181, 59, 255}, kInk{42, 33, 24, 255}, kPaper{244, 235, 214, 255}, kCream{250, 244, 228, 255},
                    kRed{200, 55, 45, 255}, kGreen{92, 190, 96, 255}, kAmber{240, 170, 50, 255}, kWhite{240, 236, 228, 255},
                    kSteelText{196, 198, 200, 255}, kChalk{236, 232, 214, 255}, kMoney{90, 220, 110, 255}, kBlue{40, 70, 160, 255};

class Kit {
public:
    Kit();
    ~Kit();
    Kit(const Kit&) = delete;
    Kit& operator=(const Kit&) = delete;

    // Loads the fonts and icons from the pack and makes the kit's textures. False when the pack has no ui/nd.
    bool init(SDL_Renderer* r, const AssetPack& pack);
    bool ready() const { return ready_; }
    void release();
    // Window pixels per canvas unit this frame (text is drawn at this size, so it stays sharp).
    void begin(float px_per_unit) {
        px_ = px_per_unit > 0.1f ? px_per_unit : 1.0f;
        if (pages_.size() > 6) drop_glyphs();  // resizing bakes text at new sizes: old pages go (4 MB each)
    }
    void drop_glyphs();
    float px() const { return px_; }

    // Text: (x, y) is the top of the line; size is the line's height in canvas units.
    // Settings Text Size: body letters (label, hand, type, chalk, marker up to 15 units) drawn this much bigger
    void set_text_scale(float k) { text_scale_ = k; }
    float scaled(Face f, float size) const { return f != Face::plate && size <= 15.5f ? size * text_scale_ : size; }
    float text_w(Face f, float size, const std::string& s);
    void text(Face f, float size, float x, float y, const std::string& s, SDL_Color c, Align a = Align::left);
    // Shrinks the size (down to 60%) so the text fits w; returns the size used.
    float text_fit(Face f, float size, float x, float y, float w, const std::string& s, SDL_Color c, Align a = Align::left);
    // Text along the bottom of a circle (a tool badge's name), centered under (cx, cy) at radius r.
    void arc_text(Face f, float size, float cx, float cy, float r, const std::string& s, SDL_Color c);
    // Word-wrapped lines (no more than max_lines); returns the height used.
    float wrap(Face f, float size, float x, float y, float w, const std::string& s, SDL_Color c, int max_lines = 99, float line_gap = 1.15f);

    // Shapes
    void fill(SDL_FRect r, SDL_Color c);
    void frame(SDL_FRect r, SDL_Color c, float w = 1);
    void round_fill(SDL_FRect r, float rad, SDL_Color top, SDL_Color bottom);
    void round_fill(SDL_FRect r, float rad, SDL_Color c) { round_fill(r, rad, c, c); }
    void round_frame(SDL_FRect r, float rad, SDL_Color c, float w = 1);
    void disc(float cx, float cy, float r, SDL_Color c);
    void ring(float cx, float cy, float r, float w, SDL_Color c);
    void line(float x0, float y0, float x1, float y1, float w, SDL_Color c);
    void shadow(SDL_FRect r, float rad, float spread = 4, Uint8 alpha = 90);
    void poly(const std::vector<SDL_FPoint>& pts, SDL_Color c);  // a convex shape (a fan from the first point)
    void polyline(const std::vector<SDL_FPoint>& pts, float w, SDL_Color c);  // joined lines, round joints
    void wood(SDL_FRect r);  // a plain wood board (frames)

    // Kit pieces
    void steel(SDL_FRect r, float rad = 3, SDL_Color tint = {255, 255, 255, 255});  // brushed dark steel
    void panel(SDL_FRect r, bool bolts = true);       // a steel panel with a light edge and bolts at the corners
    void inset(SDL_FRect r, float rad = 3);           // a dark sunken well (views, the tray)
    void bolt(float x, float y, float r = 2.2f);
    void plate(SDL_FRect r, const std::string& label, PlateKind k, bool hot = false, bool down = false, bool disabled = false, float text_size = 0);
    void paper(SDL_FRect r, bool tape = true, float tilt_px = 0);  // a cream paper card with a shadow (and tape on top)
    void tag(SDL_FRect r);                                         // a paper tag with its hole on the right
    void chalkboard(SDL_FRect r);                                  // green board in a wood frame
    void badge(float cx, float cy, float r, const std::string& icon, const std::string& label, bool hot, bool down, bool disabled, bool lit = false);
    void slot(SDL_FRect r, const std::string& icon, const std::string& label, bool hot, bool disabled = false, int count = -1);
    void bar(SDL_FRect r, float frac, SDL_Color c);
    bool icon(const std::string& id, SDL_FRect r, Uint8 alpha = 255);
    void image(SDL_Texture* t, SDL_FRect r, Uint8 alpha = 255);  // any texture, stretched over r
    bool fit_icon(const std::string& id, SDL_FRect box, Align a = Align::left);  // keeps the picture's aspect
    bool has_icon(const std::string& id) const { return icons_.count(id) > 0; }
    void gold_edge_tab(SDL_FRect r, bool open, bool hot);  // the thin tab on the right edge that opens the places rail
    void stars(float x, float y, float size, float value, int n = 5);  // value 0..n, halves shown

    SDL_Renderer* renderer() const { return r_; }

private:
    struct Glyph {
        SDL_Texture* t = nullptr;  // the atlas page it sits on
        SDL_FRect src{};
        int w = 0, h = 0, xoff = 0, yoff = 0;
        float advance = 0;  // pixels
    };
    struct FontData;
    Glyph& glyph(Face f, int px, unsigned cp);
    float kern(Face f, int px, unsigned a, unsigned b);
    float ascent(Face f, int px);
    void geometry(const std::vector<SDL_Vertex>& v, const std::vector<int>& idx, SDL_Texture* t = nullptr);
    void round_path(SDL_FRect r, float rad, std::vector<SDL_FPoint>& out) const;
    SDL_Texture* make_texture(int w, int h, const std::vector<uint8_t>& rgba, bool blend);

    SDL_Renderer* r_ = nullptr;
    bool ready_ = false;
    float text_scale_ = 1;
    float px_ = 1;
    std::vector<std::unique_ptr<FontData>> fonts_;
    std::map<std::tuple<int, int, unsigned>, Glyph> glyphs_;
    // Glyphs share atlas pages: one GPU texture per glyph ran out of the driver's allocations (crash on lavapipe).
    std::vector<SDL_Texture*> pages_;
    int page_x_ = 0, page_y_ = 0, page_row_ = 0;
    static constexpr int kPage = 1024;
    std::map<std::string, SDL_Texture*> icons_;
    SDL_Texture *steel_ = nullptr, *paper_ = nullptr, *chalk_ = nullptr, *wood_ = nullptr;
};

}  // namespace nd
}  // namespace gh
