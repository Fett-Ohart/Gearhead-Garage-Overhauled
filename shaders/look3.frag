#version 450
#extension GL_GOOGLE_include_directive : require
// Enhanced look 3 (2007-2010 era): the original's shading (model_shade.glsl, all paint finishes) drawn into an HDR
// target, then per material: a real shadow from a shadow map, reflections of the scene from its own reflection map
// (a cube map taken where the car stands), a clear coat on paint, mirror chrome, dark see-through glass, matte rubber.
// post.frag tone maps it (filmic) and adds a soft bloom. Original mode never uses this file (model.frag).
#define GH_LOOK3 1

// Materials (Material.surface.x), set per part by render3d.cpp (material tags, src/material.h)
#define SURF_PLAIN   0.0   // painted-on / unknown: the original's shading, a faint reflection
#define SURF_PAINT   1.0   // the player's paint: clear coat
#define SURF_CHROME  2.0   // mirror
#define SURF_METAL   3.0   // bare / cast metal: blurred tinted reflection
#define SURF_GLASS   4.0   // dark see-through glass
#define SURF_RUBBER  5.0   // matte, nothing
#define SURF_PLASTIC 6.0   // satin plastic / trim: a soft sheen
#define SURF_GLOW    7.0
#define SURF_FELT    8.0   // felt (3D customer faces): matte fibers and a soft sheen at the edges, in its own color
#define L3_FELT_SCALE 3.0      // fiber size: repeats per model unit (person scale)
#define L3_GRIME_SCALE (1.0 / 160.0)   // grime pattern repeat in model units   // lamp lenses: a glassy reflection, they glow at night

layout(set = 2, binding = 2) uniform sampler2DShadow shadowmap;
layout(set = 2, binding = 3) uniform samplerCube envcube;
layout(set = 2, binding = 4) uniform sampler2D grime_map;  // red: dirt blotches, green: streaks down the sides (tiles)
layout(location = 3) in vec3 v_local;                      // the model-space point, for the grime

layout(set = 3, binding = 2) uniform Look3 {
    mat4 shadow_vp;     // world -> shadow map clip space
    vec4 l3a;           // x: 1 = shadow map on; y: 1 = reflection map on; z: strength of the shadow; w: 1 = outdoors
    vec4 l3b;           // x: shadow softness (uv radius); y: depth bias; z: largest reflection mip; w: normal offset
    vec4 sky_top;       // rgb: zenith color of the sky dome (cube faces outdoors); w: reflection strength
    vec4 sky_low;       // rgb: horizon color; w: highlight strength (HDR)
    vec4 shadow_dir;    // xyz: direction toward the light that casts the shadow map (sun, or the shop's ceiling lights)
};

vec3 look3_env(vec3 r, vec3 fallback, float fx);
void look3_finish(inout vec3 rgb, vec4 base, vec3 n, vec3 to_cam, vec3 l, float ndv, float fx);

#include "model_shade.glsl"

bool l3_maps() { return surface.y < 0.5; }

float l3_shadow(vec3 n, vec3 l) {
    if (l3a.x < 0.5 || !l3_maps()) return 1.0;
    vec3 wp = v_world + n * l3b.w;
    vec4 p = shadow_vp * vec4(wp, 1.0);
    vec3 q = p.xyz / p.w;
    vec2 uv = vec2(q.x * 0.5 + 0.5, 0.5 - q.y * 0.5);
    if (uv.x <= 0.0 || uv.x >= 1.0 || uv.y <= 0.0 || uv.y >= 1.0 || q.z >= 1.0) return 1.0;
    float z = q.z - l3b.y;
    float lit = 0.0;
    // 16 filtered taps on a fixed spiral, turned per pixel a little (soft, even edges rather than grain)
    float turn = fract(sin(dot(gl_FragCoord.xy, vec2(12.9898, 78.233))) * 43758.5453) * 6.2831853;
    for (int k = 0; k < 16; ++k) {
        float a = float(k) * 2.3999632 + turn;
        float d = sqrt((float(k) + 0.5) / 16.0);
        lit += textureLod(shadowmap, vec3(uv + vec2(cos(a), sin(a)) * d * l3b.x, z), 0.0);
    }
    // surfaces turned away from (or edge-on to) the shadow's light are already dark from their shading: fading the
    // shadow there keeps them from being darkened twice, and from the speckle a grazing shadow map gives
    float facing = dot(n, normalize(shadow_dir.xyz));
    return mix(1.0, lit / 16.0, smoothstep(0.02, 0.25, facing));
}

float l3_hash(vec3 p) { return fract(sin(dot(p, vec3(127.1, 311.7, 74.7))) * 43758.5453); }
float l3_vnoise(vec3 p) {  // smooth value noise: the shared felt fuzz pattern
    vec3 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = mix(mix(l3_hash(i), l3_hash(i + vec3(1, 0, 0)), f.x), mix(l3_hash(i + vec3(0, 1, 0)), l3_hash(i + vec3(1, 1, 0)), f.x), f.y);
    float b = mix(mix(l3_hash(i + vec3(0, 0, 1)), l3_hash(i + vec3(1, 0, 1)), f.x), mix(l3_hash(i + vec3(0, 1, 1)), l3_hash(i + vec3(1, 1, 1)), f.x), f.y);
    return mix(a, b, f.z);
}

