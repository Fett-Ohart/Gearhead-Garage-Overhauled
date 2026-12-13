// The original's bitmap fonts (blitfont.cpp): a strip image of glyphs in a fixed character order, split
// where the columns go back to the background colour.
#pragma once

#include <string>
#include <vector>

#include "assets.h"
#include "draw2d.h"

namespace gh {

class BitmapFont {
public:
    // chars: the order of the glyphs in the strip (the original passes it with each font).
    // dark_ink: dark letters on a light strip (SignInFont, DialogFont, TinyBlack); the strip's own colour is
    // then made see-through instead of black.
    bool load(const AssetPack& pack, const std::string& rel, const std::string& chars, int space_width = 6,
              bool dark_ink = false);
    bool ok() const { return height_ > 0; }
    // Heights and widths are at the font's text size (Settings > Text Size: Large draws the letters bigger).
    int height() const { return int(float(height_) * eff() + 0.5f); }
    int width(const std::string& text) const;
    int normal_width(const std::string& text) const { return raw_width(text, 0); }  // at Normal text size
    // fit(), but never tighter than the text's normal width: Large text shrinks back, Normal stays as it was
    std::string fit_large(const std::string& text, int max_width) const {
        const int n = normal_width(text);
        return fit(text, n > max_width ? n : max_width);
    }
    // Draws text with its top-left at (x, y) in 640x480 coordinates; returns the width drawn. Bigger text
    // keeps the middle of the line where the normal size would have it.
    int draw(Draw2D& d, const std::string& text, float x, float y) const;
    // Text that fits in max_width: at a bigger text size first a smaller size (never below normal), then cut
    // with "..." when even that is too wide. A smaller size travels with the string (a leading kSizeMark and
    // its size), so width() and draw() of what fit() returns agree.
    std::string fit(const std::string& text, int max_width) const;
    void set_scale(float k) { scale_ = k; }
    float scale() const { return eff(); }
    // While one lives, text is drawn no bigger than k times normal (tightly packed lists like Settings).
    struct Cap {
        float was;
        explicit Cap(float k) : was(cap_) { cap_ = k < cap_ ? k : cap_; }
        ~Cap() { cap_ = was; }
    };
    static constexpr char kSizeMark = '\x1f';
    // Every line drawn this frame (for the text overflow check): where it went, at normal and at drawn size.
    struct Drawn { std::string text; SDL_FRect normal, drawn; };
    static std::vector<Drawn>* audit;
    // A panel drawn over what came before (a pop-up, the menu): lines under it are hidden, not run into.
    static void audit_cover(SDL_FRect r) { if (audit) audit->push_back({std::string(1, '\x01'), r, r}); }

    static const char* kAllChars;     // the full character order of the original's fonts
    static const char* kSignInChars;  // SignInFont: capitals only (lower case maps to them), fewer symbols
    static const char* kCashChars;    // CashFont: digits, point and dollar sign

private:
    struct Glyph { int x = 0, w = 0; };
    std::string rel_;
    Glyph glyphs_[256] = {};
    int height_ = 0, space_ = 6, gap_ = 1;
    float scale_ = 1.0f;
    static inline float cap_ = 100.0f;
    float eff() const { return scale_ < cap_ ? scale_ : cap_; }
    float size_of(const std::string& text, size_t& start) const;  // the text's size (its mark) and where it begins
    int raw_width(const std::string& text, size_t start) const;
    bool dark_ink_ = false;
};

// The game's fonts, set up the way blitfont.cpp loads them.
struct Fonts {
    BitmapFont standard, tiny_white, tiny_black, dialog, dialog_title, signin, cash;
    bool load(const AssetPack& pack);  // false if any is missing
    void set_scale(float k);           // text size for every font but the cash digits (1 normal, 1.25 large)
    // Breaks text into lines no wider than max_width (at spaces; '\n' always breaks).
    static std::vector<std::string> wrap(const BitmapFont& f, const std::string& text, int max_width);
};

}  // namespace gh
