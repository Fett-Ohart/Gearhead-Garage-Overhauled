// Pictures of one vehicle with chosen parts fitted (the stock car plus them, as upgraded_car fits them), drawn with
// the game's own 3D renderer: for checking how new parts look and sit without starting the game.
// Usage: gh_part_sheet <asset pack> <out.png> <folder> <ids,comma,separated|-> <yaw> <pitch> <distance> [focus id] [nobody]
//   focus id: aim at that part's mesh (default: the whole vehicle); nobody: only the engine tab parts (as the Engine tab shows the car).
#include <SDL3/SDL.h>

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <string>
#include <vector>

#include "assets.h"
#include "autocar.h"
#include "camera.h"
#include "cardef.h"
#include "kinds.h"
#include "kit.h"
#include "model.h"
#include "render3d.h"
#include "upgrades.h"

int main(int argc, char** argv) {
    if (argc < 8) { std::fprintf(stderr, "usage: %s pack out.png folder ids yaw pitch dist [focus] [nobody]\n", argv[0]); return 2; }
    const std::string root = argv[1], out = argv[2], folder = argv[3], ids = argv[4];
    const float yaw = float(std::atof(argv[5])), pitch = float(std::atof(argv[6])), dist = float(std::atof(argv[7]));
    const int focus = argc > 8 ? std::atoi(argv[8]) : -1;
    const bool nobody = argc > 9 && std::string(argv[9]) == "nobody";
    gh::AssetPack pack;
    if (!pack.open(root)) { std::fprintf(stderr, "pack: %s\n", pack.error().c_str()); return 1; }
    gh::set_parts_kit(true);
    gh::load_kind_profiles(pack);
    gh::set_remodel_pack(&pack);
    gh::CarDef def;
    std::string err;
    if (!gh::load_cardef(pack, folder, def, err)) { std::fprintf(stderr, "car: %s\n", err.c_str()); return 1; }
    std::vector<int> want;
    if (ids != "-") {
        std::stringstream ss(ids);
        for (std::string t; std::getline(ss, t, ',');) want.push_back(std::atoi(t.c_str()));
    }
    for (size_t i = 0; i < want.size(); ++i)  // a kit tire brings the kit rim it sits on
        if (const gh::PartDef* d = def.part(want[i]))
            for (int a : d->attach_dep)
                if (const gh::PartDef* r = def.part(a); r && r->custom && std::find(want.begin(), want.end(), a) == want.end()) want.push_back(a);
    std::stable_partition(want.begin(), want.end(), [&](int id) {  // what others sit on goes on first
        for (int o : want)
            if (const gh::PartDef* d = def.part(o); d && std::find(d->attach_dep.begin(), d->attach_dep.end(), id) != d->attach_dep.end()) return true;
        return false;
    });
    auto car = gh::upgraded_car(def, want);
    if (!car) {
        std::fprintf(stderr, "those parts don't go on together:");
        for (int id : want) std::fprintf(stderr, " %d %s;", id, def.part(id) ? def.part(id)->name.c_str() : "?");
        std::fprintf(stderr, "\n");
        return 1;
    }
    gh::Model m;
    if (!gh::load_model(pack, "cars/" + folder + "/" + folder + ".gltf", m, err, true)) { std::fprintf(stderr, "model: %s\n", err.c_str()); return 1; }
    std::vector<std::string> hidden = car->hidden_nodes();
    if (nobody)
        for (const auto& p : def.parts)  // as the Engine tab shows it: only the engine's parts
            if (p.region != gh::Region::engine) hidden.push_back(p.mesh);
    gh::Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    const gh::PartDef* fp = focus >= 0 ? def.part(focus) : nullptr;
    for (const auto& d : m.parts) {
        if (fp && d.node != fp->mesh) continue;
        for (uint32_t k = d.first; k < d.first + d.count; ++k) {
            const float* v = m.vertices[k].pos;
            lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
            hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
        }
    }
    if (lo.x > hi.x) { std::fprintf(stderr, "nothing to aim at\n"); return 1; }
    if (!SDL_Init(SDL_INIT_VIDEO)) { std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
    SDL_Window* win = SDL_CreateWindow("parts", 64, 64, SDL_WINDOW_HIDDEN);
    SDL_Renderer* ren = win ? SDL_CreateGPURenderer(nullptr, win) : nullptr;
    if (!ren) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
    int code = 0;
    {
        gh::Renderer3D r3d(ren);
        if (!r3d.ok()) { std::fprintf(stderr, "3D: %s\n", r3d.error().c_str()); return 1; }
        auto gpu = r3d.upload(m);
        std::vector<gh::Renderer3D::Item> items(1);
        items[0].model = gpu;
        items[0].hidden_nodes = &hidden;
        gh::Camera cam;
        cam.target = (lo + hi) * 0.5f;
        if (fp && !fp->bolts.empty()) {  // aim at where it bolts on
            gh::Vec3 b{0, 0, 0};
            for (const auto& q : fp->bolts) b = b + gh::Vec3{q[0], q[1], q[2]};
            cam.target = b * (1.0f / float(fp->bolts.size()));
        }
        cam.yaw = yaw;
        cam.pitch = pitch;
        cam.distance = dist;
        cam.fov_y = 0.6f;
        const int w = 800, h = 560;
        const float bg[4] = {0.78f, 0.80f, 0.83f, 1};
        SDL_Texture* cell = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, w, h);
        if (SDL_Texture* t = r3d.draw(w, h, cam, items, bg)) {
            SDL_SetRenderTarget(ren, cell);
            SDL_RenderTexture(ren, t, nullptr, nullptr);
            if (SDL_Surface* px = SDL_RenderReadPixels(ren, nullptr)) {
                if (!SDL_SavePNG(px, out.c_str())) { std::fprintf(stderr, "save: %s\n", SDL_GetError()); code = 1; }
                SDL_DestroySurface(px);
            }
            SDL_SetRenderTarget(ren, nullptr);
        } else code = 1;
        SDL_DestroyTexture(cell);
        r3d.release();
    }
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return code;
}
