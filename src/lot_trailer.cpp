#include "lot_trailer.h"

#include <cmath>

namespace gh {

using namespace outdoor;

namespace {

// Van side: weathered white aluminium sheets between rivet lines, a faded two-tone stripe and fleet lettering,
// grime darker towards the bottom rail and streaks under the roof rail. u runs along the trailer (rear at u 0).
Image van_side_image() {
    const int w = 1024, h = 192;
    Image im = blank(w, h);
    Noise coarse(10, 41), fine(96, 42), streak(48, 43);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const float u = (i + 0.5f) / w, v = (j + 0.5f) / h;
            float g = 0.90f + 0.04f * coarse.at(u, v) + 0.02f * fine.at(u, v);
            const int panel = i % 22;
            if (panel == 0) g -= 0.16f;                         // a rivet line every ~35 cm
            else if (panel == 1 || panel == 21) g -= 0.05f;
            if (j < 6) g -= 0.20f;                              // roof rail shadow
            if (j > h - 8) g -= 0.30f;                          // bottom rail
            float grime = std::pow(v, 3.0f) * 0.18f + std::max(0.0f, streak.at(u * 6, 0.1f) - 0.55f) * 0.5f * (1 - v);
            g -= grime;
            float r = g, gg = g, b = g * 0.985f;
            // faded stripe: dark blue band with a thin red line under it
            if (j >= 120 && j < 138) { r = 0.22f * g + 0.08f; gg = 0.30f * g + 0.08f; b = 0.50f * g + 0.10f; }
            if (j >= 141 && j < 146) { r = 0.62f * g; gg = 0.18f * g; b = 0.16f * g; }
            put(im, i, j, r, gg, b);
        }
    const std::string name = "PRAIRIE LINE";
    int px = 8;
    paint_text_soft(im, name, (w - text_width(name, px)) / 2, 40, px, 0.20f, 0.28f, 0.46f);
    const std::string sub = "FREIGHT";
    paint_text_soft(im, sub, (w - text_width(sub, 4)) / 2, 102, 4, 0.55f, 0.18f, 0.16f);
    return im;
}

// Rear: two swing doors with a centre seam, hinges at the edges, lock rods drawn as geometry.
Image van_doors_image() {
    const int w = 256, h = 256;
    Image im = blank(w, h);
    Noise fine(64, 44);
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            const float u = (i + 0.5f) / w, v = (j + 0.5f) / h;
            float g = 0.84f + 0.04f * fine.at(u, v) - std::pow(v, 3.0f) * 0.20f;
            if (std::abs(i - w / 2) < 2) g = 0.35f;                  // seam
            if (i < 8 || i >= w - 8 || j < 6 || j >= h - 6) g = 0.55f;  // frame
            for (int hy : {30, 110, 190})
                if ((i < 18 || i >= w - 18) && j >= hy && j < hy + 14) g = 0.45f;  // hinges
            put(im, i, j, g, g, g * 0.98f);
        }
    return im;
}

// The ground it stands on: a worn gravel pad, grass creeping in towards the edges (alpha-free: the edge is painted).
Image pad_image() {
    const int n = 256;
    Image im = blank(n, n);
    Noise coarse(8, 45), fine(128, 46), clump(24, 47);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float u = (i + 0.5f) / n, v = (j + 0.5f) / n;
            const float edge = std::min(std::min(u, 1 - u) * 4.0f, std::min(v, 1 - v) * 1.0f);  // the pad is long: v along it
            const float grass = std::clamp((0.9f - edge) * 1.6f + (clump.at(u, v) - 0.5f) * 1.2f, 0.0f, 1.0f);
            const float k = 0.75f + 0.25f * fine.at(u, v) + 0.1f * coarse.at(u, v);
            const float gr = 0.47f * k, gg = 0.45f * k, gb = 0.41f * k;           // gravel
            const float sr = 0.30f * k, sg = 0.42f * k, sb = 0.20f * k;           // grass
            put(im, i, j, gr + (sr - gr) * grass, gg + (sg - gg) * grass, gb + (sb - gb) * grass);
        }
    return im;
}

Image field_image() {  // tiling rough grass, dry patches
    const int n = 256;
    Image im = blank(n, n);
    Noise patch(4, 48), mid(16, 49), fine(64, 50), blade(128, 51);
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x) {
            const float u = float(x) / n, v = float(y) / n;
            const float d = std::clamp((patch.at(u, v) * 0.6f + mid.at(u, v) * 0.4f - 0.52f) * 4.0f, 0.0f, 1.0f) * 0.7f;
            const float s = 0.55f + mid.at(u, v) * 0.35f + fine.at(u, v) * 0.35f + (blade.at(u, v) - 0.5f) * 0.6f;
            const float r = 0.27f + (0.55f - 0.27f) * d, gg = 0.38f + (0.48f - 0.38f) * d, b = 0.17f + (0.28f - 0.17f) * d;
            put(im, x, y, r * s, gg * s, b * s);
        }
    return im;
}

