#include <filesystem>
#include <fstream>
#include "draw2d.h"

// Draws with SDL's software renderer into a 2560x1440 surface, so these checks need no GPU or screen.
TEST(draw2d_fit_and_coordinates) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    SDL_Surface* surf = SDL_CreateSurface(2560, 1440, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer* r = SDL_CreateSoftwareRenderer(surf);
    CHECK(r != nullptr);
    if (!r) return;
    {
        gh::Draw2D d(r, p);
        d.set_scale_mode(gh::ScaleMode::Pixel);
        d.begin_frame();
        CHECK(d.draw("gfx/Gfx24/workshop.png", 0, 0));
        CHECK(!d.draw("gfx/Gfx24/missing.png", 0, 0));
        CHECK(!d.error().empty());
        SDL_RenderPresent(r);

        // 640x480 fits 2560x1440 as 1920x1440 (exactly 3x) with 320-pixel bars left and right.
        SDL_FPoint a = d.window_to_view(320, 0), b = d.window_to_view(2240, 1440), c = d.window_to_view(0, 720);
        CHECK(SDL_fabsf(a.x) < 0.01f && SDL_fabsf(a.y) < 0.01f);
        CHECK(SDL_fabsf(b.x - 640) < 0.01f && SDL_fabsf(b.y - 480) < 0.01f);
        CHECK(c.x < 0);  // inside the left bar

        auto src = p.load_image("gfx/Gfx24/workshop.png");
        Uint8 rr, gg, bb, aa;
        // Bar is black.
        SDL_ReadSurfacePixel(surf, 100, 720, &rr, &gg, &bb, &aa);
        CHECK(rr == 0 && gg == 0 && bb == 0);
        // With pixel scaling (3x here), window pixel (320 + 3*x + 1, 3*y + 1) shows source pixel (x, y) exactly.
        int bad = 0;
        for (int y = 5; y < 480; y += 37) {
            for (int x = 3; x < 640; x += 41) {
                SDL_ReadSurfacePixel(surf, 320 + 3 * x + 1, 3 * y + 1, &rr, &gg, &bb, &aa);
                const uint8_t* s = &src->rgba[(size_t(y) * 640 + x) * 4];
                if (rr != s[0] || gg != s[1] || bb != s[2]) ++bad;
            }
        }
        CHECK(bad == 0);
    }
    SDL_DestroyRenderer(r);
    SDL_DestroySurface(surf);
}

TEST(draw2d_black_is_transparent_for_pointers) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    SDL_Surface* surf = SDL_CreateSurface(640, 480, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer* r = SDL_CreateSoftwareRenderer(surf);
    if (!r) { CHECK(false); return; }
    {
        gh::Draw2D d(r, p);
        d.begin_frame();
        SDL_SetRenderDrawColor(r, 200, 10, 10, 255);
        SDL_RenderClear(r);
        CHECK(d.draw("gfx/Gfx24/pointers/glove.png", 100, 100, true));
        SDL_RenderPresent(r);
        Uint8 rr, gg, bb, aa;
        SDL_ReadSurfacePixel(surf, 100, 100 + 31, &rr, &gg, &bb, &aa);  // a black corner of the glove image
        CHECK(rr == 200 && gg == 10 && bb == 10);
    }
    SDL_DestroyRenderer(r);
    SDL_DestroySurface(surf);
}

TEST(draw2d_scale_mode_names) {
    gh::ScaleMode m;
    CHECK(gh::parse_scale_mode("smooth", m) && m == gh::ScaleMode::Smooth);
    CHECK(gh::parse_scale_mode("sharp", m) && m == gh::ScaleMode::Sharp);
    CHECK(!gh::parse_scale_mode("other", m));
}

// Upscaled art (hd/<path>) is drawn at the original's size, with source rectangles scaled to match.
TEST(draw2d_upscaled_art) {
    namespace fs = std::filesystem;
    fs::path dir = fs::temp_directory_path() / "gh_hd_test";
    fs::remove_all(dir);
    fs::create_directories(dir / "hd");
    auto save = [](const fs::path& f, int size, Uint8 r, Uint8 g, Uint8 b) {
        SDL_Surface* s = SDL_CreateSurface(size, size, SDL_PIXELFORMAT_RGBA32);
        SDL_FillSurfaceRect(s, nullptr, SDL_MapSurfaceRGBA(s, r, g, b, 255));
        bool ok = SDL_SaveBMP(s, f.string().c_str());
        SDL_DestroySurface(s);
        return ok;
    };
    CHECK(save(dir / "a.bmp", 4, 200, 0, 0));        // original: red 4x4
    CHECK(save(dir / "hd" / "a.bmp", 16, 0, 200, 0)); // upscaled: green 16x16
    CHECK(save(dir / "b.bmp", 4, 200, 0, 0));
    CHECK(save(dir / "hd" / "b.bmp", 10, 0, 200, 0)); // not a whole multiple: ignored
    { std::ofstream m(dir / "MANIFEST.txt"); m << std::string(64, '0') << "  a.bmp\n"; }
    gh::AssetPack p;
    CHECK(p.open(dir.string()));
    SDL_Surface* surf = SDL_CreateSurface(2560, 1440, SDL_PIXELFORMAT_RGBA32);
    SDL_Renderer* r = SDL_CreateSoftwareRenderer(surf);
    if (!r) { CHECK(false); return; }
    Uint8 rr, gg, bb, aa;
    {
        gh::Draw2D d(r, p);
        d.set_scale_mode(gh::ScaleMode::Pixel);
        d.set_upscaled(true);
        d.begin_frame();
        CHECK(d.draw("a.bmp", 0, 0));
        CHECK(d.draw_part("a.bmp", SDL_FRect{2, 2, 2, 2}, 100, 100));
        CHECK(d.draw("b.bmp", 200, 0));
        SDL_RenderPresent(r);
        // 3x view: a.bmp covers window x 320..331 (4 original pixels), green from the hd copy.
        SDL_ReadSurfacePixel(surf, 320 + 10, 10, &rr, &gg, &bb, &aa);
        CHECK(gg == 200 && rr == 0);
        SDL_ReadSurfacePixel(surf, 320 + 13, 10, &rr, &gg, &bb, &aa);
        CHECK(gg == 0 && rr == 0);  // past its original size: background
        SDL_ReadSurfacePixel(surf, 320 + 300 + 5, 300 + 5, &rr, &gg, &bb, &aa);
        CHECK(gg == 200);           // the part, 2x2 at (100, 100)
        SDL_ReadSurfacePixel(surf, 320 + 600 + 5, 5, &rr, &gg, &bb, &aa);
        CHECK(rr == 200 && gg == 0);  // odd-size hd copy ignored: original red
        d.set_upscaled(false);
        d.begin_frame();
        CHECK(d.draw("a.bmp", 0, 0));
        SDL_RenderPresent(r);
        SDL_ReadSurfacePixel(surf, 320 + 10, 10, &rr, &gg, &bb, &aa);
        CHECK(rr == 200 && gg == 0);  // original art again
    }
    SDL_DestroyRenderer(r);
    SDL_DestroySurface(surf);
    fs::remove_all(dir);
}
