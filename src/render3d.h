// 3D drawing on the SDL GPU device that the 2D renderer uses. A scene is drawn into an offscreen
// texture the size of the 3D view (in real pixels); the 2D layer then places that texture on screen.
#pragma once
#include <SDL3/SDL.h>

#include <memory>
#include <string>
#include <vector>

#include "math3d.h"
#include "model.h"

namespace gh {

struct Camera {
    // Orbit camera around `target`: yaw/pitch in radians, distance in model units.
    Vec3 target;
    float yaw = 0.6f, pitch = 0.3f, distance = 500;
    float fov_y = 0.75f;
    Vec3 eye() const;
};

class GpuModel;  // a Model uploaded to the GPU

class Renderer3D {
public:
    Renderer3D(SDL_Renderer* r2d);  // uses the GPU device behind the 2D renderer
    ~Renderer3D();
    void release();  // frees GPU objects; call before destroying the 2D renderer (models must be released first)
    bool ok() const { return ok_; }
    const std::string& error() const { return error_; }

    std::shared_ptr<GpuModel> upload(const Model& m);

    struct Item {
        std::shared_ptr<GpuModel> model;
        Mat4 transform;
        float paint[4] = {0, 0, 0, 0};  // player paint colour for "paint" parts; alpha 0 = the model's own
    };
    // Draws the items into a w x h texture (made or resized as needed) and returns it as an SDL texture
    // for the 2D layer, or nullptr on failure.
    SDL_Texture* draw(int w, int h, const Camera& cam, const std::vector<Item>& items, const float clear[4]);

private:
    bool make_targets(int w, int h);
    SDL_Renderer* r2d_;
    SDL_GPUDevice* dev_ = nullptr;
    SDL_GPUGraphicsPipeline* pipe_ = nullptr;
    SDL_GPUSampler* sampler_ = nullptr;
    SDL_GPUTexture* white_ = nullptr;   // 1x1 texture for untextured parts
    SDL_Texture* color_ = nullptr;      // render target, owned by the 2D renderer
    SDL_GPUTexture* depth_ = nullptr;
    int w_ = 0, h_ = 0;
    bool ok_ = false;
    std::string error_;
    friend class GpuModel;
};

}  // namespace gh
