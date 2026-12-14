// The car and scene shading shared by model.frag (the original look) and look3.frag (the Enhanced look 3 engine).
// Included after the including file has set things up; GH_LOOK3 adds look 3's hooks (reflection map in the
// finishes, shadows/reflections/glass at the end). SDL GPU (SPIR-V): fragment samplers in set 2, uniforms in set 3.
// Simple lighting close to the original's look: one sun-like light plus ambient, both sides lit.
// SDL GPU (SPIR-V): fragment samplers live in set 2, fragment uniforms in set 3.
layout(location = 0) in vec3 v_normal;
layout(location = 1) in vec2 v_uv;
layout(location = 2) in vec3 v_world;

layout(set = 2, binding = 0) uniform sampler2D tex;
layout(set = 2, binding = 1) uniform sampler2D finish_map;   // F3: red = finish id + 1 per texel, 0 = the panel's own

layout(set = 3, binding = 0) uniform Material {
    vec4 color;         // base colour (multiplies the texture)
    vec4 light_dir;     // xyz: direction the light shines from; w: 1 = use texture
    vec4 camera_pos;    // xyz: camera position, for a small highlight; w: the second paint color, packed (paint2_rgb)
    vec4 finish;        // x: paint finish of a painted panel (0 the original's, 1 metallic, 2 pearl, 3 matte, 4 metalflake); y: 1 = rubber (no highlight); z: 1 = Enhanced light; w: 1 = ground (takes car shadows and lamp pools), 2 = glows (bulbs: lit at night, whatever the light)
#ifdef GH_LOOK3
    vec4 surface;       // look 3: x: material (look3.frag SURF_*); y: 1 = no shadow/reflection map (cube faces, small views); z: 1 = see-through glass pass
#endif
};

// Outdoor scenes (Enhanced car lot / auction): soft car shadows on the ground, time-of-day light, lamp pools.
layout(set = 3, binding = 1) uniform Env {
    vec4 shadow[16];     // xy: center (x, z); zw: half size (x, z)
    vec4 shadow_b[16];   // x: ground height; y: turn (radians); z: strength; w: softness (units)
    vec4 lamp[8];        // xyz: lamp position; w: reach
    vec4 env_counts;     // x: shadows; y: lamps; z: 1 = on; w: snow on the ground (0..1)
    vec4 env_sun;        // rgb: light color over everything
    vec4 env_lamp;       // rgb: lamp color; w: lamp strength
};

layout(location = 0) out vec4 out_color;

float env_hash(vec2 p) { return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453); }
// The car's second paint color (color-shift), packed as r*65536 + g*256 + b in camera_pos.w; 0 = none (then the
// hue turned a third of the way round).
vec3 paint2_rgb(vec3 base) {
    float v = camera_pos.w;
    if (v < 0.5) return base.brg;
    float r = floor(v / 65536.0), g = floor(mod(v, 65536.0) / 256.0), b = mod(v, 256.0);
    return vec3(r, g, b) / 255.0;
}
float env_noise(vec2 p) {
    vec2 i = floor(p), f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    float a = env_hash(i), b = env_hash(i + vec2(1.0, 0.0)), c = env_hash(i + vec2(0.0, 1.0)), d = env_hash(i + vec2(1.0, 1.0));
    return mix(mix(a, b, f.x), mix(c, d, f.x), f.y);
}


