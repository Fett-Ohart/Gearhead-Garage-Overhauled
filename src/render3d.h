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
#include "carlook.h"
#include "model.h"

namespace gh {

class GpuModel;  // a Model uploaded to the GPU

// Enhanced 3D look (on unless the master Original switch is set): softer sky/ground light, a fill light, a
// crisper highlight with a faint sky sheen, and smooth edges (the view is drawn at twice the size and scaled down).
void set_enhanced_3d(bool on);
bool enhanced_3d();
// Enhanced look 3 (2007-2010 era engine, src/material.h tags): on whenever Enhanced 3D is on and the GPU made its
// pipelines; HDR light with a filmic tone map and soft bloom, 4x MSAA, a real shadow map, a reflection map of each
// scene, a clear coat on paint, mirror chrome and see-through tinted glass. There is no setting: Original mode keeps
// the original look, Enhanced always gets this one (it falls back to the earlier Enhanced light if the GPU cannot).
bool look3_active();
// Look 3 on this GPU driver ("vulkan", "direct3d12"...)? Not on Direct3D 12 unless forced (render3d.cpp).
inline bool look3_allowed_on(const char* gpu_driver, bool forced) {
    return forced || !gpu_driver || std::string(gpu_driver) != "direct3d12";
}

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
        float paint[4] = {0, 0, 0, 0};  // player paint color for "paint" parts; alpha 0 = the model's own
        SDL_GPUTexture* paint_tex = nullptr;  // when set, "paint" parts show this texture (PaintOnTex) instead
        int finish = 0;  // Enhanced paint finish on the "paint" parts: 0 the original's, 1 metallic, 2 pearl, 3 matte, 4 metalflake,
                         // 5 candy, 6 color-shift, 7 satin, 8 chrome, 9 brushed, 10 frost, 11 glow, 12 prism, 13 clear over patina
        // Enhanced finish per panel (F3, src/painttex.h FinishMap): red = finish id + 1 per texel, 0 = `finish`.
        SDL_GPUTexture* finish_map = nullptr;
        float paint2[3] = {-1, -1, -1};  // the car's second paint color (color-shift's edge color); r < 0 = none
        bool show_photo_model = false;  // draw the "model" node (Model in Photo)
        bool show_open = false;         // draw opened panels instead of closed ones
        bool clip = false;              // cut by the set_clip plane (INTERIOR tab cutaway); other items never are
        // When set: the parts to leave out (nodes of parts not fitted), instead of the open/custom guess.
        const std::vector<std::string>* hidden_nodes = nullptr;
        // When set: parts drawn in a flat color instead of their own (Show Condition), by node name.
        const std::map<std::string, std::array<float, 4>>* tints = nullptr;
        // Enhanced part looks (src/carlook.h: rim color, strips, blackout, tint, engine bay), one per model part.
        const std::vector<PartLook>* looks = nullptr;
        // Moving parts (A5): these nodes drawn turned/slid open by `open` (0 shut .. 1 open).
        const std::vector<NodeMove>* moves = nullptr;
        float open = 0;
        // Posed nodes (Enhanced people, src/people.h): these nodes drawn with their own matrix (in model space,
        // before `transform`).
        const std::map<std::string, Mat4>* node_xf = nullptr;
        // Enhanced tire sizes (src/stance.h): tire nodes drawn grown from the bead / widened (8 floats a node:
        // center xyz, bead radius, outward factor, width factor, on, unused), before node_xf and transform.
        const std::map<std::string, std::array<float, 8>>* deform = nullptr;
        bool soft_glow = false;  // glow parts drawn as a soft, see-through pad (texture alpha = strength; the underglow)
        bool spot_glow = false;  // Attach Glow (Enhanced): every part drawn see-through in its tint, tint alpha = strength
        bool ground = false;  // takes the outdoor shadows and lamp pools (the car lot / auction scene)
        bool scene = false;   // look 3: always part of the surroundings (the bay while a car drives out of it)
        float grime = 0.0f;   // look 3: 0 clean .. 1 filthy; road grime over paint and body (set_grime_texture's pattern)
        float snow = 0.0f;    // look 3: 0 none .. 1 heavy; snow on the upward faces (winter season B4); wins over grime
    };
    // Outdoor light for the Enhanced car lot and auction: soft shadows under cars on the ground, a light color
    // over everything (time of day) and pools of lamp light. Off (on = false) everywhere else.
    struct Env {
        static constexpr int kShadows = 16, kLamps = 8;
        struct Shadow { float x = 0, z = 0, half_x = 0, half_z = 0, ground = 0, turn = 0, strength = 0.5f, soft = 30; };
        struct Lamp { float x = 0, y = 0, z = 0, reach = 300; };
        bool on = false;
        std::vector<Shadow> shadows;  // first kShadows used
        std::vector<Lamp> lamps;      // first kLamps used
        float sun[3] = {1, 1, 1};
        float lamp_color[3] = {1.0f, 0.85f, 0.55f};
        float lamp_strength = 0;
        float snow = 0;  // snow on the ground items, 0..1
        float wet = 0;   // wet ground with puddles (weather days), 0..1; snow wins
    };
    // A sky picture already on the GPU to use instead of the one passed to draw (the Enhanced lot's sky tinted
    // for the time of day). nullptr: off.
    void set_sky_override(SDL_GPUTexture* t, int w, int h) { sky_override_ = t; sky_w_ = w; sky_h_ = h; }
    void set_env(const Env& e) { env_ = e; }
    // Cutaway: vehicle items (not the scene) lose everything on the far side of a world-space plane; kept where
    // a*x + b*y + c*z + d >= 0. Off until set again with on = false.
    // look 3's grime pattern, tiled over a vehicle in its own space (about every 1.6 m): red = dirt, green = streaks
    // that run down the sides. Without one, a built-in noise pattern is used. RGBA8, any power-of-two size.
    void set_grime_texture(int w, int h, const uint8_t* rgba);
    void set_clip(bool on, float a = 0, float b = 0, float c = 0, float d = 0) {
        clip_on_ = on; clip_[0] = a; clip_[1] = b; clip_[2] = c; clip_[3] = d;
    }
    const Env& env() const { return env_; }
    // Draws the items into a w x h texture (made or resized as needed) and returns it as an SDL texture
    // for the 2D layer, or nullptr on failure.
    // sky: optional 2D image stretched over the top sky_frac of the view before the 3D is drawn
    // (the original game's clouds picture); the rest is filled with clear.
    SDL_Texture* draw(int w, int h, const Camera& cam, const std::vector<Item>& items, const float clear[4],
                      SDL_Texture* sky = nullptr, float sky_frac = 1, int target = 0);

