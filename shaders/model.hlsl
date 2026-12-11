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
};

float4 PSMain(VsOut i) : SV_Target0 {
    float3 n = normalize(i.normal);
    float3 to_cam = normalize(camera_pos.xyz - i.world);
    if (dot(n, to_cam) < 0.0) n = -n;  // double-sided: light the side facing the camera
    float3 l = normalize(light_dir.xyz);
    float diffuse = max(dot(n, l), 0.0);
    float spec = pow(max(dot(reflect(-l, n), to_cam), 0.0), 24.0) * 0.25;
    float4 base = color;
    if (light_dir.w > 0.5) base *= tex.Sample(tex_sampler, i.uv);
    if (base.a < 0.05) discard;
    float3 rgb = base.rgb * (0.35 + 0.75 * diffuse) + float3(spec, spec, spec);
    return float4(rgb, 1.0);
}
