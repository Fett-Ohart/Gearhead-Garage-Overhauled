#include "paint.h"

#include <algorithm>

namespace gh {

std::vector<Rgb> load_paint_colors(const AssetPack& pack) {
    std::vector<Rgb> out;
    auto img = pack.load_image("gfx/Gfx24/paintcolors.png");
    if (!img) return out;
    for (size_t i = 0; i + 3 < img->rgba.size(); i += 4)
        out.push_back({img->rgba[i] / 256.0f, img->rgba[i + 1] / 256.0f, img->rgba[i + 2] / 256.0f});
    return out;
}

size_t pick_paint(size_t count, float roll) {
    if (count == 0) return 0;
    return std::min(count - 1, size_t(std::max(0.0f, roll) * float(count)));
}

}  // namespace gh