void gh_shade() {
    vec3 n = normalize(v_normal);
    vec3 to_cam = normalize(camera_pos.xyz - v_world);
    if (dot(n, to_cam) < 0.0) n = -n;   // double-sided: light the side facing the camera
    vec3 l = normalize(light_dir.xyz);
    float diffuse = max(dot(n, l), 0.0);
    float spec = pow(max(dot(reflect(-l, n), to_cam), 0.0), 24.0) * 0.25 * (1.0 - finish.y);
    float fx = finish.x;   // the finish here: the panel's, or the finish map's (finish.x + 64 = read the map)
    if (fx > 63.5) {
        fx -= 64.0;
        float m = floor(texture(finish_map, v_uv).r * 255.0 + 0.5);
        if (m > 0.5) fx = m - 1.0;
    }
    vec4 base = color;
    if (light_dir.w > 0.5) base *= texture(tex, v_uv);
    if (base.a < 0.05) discard;
    if (finish.w > 3.5) {   // Attach Glow: the spot a dragged part goes on, see-through, brightest at its outline
        float rim = 1.0 - max(dot(n, to_cam), 0.0);
        float keep = base.a * (0.45 + 0.75 * rim * rim);
        float th = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        if (keep < th) discard;
        out_color = vec4(min(base.rgb * (0.9 + 0.5 * rim) + vec3(0.12 * rim), vec3(1.0)), 1.0);
        return;
    }
    if (finish.w > 2.5) {   // a soft glow (underglow): the texture's alpha says how strong, drawn as a fine screen dither
        float th = fract(52.9829189 * fract(dot(gl_FragCoord.xy, vec2(0.06711056, 0.00583715))));
        if (base.a < th) discard;
        out_color = vec4(base.rgb * (0.75 + 0.35 * base.a), 1.0);
        return;
    }
    vec3 rgb = base.rgb * (0.35 + 0.75 * diffuse) + vec3(spec);
    if (finish.z > 0.5) {   // Enhanced light: sky/ground ambient, a soft fill, crisper highlight, faint sky sheen
        float up = n.y * 0.5 + 0.5;
        vec3 ambient = mix(vec3(0.24, 0.22, 0.20), vec3(0.40, 0.42, 0.46), up);
        vec3 fl = normalize(vec3(-l.x, 0.35, -l.z));
        float fill = max(dot(n, fl), 0.0) * 0.18;
        float shine = 1.0 - finish.y;   // rubber stays dull
        float fres = pow(1.0 - max(dot(n, to_cam), 0.0), 3.0) * shine;
        vec3 r0 = reflect(-to_cam, n);
        vec3 skyc = mix(vec3(0.30, 0.28, 0.26), vec3(0.85, 0.90, 0.98), smoothstep(-0.2, 0.6, r0.y));
        float spec2 = pow(max(dot(reflect(-l, n), to_cam), 0.0), 40.0) * 0.35 * shine + spec * 0.4;
#ifdef GH_LOOK3
        // look 3's clear coat brings its own sharp highlight and room reflection: the wide old lobe on paint
        // turned into a big white blob on dark colors under the shop's ceiling light
        if (surface.x > 0.5 && surface.x < 1.5) spec2 *= 0.25;
#endif
        rgb = base.rgb * (ambient + 0.72 * diffuse + fill) + vec3(spec2) + skyc * fres * 0.22;
    }
    float ndv = max(dot(n, to_cam), 0.0);
    if (fx > 4.5) {   // Enhanced finishes (paint round 2): 5 candy, 6 color-shift, 7 satin, 8 chrome, 9 brushed, 10 frost, 11 glow, 12 prism flake, 13 clear over patina
        vec3 r = reflect(-to_cam, n);
        float hh = clamp(r.y * 3.0, -1.0, 1.0);
        vec3 sky = mix(vec3(0.55, 0.62, 0.72), vec3(0.95, 0.97, 1.0), smoothstep(0.0, 1.0, hh));
        vec3 grd = mix(vec3(0.12, 0.1, 0.09), vec3(0.35, 0.3, 0.26), smoothstep(-1.0, 0.0, hh));
        vec3 env = hh > 0.0 ? sky : grd;
#ifdef GH_LOOK3
        env = look3_env(r, env, fx);  // look 3: the scene's own reflection map
#endif
        float sp = max(dot(reflect(-l, n), to_cam), 0.0);
        float fr = pow(1.0 - ndv, 3.0);
        int f = int(fx + 0.5);
        if (f == 5) {        // candy: a deep see-through color over a bright base, dark in the folds, wet gloss on top
            float mx = max(max(base.r, base.g), base.b);
            vec3 sat = clamp((base.rgb - mx) * 1.6 + mx, 0.0, 1.0);
            vec3 deepc = sat * sat * sat;
            float thick = pow(ndv, 1.4);
            vec3 body = mix(deepc * 0.25, sat * 1.25, thick) * (0.30 + 0.85 * diffuse);
            rgb = body + env * (0.04 + 0.6 * fr) + vec3(pow(sp, 90.0) * 1.5 + pow(sp, 16.0) * 0.10);
        } else if (f == 6) { // color-shift: face-on the color, edge-on a second color (here the hue turned a third)
            vec3 c2 = paint2_rgb(base.rgb);
            vec3 b = mix(base.rgb, c2, smoothstep(0.15, 0.85, 1.0 - ndv));
            rgb = b * (0.3 + 0.7 * diffuse) + env * b * 0.35 + vec3(pow(sp, 50.0) * 0.9) + env * fr * 0.15;
        } else if (f == 7) { // satin: soft wide sheen, no sharp highlight, between gloss and matte
            rgb = base.rgb * (0.4 + 0.55 * diffuse) + base.rgb * pow(sp, 6.0) * 0.25 + vec3(pow(sp, 6.0) * 0.08) + env * fr * 0.08;
        } else if (f == 8) { // chrome: a mirror, the color only tints it
            vec3 sky2 = mix(vec3(0.45, 0.52, 0.62), vec3(1.0), smoothstep(0.0, 0.6, hh));
            vec3 grd2 = mix(vec3(0.05, 0.045, 0.04), vec3(0.42, 0.38, 0.33), smoothstep(-0.9, 0.0, hh));
            vec3 e = hh > 0.0 ? sky2 : grd2;
            float horizon = exp(-abs(hh) * 18.0);
            rgb = e * mix(vec3(1.0), base.rgb, 0.35) * 1.05 + vec3(horizon * 0.25) + vec3(pow(sp, 120.0) * 1.5);
        } else if (f == 9) { // brushed metal: grain along the length, a stretched highlight
            float grain = env_noise(vec2(v_world.x * 0.08, v_world.y * 9.0 + v_world.z * 9.0)) * 0.18 - 0.09;
            float aniso = pow(max(1.0 - abs(dot(normalize(cross(n, vec3(1.0, 0.0, 0.0))), normalize(l + to_cam))), 0.0), 6.0);
            rgb = base.rgb * (0.35 + 0.55 * diffuse + grain) + env * base.rgb * 0.35 + vec3(aniso * 0.45);
        } else if (f == 10) { // frost: matte metallic, a fine sparkle without the gloss
            vec3 cell = floor(v_world * 9.0);
            float rn = fract(sin(dot(cell, vec3(127.1, 311.7, 74.7))) * 43758.5453);
            float spark = step(0.93, rn) * pow(max(dot(n, normalize(l + to_cam)), 0.0), 3.0) * 0.6;
            float lum = dot(base.rgb, vec3(0.3, 0.59, 0.11));
            rgb = mix(base.rgb, vec3(lum), 0.15) * (0.45 + 0.4 * diffuse) + mix(base.rgb, vec3(1.0), 0.5) * spark;
        } else if (f == 11) { // glow: lit from inside, as if after dark
            rgb = base.rgb * (0.85 + 0.25 * diffuse) + base.rgb * 0.35 * (1.0 - fr);
        } else if (f == 12) { // prism flake: tiny flakes that each throw a rainbow color
            vec3 cell = floor(v_world * 3.2);
            vec3 rnd = fract(sin(vec3(dot(cell, vec3(127.1, 311.7, 74.7)), dot(cell, vec3(269.5, 183.3, 246.1)),
                                      dot(cell, vec3(113.5, 271.9, 124.6)))) * 43758.5453) * 2.0 - 1.0;
            vec3 fn = normalize(n + rnd * 0.5);
            float fl = pow(max(dot(reflect(-l, fn), to_cam), 0.0), 18.0);
            float hue = fract(dot(rnd, vec3(0.37, 0.29, 0.51)) + dot(n, to_cam) * 0.7);
            vec3 rainbow = clamp(abs(fract(hue + vec3(0.0, 0.333, 0.667)) * 6.0 - 3.0) - 1.0, 0.0, 1.0);
            rgb = base.rgb * (0.3 + 0.6 * diffuse) + rainbow * fl * 1.6 + vec3(pow(sp, 60.0) * 0.8) + env * fr * 0.15;
        } else {              // clear over patina: the worn paint kept under a wet gloss coat
            rgb = base.rgb * (0.22 + 0.62 * diffuse) + env * (0.22 + 0.55 * fr) + vec3(pow(sp, 70.0) * 1.4 + pow(sp, 12.0) * 0.15);
        }

    } else if (fx > 3.5) {          // metalflake: big chopper flakes, each catching the light on its own, over a deep gloss
        vec3 cell = floor(v_world * 2.6);
        vec3 rnd = fract(sin(vec3(dot(cell, vec3(127.1, 311.7, 74.7)), dot(cell, vec3(269.5, 183.3, 246.1)),
                                  dot(cell, vec3(113.5, 271.9, 124.6)))) * 43758.5453) * 2.0 - 1.0;
        vec3 fn = normalize(n + rnd * 0.55);
        float flake = pow(max(dot(reflect(-l, fn), to_cam), 0.0), 40.0) * 0.85;
        float gloss = pow(max(dot(reflect(-l, n), to_cam), 0.0), 60.0) * 0.9;
        vec3 deep = base.rgb * (0.28 + 0.62 * diffuse);
        rgb = deep + mix(base.rgb, vec3(1.0), 0.3) * flake + vec3(gloss, gloss, gloss);
    } else if (fx > 2.5) {          // matte: almost no shading, darker and greyer, no highlight
        float lum = dot(base.rgb, vec3(0.3, 0.59, 0.11));
        rgb = mix(base.rgb, vec3(lum, lum, lum), 0.3) * (0.5 + 0.18 * diffuse);
    } else if (fx > 1.5) {   // pearl: keeps its color, the hue drifts at glancing angles, soft glow
        float edge = pow(1.0 - ndv, 1.5);
        vec3 shifted = base.gbr * 0.85 + base.rgb * 0.15 + 0.08;
        vec3 b = mix(base.rgb, shifted, edge * 0.45);
        float soft = pow(max(dot(reflect(-l, n), to_cam), 0.0), 10.0) * 0.18;
        float s = pow(max(dot(reflect(-l, n), to_cam), 0.0), 60.0) * 0.45;
        rgb = b * (0.38 + 0.72 * diffuse) + b * soft + vec3(s, s, s);
    } else if (fx > 0.5) {   // metallic: shiny like chrome paint, a sky and horizon reflection and a broad highlight
        vec3 r = reflect(-to_cam, n);
        float h = clamp(r.y * 3.0, -1.0, 1.0);
        vec3 sky = mix(vec3(0.55, 0.62, 0.72), vec3(0.95, 0.97, 1.0), smoothstep(0.0, 1.0, h));
        vec3 ground = mix(vec3(0.12, 0.1, 0.09), vec3(0.35, 0.3, 0.26), smoothstep(-1.0, 0.0, h));
        vec3 env = h > 0.0 ? sky : ground;
#ifdef GH_LOOK3
        env = look3_env(r, env, fx);  // look 3: the scene's own reflection map
#endif
        float broad = pow(max(dot(reflect(-l, n), to_cam), 0.0), 12.0) * 0.5;
        float s = pow(max(dot(reflect(-l, n), to_cam), 0.0), 50.0) * 1.2;
        rgb = base.rgb * (0.2 + 0.6 * diffuse) + env * base.rgb * 0.75 + env * 0.12 + vec3(broad + s, broad + s, broad + s);
    }
    if (env_counts.z > 0.5) {
        float sh = 1.0;
        float roof = 0.0;
        if (finish.w > 0.5 && finish.w < 1.5 && n.y > 0.6) {
            for (int i = 0; i < int(env_counts.x); ++i) {
                if (abs(v_world.y - shadow_b[i].x) > 40.0) continue;
                vec2 p = v_world.xz - shadow[i].xy;
                float c = cos(shadow_b[i].y), s = sin(shadow_b[i].y);
                p = vec2(c * p.x + s * p.y, -s * p.x + c * p.y);
                vec2 q = abs(p) - shadow[i].zw;
                float d = length(max(q, vec2(0.0))) + min(max(q.x, q.y), 0.0);
                float cov = 1.0 - smoothstep(-shadow_b[i].w * 0.4, shadow_b[i].w, d);
                sh *= 1.0 - abs(shadow_b[i].z) * cov;
                if (shadow_b[i].z < 0.0) roof = max(roof, cov);  // a roof (negative strength): no snow or rain under it
            }
        }
        if (env_counts.w > 0.0 && finish.w > 0.5 && finish.w < 1.5 && n.y > 0.6) {  // patchy snow on the ground, thin in the tire tracks
            float nz = env_noise(v_world.xz / 90.0) * 0.65 + env_noise(v_world.xz / 23.0) * 0.35;
            float m = smoothstep(0.50, 0.68, nz + (env_counts.w - 0.5) * 0.6) * min(1.0, env_counts.w * 1.2) * (1.0 - roof);
            rgb = mix(rgb, vec3(0.86, 0.88, 0.92) * (0.62 + 0.45 * diffuse), m);
        }
        if (env_counts.w < 0.0 && finish.w > 0.5 && finish.w < 1.5 && n.y > 0.6) {  // weather days: wet ground, puddles
            float wet = -env_counts.w * (1.0 - roof);
            float nz = env_noise(v_world.xz / 120.0) * 0.55 + env_noise(v_world.xz / 26.0) * 0.45;
            float pud = smoothstep(0.67, 0.72, nz) * wet;
            float graze = pow(1.0 - max(dot(n, to_cam), 0.0), 2.0);
            rgb *= 1.0 - 0.3 * wet;
            rgb += vec3(0.5, 0.53, 0.58) * (graze * 0.12 * wet);
            vec3 refl = mix(vec3(0.30, 0.32, 0.35), vec3(0.66, 0.69, 0.74), graze);
            rgb = mix(rgb, rgb * 0.4 + refl * 0.5, pud);
        }
        rgb = rgb * env_sun.rgb * sh;
        for (int i = 0; i < int(env_counts.y); ++i) {
            float d = length(v_world.xz - lamp[i].xz);
            float g = clamp(1.0 - d / lamp[i].w, 0.0, 1.0);
            rgb += base.rgb * env_lamp.rgb * (g * g * env_lamp.w);
        }

        if (finish.w > 1.5) {  // a bulb: as the light falls it shines in its own color
            float night = clamp(1.0 - dot(env_sun.rgb, vec3(0.333)) * 1.25, 0.0, 1.0);
            rgb = mix(rgb, min(base.rgb, vec3(1.0)), clamp(0.25 + night * 1.5, 0.0, 1.0));
        }
    }
#ifdef GH_LOOK3
    look3_finish(rgb, base, n, to_cam, l, ndv, fx);  // look 3 (look3.frag): shadows, reflections, glass
#else
    out_color = vec4(rgb, 1.0);
#endif
}
