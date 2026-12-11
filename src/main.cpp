// Gearhead Garage native rebuild: program entry.
// Phase 1 preview: opens a window at any resolution on SDL3 GPU (Vulkan on Linux) and shows the original
// 640x480 screens from the asset pack, scaled to fit with their 4:3 shape kept. Left/Right flips through
// the screens; the original glove pointer follows the mouse.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

#include "assets.h"
#include "draw2d.h"
#include "options.h"

namespace {

void log_error(const char* what) { SDL_Log("%s failed: %s", what, SDL_GetError()); }

bool ends_with(const std::string& s, const std::string& end) {
    return s.size() >= end.size() && s.compare(s.size() - end.size(), end.size(), end) == 0;
}

// The full-size screens in gfx/Gfx24 (640x480 images in the top folder and splash/), by name without ".png".
std::vector<std::string> list_screens(const gh::AssetPack& pack) {
    std::vector<std::string> out;
    for (const char* dir : {"", "splash/"}) {
        for (auto& f : pack.list(std::string("gfx/Gfx24/") + dir)) {
            if (!ends_with(f, ".png")) continue;
            std::string name = std::string(dir) + f.substr(0, f.size() - 4);
            auto img = pack.load_image("gfx/Gfx24/" + name + ".png");
            if (img && img->width == 640 && img->height == 480) out.push_back(name);
        }
    }
    return out;
}

bool save_screenshot(SDL_Renderer* r, const std::string& path) {
    SDL_Surface* s = SDL_RenderReadPixels(r, nullptr);
    if (!s) { log_error("SDL_RenderReadPixels"); return false; }
    bool ok = ends_with(path, ".bmp") ? SDL_SaveBMP(s, path.c_str()) : SDL_SavePNG(s, path.c_str());
    if (!ok) log_error("saving screenshot");
    else SDL_Log("saved %s (%dx%d)", path.c_str(), s->w, s->h);
    SDL_DestroySurface(s);
    return ok;
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<std::string> args(argv + 1, argv + argc);
    gh::Options opt = gh::parse_options(args);
    if (!opt.error.empty()) {
        if (opt.error != "help") std::fprintf(stderr, "%s\n", opt.error.c_str());
        std::fputs(gh::usage(), stderr);
        return opt.error == "help" ? 0 : 2;
    }

    gh::AssetPack pack;
    if (!pack.open(opt.assets)) {
        SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Gearhead Garage", pack.error().c_str(), nullptr);
        std::fprintf(stderr, "%s\n", pack.error().c_str());
        return 1;
    }
    SDL_Log("asset pack %s: %zu files", pack.root().c_str(), pack.manifest_size());

    SDL_SetAppMetadata("Gearhead Garage", "0.1", "local.gearhead.rebuild");
    if (!SDL_Init(SDL_INIT_VIDEO)) { log_error("SDL_Init"); return 1; }

    SDL_WindowFlags flags = SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;
    if (opt.fullscreen) flags |= SDL_WINDOW_FULLSCREEN;
    SDL_Window* win = SDL_CreateWindow("Gearhead Garage", opt.width, opt.height, flags);
    if (!win) { log_error("SDL_CreateWindow"); return 1; }

    // The renderer runs on an SDL GPU device (Vulkan on Linux); phase 2 reuses that device for 3D.
    SDL_Renderer* ren = SDL_CreateGPURenderer(nullptr, win);
    if (!ren) { log_error("SDL_CreateGPURenderer"); return 1; }
    SDL_SetRenderVSync(ren, 1);
    SDL_GPUDevice* dev = SDL_GetGPURendererDevice(ren);

    int pw = 0, ph = 0;
    SDL_GetWindowSizeInPixels(win, &pw, &ph);
    SDL_Log("video driver %s, GPU driver %s, window %dx%d pixels%s", SDL_GetCurrentVideoDriver(),
            dev ? SDL_GetGPUDeviceDriver(dev) : "?", pw, ph, opt.fullscreen ? " (fullscreen)" : "");

    gh::Draw2D draw(ren, pack);
    gh::ScaleMode mode = gh::ScaleMode::Sharp;
    gh::parse_scale_mode(opt.scale, mode);
    draw.set_scale_mode(mode);

    std::vector<std::string> screens = list_screens(pack);
    size_t cur = 0;
    if (auto it = std::find(screens.begin(), screens.end(), opt.screen); it != screens.end())
        cur = size_t(it - screens.begin());
    else if (!screens.empty())
        SDL_Log("screen '%s' not found, showing '%s'", opt.screen.c_str(), screens[0].c_str());
    SDL_Log("%zu screens available", screens.size());

    SDL_HideCursor();
    SDL_FPoint mouse{320, 240};
    bool fixed_pointer = opt.pointer_x >= 0;
    if (fixed_pointer) mouse = SDL_FPoint{opt.pointer_x, opt.pointer_y};
    bool running = !screens.empty();
    int rc = 0;
    for (int n = 0; running; ++n) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) running = false;
            if (ev.type == SDL_EVENT_MOUSE_MOTION && !fixed_pointer) mouse = draw.window_to_view(ev.motion.x, ev.motion.y);
            if (ev.type == SDL_EVENT_KEY_DOWN) {
                switch (ev.key.key) {
                    case SDLK_ESCAPE: running = false; break;
                    case SDLK_RIGHT: cur = (cur + 1) % screens.size(); break;
                    case SDLK_LEFT: cur = (cur + screens.size() - 1) % screens.size(); break;
                    case SDLK_F1: draw.set_scale_mode(gh::ScaleMode::Sharp); break;
                    case SDLK_F2: draw.set_scale_mode(gh::ScaleMode::Smooth); break;
                    case SDLK_F3: draw.set_scale_mode(gh::ScaleMode::Pixel); break;
                    case SDLK_F11:
                        SDL_SetWindowFullscreen(win, !(SDL_GetWindowFlags(win) & SDL_WINDOW_FULLSCREEN));
                        break;
                    default: break;
                }
                SDL_SetWindowTitle(win, ("Gearhead Garage - " + screens[cur]).c_str());
            }
        }

        draw.begin_frame();
        if (!draw.draw("gfx/Gfx24/" + screens[cur] + ".png", 0, 0)) SDL_Log("%s", draw.error().c_str());
        draw.draw("gfx/Gfx24/pointers/glove.png", mouse.x, mouse.y, true);

        bool last = opt.frames && n + 1 >= opt.frames;
        if (last && !opt.screenshot.empty()) rc = save_screenshot(ren, opt.screenshot) ? 0 : 1;
        SDL_RenderPresent(ren);
        if (last) running = false;
    }

    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return rc;
}