private:
    bool make_targets(int w, int h, int ss);
    // look 3
    bool init_look3();
    void release_look3();
    bool make_look3_targets(int w, int h);
    SDL_Texture* draw_look3(int w, int h, const Camera& cam, const std::vector<Item>& items, const float clear[4],
                            SDL_GPUTexture* sky_tex, float sky_frac, SDL_GPUTexture* out_tex);
    SDL_GPUGraphicsPipeline* make_look3_pipeline(int kind);  // 0 scene (MSAA), 1 glass (MSAA, blended), 2 cube face, 3 shadow, 4 post
    bool look3_ok_ = false;
    int l3_samples_ = 1;  // 4 when the GPU takes 4x MSAA on the HDR format, else 1 (then drawn at 2x and filtered)
    SDL_GPUTextureFormat l3_depth_fmt_ = SDL_GPU_TEXTUREFORMAT_D16_UNORM, l3_shadow_fmt_ = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
    SDL_GPUGraphicsPipeline *l3_scene_ = nullptr, *l3_glass_ = nullptr, *l3_cube_pipe_ = nullptr, *l3_shadow_pipe_ = nullptr,
                            *l3_post_ = nullptr;
    SDL_GPUSampler *l3_clamp_ = nullptr, *l3_cmp_ = nullptr, *l3_mip_ = nullptr;
    SDL_GPUTexture *l3_shadow_ = nullptr, *l3_cube_ = nullptr, *l3_cube_depth_ = nullptr, *l3_no_cube_ = nullptr,
                   *l3_no_shadow_ = nullptr, *l3_black_ = nullptr, *l3_grime_ = nullptr;
    std::shared_ptr<GpuModel> l3_dome_;  // sky dome behind the reflection map's faces outdoors
    std::string l3_cube_key_;            // what the reflection map shows now (re-taken when it changes)
    SDL_Renderer* r2d_;
    Env env_;
    bool clip_on_ = false;
    bool clip_test_ = false;  // GH_TEST_CLIP: cut every vehicle item
    float clip_[4] = {0, 0, 0, 1};
    SDL_GPUTexture* sky_override_ = nullptr;
    int sky_w_ = 0, sky_h_ = 0;
    SDL_GPUDevice* dev_ = nullptr;
    SDL_GPUGraphicsPipeline* pipe_ = nullptr;
    SDL_GPUSampler* sampler_ = nullptr;
    SDL_GPUTexture* white_ = nullptr;   // 1x1 texture for untextured parts
    SDL_GPUSampler* nearest_ = nullptr;  // the finish map's sampler
    SDL_GPUTexture* no_finish_ = nullptr;  // 1x1 "the car's own finish everywhere"
    struct Target {
        SDL_Texture* color = nullptr;   // render target, owned by the 2D renderer
        SDL_GPUTexture* depth = nullptr;
        SDL_GPUTexture* big = nullptr;  // Enhanced smooth edges: the scene at ss x the size, scaled down into color
        // look 3: HDR scene (MSAA), its resolve, its depth, and the bloom chain (1/2, 1/4, 1/8, 1/16)
        SDL_GPUTexture *hdr_ms = nullptr, *hdr = nullptr, *depth3 = nullptr, *bl[4] = {nullptr, nullptr, nullptr, nullptr};
        int w3 = 0, h3 = 0;
        int w = 0, h = 0, ss = 1;
    };
    Target targets_[2];  // 0: the main 3D view; 1: the parts bin's little views (drawn in the same frame)
    int cur_ = 0;
    bool ok_ = false;
    std::string error_;
    friend class GpuModel;
};

}  // namespace gh
