// 3D drawing on the SDL GPU device that the 2D renderer uses. A scene is drawn into an offscreen
// texture the size of the 3D view (in real pixels); the 2D layer then places that texture on screen.
#pragma once
#include <SDL3/SDL.h>

#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "camera.h"
#include "math3d.h"
#include "model.h"

namespace gh {

class GpuModel;  // a Model uploaded to the GPU

// Enhanced 3D look (on unless the master Original switch is set): softer sky/ground light, a fill light, a
// crisper highlight with a faint sky sheen, and smooth edges (the view is drawn at twice the size and scaled down).
void set_enhanced_3d(bool on);
bool enhanced_3d();

class Renderer3D {
public:
    Renderer3D(SDL_Renderer* r2d);  // uses the GPU device behind the 2D renderer
    ~Renderer3D();
    void release();  // frees GPU objects; call before destroying the 2D renderer (models must be released first)
    bool ok() const { return ok_; }
    const std::string& error() const { return error_; }

    std::shared_ptr<GpuModel> upload(const Model& m);
    // A picture as a GPU texture (the car's paint texture); freed when the last copy of the pointer goes.
    std::shared_ptr<SDL_GPUTexture> upload_texture(const Image& img);

    struct Item {
        std::shared_ptr<GpuModel> model;
        Mat4 transform;
        float paint[4] = {0, 0, 0, 0};  // player paint colour for "paint" parts; alpha 0 = the model's own
        SDL_GPUTexture* paint_tex = nullptr;  // when set, "paint" parts show this texture (PaintOnTex) instead
        int finish = 0;  // Enhanced paint finish on the "paint" parts: 0 the original's, 1 metallic, 2 pearl, 3 matte, 4 metalflake
        bool show_photo_model = false;  // draw the "model" node (Model in Photo)
        bool show_open = false;         // draw opened panels instead of closed ones
        // When set: the parts to leave out (nodes of parts not fitted), instead of the open/custom guess.
        const std::vector<std::string>* hidden_nodes = nullptr;
        // When set: parts drawn in a flat colour instead of their own (Show Condition), by node name.
        const std::map<std::string, std::array<float, 4>>* tints = nullptr;
    };
    // Draws the items into a w x h texture (made or resized as needed) and returns it as an SDL texture
    // for the 2D layer, or nullptr on failure.
    // sky: optional 2D image stretched over the top sky_frac of the view before the 3D is drawn
    // (the original game's clouds picture); the rest is filled with clear.
    SDL_Texture* draw(int w, int h, const Camera& cam, const std::vector<Item>& items, const float clear[4],
                      SDL_Texture* sky = nullptr, float sky_frac = 1, int target = 0);

private:
    bool make_targets(int w, int h, int ss);
    SDL_Renderer* r2d_;
    SDL_GPUDevice* dev_ = nullptr;
    SDL_GPUGraphicsPipeline* pipe_ = nullptr;
    SDL_GPUSampler* sampler_ = nullptr;
    SDL_GPUTexture* white_ = nullptr;   // 1x1 texture for untextured parts
    struct Target {
        SDL_Texture* color = nullptr;   // render target, owned by the 2D renderer
        SDL_GPUTexture* depth = nullptr;
        SDL_GPUTexture* big = nullptr;  // Enhanced smooth edges: the scene at ss x the size, scaled down into color
        int w = 0, h = 0, ss = 1;
    };
    Target targets_[2];  // 0: the main 3D view; 1: the parts bin's little views (drawn in the same frame)
    int cur_ = 0;
    bool ok_ = false;
    std::string error_;
    friend class GpuModel;
};

}  // namespace gh
