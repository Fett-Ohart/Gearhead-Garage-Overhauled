// Enhanced office computer (O12): our own late-90s desktop wallpapers, painted in code so they need no art files.
// paint() returns RGBA pixels; main saves each one once as a PNG in the user folder and shows it from there.
#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace gh::wallpaper {

struct Info { const char* id; const char* name; };
// Every wallpaper, "plain" (the desktop color, no picture) first.
const std::vector<Info>& all();
const Info* find(const std::string& id);

struct Picture {
    int w = 0, h = 0;
    std::vector<uint8_t> rgba;  // w*h*4
};
// The wallpaper at w x h (empty for "plain" or an unknown id). Same id, same picture.
Picture paint(const std::string& id, int w, int h);

}  // namespace gh::wallpaper