// A wheel on its side: axis along x (the trailer lies along z), tyre with a grey steel rim face on the outside.
void tyre(Builder& b, Vec3 c, float r, float width, float out_sign, int segs = 14) {
    const float x0 = c.x - width / 2, x1 = c.x + width / 2;
    for (int i = 0; i < segs; ++i) {
        const float a0 = 6.2831853f * i / segs, a1 = 6.2831853f * (i + 1) / segs;
        const Vec3 d0{0, std::cos(a0), std::sin(a0)}, d1{0, std::cos(a1), std::sin(a1)};
        b.quad(Vec3{x0, c.y, c.z} + d0 * r, Vec3{x0, c.y, c.z} + d1 * r, Vec3{x1, c.y, c.z} + d1 * r, Vec3{x1, c.y, c.z} + d0 * r);
        const float xf = out_sign > 0 ? x1 : x0;  // the outer face (the inner one never shows)
        const Vec3 n{out_sign, 0, 0};
        const Vec3 q0 = Vec3{xf, c.y, c.z} + d0 * r, q1 = Vec3{xf, c.y, c.z} + d1 * r;
        if (out_sign > 0) { b.vert({xf, c.y, c.z}, n, 0, 0); b.vert(q1, n, 0, 0); b.vert(q0, n, 0, 0); }
        else { b.vert({xf, c.y, c.z}, n, 0, 0); b.vert(q0, n, 0, 0); b.vert(q1, n, 0, 0); }
    }
}

}  // namespace

