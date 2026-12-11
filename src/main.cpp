// Gearhead Garage native rebuild: program entry.
// Part 1.1: opens a window at any resolution on SDL3 GPU (Vulkan on Linux, D3D12 or Vulkan on Windows)
// and clears it. Frames are drawn into our own texture first, then copied to the window, so the same
// image can be saved with --screenshot for checks without a screen.
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <cstdio>
#include <string>
#include <vector>

#include "assets.h"
#include "options.h"

namespace {

void log_error(const char* what) { SDL_Log("%s failed: %s", what, SDL_GetError()); }

// Saves an RGBA8 GPU texture to a BMP file.
bool save_texture(SDL_GPUDevice* dev, SDL_GPUTexture* tex, Uint32 w, Uint32 h, const std::string& path) {
    SDL_GPUTransferBufferCreateInfo tbi{};
    tbi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_DOWNLOAD;
    tbi.size = w * h * 4;
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &tbi);
    if (!tb) { log_error("SDL_CreateGPUTransferBuffer"); return false; }
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
    SDL_GPUCopyPass* copy = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureRegion src{};
    src.texture = tex; src.w = w; src.h = h; src.d = 1;
    SDL_GPUTextureTransferInfo dst{};
    dst.transfer_buffer = tb;
    SDL_DownloadFromGPUTexture(copy, &src, &dst);
    SDL_EndGPUCopyPass(copy);
    SDL_GPUFence* fence = SDL_SubmitGPUCommandBufferAndAcquireFence(cmd);
    SDL_WaitForGPUFences(dev, true, &fence, 1);
    SDL_ReleaseGPUFence(dev, fence);
    void* px = SDL_MapGPUTransferBuffer(dev, tb, false);
    SDL_Surface* s = SDL_CreateSurfaceFrom(int(w), int(h), SDL_PIXELFORMAT_ABGR8888, px, int(w * 4));
    bool ok = s && SDL_SaveBMP(s, path.c_str());
    if (!ok) log_error("SDL_SaveBMP");
    SDL_DestroySurface(s);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_ReleaseGPUTransferBuffer(dev, tb);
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

    SDL_GPUDevice* dev = SDL_CreateGPUDevice(
        SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_DXBC, false, nullptr);
    if (!dev) { log_error("SDL_CreateGPUDevice"); return 1; }
    if (!SDL_ClaimWindowForGPUDevice(dev, win)) { log_error("SDL_ClaimWindowForGPUDevice"); return 1; }

    int pw = 0, ph = 0;
    SDL_GetWindowSizeInPixels(win, &pw, &ph);
    SDL_Log("video driver %s, GPU driver %s, window %dx%d pixels%s", SDL_GetCurrentVideoDriver(),
            SDL_GetGPUDeviceDriver(dev), pw, ph, opt.fullscreen ? " (fullscreen)" : "");

    SDL_GPUTexture* frame = nullptr;
    Uint32 fw = 0, fh = 0;
    bool running = true;
    for (int n = 0; running; ++n) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type == SDL_EVENT_QUIT) running = false;
            if (ev.type == SDL_EVENT_KEY_DOWN && ev.key.key == SDLK_ESCAPE) running = false;
        }
        SDL_GetWindowSizeInPixels(win, &pw, &ph);
        if (!frame || fw != Uint32(pw) || fh != Uint32(ph)) {
            if (frame) SDL_ReleaseGPUTexture(dev, frame);
            SDL_GPUTextureCreateInfo ti{};
            ti.type = SDL_GPU_TEXTURETYPE_2D;
            ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
            ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            ti.width = fw = Uint32(pw);
            ti.height = fh = Uint32(ph);
            ti.layer_count_or_depth = 1;
            ti.num_levels = 1;
            frame = SDL_CreateGPUTexture(dev, &ti);
            if (!frame) { log_error("SDL_CreateGPUTexture"); return 1; }
        }

        SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
        SDL_GPUColorTargetInfo ct{};
        ct.texture = frame;
        ct.clear_color = SDL_FColor{0.10f, 0.12f, 0.16f, 1.0f};
        ct.load_op = SDL_GPU_LOADOP_CLEAR;
        ct.store_op = SDL_GPU_STOREOP_STORE;
        SDL_EndGPURenderPass(SDL_BeginGPURenderPass(cmd, &ct, 1, nullptr));

        SDL_GPUTexture* sc = nullptr;
        Uint32 sw = 0, sh = 0;
        if (SDL_WaitAndAcquireGPUSwapchainTexture(cmd, win, &sc, &sw, &sh) && sc) {
            SDL_GPUBlitInfo bi{};
            bi.source.texture = frame; bi.source.w = fw; bi.source.h = fh;
            bi.destination.texture = sc; bi.destination.w = sw; bi.destination.h = sh;
            bi.load_op = SDL_GPU_LOADOP_DONT_CARE;
            bi.filter = SDL_GPU_FILTER_NEAREST;
            SDL_BlitGPUTexture(cmd, &bi);
        }
        SDL_SubmitGPUCommandBuffer(cmd);

        if (opt.frames && n + 1 >= opt.frames) running = false;
    }

    int rc = 0;
    if (!opt.screenshot.empty()) {
        rc = save_texture(dev, frame, fw, fh, opt.screenshot) ? 0 : 1;
        if (!rc) SDL_Log("saved %s (%ux%u)", opt.screenshot.c_str(), fw, fh);
    }
    SDL_ReleaseGPUTexture(dev, frame);
    SDL_ReleaseWindowFromGPUDevice(dev, win);
    SDL_DestroyGPUDevice(dev);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return rc;
}
