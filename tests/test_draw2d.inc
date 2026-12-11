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
