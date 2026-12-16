// Picture sheets of the Enhanced holiday dressing (src/holidaydeco.h) on the places, drawn with the game's own 3D
// renderer, for checking how every holiday looks without starting the game.
// Usage: gh_holiday_sheet <asset pack> <out.png> [lot|truckyard|yard|stage] [holiday ...]
//   one row per holiday (default: all 11), one column per view of the place.
#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "assets.h"
#include "camera.h"
#include "holidaydeco.h"
#include "outdoor.h"
#include "render3d.h"
#include "scene.h"
#include "truckyard.h"
#include "yardscene.h"

namespace {

struct View { gh::Vec3 target; float yaw, pitch, distance; };

// The car lot's views (its constants are in outdoor.cpp: fence x -868, garage front z 3245, booth near z -3400)
const std::vector<View> kLotViews = {
    {{-760, 70, -1900}, 0.55f, 0.16f, 1500},   // along the fence from the lot
    {{60, 260, 3245}, -1.85f, 0.12f, 1900},  // the garage front: office door, window, sign, roof edge
    {{-700, 60, -3150}, 0.95f, 0.22f, 700},    // the booth corner
    {{-760, 90, 2700}, -0.75f, 0.14f, 900},    // the fence end by the garage
    {{-1088, 380, -2914}, 0.35f, 0.05f, 950},  // the roadside sign
    {{-600, 0, -1600}, 0.0f, 0.75f, 2200},     // the fence aisle from above (the Sleigh's tracks in December)
};

// yaw: 0 looks from +x, pi/2 from +z, pi from -x, -pi/2 from -z
const std::vector<View> kTruckViews = {
    {{775, 250, 3700}, -1.5708f, 0.15f, 2200},   // the canopy and office from the lane
    {{1700, 150, 3600}, 3.1416f, 0.12f, 1300},   // the office front
    {{-1150, 450, -350}, -1.5708f, 0.08f, 1400}, // the sign
    {{500, 100, 1800}, -1.3f, 0.45f, 6200},      // the whole yard
};
const std::vector<View> kYardViews = {
    {{690, 250, 1700}, 3.1416f, 0.12f, 1300},    // the shack, door and sign
    {{-2350, 200, -2300}, 1.5708f, 0.18f, 1300}, // the crushed-car stacks
    {{-1600, 600, 1700}, 0.3f, 0.10f, 2600},     // the crane
    {{-1000, 100, 0}, 0.4f, 0.40f, 6000},        // the whole yard
};
const std::vector<View> kStageViews = {
    {{0, 160, -300}, 1.5708f, 0.10f, 1500},      // the stage from the seats
    {{0, 120, -300}, 1.5708f, 0.25f, 800},       // as the game frames it
};

}  // namespace

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: %s pack out.png [lot] [holiday ...]\n", argv[0]); return 2; }
    const std::string root = argv[1], out = argv[2];
    std::string place = "lot";
    std::vector<std::string> hols;
    for (int i = 3; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "lot" || a == "truckyard" || a == "yard" || a == "stage") place = a; else hols.push_back(a);
    }
    if (hols.empty()) hols = gh::holidaydeco::holidays();
    gh::AssetPack pack;
    if (!pack.open(root)) { std::fprintf(stderr, "pack: %s\n", pack.error().c_str()); return 1; }
    gh::Scene scene;
    std::string err;
    if (!gh::load_scene(pack, "carlot", scene, err, true)) { std::fprintf(stderr, "scene: %s\n", err.c_str()); return 1; }
    if (!SDL_Init(SDL_INIT_VIDEO)) { std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
    SDL_Window* win = SDL_CreateWindow("holiday", 64, 64, SDL_WINDOW_HIDDEN);
    SDL_Renderer* ren = win ? SDL_CreateGPURenderer(nullptr, win) : nullptr;
    if (!ren) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
    int code = 0;
    {
        gh::Renderer3D r3d(ren);
        if (!r3d.ok()) { std::fprintf(stderr, "3D: %s\n", r3d.error().c_str()); return 1; }
        auto scene_gpu = place == "lot" ? r3d.upload(scene.model) : nullptr;
        gh::Model far = place == "lot" ? gh::make_lot_surroundings(scene) : gh::Model{};
        auto far_gpu = far.vertices.empty() ? nullptr : r3d.upload(far);
        const auto& views = place == "truckyard" ? kTruckViews : place == "yard" ? kYardViews : place == "stage" ? kStageViews : kLotViews;
        const int cw = 560, ch = 340, cols = int(views.size()), rows = int(hols.size());
        SDL_Surface* sheet = SDL_CreateSurface(cw * cols, ch * rows, SDL_PIXELFORMAT_RGBA32);
        SDL_Texture* cell = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, cw, ch);
        const float bg[4] = {0.62f, 0.72f, 0.82f, 1};
        static const std::map<std::string, int> month = {{"newyear", 1}, {"groundhog", 2}, {"valentine", 2}, {"stpatrick", 3},
            {"easter", 4}, {"mothersday", 5}, {"fathersday", 6}, {"july4", 7}, {"halloween", 10}, {"thanksgiving", 11}, {"christmas", 12}};
        for (int r = 0; r < rows; ++r) {
            const std::string& h = hols[size_t(r)];
            const int m = month.count(h) ? month.at(h) : 6;
            gh::Model dress = place == "truckyard" ? gh::truckyard::make_dressing(4, {}, h)
                              : place == "yard"    ? gh::make_yard_dressing(nullptr, {{0.6f, 0.2f, 0.1f}, {0.2f, 0.3f, 0.6f}}, h)
                              : place == "stage"   ? gh::make_stage_dressing({0, 0, -300}, 260, 140, 7, nullptr, "AUCTION", h)
                                                   : gh::make_lot_dressing(scene, "Fett", m, 0, h);
            auto dress_gpu = r3d.upload(dress);
            gh::Renderer3D::Env env;
            env.on = true;
            env.snow = (m == 12 || m <= 2) ? 0.5f : 0;
            r3d.set_env(env);
            for (int c = 0; c < cols; ++c) {
                std::vector<gh::Renderer3D::Item> items;
                if (scene_gpu) { items.emplace_back(); items.back().model = scene_gpu; }
                items.emplace_back();
                items.back().model = dress_gpu;
                if (far_gpu) { items.emplace_back(); items.back().model = far_gpu; items.back().ground = true; }
                gh::Camera cam;
                cam.target = views[size_t(c)].target;
                cam.yaw = views[size_t(c)].yaw;
                cam.pitch = views[size_t(c)].pitch;
                cam.distance = views[size_t(c)].distance;
                cam.fov_y = 0.6f;
                if (SDL_Texture* t = r3d.draw(cw, ch, cam, items, bg)) {
                    SDL_SetRenderTarget(ren, cell);
                    SDL_RenderTexture(ren, t, nullptr, nullptr);
                    if (SDL_Surface* px = SDL_RenderReadPixels(ren, nullptr)) {
                        SDL_Rect dst{c * cw, r * ch, cw, ch};
                        SDL_BlitSurface(px, nullptr, sheet, &dst);
                        SDL_DestroySurface(px);
                    }
                    SDL_SetRenderTarget(ren, nullptr);
                }
            }
            std::printf("%s: %zu parts\n", h.c_str(), dress.parts.size());
        }
        if (!SDL_SavePNG(sheet, out.c_str())) { std::fprintf(stderr, "save: %s\n", SDL_GetError()); code = 1; }
        SDL_DestroySurface(sheet);
        SDL_DestroyTexture(cell);
        r3d.release();
    }
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return code;
}
