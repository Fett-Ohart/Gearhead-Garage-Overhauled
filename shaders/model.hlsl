// The same car and scene shaders as model.vert / model.frag, in HLSL for Direct3D 12 (Windows without Vulkan).
// Compiled when the game starts with D3DCompile (d3dcompiler_47.dll, part of Windows) to DXBC shader model 5.1.
// SDL GPU's D3D12 slots: vertex uniforms b0 space1; fragment textures/samplers t0/s0 space2, uniforms b0 space3;
// vertex inputs are TEXCOORD<location>. Matrices are column-major like GLSL, so mul(M, v) == M * v.

cbuffer Matrices : register(b0, space1) {
    column_major float4x4 view_proj;
    column_major float4x4 model;
    float4 deform_a;  // Enhanced tyre sizes (src/stance.h): centre xyz, bead radius
    float4 deform_b;  // outward factor, width factor, on (> 0.5), z of the inner face (widening pivot)
    float4 clip;      // cutaway plane (world), as model.vert
    float4 misc;      // x: depth push, as model.vert
};

struct VsIn {
    float3 pos : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float2 uv : TEXCOORD2;
};

struct VsOut {
    float3 normal : TEXCOORD0;
    float2 uv : TEXCOORD1;
    float3 world : TEXCOORD2;
    float4 pos : SV_Position;
    float clip : SV_ClipDistance0;
};

VsOut VSMain(VsIn i) {
    VsOut o;
    float3 p = i.pos;
    float3 n = i.normal;
    if (deform_b.z > 0.5) {  // as model.vert: a tyre grown from its bead and widened
        float3 d = p - deform_a.xyz;
        float r = length(d.xy);
        if (r > deform_a.w && r > 1e-4) d.xy *= (deform_a.w + (r - deform_a.w) * deform_b.x) / r;
        p = deform_a.xyz + d;
        p.z = deform_b.w + (p.z - deform_b.w) * deform_b.y;  // wider outward from the inner face
        n = normalize(float3(n.xy, n.z / deform_b.y));
    }
    float4 world = mul(model, float4(p, 1.0));
    o.world = world.xyz;
    o.normal = mul((float3x3)model, n);
    o.uv = i.uv;
    o.pos = mul(view_proj, world);
    o.clip = dot(clip.xyz, world.xyz) + clip.w;
    o.pos.z += misc.x * o.pos.w;
    return o;
}

Texture2D<float4> tex : register(t0, space2);
SamplerState tex_sampler : register(s0, space2);
Texture2D<float4> finish_map : register(t1, space2);  // F3: red = finish id + 1 per texel, 0 = the panel's own
SamplerState finish_sampler : register(s1, space2);

cbuffer Material : register(b0, space3) {
    float4 color;       // base colour (multiplies the texture)
    float4 light_dir;   // xyz: direction the light shines from; w: 1 = use texture
    float4 camera_pos;  // xyz: camera position, for a small highlight
    float4 finish;      // x: paint finish of a painted panel (0 the original's, 1 metallic, 2 pearl, 3 matte, 4 metalflake); y: 1 = rubber (no highlight); z: 1 = Enhanced light; w: 1 = ground (takes car shadows and lamp pools), 2 = glows (bulbs: lit at night, whatever the light)
};

// Outdoor scenes (Enhanced car lot / auction): soft car shadows on the ground, time-of-day light, lamp pools.
cbuffer Env : register(b1, space3) {
    float4 shadow[16];     // xy: centre (x, z); zw: half size (x, z)
    float4 shadow_b[16];   // x: ground height; y: turn (radians); z: strength; w: softness (units)
    float4 lamp[8];        // xyz: lamp position; w: reach
    float4 env_counts;     // x: shadows; y: lamps; z: 1 = on; w: snow on the ground (0..1)
    float4 env_sun;        // rgb: light colour over everything
    float4 env_lamp;       // rgb: lamp colour; w: lamp strength
};

