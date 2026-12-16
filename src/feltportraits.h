// Overhauled felt customer faces in every portrait spot: wherever the game draws a painted picture
// faces/people/<id>/<mood>.jpg, Draw2D asks this first, and when the pack has the person's felt model
// (faces3d/<id>.gltf) it gets that person drawn live instead: posed by FeltFace (src/feltface.h) in the mood
// the picture's name says, blinking, glancing and talking a little when they first show up or change mood.
// The painted pictures stay the fallback (no felt model, Classic mode, or look 3 off).
#pragma once
#include <SDL3/SDL.h>

#include <cstdint>
#include <map>
#include <memory>
#include <string>

#include "assets.h"
#include "feltface.h"
#include "model.h"

namespace gh {

class Renderer3D;
struct GpuModel;

class FeltPortraits {
public:
    FeltPortraits(SDL_Renderer* r, const AssetPack& pack);
    ~FeltPortraits();
    FeltPortraits(const FeltPortraits&) = delete;
    FeltPortraits& operator=(const FeltPortraits&) = delete;
    void set_enabled(bool on) { on_ = on; }
    bool enabled() const { return on_; }
    // rel: "faces/people/<id>/<mood>.jpg". The live picture (square, the painted picture's framing) or nullptr.
    // Drawn at most once a frame per person.
    SDL_Texture* picture(const std::string& rel, uint64_t frame);
    bool has(const std::string& id) const;  // the pack has this person in felt
    void release();                         // frees GPU objects; call before destroying the renderer

    static constexpr int kSize = 402;  // picture pixels (the painted hd pictures' size)

private:
    struct Person {
        Model model;
        std::shared_ptr<GpuModel> gpu;
        FeltFace face;
        SDL_Texture* tex = nullptr;
        std::string mood;
        uint64_t frame = 0;
        Uint64 ticks = 0;
    };
    SDL_Renderer* r_;
    const AssetPack& pack_;
    std::unique_ptr<Renderer3D> r3d_;
    bool on_ = true, broken_ = false;
    std::map<std::string, std::unique_ptr<Person>> people_;
    std::map<std::string, bool> missing_;
    void forget_old(uint64_t frame);
};

// "faces/people/<id>/<mood>.jpg" -> {id, mood}; empty id when it isn't one.
std::pair<std::string, std::string> felt_portrait_parts(const std::string& rel);

}  // namespace gh
