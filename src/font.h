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
    bool load(const AssetPack& pack, const std::string& rel, const std::string& chars, int space_width = 6);
    bool ok() const { return height_ > 0; }
    int height() const { return height_; }
    int width(const std::string& text) const;
    // Draws text with its top-left at (x, y) in 640x480 coordinates; returns the width drawn.
    int draw(Draw2D& d, const std::string& text, float x, float y) const;
    // Characters that fit in max_width, cut with "..." when needed.
    std::string fit(const std::string& text, int max_width) const;

    static const char* kAllChars;  // the full character order of the original's fonts

private:
    struct Glyph { int x = 0, w = 0; };
    std::string rel_;
    Glyph glyphs_[256] = {};
    int height_ = 0, space_ = 6, gap_ = 1;
};

}  // namespace gh