float env_hash(float2 p) { return frac(sin(dot(p, float2(12.9898, 78.233))) * 43758.5453); }
float3 paint2_rgb(float3 base) {  // the second paint colour packed in camera_pos.w (see model.frag)
    float v = camera_pos.w;
    if (v < 0.5) return base.brg;
    float r = floor(v / 65536.0), g = floor(fmod(v, 65536.0) / 256.0), b = fmod(v, 256.0);
    return float3(r, g, b) / 255.0;
}
float env_noise(float2 p) {
    float2 i = floor(p), f = frac(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = env_hash(i), b = env_hash(i + float2(1.0, 0.0)), c = env_hash(i + float2(0.0, 1.0)), d = env_hash(i + float2(1.0, 1.0));
    return lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
}

float4 PSMain(VsOut i) : SV_Target0 {
    float3 n = normalize(i.normal);
    float3 to_cam = normalize(camera_pos.xyz - i.world);
    if (dot(n, to_cam) < 0.0) n = -n;  // double-sided: light the side facing the camera
    float3 l = normalize(light_dir.xyz);
    float diffuse = max(dot(n, l), 0.0);
    float spec = pow(max(dot(reflect(-l, n), to_cam), 0.0), 24.0) * 0.25 * (1.0 - finish.y);
    float fx = finish.x;  // the finish here: the panel's, or the finish map's (finish.x + 64 = read the map)
    if (fx > 63.5) {
        fx -= 64.0;
        float m = floor(finish_map.Sample(finish_sampler, i.uv).r * 255.0 + 0.5);
        if (m > 0.5) fx = m - 1.0;
    }
    float4 base = color;
    if (light_dir.w > 0.5) base *= tex.Sample(tex_sampler, i.uv);
    if (base.a < 0.05) discard;
    if (finish.w > 3.5) {   // Attach Glow: the spot a dragged part goes on, see-through, brightest at its outline
        float rim = 1.0 - max(dot(n, to_cam), 0.0);
        float keep = base.a * (0.45 + 0.75 * rim * rim);
        float th = frac(52.9829189 * frac(dot(i.pos.xy, float2(0.06711056, 0.00583715))));
        if (keep < th) discard;
        return float4(min(base.rgb * (0.9 + 0.5 * rim) + float3(0.12 * rim, 0.12 * rim, 0.12 * rim), float3(1.0, 1.0, 1.0)), 1.0);
    }
    if (finish.w > 2.5) {   // a soft glow (underglow): the texture's alpha says how strong, drawn as a fine screen dither
        float th = frac(52.9829189 * frac(dot(i.pos.xy, float2(0.06711056, 0.00583715))));
        if (base.a < th) discard;
        return float4(base.rgb * (0.75 + 0.35 * base.a), 1.0);
    }
    float3 rgb = base.rgb * (0.35 + 0.75 * diffuse) + float3(spec, spec, spec);
    if (finish.z > 0.5) {   // Enhanced light: sky/ground ambient, a soft fill, crisper highlight, faint sky sheen
        float up = n.y * 0.5 + 0.5;
        float3 ambient = lerp(float3(0.24, 0.22, 0.20), float3(0.40, 0.42, 0.46), up);
        float3 fl = normalize(float3(-l.x, 0.35, -l.z));
        float fill = max(dot(n, fl), 0.0) * 0.18;
        float shine = 1.0 - finish.y;   // rubber stays dull
        float fres = pow(1.0 - max(dot(n, to_cam), 0.0), 3.0) * shine;
        float3 r0 = reflect(-to_cam, n);
        float3 skyc = lerp(float3(0.30, 0.28, 0.26), float3(0.85, 0.90, 0.98), smoothstep(-0.2, 0.6, r0.y));
        float spec2 = pow(max(dot(reflect(-l, n), to_cam), 0.0), 40.0) * 0.35 * shine + spec * 0.4;
        rgb = base.rgb * (ambient + 0.72 * diffuse + fill) + float3(spec2, spec2, spec2) + skyc * fres * 0.22;
    }
    float ndv = max(dot(n, to_cam), 0.0);
    if (fx > 4.5) {   // Enhanced finishes (paint round 2): 5 candy, 6 colour-shift, 7 satin, 8 chrome, 9 brushed, 10 frost, 11 glow, 12 prism flake, 13 clear over patina
        float3 r = reflect(-to_cam, n);
        float hh = clamp(r.y * 3.0, -1.0, 1.0);
        float3 sky = lerp(float3(0.55, 0.62, 0.72), float3(0.95, 0.97, 1.0), smoothstep(0.0, 1.0, hh));
        float3 grd = lerp(float3(0.12, 0.1, 0.09), float3(0.35, 0.3, 0.26), smoothstep(-1.0, 0.0, hh));
        float3 env = hh > 0.0 ? sky : grd;
        float sp = max(dot(reflect(-l, n), to_cam), 0.0);
        float fr = pow(1.0 - ndv, 3.0);
        int f = int(fx + 0.5);
        if (f == 5) {        // candy: a deep see-through colour over a bright base, dark in the folds, wet gloss on top
            float mx = max(max(base.r, base.g), base.b);
            float3 sat = clamp((base.rgb - mx) * 1.6 + mx, 0.0, 1.0);
            float3 deepc = sat * sat * sat;
            float thick = pow(ndv, 1.4);
            float3 body = lerp(deepc * 0.25, sat * 1.25, thick) * (0.30 + 0.85 * diffuse);
            rgb = body + env * (0.04 + 0.6 * fr) + float3(pow(sp, 90.0) * 1.5 + pow(sp, 16.0) * 0.10);
        } else if (f == 6) { // colour-shift: face-on the colour, edge-on a second colour (here the hue turned a third)
            float3 c2 = paint2_rgb(base.rgb);
            float3 b = lerp(base.rgb, c2, smoothstep(0.15, 0.85, 1.0 - ndv));
            rgb = b * (0.3 + 0.7 * diffuse) + env * b * 0.35 + float3(pow(sp, 50.0) * 0.9) + env * fr * 0.15;
        } else if (f == 7) { // satin: soft wide sheen, no sharp highlight, between gloss and matte
            rgb = base.rgb * (0.4 + 0.55 * diffuse) + base.rgb * pow(sp, 6.0) * 0.25 + float3(pow(sp, 6.0) * 0.08) + env * fr * 0.08;
        } else if (f == 8) { // chrome: a mirror, the colour only tints it
            float3 sky2 = lerp(float3(0.45, 0.52, 0.62), float3(1.0), smoothstep(0.0, 0.6, hh));
            float3 grd2 = lerp(float3(0.05, 0.045, 0.04), float3(0.42, 0.38, 0.33), smoothstep(-0.9, 0.0, hh));
            float3 e = hh > 0.0 ? sky2 : grd2;
            float horizon = exp(-abs(hh) * 18.0);
            rgb = e * lerp(float3(1.0), base.rgb, 0.35) * 1.05 + float3(horizon * 0.25) + float3(pow(sp, 120.0) * 1.5);
        } else if (f == 9) { // brushed metal: grain along the length, a stretched highlight
            float grain = env_noise(float2(i.world.x * 0.08, i.world.y * 9.0 + i.world.z * 9.0)) * 0.18 - 0.09;
            float aniso = pow(max(1.0 - abs(dot(normalize(cross(n, float3(1.0, 0.0, 0.0))), normalize(l + to_cam))), 0.0), 6.0);
            rgb = base.rgb * (0.35 + 0.55 * diffuse + grain) + env * base.rgb * 0.35 + float3(aniso * 0.45);
        } else if (f == 10) { // frost: matte metallic, a fine sparkle without the gloss
            float3 cell = floor(i.world * 9.0);
            float rn = frac(sin(dot(cell, float3(127.1, 311.7, 74.7))) * 43758.5453);
            float spark = step(0.93, rn) * pow(max(dot(n, normalize(l + to_cam)), 0.0), 3.0) * 0.6;
            float lum = dot(base.rgb, float3(0.3, 0.59, 0.11));
            rgb = lerp(base.rgb, float3(lum), 0.15) * (0.45 + 0.4 * diffuse) + lerp(base.rgb, float3(1.0), 0.5) * spark;
        } else if (f == 11) { // glow: lit from inside, as if after dark
            rgb = base.rgb * (0.85 + 0.25 * diffuse) + base.rgb * 0.35 * (1.0 - fr);
        } else if (f == 12) { // prism flake: tiny flakes that each throw a rainbow colour
            float3 cell = floor(i.world * 3.2);
            float3 rnd = frac(sin(float3(dot(cell, float3(127.1, 311.7, 74.7)), dot(cell, float3(269.5, 183.3, 246.1)),
                                      dot(cell, float3(113.5, 271.9, 124.6)))) * 43758.5453) * 2.0 - 1.0;
            float3 fn = normalize(n + rnd * 0.5);
            float fl = pow(max(dot(reflect(-l, fn), to_cam), 0.0), 18.0);
            float hue = frac(dot(rnd, float3(0.37, 0.29, 0.51)) + dot(n, to_cam) * 0.7);
            float3 rainbow = clamp(abs(frac(hue + float3(0.0, 0.333, 0.667)) * 6.0 - 3.0) - 1.0, 0.0, 1.0);
            rgb = base.rgb * (0.3 + 0.6 * diffuse) + rainbow * fl * 1.6 + float3(pow(sp, 60.0) * 0.8) + env * fr * 0.15;
        } else {              // clear over patina: the worn paint kept under a wet gloss coat
            rgb = base.rgb * (0.22 + 0.62 * diffuse) + env * (0.22 + 0.55 * fr) + float3(pow(sp, 70.0) * 1.4 + pow(sp, 12.0) * 0.15);
        }

    } else if (fx > 3.5) {          // metalflake: big chopper flakes, each catching the light on its own, over a deep gloss
        float3 cell = floor(i.world * 2.6);
        float3 rnd = frac(sin(float3(dot(cell, float3(127.1, 311.7, 74.7)), dot(cell, float3(269.5, 183.3, 246.1)),
                                     dot(cell, float3(113.5, 271.9, 124.6)))) * 43758.5453) * 2.0 - 1.0;
        float3 fn = normalize(n + rnd * 0.55);
        float flake = pow(max(dot(reflect(-l, fn), to_cam), 0.0), 40.0) * 0.85;
        float gloss = pow(max(dot(reflect(-l, n), to_cam), 0.0), 60.0) * 0.9;
        float3 deep = base.rgb * (0.28 + 0.62 * diffuse);
        rgb = deep + lerp(base.rgb, float3(1.0, 1.0, 1.0), 0.3) * flake + float3(gloss, gloss, gloss);
    } else if (fx > 2.5) {          // matte: almost no shading, darker and greyer, no highlight
        float lum = dot(base.rgb, float3(0.3, 0.59, 0.11));
        rgb = lerp(base.rgb, float3(lum, lum, lum), 0.3) * (0.5 + 0.18 * diffuse);
    } else if (fx > 1.5) {   // pearl: keeps its colour, the hue drifts at glancing angles, soft glow
        float edge = pow(1.0 - ndv, 1.5);
        float3 shifted = base.gbr * 0.85 + base.rgb * 0.15 + 0.08;
        float3 b = lerp(base.rgb, shifted, edge * 0.45);
        float soft = pow(max(dot(reflect(-l, n), to_cam), 0.0), 10.0) * 0.18;
        float s = pow(max(dot(reflect(-l, n), to_cam), 0.0), 60.0) * 0.45;
        rgb = b * (0.38 + 0.72 * diffuse) + b * soft + float3(s, s, s);
    } else if (fx > 0.5) {   // metallic: shiny like chrome paint, a sky and horizon reflection and a broad highlight
        float3 r = reflect(-to_cam, n);
        float h = clamp(r.y * 3.0, -1.0, 1.0);
        float3 sky = lerp(float3(0.55, 0.62, 0.72), float3(0.95, 0.97, 1.0), smoothstep(0.0, 1.0, h));
        float3 ground = lerp(float3(0.12, 0.1, 0.09), float3(0.35, 0.3, 0.26), smoothstep(-1.0, 0.0, h));
        float3 env = h > 0.0 ? sky : ground;
        float broad = pow(max(dot(reflect(-l, n), to_cam), 0.0), 12.0) * 0.5;
        float s = pow(max(dot(reflect(-l, n), to_cam), 0.0), 50.0) * 1.2;
        rgb = base.rgb * (0.2 + 0.6 * diffuse) + env * base.rgb * 0.75 + env * 0.12 + float3(broad + s, broad + s, broad + s);
    }
    if (env_counts.z > 0.5) {
        float sh = 1.0;
        float roof = 0.0;
        if (finish.w > 0.5 && finish.w < 1.5 && n.y > 0.6) {
            for (int k = 0; k < int(env_counts.x); ++k) {
                if (abs(i.world.y - shadow_b[k].x) > 40.0) continue;
                float2 p = i.world.xz - shadow[k].xy;
                float c = cos(shadow_b[k].y), s = sin(shadow_b[k].y);
                p = float2(c * p.x + s * p.y, -s * p.x + c * p.y);
                float2 q = abs(p) - shadow[k].zw;
                float d = length(max(q, float2(0.0, 0.0))) + min(max(q.x, q.y), 0.0);
                float cov = 1.0 - smoothstep(-shadow_b[k].w * 0.4, shadow_b[k].w, d);
                sh *= 1.0 - abs(shadow_b[k].z) * cov;
                if (shadow_b[k].z < 0.0) roof = max(roof, cov);  // a roof (negative strength): no snow or rain under it
            }
        }
        if (env_counts.w > 0.0 && finish.w > 0.5 && finish.w < 1.5 && n.y > 0.6) {  // patchy snow on the ground, thin in the tyre tracks
            float nz = env_noise(i.world.xz / 90.0) * 0.65 + env_noise(i.world.xz / 23.0) * 0.35;
            float m = smoothstep(0.50, 0.68, nz + (env_counts.w - 0.5) * 0.6) * min(1.0, env_counts.w * 1.2) * (1.0 - roof);
            rgb = lerp(rgb, float3(0.86, 0.88, 0.92) * (0.62 + 0.45 * diffuse), m);
        }
        if (env_counts.w < 0.0 && finish.w > 0.5 && finish.w < 1.5 && n.y > 0.6) {  // weather days: wet ground, puddles
            float wet = -env_counts.w * (1.0 - roof);
            float nz = env_noise(i.world.xz / 120.0) * 0.55 + env_noise(i.world.xz / 26.0) * 0.45;
            float pud = smoothstep(0.67, 0.72, nz) * wet;
            float graze = pow(1.0 - max(dot(n, to_cam), 0.0), 2.0);
            rgb *= 1.0 - 0.3 * wet;
            rgb += float3(0.5, 0.53, 0.58) * (graze * 0.12 * wet);
            float3 refl = lerp(float3(0.30, 0.32, 0.35), float3(0.66, 0.69, 0.74), graze);
            rgb = lerp(rgb, rgb * 0.4 + refl * 0.5, pud);
        }
        rgb = rgb * env_sun.rgb * sh;
        for (int k = 0; k < int(env_counts.y); ++k) {
            float d = length(i.world.xz - lamp[k].xz);
            float g = clamp(1.0 - d / lamp[k].w, 0.0, 1.0);
            rgb += base.rgb * env_lamp.rgb * (g * g * env_lamp.w);
        }

        if (finish.w > 1.5) {  // a bulb: as the light falls it shines in its own colour
            float night = clamp(1.0 - dot(env_sun.rgb, float3(0.333, 0.333, 0.333)) * 1.25, 0.0, 1.0);
            rgb = lerp(rgb, min(base.rgb, float3(1.0, 1.0, 1.0)), clamp(0.25 + night * 1.5, 0.0, 1.0));
        }
    }
    return float4(rgb, 1.0);
}