void add_lot_trailer(Builder& b, std::vector<Image>& tex, Vec3 at) {
    const int ts = int(tex.size());
    tex.push_back(van_side_image());   // ts
    tex.push_back(van_doors_image());  // ts + 1
    tex.push_back(pad_image());        // ts + 2
    tex.push_back(field_image());      // ts + 3
    const float g = at.y, L = 1615, W = 259, H = 411;
    const float x0 = at.x - W / 2, x1 = at.x + W / 2, zr = at.z + L / 2, zf = at.z - L / 2;  // rear at +z
    const float yb = g + 122, yt = g + H;  // box bottom (deck height ~1.2 m) and roof

    // Gravel pad under it, a little bigger than the trailer
    b.begin("lot:trailer:pad", 1, 1, 1, ts + 2);
    b.quad({x0 - 120, g + 0.4f, zr + 160}, {x1 + 120, g + 0.4f, zr + 160}, {x1 + 120, g + 0.4f, zf - 160}, {x0 - 120, g + 0.4f, zf - 160});

    // The neighbour's field all along the fence (there was only sky under the fence before), a little below the tarmac
    b.begin("lot:trailer:field", 1, 1, 1, ts + 3);
    {
        const float fx0 = -6000, fx1 = -869, fz0 = -6000, fz1 = 6000, fy = g - 0.2f, tile = 700;
        b.quad({fx0, fy, fz1}, {fx1, fy, fz1}, {fx1, fy, fz0}, {fx0, fy, fz0}, fx0 / tile, fz1 / tile, fx1 / tile, fz0 / tile);
    }

    // The box: sides carry the painted sheet (u along the trailer, rear at the left of the picture on both sides)
    b.begin("lot:trailer:box", 1, 1, 1, ts);
    b.quad({x1, yt, zr}, {x1, yt, zf}, {x1, yb, zf}, {x1, yb, zr}, 0, 0, 1, 1);      // +x side (towards the lot)
    b.quad({x0, yt, zf}, {x0, yt, zr}, {x0, yb, zr}, {x0, yb, zf}, 1, 0, 0, 1);      // -x side
    b.begin("lot:trailer:roof", 0.80f, 0.80f, 0.79f);
    b.box({x0, yt - 1, zf}, {x1, yt + 3, zr});
    b.begin("lot:trailer:nose", 0.86f, 0.86f, 0.85f);
    b.quad({x0, yt, zf}, {x1, yt, zf}, {x1, yb, zf}, {x0, yb, zf});
    b.begin("lot:trailer:doors", 1, 1, 1, ts + 1);
    b.quad({x1, yt, zr}, {x0, yt, zr}, {x0, yb, zr}, {x1, yb, zr});
    b.begin("lot:trailer:rails", 0.70f, 0.71f, 0.72f);  // corner posts, roof and bottom rails
    b.shiny();
    for (float x : {x0, x1}) {
        b.box({x - 3, yb - 14, zf}, {x + 3, yb + 2, zr});       // bottom rail
        b.box({x - 3, yt - 6, zf}, {x + 3, yt + 4, zr});        // roof rail
        b.box({x - 4, yb - 14, zr - 8}, {x + 4, yt + 4, zr + 2});  // rear corner posts
        b.box({x - 4, yb - 14, zf - 2}, {x + 4, yt + 4, zf + 8});  // front corner posts
    }
    b.box({x0, yb - 14, zr - 2}, {x1, yb, zr + 4});   // rear sill
    b.begin("lot:trailer:lockrods", 0.62f, 0.63f, 0.64f);
    b.shiny();
    for (float x : {at.x - 70, at.x - 30, at.x + 30, at.x + 70}) b.box({x - 2, yb + 4, zr + 2}, {x + 2, yt - 8, zr + 6});

    // Underneath: frame, landing gear at the front, a sliding tandem axle at the rear, ICC bumper, mud flaps
    b.begin("lot:trailer:frame", 0.16f, 0.16f, 0.17f);
    for (float x : {at.x - 50, at.x + 50}) b.box({x - 6, yb - 30, zf + 40}, {x + 6, yb - 2, zr - 20});
    for (float z = zf + 120; z < zr - 60; z += 160) b.box({x0 + 10, yb - 16, z - 5}, {x1 - 10, yb - 2, z + 5});  // crossmembers
    b.box({at.x - 70, yb - 20, zr - 380}, {at.x + 70, yb - 4, zr - 120});  // slider box
    b.box({at.x - 12, yb - 10, zf + 80}, {at.x + 12, yb - 2, zf + 104});  // kingpin plate
    b.begin("lot:trailer:landing", 0.22f, 0.22f, 0.24f);
    const float zl = zf + 330;
    for (float x : {at.x - 95, at.x + 95}) {
        b.box({x - 7, g + 8, zl - 7}, {x + 7, yb - 4, zl + 7});        // leg
        b.box({x - 18, g, zl - 16}, {x + 18, g + 8, zl + 16});          // sand shoe
    }
    b.box({at.x - 95, g + 60, zl - 3}, {at.x + 95, g + 66, zl + 3});    // cross brace
    b.box({x1 - 4, g + 82, zl - 3}, {x1 + 12, g + 88, zl + 3});         // crank handle
    b.begin("lot:trailer:bumper", 0.20f, 0.20f, 0.21f);
    b.box({x0 + 14, g + 50, zr - 14}, {x1 - 14, g + 62, zr - 2});
    for (float x : {x0 + 40, x1 - 40}) b.box({x - 4, g + 56, zr - 30}, {x + 4, yb - 14, zr - 8});
    b.begin("lot:trailer:mudflaps", 0.08f, 0.08f, 0.09f);
    const float za = zr - 190, zb = zr - 315;  // the two axles
    for (float x : {x0 + 32, x1 - 32}) b.box({x - 28, g + 18, za + 54}, {x + 28, g + 76, za + 57});

    const float R = 51;  // 11R22.5 tyres, about 1 m tall
    b.begin("lot:trailer:tyres", 0.10f, 0.10f, 0.11f);
    for (float z : {za, zb})
        for (int s : {-1, 1}) {
            const float xo = s > 0 ? x1 - 14 : x0 + 14;   // outer tyre centre line
            tyre(b, {xo - s * 13, g + R, z}, R, 25, float(s));
            tyre(b, {xo - s * 42, g + R, z}, R, 25, float(s));
        }
    b.begin("lot:trailer:hubs", 0.62f, 0.63f, 0.65f);
    b.shiny();
    for (float z : {za, zb})
        for (int s : {-1, 1}) {
            const float xf = s > 0 ? x1 - 14 + 13 + 12.6f : x0 + 14 - 13 - 12.6f;
            b.box({xf - 1.5f, g + R - 20, z - 20}, {xf + 1.5f, g + R + 20, z + 20});  // rim face
            b.box({xf - 3, g + R - 7, z - 7}, {xf + 3, g + R + 7, z + 7});            // hub
        }
    b.begin("lot:trailer:axles", 0.14f, 0.14f, 0.15f);
    for (float z : {za, zb}) b.box({x0 + 30, g + R - 6, z - 6}, {x1 - 30, g + R + 6, z + 6});

    // Lights: red tail lights low on the rear sill, amber markers along the sides (glow at dusk like the lot's bulbs)
    b.begin("lot:trailer:taillights", 0.75f, 0.10f, 0.08f);
    b.glow();
    for (float x : {x0 + 30, x1 - 30}) b.box({x - 12, yb - 12, zr + 4}, {x + 12, yb - 2, zr + 7});
    b.begin("lot:trailer:markers", 0.95f, 0.55f, 0.12f);
    b.glow();
    for (float z : {zf + 20, at.z, zr - 20})
        for (float x : {x0 - 2, x1 + 2}) b.box({x - 1.5f, yb - 10, z - 6}, {x + 1.5f, yb - 4, z + 6});
    // Reflective tape along the bottom rail (red and white blocks), as on real trailers
    b.begin("lot:trailer:tape", 0.80f, 0.16f, 0.12f);
    for (float z = zf + 40; z < zr - 40; z += 120)
        for (float x : {x0 - 3.5f, x1 + 3.5f}) b.box({x - 0.6f, yb - 9, z}, {x + 0.6f, yb - 5, z + 30});
}

}  // namespace gh
