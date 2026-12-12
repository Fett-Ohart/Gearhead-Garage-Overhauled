// The same car and scene shaders as model.vert / model.frag, in HLSL for Direct3D 12 (Windows without Vulkan).
// Compiled when the game starts with D3DCompile (d3dcompiler_47.dll, part of Windows) to DXBC shader model 5.1.
// SDL GPU's D3D12 slots: vertex uniforms b0 space1; fragment textures/samplers t0/s0 space2, uniforms b0 space3;
// vertex inputs are TEXCOORD<location>. Matrices are column-major like GLSL, so mul(M, v) == M * v.

cbuffer Matrices : register(b0, space1) {
    column_major float4x4 view_proj;
    column_major float4x4 model;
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
};

VsOut VSMain(VsIn i) {
    VsOut o;
    float4 world = mul(model, float4(i.pos, 1.0));
    o.world = world.xyz;
    o.normal = mul((float3x3)model, i.normal);
    o.uv = i.uv;
    o.pos = mul(view_proj, world);
    return o;
}

Texture2D<float4> tex : register(t0, space2);
SamplerState tex_sampler : register(s0, space2);

cbuffer Material : register(b0, space3) {
    float4 color;       // base colour (multiplies the texture)
    float4 light_dir;   // xyz: direction the light shines from; w: 1 = use texture
    float4 camera_pos;  // xyz: camera position, for a small highlight
    float4 finish;      // x: paint finish of a painted panel (0 the original's, 1 metallic, 2 pearl, 3 matte, 4 metalflake); y: 1 = rubber (no highlight); z: 1 = Enhanced light
};

float4 PSMain(VsOut i) : SV_Target0 {
    float3 n = normalize(i.normal);
    float3 to_cam = normalize(camera_pos.xyz - i.world);
    if (dot(n, to_cam) < 0.0) n = -n;  // double-sided: light the side facing the camera
    float3 l = normalize(light_dir.xyz);
    float diffuse = max(dot(n, l), 0.0);
    float spec = pow(max(dot(reflect(-l, n), to_cam), 0.0), 24.0) * 0.25 * (1.0 - finish.y);
    float4 base = color;
    if (light_dir.w > 0.5) base *= tex.Sample(tex_sampler, i.uv);
    if (base.a < 0.05) discard;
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
    if (finish.x > 3.5) {          // metalflake: big chopper flakes, each catching the light on its own, over a deep gloss
        float3 cell = floor(i.world * 2.6);
        float3 rnd = frac(sin(float3(dot(cell, float3(127.1, 311.7, 74.7)), dot(cell, float3(269.5, 183.3, 246.1)),
                                     dot(cell, float3(113.5, 271.9, 124.6)))) * 43758.5453) * 2.0 - 1.0;
        float3 fn = normalize(n + rnd * 0.55);
        float flake = pow(max(dot(reflect(-l, fn), to_cam), 0.0), 40.0) * 0.85;
        float gloss = pow(max(dot(reflect(-l, n), to_cam), 0.0), 60.0) * 0.9;
        float3 deep = base.rgb * (0.28 + 0.62 * diffuse);
        rgb = deep + lerp(base.rgb, float3(1.0, 1.0, 1.0), 0.3) * flake + float3(gloss, gloss, gloss);
    } else if (finish.x > 2.5) {          // matte: almost no shading, darker and greyer, no highlight
        float lum = dot(base.rgb, float3(0.3, 0.59, 0.11));
        rgb = lerp(base.rgb, float3(lum, lum, lum), 0.3) * (0.5 + 0.18 * diffuse);
    } else if (finish.x > 1.5) {   // pearl: keeps its colour, the hue drifts at glancing angles, soft glow
        float edge = pow(1.0 - ndv, 1.5);
        float3 shifted = base.gbr * 0.85 + base.rgb * 0.15 + 0.08;
        float3 b = lerp(base.rgb, shifted, edge * 0.45);
        float soft = pow(max(dot(reflect(-l, n), to_cam), 0.0), 10.0) * 0.18;
        float s = pow(max(dot(reflect(-l, n), to_cam), 0.0), 60.0) * 0.45;
        rgb = b * (0.38 + 0.72 * diffuse) + b * soft + float3(s, s, s);
    } else if (finish.x > 0.5) {   // metallic: shiny like chrome paint, a sky and horizon reflection and a broad highlight
        float3 r = reflect(-to_cam, n);
        float h = clamp(r.y * 3.0, -1.0, 1.0);
        float3 sky = lerp(float3(0.55, 0.62, 0.72), float3(0.95, 0.97, 1.0), smoothstep(0.0, 1.0, h));
        float3 ground = lerp(float3(0.12, 0.1, 0.09), float3(0.35, 0.3, 0.26), smoothstep(-1.0, 0.0, h));
        float3 env = h > 0.0 ? sky : ground;
        float broad = pow(max(dot(reflect(-l, n), to_cam), 0.0), 12.0) * 0.5;
        float s = pow(max(dot(reflect(-l, n), to_cam), 0.0), 50.0) * 1.2;
        rgb = base.rgb * (0.2 + 0.6 * diffuse) + env * base.rgb * 0.75 + env * 0.12 + float3(broad + s, broad + s, broad + s);
    }
    return float4(rgb, 1.0);
}
