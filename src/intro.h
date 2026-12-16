// Enhanced start-up intro: the Gearhead Garage: Overhauled crest builds itself (wrenches swing in, the gear spins
// in, the name drops into its arch, the OVERHAULED ribbon unrolls, a glint runs over it), then fades into the
// sign-in screen. It also stands in for the original's Loading2 screen while a mechanic loads. Art: intro/ in the
// pack (tools/make_intro_art.py). The Original switch keeps the 1999 loading screens.
#pragma once
#include <SDL3/SDL.h>

#include <string>
#include <vector>

namespace gh {

class AssetPack;
class Draw2D;

class Intro {
public:
    static constexpr float kBuilt = 3600;   // ms: every piece in place
    static constexpr float kHold = 6800;    // ms: the fade into the sign-in screen starts (about 3 s on the finished crest)
    static constexpr float kFade = 900;     // ms the fade takes
    struct Cue { float at; const char* sound; };
    static const std::vector<Cue>& cues();  // sounds at points of the build (ratchet, klunk)

    bool load(const AssetPack& pack);       // false: no intro art (an older pack): the caller shows Loading1
    bool loaded() const { return loaded_; }
    // Draws the intro t ms in, over the whole render target, at opacity alpha (0..1). t >= kBuilt is the finished
    // crest (the gear keeps turning slowly).
    void draw(SDL_Renderer* r, Draw2D& d, float t, float alpha) const;

private:
    struct Piece {
        std::string name;
        float x = 0, y = 0, angle = 0, w = 0, h = 0;
    };
    const Piece* find(const std::string& name) const;
    std::vector<Piece> pieces_;
    float crest_h_ = 0;
    std::vector<Piece> credits_;  // the 1999 loading screen's logos, left to right along the bottom
    bool loaded_ = false;
};

}  // namespace gh
