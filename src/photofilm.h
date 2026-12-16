// Photo mode film looks and background blur (New Design camera bar), done on the picture's pixels so the saved
// photo matches the preview exactly.
#pragma once
#include <cstdint>

namespace gh::photo {

enum Film { kNone = 0, kOldPhoto = 1, kPolaroid = 2, kBlackWhite = 3 };
constexpr int kFilms = 4;
inline const char* film_name(int f) {
    static const char* n[kFilms] = {"None", "Old Photo", "Polaroid", "B&W"};
    return n[f < 0 || f >= kFilms ? 0 : f];
}
// blur 0 off, 1 low, 2 high: the top and bottom of the picture go soft (tilt-shift), the middle stays sharp.
// rgba: w x h, `pitch` bytes a row, 4 bytes a pixel in R G B A order.
void apply(uint8_t* rgba, int w, int h, int pitch, int film, int blur);

}  // namespace gh::photo
