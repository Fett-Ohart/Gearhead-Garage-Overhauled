// A small animated GIF writer (Car Editor turntable clips, G1): RGBA frames, one shared 252-colour palette
// (6x7x6 levels with a light ordered dither), looping forever. No library needed.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace gh {

// frames: w*h*4 bytes each (RGBA, alpha ignored). delay_cs: time per frame in hundredths of a second.
std::vector<uint8_t> encode_gif(const std::vector<std::vector<uint8_t>>& frames, int w, int h, int delay_cs);
bool write_gif(const std::string& path, const std::vector<std::vector<uint8_t>>& frames, int w, int h, int delay_cs);

}  // namespace gh
