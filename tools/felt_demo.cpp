// Felt face test (Enhanced 3D customer faces): plays a short script with src/feltface.h and writes one PNG a frame,
// drawn with the game's own 3D renderer. Usage: gh_people_sheet felt <pack> <model rel path> <out dir> [W] [fps]
#include <SDL3/SDL.h>

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "assets.h"
#include "camera.h"
#include "feltface.h"
#include "model.h"
#include "render3d.h"

int felt_demo_main(int argc, char** argv) {  // argv[0] = "felt"
    if (argc < 4) { std::fprintf(stderr, "usage: %s pack model.gltf outdir [size] [fps]\n", argv[0]); return 2; }
    const int W = argc > 4 ? std::atoi(argv[4]) : 560;
    const float fps = argc > 5 ? float(std::atof(argv[5])) : 30.f;
    gh::AssetPack pack;
    if (!pack.open(argv[1])) { std::fprintf(stderr, "pack: %s\n", pack.error().c_str()); return 1; }
    gh::Model model; std::string err;
    if (!gh::load_model(pack, argv[2], model, err)) { std::fprintf(stderr, "model: %s\n", err.c_str()); return 1; }
    if (!SDL_Init(SDL_INIT_VIDEO)) { std::fprintf(stderr, "SDL_Init: %s\n", SDL_GetError()); return 1; }
    SDL_Window* win = SDL_CreateWindow("felt", 64, 64, SDL_WINDOW_HIDDEN);
    SDL_Renderer* ren = win ? SDL_CreateGPURenderer(nullptr, win) : nullptr;
    if (!ren) { std::fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
    {
        gh::set_enhanced_3d(true);  // look 3, as the Overhauled game draws it
        gh::Renderer3D r3d(ren);
        if (!r3d.ok()) { std::fprintf(stderr, "3D: %s\n", r3d.error().c_str()); return 1; }
        auto gpu = r3d.upload(model);
        gh::FeltFace face;
        face.bind(model);
        // the script: {time, action}
        struct Cue { float t; const char* what; const char* arg; float len; };
        const char* only = std::getenv("GH_FELT_MOOD");  // one mood held (stills)
        std::vector<Cue> cues = {{0.3f, "talk", "", 2.5f}, {3.2f, "mood", "happy", 0}, {4.8f, "mood", "embarrassed", 0},
                                 {6.4f, "mood", "angry", 0}, {6.6f, "react", "shake", 0}, {7.2f, "talk", "", 1.3f},
                                 {9.4f, "mood", "worried", 0}, {9.8f, "talk", "", 1.0f}, {11.8f, "mood", "shocked", 0},
                                 {13.2f, "mood", "crying", 0}, {13.6f, "talk", "", 1.2f}, {16.2f, "mood", "happy", 0},
                                 {16.4f, "react", "nod", 0}, {16.8f, "talk", "", 1.5f}};
        const float total = only ? 1.0f : 19.0f;
        std::string mood_now = "neutral";
        std::vector<float> voice_mouth;  // GH_FELT_MOUTH: the voice track's mouth opening per frame
        if (const char* mf = std::getenv("GH_FELT_MOUTH"))
            if (std::FILE* fp = std::fopen(mf, "r")) { float v; while (std::fscanf(fp, "%f", &v) == 1) voice_mouth.push_back(v); std::fclose(fp); }
        int said = 0;
        std::FILE* syll = only ? nullptr : std::fopen((std::string(argv[3]) + "/syllables.txt").c_str(), "w");
        if (only) { cues.clear(); face.set_mood(only); }
        SDL_Texture* cell = SDL_CreateTexture(ren, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, W, W);
        const float bg[4] = {0.227f, 0.224f, 0.243f, 1};  // the New Design card
        size_t next = 0;
        const int frames = int(total * fps);
        for (int f = 0; f < frames; ++f) {
            const float t = float(f) / fps;
            while (next < cues.size() && cues[next].t <= t) {
                const Cue& c = cues[next++];
                std::string w = c.what;
                if (w == "talk") { if (voice_mouth.empty()) face.talk(c.len); }
                else if (w == "mood") { face.set_mood(c.arg); mood_now = c.arg; }
                else if (w == "react") face.react(c.arg);
            }
            if (!voice_mouth.empty()) face.set_mouth(f < int(voice_mouth.size()) ? voice_mouth[f] : 0.0f);
            face.update(1.0f / fps);
            if (syll && face.syllables() != said) { said = face.syllables(); std::fprintf(syll, "%.3f %.3f %s\n", t, face.syllable_open(), mood_now.c_str()); }
            if (only) for (int k = 0; k < 40; ++k) face.update(1.0f / fps);  // settle
            std::map<std::string, gh::Mat4> xf;
            std::vector<std::string> hidden;
            face.pose(xf, hidden);
            std::vector<gh::Renderer3D::Item> items(1);
            items[0].model = gpu;
            items[0].node_xf = &xf;
            items[0].hidden_nodes = &hidden;
            gh::Camera cam;
            const gh::Vec3 hc = face.head_center();
            cam.yaw = 1.5708f - 0.04f;  // facing the player cam.pitch = 0.04f; cam.fov_y = 0.42f;
            cam.distance = std::getenv("GH_FELT_D") ? float(std::atof(std::getenv("GH_FELT_D"))) : 58.f;
            cam.target = {hc.x, hc.y - 2.6f, hc.z};
            if (SDL_Texture* tx = r3d.draw(W, W, cam, items, bg)) {
                SDL_SetRenderTarget(ren, cell);
                SDL_RenderTexture(ren, tx, nullptr, nullptr);
                if (SDL_Surface* px = SDL_RenderReadPixels(ren, nullptr)) {
                    char name[512];
                    std::snprintf(name, sizeof name, "%s/f%04d.png", argv[3], f);
                    SDL_SavePNG(px, name);
                    SDL_DestroySurface(px);
                }
                SDL_SetRenderTarget(ren, nullptr);
            }
        }
        if (syll) std::fclose(syll);
        SDL_DestroyTexture(cell);
        r3d.release();
    }
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