vec3 l3_cube(vec3 r, float mip) { return textureLod(envcube, r, min(mip, l3b.z)).rgb; }

vec3 look3_env(vec3 r, vec3 fallback, float fx) {
    if (l3a.y < 0.5 || !l3_maps()) return fallback;
    // the finishes' sky/ground stand-in becomes the real scene: sharp for chrome/candy/clear, softer for satin/brushed
    float mip = (fx > 6.5 && fx < 7.5) || (fx > 8.5 && fx < 9.5) ? 3.5 : (fx > 7.5 && fx < 8.5) ? 0.0 : 1.0;
    return mix(fallback, l3_cube(r, mip) * 1.1, 0.85);
}

void look3_finish(inout vec3 rgb, vec4 base, vec3 n, vec3 to_cam, vec3 l, float ndv, float fx) {
    float s = surface.x;
    float sh = l3_shadow(n, l);
    // what the shadow takes away: the direct light (about half of a lit surface), less on dark and glass parts
    float dark = s > 3.5 && s < 4.5 ? 0.25 : 1.0;
    rgb *= mix(1.0, 1.0 - l3a.z * dark, 1.0 - sh);

    vec3 R = reflect(-to_cam, n);
    float fr = pow(1.0 - ndv, 5.0);
    bool maps = l3a.y > 0.5 && l3_maps();
    float lum = dot(base.rgb, vec3(0.3, 0.59, 0.11));
    float k = sky_top.w;  // overall reflection strength
    vec3 h = normalize(l + to_cam);
    float nh = max(dot(n, h), 0.0);
    // the finishes that are not a gloss coat: matte (3), satin (7) softer, frost (10) and glow (11) none
    bool matte = (fx > 2.5 && fx < 3.5) || (fx > 9.5 && fx < 11.5);
    bool satin = fx > 6.5 && fx < 7.5;
    bool own_mirror = fx > 7.5 && fx < 9.5;  // chrome / brushed finishes already reflect the scene (look3_env)

    // road grime (Item.grime in surface.w): tiled in the vehicle's own space, blended by the face's facing (triplanar),
    // heavier low down and on faces turned to the ground; it dulls the color and takes the shine off whatever it covers
    float grime = 0.0;
    float snowfall = surface.w > 1.0 ? surface.w - 1.0 : 0.0;  // winter season (B4): snow on the upward faces
    if (snowfall > 0.0 && (s < 3.5 || (s > 4.5 && s < 6.5))) {
        vec3 q = v_local * L3_GRIME_SCALE * 0.7;
        float drift = texture(grime_map, q.xz).r;
        float up = smoothstep(0.45, 0.85, n.y);
        float cover = up * smoothstep(0.75 - snowfall * 0.8, 1.0 - snowfall * 0.6, 0.55 + 0.45 * drift);
        cover = clamp(cover * (0.6 + 0.4 * snowfall), 0.0, 0.95);
        vec3 white = vec3(0.92, 0.94, 0.98) * (0.55 + 0.45 * max(dot(n, l), 0.0));
        rgb = mix(rgb, white, cover);
        grime = cover * 0.6;  // snow takes most of the shine off what it covers (the k/sh lines below)
    } else if (surface.w > 0.001 && surface.w <= 1.0 && (s < 3.5 || (s > 4.5 && s < 6.5))) {
        vec3 ln = normalize(cross(dFdx(v_local), dFdy(v_local)));
        vec3 w3 = pow(abs(ln), vec3(4.0));
        w3 /= max(w3.x + w3.y + w3.z, 1e-4);
        vec3 q = v_local * L3_GRIME_SCALE;
        vec2 gx = texture(grime_map, q.zy).rg, gy = texture(grime_map, q.xz).rg, gz = texture(grime_map, q.xy).rg;
        vec2 g = gx * w3.x + gy * w3.y + gz * w3.z;
        float low = clamp(1.0 - n.y, 0.0, 1.0);                  // sides and undersides
        float c = surface.w;
        // the condition sets how much of the pattern is covered: a few blotches low down, up to caked all over
        float edge = 1.0 - c;
        float amount = smoothstep(edge - 0.18, edge + 0.12, g.x * (0.55 + 0.45 * low) + 0.3 * low * c) * (0.35 + 0.6 * c);
        amount = max(amount, g.y * (1.0 - w3.y) * c * 0.75);     // streaks run down the side panels only
        grime = clamp(amount, 0.0, 0.92);
        vec3 dirt = vec3(0.30, 0.25, 0.19) * (0.55 + 0.45 * max(dot(n, l), 0.0)) * (dot(rgb, vec3(0.33)) * 0.6 + 0.4);
        rgb = mix(rgb, dirt, grime);
    }
    k *= 1.0 - grime;
    sh *= 1.0 - 0.9 * grime;  // (sh only feeds the highlights from here on)

    float out_a = 1.0;
    if (s > 0.5 && s < 1.5) {                 // paint: a clear coat over the color (Schlick fresnel, F0 ~0.05)
        if (!matte && !own_mirror) {
            vec3 e = maps ? l3_cube(R, satin ? 3.5 : 1.0) : mix(vec3(0.25, 0.23, 0.21), vec3(0.85, 0.9, 0.98), smoothstep(-0.2, 0.6, R.y));
            float F = (0.05 + 0.95 * fr) * (satin ? 0.5 : 1.0) * k * mix(0.6, 1.0, sh);
            rgb = rgb * (1.0 - F) + e * F;
            // a clear coat is near mirror smooth: the shop light is a small sharp spot, not a wide glow
            rgb += vec3(pow(nh, satin ? 60.0 : 2500.0)) * sky_low.w * sh * (satin ? 0.3 : 1.3);
        }
    } else if (s > 1.5 && s < 2.5) {          // chrome: a mirror with a hint of its own color
        vec3 e = maps ? l3_cube(R, 0.0) : mix(vec3(0.08, 0.07, 0.06), vec3(1.0), smoothstep(-0.3, 0.5, R.y));
        vec3 tint = mix(vec3(1.0), base.rgb / max(lum, 0.05), 0.12);
        rgb = mix(rgb, e * tint * 0.95, 0.9 * k);
        rgb += vec3(pow(nh, 900.0)) * sky_low.w * 1.4 * sh;
    } else if (s > 2.5 && s < 3.5) {          // bare metal: blurred, tinted by the metal
        vec3 e = maps ? l3_cube(R, 3.0) : mix(vec3(0.2), vec3(0.8), smoothstep(-0.3, 0.6, R.y));
        rgb = mix(rgb, e * base.rgb * 1.3, 0.45 * k);
        rgb += vec3(pow(nh, 80.0)) * 0.25 * sh;
    } else if (s > 3.5 && s < 4.5) {          // glass: dark, a strong fresnel reflection, see-through in the glass pass
        vec3 e = maps ? l3_cube(R, 0.0) : mix(vec3(0.1), vec3(0.85, 0.9, 0.98), smoothstep(-0.2, 0.5, R.y));
        float F = clamp(0.08 + 0.92 * fr, 0.0, 1.0) * k;
        rgb = rgb * 0.42 * (1.0 - F) + e * max(F, 0.22 * k);
        rgb += vec3(pow(nh, 700.0)) * sky_low.w * 1.2 * sh;
        if (surface.z > 0.5) {
            // tinted glass lets the inside show: darker tint = less see-through; it gets solid at grazing angles
            float tint = 1.0 - clamp(lum * 1.4, 0.0, 1.0);
            out_a = clamp(mix(0.30, 0.80, tint) + 0.55 * fr, 0.0, 1.0);
            out_a = max(out_a, F);
        }
    } else if (s > 4.5 && s < 5.5) {          // rubber: no reflection at all
    } else if (s > 5.5 && s < 6.5) {          // satin plastic / trim: a soft, wide sheen
        vec3 e = maps ? l3_cube(R, 4.0) : vec3(0.5);
        rgb += e * (0.03 + 0.2 * fr) * k;
    } else if (s > 7.5 && s < 8.5) {          // felt: no reflection; fibers (two octaves of fuzz) and a soft sheen
        vec3 q = v_local * L3_FELT_SCALE;
        float fuzz = l3_vnoise(q) * 0.2 + l3_vnoise(q * 3.7) * 0.35 + l3_vnoise(q * 11.0) * 0.45;
        // felt is soft: flatten the light a little toward the even color, then the mottled fibers on top
        rgb = mix(rgb, base.rgb, 0.18);
        rgb *= 0.9 + 0.2 * fuzz;
        float rim = pow(1.0 - ndv, 2.2);  // fabric catches light at grazing angles, tinted by its own color
        rgb += mix(base.rgb, vec3(1.0), 0.3) * rim * (0.28 + 0.12 * fuzz) * mix(0.55, 1.0, sh);
    } else if (s > 6.5 && s < 7.5) {          // lamp lens: glassy
        vec3 e = maps ? l3_cube(R, 0.0) : vec3(0.7);
        rgb += e * (0.06 + 0.5 * fr) * k;
        rgb += vec3(pow(nh, 600.0)) * sky_low.w * sh;
    } else {                                  // plain / unknown: the original's look, a faint room reflection
        vec3 e = maps ? l3_cube(R, 4.0) : vec3(0.5);
        rgb += e * fr * 0.12 * k;
    }
    out_color = vec4(max(rgb, vec3(0.0)), out_a);
}

void main() {
    if (finish.w > 4.5) {  // the sky dome behind the reflection map's faces outdoors
        vec3 d = normalize(v_world - camera_pos.xyz);
        float up = clamp(d.y, -1.0, 1.0);
        vec3 c = up > 0.0 ? mix(sky_low.rgb, sky_top.rgb, pow(up, 0.6)) : sky_low.rgb * mix(0.85, 0.45, min(-up * 3.0, 1.0));
        out_color = vec4(c, 1.0);
        return;
    }
    gh_shade();
}
