#include "render3d.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include <vector>

#include "material.h"
#include "shaders/look3.frag.h"
#include "shaders/model.frag.h"
#include "shaders/model.hlsl.h"
#include "shaders/model.vert.h"
#include "shaders/post.frag.h"
#include "shaders/post.vert.h"
#include "shaders/shadow.frag.h"
#ifdef _WIN32
#include "shaders/look3.frag.hlsl.h"
#include "shaders/model.vert.hlsl.h"
#include "shaders/post.frag.hlsl.h"
#include "shaders/post.vert.hlsl.h"
#include "shaders/shadow.frag.hlsl.h"
#endif

#ifdef _WIN32
#include <d3dcompiler.h>
#endif

namespace gh {

#ifdef _WIN32
namespace {
// Direct3D 12 takes DXBC shader model 5.1. d3dcompiler_47.dll comes with Windows (8.1 and newer), so it is
// loaded when needed rather than shipped; Wine has its own.
using D3DCompileFn = HRESULT(WINAPI*)(LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*, LPCSTR, LPCSTR,
                                      UINT, UINT, ID3DBlob**, ID3DBlob**);
bool compile_hlsl(const char* entry, const char* target, std::vector<uint8_t>& out, std::string& err,
                  const char* src = model_hlsl, size_t src_len = sizeof model_hlsl - 1, const char* name = "model.hlsl") {
    static SDL_SharedObject* lib = SDL_LoadObject("d3dcompiler_47.dll");
    if (!lib) { err = "d3dcompiler_47.dll not found"; return false; }
    auto compile = reinterpret_cast<D3DCompileFn>(SDL_LoadFunction(lib, "D3DCompile"));
    if (!compile) { err = "D3DCompile not found in d3dcompiler_47.dll"; return false; }
    ID3DBlob* code = nullptr;
    ID3DBlob* msgs = nullptr;
    HRESULT hr = compile(src, src_len, name, nullptr, nullptr, entry, target,
                         D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &msgs);
    if (FAILED(hr) || !code) {
        err = std::string("HLSL ") + entry + ": " +
              (msgs ? std::string(static_cast<const char*>(msgs->GetBufferPointer()), msgs->GetBufferSize()) : "failed");
        if (msgs) msgs->Release();
        if (code) code->Release();
        return false;
    }
    const auto* p = static_cast<const uint8_t*>(code->GetBufferPointer());
    out.assign(p, p + code->GetBufferSize());
    code->Release();
    if (msgs) msgs->Release();
    return true;
}
}  // namespace
#endif

class GpuModel {
public:
    GpuModel(SDL_GPUDevice* d) : dev(d) {}
    ~GpuModel() {
        if (vbuf) SDL_ReleaseGPUBuffer(dev, vbuf);
        for (auto* t : textures)
            if (t) SDL_ReleaseGPUTexture(dev, t);
    }
    SDL_GPUDevice* dev;
    SDL_GPUBuffer* vbuf = nullptr;
    std::vector<SDL_GPUTexture*> textures;
    std::vector<DrawPart> parts;
    // look 3: each part's material (src/material.h) and middle (glass is drawn far to near), the model's bounds
    std::vector<uint8_t> material;
    std::vector<float> depth_push;  // per part: +1 the base shell steps back, -1 glass forward (no flicker where they meet)
    std::vector<Vec3> middle;
    Vec3 min{0, 0, 0}, max{0, 0, 0};
    float radius = 0;
    bool vehicle = false;  // has player paint
};

namespace {

bool g_enhanced3d = false;
bool g_look3 = false;  // look 3 pipelines made (Renderer3D::init_look3)
constexpr float kDepthPush = 0.000015f;  // NDC depth a pushed part moves (x w)
struct VertUniforms { float view_proj[16]; float model[16]; float deform[8] = {0, 0, 0, 0, 1, 1, 0, 0}; float clip[4] = {0, 0, 0, 1}; float misc[4] = {0, 0, 0, 0}; };  // misc.x: depth push (flicker fix)  // deform: stance.h TyreDeform; clip: world plane, kept where dot(xyz, p) + w >= 0
struct FragUniforms { float color[4]; float light_dir[4]; float camera_pos[4]; float finish[4]; };
struct EnvUniforms { float shadow[16][4]; float shadow_b[16][4]; float lamp[8][4]; float counts[4]; float sun[4]; float lamp_color[4]; };

SDL_GPUTexture* make_texture(SDL_GPUDevice* dev, int w, int h, const uint8_t* rgba) {
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D;
    ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_SAMPLER;
    ti.width = Uint32(w);
    ti.height = Uint32(h);
    ti.layer_count_or_depth = 1;
    ti.num_levels = 1;
    SDL_GPUTexture* t = SDL_CreateGPUTexture(dev, &ti);
    if (!t) return nullptr;
    SDL_GPUTransferBufferCreateInfo tbi{};
    tbi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tbi.size = Uint32(w * h * 4);
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev, &tbi);
    void* map = tb ? SDL_MapGPUTransferBuffer(dev, tb, false) : nullptr;
    if (!map) {  // out of graphics memory: no texture rather than a crash
        if (tb) SDL_ReleaseGPUTransferBuffer(dev, tb);
        SDL_ReleaseGPUTexture(dev, t);
        return nullptr;
    }
    std::memcpy(map, rgba, size_t(w) * h * 4);
    SDL_UnmapGPUTransferBuffer(dev, tb);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTextureTransferInfo src{};
    src.transfer_buffer = tb;
    SDL_GPUTextureRegion dst{};
    dst.texture = t; dst.w = Uint32(w); dst.h = Uint32(h); dst.d = 1;
    SDL_UploadToGPUTexture(cp, &src, &dst, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(dev, tb);
    return t;
}

}  // namespace

void set_enhanced_3d(bool on) { g_enhanced3d = on; }
bool enhanced_3d() { return g_enhanced3d; }
bool look3_active() { return g_enhanced3d && g_look3 && !std::getenv("GH_NO_LOOK3"); }

Renderer3D::Renderer3D(SDL_Renderer* r2d) : r2d_(r2d) {
    dev_ = SDL_GetGPURendererDevice(r2d);
    if (!dev_) { error_ = "no GPU device (3D needs the Vulkan or Direct3D 12 renderer)"; return; }
    if (const char* c = std::getenv("GH_TEST_CLIP")) {  // test switch: a cutaway plane "a,b,c,d" on the cars
        float v[4] = {0, 0, 0, 1};
        if (std::sscanf(c, "%f,%f,%f,%f", &v[0], &v[1], &v[2], &v[3]) == 4) { set_clip(true, v[0], v[1], v[2], v[3]); clip_test_ = true; }
    }
    const SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(dev_);

    SDL_GPUShaderCreateInfo vs{};
    vs.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    vs.num_uniform_buffers = 1;
    SDL_GPUShaderCreateInfo fs = vs;
    fs.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    fs.num_samplers = 2;  // the texture, and the finish per panel (F3)
    fs.num_uniform_buffers = 2;
    std::vector<uint8_t> vs_dxbc, fs_dxbc;  // must outlive SDL_CreateGPUShader
    if (formats & SDL_GPU_SHADERFORMAT_SPIRV) {
        vs.code = model_vert_spv_bytes();
        vs.code_size = model_vert_spv_size();
        fs.code = model_frag_spv_bytes();
        fs.code_size = model_frag_spv_size();
        vs.entrypoint = fs.entrypoint = "main";
        vs.format = fs.format = SDL_GPU_SHADERFORMAT_SPIRV;
    } else if (formats & SDL_GPU_SHADERFORMAT_DXBC) {
#ifdef _WIN32
        if (!compile_hlsl("VSMain", "vs_5_1", vs_dxbc, error_) || !compile_hlsl("PSMain", "ps_5_1", fs_dxbc, error_)) return;
        vs.code = vs_dxbc.data();
        vs.code_size = vs_dxbc.size();
        fs.code = fs_dxbc.data();
        fs.code_size = fs_dxbc.size();
        vs.entrypoint = "VSMain";
        fs.entrypoint = "PSMain";
        vs.format = fs.format = SDL_GPU_SHADERFORMAT_DXBC;
        SDL_Log("3D: Direct3D 12 shaders compiled (%zu + %zu bytes)", vs_dxbc.size(), fs_dxbc.size());
#else
        error_ = "Direct3D shaders are only built on Windows";
        return;
#endif
    } else {
        error_ = "the GPU driver takes neither SPIR-V nor DXBC shaders";
        return;
    }
    SDL_GPUShader* v = SDL_CreateGPUShader(dev_, &vs);
    SDL_GPUShader* f = SDL_CreateGPUShader(dev_, &fs);
    if (!v || !f) { error_ = std::string("shaders: ") + SDL_GetError(); return; }

    SDL_GPUVertexBufferDescription vb{};
    vb.slot = 0;
    vb.pitch = sizeof(Vertex);
    vb.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
    SDL_GPUVertexAttribute attrs[3] = {
        {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, pos)},
        {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, normal)},
        {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex, uv)},
    };
    SDL_GPUColorTargetDescription ct{};
    ct.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    SDL_GPUGraphicsPipelineCreateInfo pi{};
    pi.vertex_shader = v;
    pi.fragment_shader = f;
    pi.vertex_input_state.vertex_buffer_descriptions = &vb;
    pi.vertex_input_state.num_vertex_buffers = 1;
    pi.vertex_input_state.vertex_attributes = attrs;
    pi.vertex_input_state.num_vertex_attributes = 3;
    pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
    pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;  // the original's models are double-sided
    pi.depth_stencil_state.enable_depth_test = true;
    pi.depth_stencil_state.enable_depth_write = true;
    pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    pi.target_info.color_target_descriptions = &ct;
    pi.target_info.num_color_targets = 1;
    pi.target_info.has_depth_stencil_target = true;
    pi.target_info.depth_stencil_format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
    pipe_ = SDL_CreateGPUGraphicsPipeline(dev_, &pi);
    SDL_ReleaseGPUShader(dev_, v);
    SDL_ReleaseGPUShader(dev_, f);
    if (!pipe_) { error_ = std::string("pipeline: ") + SDL_GetError(); return; }

    SDL_GPUSamplerCreateInfo si{};
    si.min_filter = SDL_GPU_FILTER_LINEAR;
    si.mag_filter = SDL_GPU_FILTER_LINEAR;
    si.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    si.address_mode_u = si.address_mode_v = si.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_REPEAT;
    sampler_ = SDL_CreateGPUSampler(dev_, &si);
    const uint8_t white[4] = {255, 255, 255, 255};
    white_ = make_texture(dev_, 1, 1, white);
    si.min_filter = si.mag_filter = SDL_GPU_FILTER_NEAREST;  // finish ids are read exactly, never blended
    si.address_mode_u = si.address_mode_v = si.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    nearest_ = SDL_CreateGPUSampler(dev_, &si);
    const uint8_t none[4] = {0, 0, 0, 0};
    no_finish_ = make_texture(dev_, 1, 1, none);
    ok_ = sampler_ && white_ && nearest_ && no_finish_;
    if (!ok_) error_ = std::string("sampler: ") + SDL_GetError();
    if (ok_) {
        look3_ok_ = init_look3();
        g_look3 = look3_ok_;
        SDL_Log("3D: look 3 %s (MSAA %dx)", look3_ok_ ? "ready" : "unavailable, using the earlier Enhanced light", l3_samples_);
        if (!look3_ok_) release_look3();
    }
}

Renderer3D::~Renderer3D() { release(); }

void Renderer3D::release() {
    if (!dev_) return;
    SDL_WaitForGPUIdle(dev_);
    for (auto& t : targets_) {
        if (t.color) SDL_DestroyTexture(t.color);
        if (t.depth) SDL_ReleaseGPUTexture(dev_, t.depth);
        if (t.big) SDL_ReleaseGPUTexture(dev_, t.big);
        for (SDL_GPUTexture* x : {t.hdr_ms, t.hdr, t.depth3, t.bl[0], t.bl[1], t.bl[2], t.bl[3]})
            if (x) SDL_ReleaseGPUTexture(dev_, x);
        t = Target{};
    }
    release_look3();
    if (white_) SDL_ReleaseGPUTexture(dev_, white_);
    if (no_finish_) SDL_ReleaseGPUTexture(dev_, no_finish_);
    if (sampler_) SDL_ReleaseGPUSampler(dev_, sampler_);
    if (nearest_) SDL_ReleaseGPUSampler(dev_, nearest_);
    no_finish_ = nullptr; nearest_ = nullptr;
    if (pipe_) SDL_ReleaseGPUGraphicsPipeline(dev_, pipe_);
    white_ = nullptr; sampler_ = nullptr; pipe_ = nullptr;
    dev_ = nullptr;
    ok_ = false;
}

std::shared_ptr<SDL_GPUTexture> Renderer3D::upload_texture(const Image& img) {
    if (!ok_ || img.rgba.empty()) return nullptr;
    SDL_GPUTexture* t = make_texture(dev_, img.width, img.height, img.rgba.data());
    if (!t) return nullptr;
    SDL_GPUDevice* dev = dev_;
    return std::shared_ptr<SDL_GPUTexture>(t, [dev](SDL_GPUTexture* p) { SDL_ReleaseGPUTexture(dev, p); });
}

std::shared_ptr<GpuModel> Renderer3D::upload(const Model& m) {
    if (!ok_) return nullptr;
    auto g = std::make_shared<GpuModel>(dev_);
    g->parts = m.parts;
    Uint32 bytes = Uint32(m.vertices.size() * sizeof(Vertex));
    SDL_GPUBufferCreateInfo bi{};
    bi.usage = SDL_GPU_BUFFERUSAGE_VERTEX;
    bi.size = bytes;
    g->vbuf = SDL_CreateGPUBuffer(dev_, &bi);
    SDL_GPUTransferBufferCreateInfo tbi{};
    tbi.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
    tbi.size = bytes;
    SDL_GPUTransferBuffer* tb = SDL_CreateGPUTransferBuffer(dev_, &tbi);
    if (!g->vbuf || !tb) { error_ = SDL_GetError(); return nullptr; }
    std::memcpy(SDL_MapGPUTransferBuffer(dev_, tb, false), m.vertices.data(), bytes);
    SDL_UnmapGPUTransferBuffer(dev_, tb);
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev_);
    SDL_GPUCopyPass* cp = SDL_BeginGPUCopyPass(cmd);
    SDL_GPUTransferBufferLocation src{tb, 0};
    SDL_GPUBufferRegion dst{g->vbuf, 0, bytes};
    SDL_UploadToGPUBuffer(cp, &src, &dst, false);
    SDL_EndGPUCopyPass(cp);
    SDL_SubmitGPUCommandBuffer(cmd);
    SDL_ReleaseGPUTransferBuffer(dev_, tb);
    for (const auto& img : m.textures)
        g->textures.push_back(img.rgba.empty() ? nullptr : make_texture(dev_, img.width, img.height, img.rgba.data()));
    // look 3 materials: vehicles (models with player paint) get tags or guesses; scenes, people and props stay plain
    // unless their file tags a part
    const bool vehicle = std::any_of(m.parts.begin(), m.parts.end(), [](const DrawPart& p) { return p.paint; });
    g->vehicle = vehicle;
    g->min = m.min; g->max = m.max;
    if (g->min.x > g->max.x) g->min = g->max = Vec3{0, 0, 0};
    g->radius = length(g->max - g->min) * 0.5f;
    for (const auto& p : m.parts) {
        Material mt = vehicle ? part_material(p) : p.material_tag >= 0 && p.material_tag < kMaterialKinds ? Material(p.material_tag)
                                                 : p.glow ? Material::glow : Material::plain;
        g->material.push_back(uint8_t(mt));
        // two faces in one place flicker: a vehicle's base shell steps back a hair, its glass forward
        float push = 0;
        if (vehicle && !std::getenv("GH_NO_DEPTH_PUSH")) {
            if (p.node == "$0Body" || p.node == "$Shell" || p.node == "$0Shell") push = 1;
            else if (mt == Material::glass) push = -1;
        }
        g->depth_push.push_back(push);
        Vec3 c{0, 0, 0};
        for (uint32_t i = 0; i < p.count; ++i) {
            const auto& v = m.vertices[p.first + i];
            c = c + Vec3{v.pos[0], v.pos[1], v.pos[2]};
        }
        g->middle.push_back(p.count ? c * (1.0f / float(p.count)) : c);
    }
    return g;
}

bool Renderer3D::make_targets(int w, int h, int ss) {
    Target& t = targets_[cur_];
    if (t.color && w == t.w && h == t.h && ss == t.ss) return true;
    if (t.color && (w != t.w || h != t.h)) { SDL_DestroyTexture(t.color); t.color = nullptr; }
    if (t.depth) SDL_ReleaseGPUTexture(dev_, t.depth);
    if (t.big) SDL_ReleaseGPUTexture(dev_, t.big);
    t.depth = t.big = nullptr;
    if (!t.color) t.color = SDL_CreateTexture(r2d_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, w, h);
    SDL_GPUTextureCreateInfo ti{};
    ti.type = SDL_GPU_TEXTURETYPE_2D;
    ti.format = SDL_GPU_TEXTUREFORMAT_D16_UNORM;
    ti.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    ti.width = Uint32(w * ss);
    ti.height = Uint32(h * ss);
    ti.layer_count_or_depth = 1;
    ti.num_levels = 1;
    t.depth = SDL_CreateGPUTexture(dev_, &ti);
    if (ss > 1) {
        ti.format = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
        ti.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
        t.big = SDL_CreateGPUTexture(dev_, &ti);
    }
    t.w = w;
    t.h = h;
    t.ss = ss;
    if (!t.color || !t.depth || (ss > 1 && !t.big)) { error_ = SDL_GetError(); t.w = t.h = t.ss = 0; return false; }  // tried again next frame
    SDL_SetTextureScaleMode(t.color, SDL_SCALEMODE_LINEAR);
    return true;
}

SDL_Texture* Renderer3D::draw(int w, int h, const Camera& cam, const std::vector<Item>& items, const float clear[4],
                              SDL_Texture* sky, float sky_frac, int target_index) {
    cur_ = target_index == 1 ? 1 : 0;
    if (look3_active() && ok_ && w >= 1 && h >= 1) {
        if (!targets_[cur_].color || targets_[cur_].w != w || targets_[cur_].h != h) {
            if (targets_[cur_].color) SDL_DestroyTexture(targets_[cur_].color);
            targets_[cur_].color = SDL_CreateTexture(r2d_, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, w, h);
            if (!targets_[cur_].color) { error_ = SDL_GetError(); return nullptr; }
            SDL_SetTextureScaleMode(targets_[cur_].color, SDL_SCALEMODE_LINEAR);
            targets_[cur_].w = w;
            targets_[cur_].h = h;
            targets_[cur_].ss = 0;  // the classic targets (depth, big) are remade if ever drawn again
        }
        auto* out3 = static_cast<SDL_GPUTexture*>(
            SDL_GetPointerProperty(SDL_GetTextureProperties(targets_[cur_].color), SDL_PROP_TEXTURE_GPU_TEXTURE_POINTER, nullptr));
        auto* sky3 = sky ? static_cast<SDL_GPUTexture*>(
            SDL_GetPointerProperty(SDL_GetTextureProperties(sky), SDL_PROP_TEXTURE_GPU_TEXTURE_POINTER, nullptr)) : nullptr;
        if (sky && sky_override_) sky3 = sky_override_;
        if (out3) return draw_look3(w, h, cam, items, clear, sky3, sky_frac, out3);
    }
    // Enhanced smooth edges: draw at twice the size, then a linear blit halves it (each pixel = 4 samples).
    const int ss = g_enhanced3d && w * 2 <= 8192 && h * 2 <= 8192 ? 2 : 1;
    if (!ok_ || w < 1 || h < 1 || !make_targets(w, h, ss)) return nullptr;
    auto* out_tex = static_cast<SDL_GPUTexture*>(
        SDL_GetPointerProperty(SDL_GetTextureProperties(targets_[cur_].color), SDL_PROP_TEXTURE_GPU_TEXTURE_POINTER, nullptr));
    if (!out_tex) { error_ = "render target has no GPU texture"; return nullptr; }
    SDL_GPUTexture* target = ss > 1 ? targets_[cur_].big : out_tex;
    const int fw = w * ss, fh = h * ss;  // size of the drawn frame

    Vec3 eye = cam.eye();
    float near_z = std::max(1.0f, cam.distance * 0.02f), far_z = cam.distance * 20 + 40000;  // scenes reach far past the car
    if (cam.ortho > 0) { near_z = std::max(1.0f, cam.distance - 3000); far_z = cam.distance + 3000; }  // a short depth range keeps it sharp
    const Mat4 proj = cam.ortho > 0 ? orthographic(cam.ortho * float(w) / float(h), cam.ortho, near_z, far_z)
                                    : perspective(cam.fov_y, float(w) / float(h), near_z, far_z);
    Mat4 vp = proj * look_at(eye, cam.target, {0, 1, 0});

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev_);
    SDL_FColor bg{clear[0], clear[1], clear[2], clear[3]};
    auto* sky_tex = sky ? static_cast<SDL_GPUTexture*>(
        SDL_GetPointerProperty(SDL_GetTextureProperties(sky), SDL_PROP_TEXTURE_GPU_TEXTURE_POINTER, nullptr)) : nullptr;
    int sky_w = sky ? sky->w : 0, sky_h = sky ? sky->h : 0;
    if (sky && sky_override_) { sky_tex = sky_override_; sky_w = sky_w_; sky_h = sky_h_; }
    if (sky_tex) {
        // Same command buffer as the 3D pass, so the sky is always underneath it.
        SDL_GPUBlitInfo bi{};
        bi.source.texture = sky_tex;
        bi.source.w = Uint32(sky_w);
        bi.source.h = Uint32(sky_h);
        bi.destination.texture = target;
        bi.destination.w = Uint32(fw);
        bi.destination.h = Uint32(std::clamp(int(std::lround(fh * sky_frac)), 1, fh));
        bi.load_op = SDL_GPU_LOADOP_CLEAR;
        bi.clear_color = bg;
        bi.filter = SDL_GPU_FILTER_LINEAR;
        SDL_BlitGPUTexture(cmd, &bi);
    }
    SDL_GPUColorTargetInfo ct{};
    ct.texture = target;
    ct.clear_color = bg;
    ct.load_op = sky_tex ? SDL_GPU_LOADOP_LOAD : SDL_GPU_LOADOP_CLEAR;
    ct.store_op = SDL_GPU_STOREOP_STORE;
    SDL_GPUDepthStencilTargetInfo dt{};
    dt.texture = targets_[cur_].depth;
    dt.clear_depth = 1;
    dt.load_op = SDL_GPU_LOADOP_CLEAR;
    dt.store_op = SDL_GPU_STOREOP_DONT_CARE;
    dt.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
    dt.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
    SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &ct, 1, &dt);
    SDL_BindGPUGraphicsPipeline(pass, pipe_);

    Vec3 light = normalize({0.4f, 0.9f, 0.5f});
    {
        EnvUniforms eu{};
        if (env_.on) {
            int ns = std::min(int(env_.shadows.size()), Env::kShadows), nl = std::min(int(env_.lamps.size()), Env::kLamps);
            for (int i = 0; i < ns; ++i) {
                const auto& sh = env_.shadows[size_t(i)];
                eu.shadow[i][0] = sh.x; eu.shadow[i][1] = sh.z; eu.shadow[i][2] = sh.half_x; eu.shadow[i][3] = sh.half_z;
                eu.shadow_b[i][0] = sh.ground; eu.shadow_b[i][1] = sh.turn; eu.shadow_b[i][2] = sh.strength; eu.shadow_b[i][3] = sh.soft;
            }
            for (int i = 0; i < nl; ++i) {
                const auto& l = env_.lamps[size_t(i)];
                eu.lamp[i][0] = l.x; eu.lamp[i][1] = l.y; eu.lamp[i][2] = l.z; eu.lamp[i][3] = l.reach;
            }
            eu.counts[0] = float(ns); eu.counts[1] = float(nl); eu.counts[2] = 1; eu.counts[3] = env_.snow > 0 ? env_.snow : -env_.wet;
            for (int k = 0; k < 3; ++k) { eu.sun[k] = env_.sun[k]; eu.lamp_color[k] = env_.lamp_color[k]; }
            eu.lamp_color[3] = env_.lamp_strength;
        }
        SDL_PushGPUFragmentUniformData(cmd, 1, &eu, sizeof eu);
    }
    for (const auto& it : items) {
        if (!it.model) continue;
        VertUniforms vu;
        std::memcpy(vu.view_proj, vp.m, sizeof vu.view_proj);
        std::memcpy(vu.model, it.transform.m, sizeof vu.model);
        if (clip_on_ && (it.clip || (clip_test_ && it.model->vehicle))) std::memcpy(vu.clip, clip_, sizeof vu.clip);
        SDL_PushGPUVertexUniformData(cmd, 0, &vu, sizeof vu);
        SDL_GPUBufferBinding vbind{it.model->vbuf, 0};
        SDL_BindGPUVertexBuffers(pass, 0, &vbind, 1);
        for (size_t pi = 0; pi < it.model->parts.size(); ++pi) {
            const auto& p = it.model->parts[pi];
            if (p.photo_model && !it.show_photo_model) continue;
            if (it.hidden_nodes) {
                if (std::find(it.hidden_nodes->begin(), it.hidden_nodes->end(), p.node) != it.hidden_nodes->end()) continue;
            } else if (p.open_state && !it.show_open) {
                continue;
            }
            SDL_GPUTexture* tex = (p.texture >= 0 && p.texture < int(it.model->textures.size()) && it.model->textures[p.texture])
                                      ? it.model->textures[p.texture] : white_;
            static const float kWhite[4] = {1, 1, 1, 1};
            const bool painted = p.paint && it.paint_tex;
            if (painted) tex = it.paint_tex;
            const bool fin_map = painted && it.finish_map;
            SDL_GPUTextureSamplerBinding sb[2] = {{tex, sampler_}, {fin_map ? it.finish_map : no_finish_, nearest_}};
            SDL_BindGPUFragmentSamplers(pass, 0, sb, 2);
            FragUniforms fu{};
            const float* c = painted ? kWhite : (p.paint && it.paint[3] > 0) ? it.paint : p.color;
            bool use_tex = tex != white_;
            const PartLook* look = it.looks && pi < it.looks->size() && (*it.looks)[pi].mode ? &(*it.looks)[pi] : nullptr;
            if (look) {
                c = look->color;
                if (look->mode == 2) use_tex = false;
            }
            if (it.tints) {
                auto t = it.tints->find(p.node);
                if (t != it.tints->end()) { c = t->second.data(); use_tex = false; }
            }
            std::memcpy(fu.color, c, sizeof fu.color);
            fu.light_dir[0] = light.x; fu.light_dir[1] = light.y; fu.light_dir[2] = light.z;
            fu.light_dir[3] = use_tex ? 1.f : 0.f;
            fu.camera_pos[0] = eye.x; fu.camera_pos[1] = eye.y; fu.camera_pos[2] = eye.z;
            if (it.paint2[0] >= 0 && p.paint) {  // packed for the shader (paint2_rgb)
                auto b = [&](float v) { return std::floor(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
                fu.camera_pos[3] = std::max(1.0f, b(it.paint2[0]) * 65536.0f + b(it.paint2[1]) * 256.0f + b(it.paint2[2]));
            }
            fu.finish[0] = p.paint && c != p.color && !(it.tints && it.tints->count(p.node)) ? float(it.finish) : 0.f;
            if (look && look->finish && !(it.tints && it.tints->count(p.node))) fu.finish[0] = float(look->finish);
            if (fin_map && !look && !(it.tints && it.tints->count(p.node))) fu.finish[0] += 64.f;  // read the finish map (F3)
            fu.finish[1] = p.rubber ? 1.f : 0.f;
            fu.finish[2] = g_enhanced3d ? 1.f : 0.f;
            fu.finish[3] = it.spot_glow ? 4.f : p.glow ? (it.soft_glow ? 3.f : 2.f) : it.ground ? 1.f : 0.f;
            SDL_PushGPUFragmentUniformData(cmd, 0, &fu, sizeof fu);
            const NodeMove* mv = nullptr;
            if (it.moves && it.open > 0)
                for (const auto& m : *it.moves) if (m.node == p.node) { mv = &m; break; }
            const Mat4* posed = nullptr;
            if (it.node_xf) {
                auto f = it.node_xf->find(p.node);
                if (f != it.node_xf->end()) posed = &f->second;
            }
            const std::array<float, 8>* dfm = nullptr;
            if (it.deform) {
                auto f = it.deform->find(p.node);
                if (f != it.deform->end()) dfm = &f->second;
            }
            const float push = pi < it.model->depth_push.size() ? it.model->depth_push[pi] * kDepthPush : 0.0f;
            if (mv || posed || dfm || push != 0) {  // this node opened, posed, a sized tire or pushed: its own uniforms, then back
                VertUniforms mu = vu;
                mu.misc[0] = push;
                if (mv || posed) {
                    const Mat4 mm = posed ? it.transform * *posed : it.transform * node_move_matrix(*mv, it.open);
                    std::memcpy(mu.model, mm.m, sizeof mu.model);
                }
                if (dfm) std::memcpy(mu.deform, dfm->data(), sizeof mu.deform);
                SDL_PushGPUVertexUniformData(cmd, 0, &mu, sizeof mu);
            }
            SDL_DrawGPUPrimitives(pass, p.count, 1, p.first, 0);
            if (mv || posed || dfm || push != 0) SDL_PushGPUVertexUniformData(cmd, 0, &vu, sizeof vu);
        }
    }
    SDL_EndGPURenderPass(pass);
    if (ss > 1) {
        SDL_GPUBlitInfo bi{};
        bi.source.texture = target;
        bi.source.w = Uint32(fw);
        bi.source.h = Uint32(fh);
        bi.destination.texture = out_tex;
        bi.destination.w = Uint32(w);
        bi.destination.h = Uint32(h);
        bi.load_op = SDL_GPU_LOADOP_DONT_CARE;
        bi.filter = SDL_GPU_FILTER_LINEAR;
        SDL_BlitGPUTexture(cmd, &bi);
    }
    SDL_SubmitGPUCommandBuffer(cmd);
    return targets_[cur_].color;
}


// ---------------------------------------------------------------------------------------------------------------
// Enhanced look 3 (2007-2010 era engine). Per view: a shadow map of the things standing in the scene, the scene's
// reflection map (a cube map taken where the cars stand, kept until the scene changes), the scene in HDR with 4x
// MSAA (look3.frag: the original's shading plus material shading), see-through glass far to near on top, then
// post.frag: soft bloom, filmic tone map, laid over the sky picture or background.

namespace {

constexpr SDL_GPUTextureFormat kHdr = SDL_GPU_TEXTUREFORMAT_R16G16B16A16_FLOAT;
constexpr int kShadowSize = 2048, kCubeSize = 256, kCubeMips = 9;  // 256 .. 1
// Models this big (radius, units) are the scene (bay room, car lot, hall): they are what the reflection map shows,
// and never the middle of the shadow map. Cars are ~180, semis with trailers ~600.
constexpr float kSceneRadius = 1200;

struct FragUniforms3 { float color[4]; float light_dir[4]; float camera_pos[4]; float finish[4]; float surface[4]; };
struct Look3Uniforms { float shadow_vp[16]; float l3a[4]; float l3b[4]; float sky_top[4]; float sky_low[4]; float shadow_dir[4]; };
struct PostUniforms { float p[4]; float texel[4]; float texel2[4]; float bg[4]; };

// The view-projection of one face of a cube map (GL/Vulkan/D3D face layout, row 0 at the top): x = sc, y = -tc, w = ma.
Mat4 cube_face_vp(int face, Vec3 eye, float near_z, float far_z) {
    // sc, tc, ma as rows over (rx, ry, rz)
    static const float tab[6][3][3] = {
        {{0, 0, -1}, {0, -1, 0}, {1, 0, 0}},   // +X
        {{0, 0, 1}, {0, -1, 0}, {-1, 0, 0}},   // -X
        {{1, 0, 0}, {0, 0, 1}, {0, 1, 0}},     // +Y
        {{1, 0, 0}, {0, 0, -1}, {0, -1, 0}},   // -Y
        {{1, 0, 0}, {0, -1, 0}, {0, 0, 1}},    // +Z
        {{-1, 0, 0}, {0, -1, 0}, {0, 0, -1}},  // -Z
    };
    const auto& t = tab[face];
    const float A = far_z / (far_z - near_z), B = -near_z * far_z / (far_z - near_z);
    Mat4 r;
    for (int c = 0; c < 3; ++c) {
        r.at(0, c) = t[0][c];
        r.at(1, c) = -t[1][c];
        r.at(2, c) = A * t[2][c];
        r.at(3, c) = t[2][c];
    }
    r.at(0, 3) = 0; r.at(1, 3) = 0; r.at(2, 3) = B; r.at(3, 3) = 0;
    return r * translate(eye * -1.0f);
}

Model make_dome() {  // a unit sphere seen from inside (the sky behind the reflection map outdoors)
    Model m;
    const int rings = 12, segs = 24;
    auto pt = [&](int i, int j) {
        float a = 3.14159265f * float(i) / rings - 1.5707963f, b = 6.2831853f * float(j) / segs;
        return Vec3{std::cos(a) * std::cos(b), std::sin(a), std::cos(a) * std::sin(b)};
    };
    for (int i = 0; i < rings; ++i)
        for (int j = 0; j < segs; ++j) {
            Vec3 q[4] = {pt(i, j), pt(i + 1, j), pt(i + 1, j + 1), pt(i, j + 1)};
            for (int k : {0, 1, 2, 0, 2, 3})
                m.vertices.push_back({{q[k].x, q[k].y, q[k].z}, {-q[k].x, -q[k].y, -q[k].z}, {0, 0}});
        }
    DrawPart p;
    p.node = "sky dome";
    p.count = uint32_t(m.vertices.size());
    p.color[0] = p.color[1] = p.color[2] = 1;
    m.parts.push_back(p);
    m.min = {-1, -1, -1}; m.max = {1, 1, 1};
    return m;
}

SDL_GPUTexture* make_gpu_texture(SDL_GPUDevice* dev, SDL_GPUTextureType type, SDL_GPUTextureFormat fmt, int w, int h,
                                 int layers, int levels, SDL_GPUTextureUsageFlags usage,
                                 SDL_GPUSampleCount samples = SDL_GPU_SAMPLECOUNT_1) {
    SDL_GPUTextureCreateInfo ti{};
    ti.type = type;
    ti.format = fmt;
    ti.usage = usage;
    ti.width = Uint32(std::max(1, w));
    ti.height = Uint32(std::max(1, h));
    ti.layer_count_or_depth = Uint32(layers);
    ti.num_levels = Uint32(levels);
    ti.sample_count = samples;
    return SDL_CreateGPUTexture(dev, &ti);
}

void bounds_of(const Renderer3D::Item& it, const GpuModel& g, Vec3& lo, Vec3& hi) {
    for (int k = 0; k < 8; ++k) {
        Vec3 c{k & 1 ? g.max.x : g.min.x, k & 2 ? g.max.y : g.min.y, k & 4 ? g.max.z : g.min.z};
        Vec3 p = it.transform.point(c);
        lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
        hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
    }
}

bool part_shown(const Renderer3D::Item& it, const DrawPart& p) {
    if (p.photo_model && !it.show_photo_model) return false;
    if (it.hidden_nodes) {
        if (std::find(it.hidden_nodes->begin(), it.hidden_nodes->end(), p.node) != it.hidden_nodes->end()) return false;
    } else if (p.open_state && !it.show_open) {
        return false;
    }
    return true;
}

// The vertex uniforms of one part when it is opened, posed or a sized tire; false = the item's own.
bool part_vertex_uniforms(const Renderer3D::Item& it, const DrawPart& p, const VertUniforms& base, VertUniforms& out) {
    const NodeMove* mv = nullptr;
    if (it.moves && it.open > 0)
        for (const auto& m : *it.moves) if (m.node == p.node) { mv = &m; break; }
    const Mat4* posed = nullptr;
    if (it.node_xf) {
        auto f = it.node_xf->find(p.node);
        if (f != it.node_xf->end()) posed = &f->second;
    }
    const std::array<float, 8>* dfm = nullptr;
    if (it.deform) {
        auto f = it.deform->find(p.node);
        if (f != it.deform->end()) dfm = &f->second;
    }
    if (!mv && !posed && !dfm) return false;
    out = base;
    if (mv || posed) {
        const Mat4 mm = posed ? it.transform * *posed : it.transform * node_move_matrix(*mv, it.open);
        std::memcpy(out.model, mm.m, sizeof out.model);
    }
    if (dfm) std::memcpy(out.deform, dfm->data(), sizeof out.deform);
    return true;
}

}  // namespace

SDL_GPUGraphicsPipeline* Renderer3D::make_look3_pipeline(int kind) {
    const SDL_GPUShaderFormat formats = SDL_GetGPUShaderFormats(dev_);
    const bool post = kind == 4, shadow = kind == 3;
    SDL_GPUShaderCreateInfo vs{};
    vs.stage = SDL_GPU_SHADERSTAGE_VERTEX;
    vs.num_uniform_buffers = post ? 0 : 1;
    SDL_GPUShaderCreateInfo fs{};
    fs.stage = SDL_GPU_SHADERSTAGE_FRAGMENT;
    fs.num_samplers = post ? 5 : shadow ? 0 : 5;  // look 3: + the grime pattern
    fs.num_uniform_buffers = post ? 1 : shadow ? 0 : 3;
    std::vector<uint8_t> vbin, fbin;  // must outlive SDL_CreateGPUShader
    if (formats & SDL_GPU_SHADERFORMAT_SPIRV) {
        vs.code = post ? post_vert_spv_bytes() : model_vert_spv_bytes();
        vs.code_size = post ? post_vert_spv_size() : model_vert_spv_size();
        fs.code = post ? post_frag_spv_bytes() : shadow ? shadow_frag_spv_bytes() : look3_frag_spv_bytes();
        fs.code_size = post ? post_frag_spv_size() : shadow ? shadow_frag_spv_size() : look3_frag_spv_size();
        vs.entrypoint = fs.entrypoint = "main";
        vs.format = fs.format = SDL_GPU_SHADERFORMAT_SPIRV;
    } else if (formats & SDL_GPU_SHADERFORMAT_DXBC) {
#ifdef _WIN32
        const char* vsrc = post ? post_vert_hlsl : model_vert_hlsl;
        const size_t vlen = post ? sizeof post_vert_hlsl - 1 : sizeof model_vert_hlsl - 1;
        const char* fsrc = post ? post_frag_hlsl : shadow ? shadow_frag_hlsl : look3_frag_hlsl;
        const size_t flen = post ? sizeof post_frag_hlsl - 1 : shadow ? sizeof shadow_frag_hlsl - 1 : sizeof look3_frag_hlsl - 1;
        std::string err;
        if (!compile_hlsl("main", "vs_5_1", vbin, err, vsrc, vlen, "look3 vertex") ||
            !compile_hlsl("main", "ps_5_1", fbin, err, fsrc, flen, "look3 pixel")) {
            SDL_Log("3D: look 3 shader: %s", err.c_str());
            return nullptr;
        }
        vs.code = vbin.data(); vs.code_size = vbin.size();
        fs.code = fbin.data(); fs.code_size = fbin.size();
        vs.entrypoint = fs.entrypoint = "main";
        vs.format = fs.format = SDL_GPU_SHADERFORMAT_DXBC;
#else
        return nullptr;
#endif
    } else {
        return nullptr;
    }
    SDL_GPUShader* v = SDL_CreateGPUShader(dev_, &vs);
    SDL_GPUShader* f = SDL_CreateGPUShader(dev_, &fs);
    SDL_GPUGraphicsPipeline* pipe = nullptr;
    if (v && f) {
        SDL_GPUVertexBufferDescription vb{};
        vb.slot = 0;
        vb.pitch = sizeof(Vertex);
        vb.input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;
        SDL_GPUVertexAttribute attrs[3] = {
            {0, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, pos)},
            {1, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3, offsetof(Vertex, normal)},
            {2, 0, SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2, offsetof(Vertex, uv)},
        };
        SDL_GPUColorTargetDescription ct{};
        ct.format = post ? SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM : kHdr;
        if (kind == 1) {  // glass: straight alpha over, alpha builds up (premultiplied result; post.frag undoes it)
            ct.blend_state.enable_blend = true;
            ct.blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;
            ct.blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            ct.blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
            ct.blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            ct.blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;
            ct.blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
        }
        SDL_GPUGraphicsPipelineCreateInfo pi{};
        pi.vertex_shader = v;
        pi.fragment_shader = f;
        if (!post) {
            pi.vertex_input_state.vertex_buffer_descriptions = &vb;
            pi.vertex_input_state.num_vertex_buffers = 1;
            pi.vertex_input_state.vertex_attributes = attrs;
            pi.vertex_input_state.num_vertex_attributes = 3;
        }
        pi.primitive_type = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST;
        pi.rasterizer_state.cull_mode = SDL_GPU_CULLMODE_NONE;  // double-sided, like the original
        if (shadow) {
            pi.rasterizer_state.enable_depth_bias = true;
            pi.rasterizer_state.depth_bias_constant_factor = 2.0f;
            pi.rasterizer_state.depth_bias_slope_factor = 2.5f;
            pi.rasterizer_state.enable_depth_clip = true;  // a bay's ceiling above the light's eye must not cast
        }
        if (kind == 0 || kind == 1) pi.multisample_state.sample_count = l3_samples_ == 4 ? SDL_GPU_SAMPLECOUNT_4 : SDL_GPU_SAMPLECOUNT_1;
        if (!post) {
            pi.depth_stencil_state.enable_depth_test = true;
            pi.depth_stencil_state.enable_depth_write = kind != 1;
            pi.depth_stencil_state.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
            pi.target_info.has_depth_stencil_target = true;
            pi.target_info.depth_stencil_format = shadow ? l3_shadow_fmt_ : l3_depth_fmt_;
        }
        if (!shadow) {
            pi.target_info.color_target_descriptions = &ct;
            pi.target_info.num_color_targets = 1;
        }
        pipe = SDL_CreateGPUGraphicsPipeline(dev_, &pi);
        if (!pipe) SDL_Log("3D: look 3 pipeline %d: %s", kind, SDL_GetError());
    } else {
        SDL_Log("3D: look 3 shaders (%d): %s", kind, SDL_GetError());
    }
    if (v) SDL_ReleaseGPUShader(dev_, v);
    if (f) SDL_ReleaseGPUShader(dev_, f);
    return pipe;
}

// look 3's built-in grime: tiling value-noise blotches (red) and vertical streaks (green), seamless at the edges
static std::vector<uint8_t> grime_pattern(int n) {
    auto hash = [](int x, int y, int s) {
        uint32_t h = uint32_t(x) * 374761393u + uint32_t(y) * 668265263u + uint32_t(s) * 2246822519u;
        h = (h ^ (h >> 13)) * 1274126177u;
        return float((h ^ (h >> 16)) & 0xffff) / 65535.0f;
    };
    auto noise = [&](float x, float y, int cells, int s) {  // wraps every `cells`
        const int x0 = int(std::floor(x)), y0 = int(std::floor(y));
        const float fx = x - float(x0), fy = y - float(y0);
        const float ux = fx * fx * (3 - 2 * fx), uy = fy * fy * (3 - 2 * fy);
        auto at = [&](int i, int j) { return hash(((i % cells) + cells) % cells, ((j % cells) + cells) % cells, s); };
        const float a = at(x0, y0), b = at(x0 + 1, y0), c = at(x0, y0 + 1), d = at(x0 + 1, y0 + 1);
        return a + (b - a) * ux + (c - a) * uy + (a - b - c + d) * ux * uy;
    };
    std::vector<uint8_t> px(size_t(n) * size_t(n) * 4);
    for (int y = 0; y < n; ++y)
        for (int x = 0; x < n; ++x) {
            const float u = float(x) / float(n), v = float(y) / float(n);
            float dirt = 0, amp = 0.5f, tot = 0;
            for (int o = 0, cells = 4; o < 5; ++o, cells *= 2, amp *= 0.5f) {
                dirt += amp * noise(u * float(cells), v * float(cells), cells, o);
                tot += amp;
            }
            dirt = std::clamp((dirt / tot - 0.35f) * 1.8f, 0.0f, 1.0f);
            // streaks: thin columns that fade in and out down the panel
            const float col = noise(u * 64.0f, v * 4.0f, 64, 9) * noise(u * 32.0f, v * 2.0f, 32, 10);
            const float streak = std::clamp((col - 0.25f) * 2.5f, 0.0f, 1.0f);
            uint8_t* p = &px[(size_t(y) * size_t(n) + size_t(x)) * 4];
            p[0] = uint8_t(dirt * 255.0f + 0.5f);
            p[1] = uint8_t(streak * 255.0f + 0.5f);
            p[2] = 0;
            p[3] = 255;
        }
    return px;
}

void Renderer3D::set_grime_texture(int w, int h, const uint8_t* rgba) {
    if (!dev_ || w <= 0 || h <= 0 || !rgba) return;
    SDL_GPUTexture* t = make_texture(dev_, w, h, rgba);
    if (!t) return;
    SDL_WaitForGPUIdle(dev_);
    if (l3_grime_) SDL_ReleaseGPUTexture(dev_, l3_grime_);
    l3_grime_ = t;
}

bool Renderer3D::init_look3() {
    if (std::getenv("GH_NO_LOOK3")) return false;
    // Direct3D 12 (Windows PCs without Vulkan): look 3's shaders are converted from the Vulkan ones and have never
    // been seen running there; a 1.3 player on Windows got a plain gray Car Lot. The hand-written Direct3D shaders
    // (model.hlsl, the earlier Enhanced light) draw instead. GH_LOOK3_D3D12=1 tries look 3 anyway (for testing).
    if (!look3_allowed_on(SDL_GetGPUDeviceDriver(dev_), std::getenv("GH_LOOK3_D3D12") != nullptr)) {
        SDL_Log("3D: look 3 is off on Direct3D 12");
        return false;
    }
    const auto ds = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET;
    if (!SDL_GPUTextureSupportsFormat(dev_, kHdr, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER))
        return false;
    if (!SDL_GPUTextureSupportsFormat(dev_, kHdr, SDL_GPU_TEXTURETYPE_CUBE, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER))
        return false;
    l3_depth_fmt_ = SDL_GPUTextureSupportsFormat(dev_, SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTURETYPE_2D, ds)
                        ? SDL_GPU_TEXTUREFORMAT_D32_FLOAT : SDL_GPU_TEXTUREFORMAT_D16_UNORM;
    l3_shadow_fmt_ = SDL_GPUTextureSupportsFormat(dev_, SDL_GPU_TEXTUREFORMAT_D32_FLOAT, SDL_GPU_TEXTURETYPE_2D, ds | SDL_GPU_TEXTUREUSAGE_SAMPLER)
                         ? SDL_GPU_TEXTUREFORMAT_D32_FLOAT : SDL_GPU_TEXTUREFORMAT_D16_UNORM;
    l3_samples_ = SDL_GPUTextureSupportsSampleCount(dev_, kHdr, SDL_GPU_SAMPLECOUNT_4) &&
                  SDL_GPUTextureSupportsSampleCount(dev_, l3_depth_fmt_, SDL_GPU_SAMPLECOUNT_4) && !std::getenv("GH_LOOK3_NO_MSAA")
                      ? 4 : 1;
    l3_scene_ = make_look3_pipeline(0);
    l3_glass_ = make_look3_pipeline(1);
    l3_cube_pipe_ = make_look3_pipeline(2);
    l3_shadow_pipe_ = make_look3_pipeline(3);
    l3_post_ = make_look3_pipeline(4);
    if (!l3_scene_ || !l3_glass_ || !l3_cube_pipe_ || !l3_shadow_pipe_ || !l3_post_) return false;

    SDL_GPUSamplerCreateInfo si{};
    si.min_filter = si.mag_filter = SDL_GPU_FILTER_LINEAR;
    si.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_NEAREST;
    si.address_mode_u = si.address_mode_v = si.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;
    l3_clamp_ = SDL_CreateGPUSampler(dev_, &si);
    si.enable_compare = true;
    si.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
    l3_cmp_ = SDL_CreateGPUSampler(dev_, &si);
    si.enable_compare = false;
    si.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;
    si.max_lod = 16;
    l3_mip_ = SDL_CreateGPUSampler(dev_, &si);

    const auto rt = SDL_GPUTextureUsageFlags(SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    l3_shadow_ = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_2D, l3_shadow_fmt_, kShadowSize, kShadowSize, 1, 1,
                                  SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    l3_no_shadow_ = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_2D, l3_shadow_fmt_, 1, 1, 1, 1,
                                     SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    l3_cube_ = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_CUBE, kHdr, kCubeSize, kCubeSize, 6, kCubeMips, rt);
    l3_no_cube_ = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_CUBE, kHdr, 1, 1, 6, 1, rt);
    l3_cube_depth_ = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_2D, l3_depth_fmt_, kCubeSize, kCubeSize, 1, 1,
                                      SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET);
    l3_black_ = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM, 1, 1, 1, 1, rt);
    if (!l3_grime_) {
        const std::vector<uint8_t> g = grime_pattern(256);
        l3_grime_ = make_texture(dev_, 256, 256, g.data());
    }
    if (!l3_clamp_ || !l3_cmp_ || !l3_mip_ || !l3_shadow_ || !l3_no_shadow_ || !l3_cube_ || !l3_no_cube_ || !l3_cube_depth_ || !l3_black_ ||
        !l3_grime_)
        return false;
    // clear the stand-ins once (no shadow: depth 1; no reflection map: black)
    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev_);
    {
        SDL_GPUDepthStencilTargetInfo dt{};
        dt.texture = l3_no_shadow_;
        dt.clear_depth = 1;
        dt.load_op = SDL_GPU_LOADOP_CLEAR;
        dt.store_op = SDL_GPU_STOREOP_STORE;
        dt.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        dt.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        SDL_EndGPURenderPass(SDL_BeginGPURenderPass(cmd, nullptr, 0, &dt));
        for (int face = 0; face < 6; ++face) {
            SDL_GPUColorTargetInfo ct{};
            ct.texture = l3_no_cube_;
            ct.layer_or_depth_plane = Uint32(face);
            ct.load_op = SDL_GPU_LOADOP_CLEAR;
            ct.store_op = SDL_GPU_STOREOP_STORE;
            SDL_EndGPURenderPass(SDL_BeginGPURenderPass(cmd, &ct, 1, nullptr));
        }
        SDL_GPUColorTargetInfo ct{};
        ct.texture = l3_black_;
        ct.load_op = SDL_GPU_LOADOP_CLEAR;
        ct.store_op = SDL_GPU_STOREOP_STORE;
        SDL_EndGPURenderPass(SDL_BeginGPURenderPass(cmd, &ct, 1, nullptr));
    }
    SDL_SubmitGPUCommandBuffer(cmd);
    l3_dome_ = upload(make_dome());
    return l3_dome_ != nullptr;
}

void Renderer3D::release_look3() {
    if (!dev_) return;
    l3_dome_.reset();
    for (SDL_GPUGraphicsPipeline** p : {&l3_scene_, &l3_glass_, &l3_cube_pipe_, &l3_shadow_pipe_, &l3_post_})
        if (*p) { SDL_ReleaseGPUGraphicsPipeline(dev_, *p); *p = nullptr; }
    for (SDL_GPUSampler** p : {&l3_clamp_, &l3_cmp_, &l3_mip_})
        if (*p) { SDL_ReleaseGPUSampler(dev_, *p); *p = nullptr; }
    for (SDL_GPUTexture** p : {&l3_shadow_, &l3_cube_, &l3_cube_depth_, &l3_no_cube_, &l3_no_shadow_, &l3_black_, &l3_grime_})
        if (*p) { SDL_ReleaseGPUTexture(dev_, *p); *p = nullptr; }
    l3_cube_key_.clear();
    look3_ok_ = false;
    g_look3 = false;
}

bool Renderer3D::make_look3_targets(int w, int h) {
    Target& t = targets_[cur_];
    const int ss = l3_samples_ == 4 ? 1 : 2;  // no MSAA: draw at twice the size, post.frag filters it down
    const int fw = w * ss, fh = h * ss;
    if (t.hdr && t.w3 == fw && t.h3 == fh) return true;
    for (SDL_GPUTexture** x : {&t.hdr_ms, &t.hdr, &t.depth3, &t.bl[0], &t.bl[1], &t.bl[2], &t.bl[3]})
        if (*x) { SDL_ReleaseGPUTexture(dev_, *x); *x = nullptr; }
    const auto rt = SDL_GPUTextureUsageFlags(SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER);
    const SDL_GPUSampleCount sc = l3_samples_ == 4 ? SDL_GPU_SAMPLECOUNT_4 : SDL_GPU_SAMPLECOUNT_1;
    if (l3_samples_ == 4)
        t.hdr_ms = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_2D, kHdr, fw, fh, 1, 1, SDL_GPU_TEXTUREUSAGE_COLOR_TARGET, sc);
    t.hdr = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_2D, kHdr, fw, fh, 1, 1, rt);
    t.depth3 = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_2D, l3_depth_fmt_, fw, fh, 1, 1, SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET, sc);
    for (int i = 0; i < 4; ++i)
        t.bl[i] = make_gpu_texture(dev_, SDL_GPU_TEXTURETYPE_2D, kHdr, std::max(1, w >> (i + 1)), std::max(1, h >> (i + 1)), 1, 1, rt);
    t.w3 = fw;
    t.h3 = fh;
    if ((l3_samples_ == 4 && !t.hdr_ms) || !t.hdr || !t.depth3 || !t.bl[0] || !t.bl[1] || !t.bl[2] || !t.bl[3]) {
        error_ = SDL_GetError();
        t.w3 = t.h3 = 0;
        return false;
    }
    return true;
}

SDL_Texture* Renderer3D::draw_look3(int w, int h, const Camera& cam, const std::vector<Item>& items, const float clear[4],
                                    SDL_GPUTexture* sky_tex, float sky_frac, SDL_GPUTexture* out_tex) {
    if (!make_look3_targets(w, h)) return nullptr;
    Target& tg = targets_[cur_];
    const bool main_view = cur_ == 0;  // the parts bin's little views and the crowd strips: no shadow / reflection map
    const bool outdoor = env_.on;
    const Vec3 eye = cam.eye();
    float near_z = std::max(1.0f, cam.distance * 0.02f), far_z = cam.distance * 20 + 40000;
    if (cam.ortho > 0) { near_z = std::max(1.0f, cam.distance - 3000); far_z = cam.distance + 3000; }
    const Mat4 proj = cam.ortho > 0 ? orthographic(cam.ortho * float(w) / float(h), cam.ortho, near_z, far_z)
                                    : perspective(cam.fov_y, float(w) / float(h), near_z, far_z);
    const Mat4 vp = proj * look_at(eye, cam.target, {0, 1, 0});
    const Vec3 light = normalize({0.4f, 0.9f, 0.5f});

    // what stands in the scene (cars, people, props) vs the scene itself: very big models, and models that hold a
    // vehicle inside their bounds (the workshop bay, the hall)
    std::vector<char> scene(items.size(), 0);
    {
        std::vector<std::pair<Vec3, Vec3>> bb(items.size());
        for (size_t i = 0; i < items.size(); ++i) {
            bb[i] = {{1e30f, 1e30f, 1e30f}, {-1e30f, -1e30f, -1e30f}};
            if (items[i].model) bounds_of(items[i], *items[i].model, bb[i].first, bb[i].second);
        }
        for (size_t i = 0; i < items.size(); ++i) {
            if (!items[i].model || items[i].model->vehicle) continue;
            if (items[i].scene || items[i].model->radius > kSceneRadius) { scene[i] = 1; continue; }
            const auto& [a, b] = bb[i];
            for (size_t j = 0; j < items.size() && !scene[i]; ++j) {
                if (j == i || !items[j].model || !items[j].model->vehicle) continue;
                const Vec3 c = (bb[j].first + bb[j].second) * 0.5f;
                if (c.x > a.x && c.x < b.x && c.y > a.y && c.y < b.y && c.z > a.z && c.z < b.z &&
                    items[i].model->radius > items[j].model->radius * 1.5f)
                    scene[i] = 1;
            }
        }
    }
    auto is_scene = [&](const Item& it) { return scene[size_t(&it - items.data())] != 0; };
    Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    bool any_env = false, any_caster = false;
    for (const auto& it : items) {
        if (!it.model) continue;
        if (is_scene(it)) { any_env = true; continue; }
        bounds_of(it, *it.model, lo, hi);
        any_caster = true;
    }
    if (std::getenv("GH_LOOK3_DEBUG") && main_view) {
        for (const auto& it : items)
            if (it.model) {
                Vec3 a{1e30f, 1e30f, 1e30f}, b{-1e30f, -1e30f, -1e30f};
                bounds_of(it, *it.model, a, b);
                SDL_Log("look3 item r=%.0f parts=%zu ground=%d lo=%.0f,%.0f,%.0f hi=%.0f,%.0f,%.0f", it.model->radius,
                        it.model->parts.size(), int(it.ground), a.x, a.y, a.z, b.x, b.y, b.z);
            }
        SDL_Log("look3 casters lo=%.0f,%.0f,%.0f hi=%.0f,%.0f,%.0f", lo.x, lo.y, lo.z, hi.x, hi.y, hi.z);
    }
    const bool use_shadow = main_view && any_caster && !std::getenv("GH_LOOK3_NO_SHADOW");
    const bool use_cube = main_view && any_env && any_caster && !std::getenv("GH_LOOK3_NO_REFLECT");
    const Vec3 mid = any_caster ? (lo + hi) * 0.5f : cam.target;

    Look3Uniforms lu{};
    lu.l3a[2] = outdoor ? 0.5f : 0.42f;    // how much a shadow darkens
    if (outdoor) {  // the sun's shadow fades with the daylight (at night the lamps light the lot)
        const float day = (env_.sun[0] + env_.sun[1] + env_.sun[2]) / 3.0f;
        lu.l3a[2] *= std::clamp((day - 0.35f) / 0.45f, 0.0f, 1.0f);
    }
    lu.l3b[2] = float(kCubeMips - 1);
    lu.sky_top[3] = 1.0f;                  // reflection strength
    lu.sky_low[3] = outdoor ? 2.4f : 2.0f;  // highlight strength (HDR: these bloom)
    {
        const float sr = outdoor ? env_.sun[0] : 1, sg = outdoor ? env_.sun[1] : 1, sb = outdoor ? env_.sun[2] : 1;
        lu.sky_top[0] = 0.42f * sr; lu.sky_top[1] = 0.58f * sg; lu.sky_top[2] = 0.86f * sb;
        lu.sky_low[0] = 0.86f * sr; lu.sky_low[1] = 0.88f * sg; lu.sky_low[2] = 0.90f * sb;
    }

    SDL_GPUCommandBuffer* cmd = SDL_AcquireGPUCommandBuffer(dev_);
    // vertex uniforms + per-part drawing shared by every pass
    auto draw_items = [&](SDL_GPURenderPass* pass, const Mat4& view_proj, const Vec3& from, int mode,
                          std::vector<std::pair<float, std::pair<const Item*, size_t>>>* glass) {
        // mode 0: the scene (glass collected); 1: the glass list; 2: a cube face (scene items only); 3: shadow depth
        auto one = [&](const Item& it, size_t pi) {
            const auto& p = it.model->parts[pi];
            const Material mat = Material(it.model->material[pi]);
            VertUniforms vu;
            std::memcpy(vu.view_proj, view_proj.m, sizeof vu.view_proj);
            std::memcpy(vu.model, it.transform.m, sizeof vu.model);
            if (clip_on_ && (it.clip || (clip_test_ && it.model->vehicle))) std::memcpy(vu.clip, clip_, sizeof vu.clip);
            vu.misc[0] = pi < it.model->depth_push.size() ? it.model->depth_push[pi] * kDepthPush : 0.0f;
            VertUniforms pu;
            SDL_PushGPUVertexUniformData(cmd, 0, part_vertex_uniforms(it, p, vu, pu) ? &pu : &vu, sizeof vu);
            if (mode == 3) { SDL_DrawGPUPrimitives(pass, p.count, 1, p.first, 0); return; }
            SDL_GPUTexture* tex = (p.texture >= 0 && p.texture < int(it.model->textures.size()) && it.model->textures[p.texture])
                                      ? it.model->textures[p.texture] : white_;
            static const float kWhite[4] = {1, 1, 1, 1};
            const bool painted = p.paint && it.paint_tex;
            if (painted) tex = it.paint_tex;
            const bool fin_map = painted && it.finish_map;
            SDL_GPUTextureSamplerBinding sb[5] = {{tex, sampler_},
                                                   {fin_map ? it.finish_map : no_finish_, nearest_},
                                                   {use_shadow && mode != 2 ? l3_shadow_ : l3_no_shadow_, l3_cmp_},
                                                   {use_cube && mode != 2 ? l3_cube_ : l3_no_cube_, l3_mip_},
                                                   {l3_grime_, sampler_}};
            SDL_BindGPUFragmentSamplers(pass, 0, sb, 5);
            FragUniforms3 fu{};
            const float* c = painted ? kWhite : (p.paint && it.paint[3] > 0) ? it.paint : p.color;
            bool use_tex = tex != white_;
            const PartLook* look = it.looks && pi < it.looks->size() && (*it.looks)[pi].mode ? &(*it.looks)[pi] : nullptr;
            if (look) {
                c = look->color;
                if (look->mode == 2) use_tex = false;
            }
            const bool tinted = it.tints && it.tints->count(p.node);
            if (tinted) { c = it.tints->find(p.node)->second.data(); use_tex = false; }
            std::memcpy(fu.color, c, sizeof fu.color);
            fu.light_dir[0] = light.x; fu.light_dir[1] = light.y; fu.light_dir[2] = light.z;
            fu.light_dir[3] = use_tex ? 1.f : 0.f;
            fu.camera_pos[0] = from.x; fu.camera_pos[1] = from.y; fu.camera_pos[2] = from.z;
            if (it.paint2[0] >= 0 && p.paint) {
                auto b = [&](float v) { return std::floor(std::clamp(v, 0.0f, 1.0f) * 255.0f + 0.5f); };
                fu.camera_pos[3] = std::max(1.0f, b(it.paint2[0]) * 65536.0f + b(it.paint2[1]) * 256.0f + b(it.paint2[2]));
            }
            fu.finish[0] = p.paint && c != p.color && !tinted ? float(it.finish) : 0.f;
            if (look && look->finish && !tinted) fu.finish[0] = float(look->finish);
            if (fin_map && !look && !tinted) fu.finish[0] += 64.f;
            fu.finish[1] = p.rubber || mat == Material::rubber || mat == Material::felt ? 1.f : 0.f;  // felt: no shine
            fu.finish[2] = 1.f;
            fu.finish[3] = it.spot_glow ? 4.f : p.glow ? (it.soft_glow ? 3.f : 2.f) : it.ground ? 1.f : 0.f;
            fu.surface[0] = tinted ? float(Material::plain) : float(mat);
            fu.surface[1] = mode == 2 ? 1.f : 0.f;
            fu.surface[2] = mode == 1 ? 1.f : 0.f;
            static const float test_grime = std::getenv("GH_TEST_GRIME") ? float(std::atof(std::getenv("GH_TEST_GRIME"))) : -1.0f;
            static const float test_snow = std::getenv("GH_TEST_SNOW") ? float(std::atof(std::getenv("GH_TEST_SNOW"))) : -1.0f;
            const float snow = std::clamp(test_snow >= 0 ? test_snow : it.snow, 0.0f, 1.0f);
            // surface.w: grime 0..1, or snow as 1 + amount (look3.frag tells them apart)
            fu.surface[3] = !it.model->vehicle ? 0.f : snow > 0.01f ? 1.0f + snow : std::clamp(test_grime >= 0 ? test_grime : it.grime, 0.0f, 1.0f);
            SDL_PushGPUFragmentUniformData(cmd, 0, &fu, sizeof fu);
            SDL_DrawGPUPrimitives(pass, p.count, 1, p.first, 0);
        };
        if (mode == 1) {
            const Item* bound = nullptr;
            for (const auto& [d, ref] : *glass) {
                if (ref.first != bound) {
                    SDL_GPUBufferBinding vbind{ref.first->model->vbuf, 0};
                    SDL_BindGPUVertexBuffers(pass, 0, &vbind, 1);
                    bound = ref.first;
                }
                one(*ref.first, ref.second);
            }
            return;
        }
        for (const auto& it : items) {
            if (!it.model) continue;
            const bool scene_item = is_scene(it);
            if (mode == 2 && !scene_item) continue;  // the reflection map shows the scene, never the cars in it
            if (it.spot_glow && mode != 0) continue;  // Attach Glow: no shadow, not in reflections
            // the scene itself casts nothing: indoors the room's walls and ceiling, outdoors the buildings and fences, whose
            // shadows the car-sized map would cut off into hard-edged wedges on the ground
            if (mode == 3 && scene_item) continue;
            SDL_GPUBufferBinding vbind{it.model->vbuf, 0};
            SDL_BindGPUVertexBuffers(pass, 0, &vbind, 1);
            for (size_t pi = 0; pi < it.model->parts.size(); ++pi) {
                const auto& p = it.model->parts[pi];
                if (!part_shown(it, p)) continue;
                const Material mat = Material(it.model->material[pi]);
                if (mode == 3 && (mat == Material::glass || (p.glow && it.soft_glow))) continue;  // glass casts no shadow
                if (mode == 0 && mat == Material::glass && glass && !(it.tints && it.tints->count(p.node))) {
                    const Vec3 c = it.transform.point(it.model->middle[pi]);
                    const Vec3 d = c - from;
                    glass->push_back({-dot(d, d), {&it, pi}});
                    continue;
                }
                one(it, pi);
            }
        }
    };

    // 1. shadow map: an orthographic view from the light over everything standing in the scene
    if (use_shadow) {
        const float rad = std::max(50.0f, length(hi - lo) * 0.5f) + 30;
        // outdoors the sun; indoors the shop's ceiling lights, nearly straight above the car
        const Vec3 sl = outdoor ? light : normalize({0.22f, 1.0f, 0.28f});
        const float above = (hi.y - mid.y) + (outdoor ? 600.0f : 40.0f);
        const float dist = above / std::max(0.2f, sl.y);
        const Vec3 leye = mid + sl * dist;
        lu.shadow_dir[0] = sl.x; lu.shadow_dir[1] = sl.y; lu.shadow_dir[2] = sl.z;
        const float depth = dist + rad + 3000;
        const Mat4 svp = orthographic(rad, rad, 0.0f, depth) * look_at(leye, mid, {0, 1, 0});
        std::memcpy(lu.shadow_vp, svp.m, sizeof lu.shadow_vp);
        lu.l3a[0] = 1;
        const float texel = 2 * rad / kShadowSize;
        lu.l3b[0] = 3.5f / kShadowSize * std::clamp(800.0f / rad, 1.0f, 3.0f);  // softness: a few texels, more on small maps
        lu.l3b[1] = 1.5f * texel / depth;
        lu.l3b[3] = 1.5f * texel;
        SDL_GPUDepthStencilTargetInfo dt{};
        dt.texture = l3_shadow_;
        dt.clear_depth = 1;
        dt.load_op = SDL_GPU_LOADOP_CLEAR;
        dt.store_op = SDL_GPU_STOREOP_STORE;
        dt.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        dt.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, nullptr, 0, &dt);
        SDL_BindGPUGraphicsPipeline(pass, l3_shadow_pipe_);
        draw_items(pass, svp, leye, 3, nullptr);
        SDL_EndGPURenderPass(pass);
    }

    // environment uniforms (outdoors): the painted round shadows give way to the real ones (a little kept as contact shade)
    {
        EnvUniforms eu{};
        if (env_.on) {
            int ns = std::min(int(env_.shadows.size()), Env::kShadows), nl = std::min(int(env_.lamps.size()), Env::kLamps);
            const float keep = use_shadow ? 0.3f : 1.0f;
            for (int i = 0; i < ns; ++i) {
                const auto& sh = env_.shadows[size_t(i)];
                eu.shadow[i][0] = sh.x; eu.shadow[i][1] = sh.z; eu.shadow[i][2] = sh.half_x; eu.shadow[i][3] = sh.half_z;
                eu.shadow_b[i][0] = sh.ground; eu.shadow_b[i][1] = sh.turn; eu.shadow_b[i][2] = sh.strength * keep; eu.shadow_b[i][3] = sh.soft;
            }
            for (int i = 0; i < nl; ++i) {
                const auto& l = env_.lamps[size_t(i)];
                eu.lamp[i][0] = l.x; eu.lamp[i][1] = l.y; eu.lamp[i][2] = l.z; eu.lamp[i][3] = l.reach;
            }
            eu.counts[0] = float(ns); eu.counts[1] = float(nl); eu.counts[2] = 1; eu.counts[3] = env_.snow > 0 ? env_.snow : -env_.wet;
            for (int k = 0; k < 3; ++k) { eu.sun[k] = env_.sun[k]; eu.lamp_color[k] = env_.lamp_color[k]; }
            eu.lamp_color[3] = env_.lamp_strength;
        }
        SDL_PushGPUFragmentUniformData(cmd, 1, &eu, sizeof eu);
    }

    // 2. the reflection map, re-taken only when the scene around the cars changes
    if (use_cube) {
        std::string key = outdoor ? "o" : "i";
        char buf[160];
        for (const auto& it : items)
            if (it.model && is_scene(it)) {
                std::snprintf(buf, sizeof buf, "|%p:%.0f,%.0f,%.0f", static_cast<const void*>(it.model.get()), it.transform.at(0, 3),
                              it.transform.at(1, 3), it.transform.at(2, 3));
                key += buf;
            }
        std::snprintf(buf, sizeof buf, "|%.0f,%.0f,%.0f|%.2f,%.2f,%.2f|%.2f|%.2f|%.2f|%d", std::round(mid.x / 40) * 40,
                      std::round(mid.y / 40) * 40, std::round(mid.z / 40) * 40, env_.sun[0], env_.sun[1], env_.sun[2],
                      env_.lamp_strength, env_.snow, env_.wet, int(env_.lamps.size()));
        key += buf;
        if (key != l3_cube_key_) {
            l3_cube_key_ = key;
            const Vec3 ce = mid;
            const float bgl = outdoor ? 1.0f : 0.25f;
            for (int face = 0; face < 6; ++face) {
                SDL_GPUColorTargetInfo ct{};
                ct.texture = l3_cube_;
                ct.layer_or_depth_plane = Uint32(face);
                ct.clear_color = {lu.sky_low[0] * bgl, lu.sky_low[1] * bgl, lu.sky_low[2] * bgl, 1};
                ct.load_op = SDL_GPU_LOADOP_CLEAR;
                ct.store_op = SDL_GPU_STOREOP_STORE;
                SDL_GPUDepthStencilTargetInfo dt{};
                dt.texture = l3_cube_depth_;
                dt.clear_depth = 1;
                dt.load_op = SDL_GPU_LOADOP_CLEAR;
                dt.store_op = SDL_GPU_STOREOP_DONT_CARE;
                dt.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
                dt.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
                SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &ct, 1, &dt);
                SDL_BindGPUGraphicsPipeline(pass, l3_cube_pipe_);
                SDL_PushGPUFragmentUniformData(cmd, 2, &lu, sizeof lu);
                const Mat4 fvp = cube_face_vp(face, ce, 5.0f, 60000.0f);
                if (outdoor && l3_dome_) {  // the sky first, far away, then the scene in front of it
                    Item dome;
                    dome.model = l3_dome_;
                    dome.transform = translate(ce) * Mat4{{30000, 0, 0, 0, 0, 30000, 0, 0, 0, 0, 30000, 0, 0, 0, 0, 1}};
                    VertUniforms vu;
                    std::memcpy(vu.view_proj, fvp.m, sizeof vu.view_proj);
                    std::memcpy(vu.model, dome.transform.m, sizeof vu.model);
                    SDL_PushGPUVertexUniformData(cmd, 0, &vu, sizeof vu);
                    SDL_GPUBufferBinding vbind{l3_dome_->vbuf, 0};
                    SDL_BindGPUVertexBuffers(pass, 0, &vbind, 1);
                    SDL_GPUTextureSamplerBinding sb[5] = {{white_, sampler_}, {no_finish_, nearest_}, {l3_no_shadow_, l3_cmp_}, {l3_no_cube_, l3_mip_}, {l3_grime_, sampler_}};
                    SDL_BindGPUFragmentSamplers(pass, 0, sb, 5);
                    FragUniforms3 fu{};
                    fu.color[0] = fu.color[1] = fu.color[2] = fu.color[3] = 1;
                    fu.camera_pos[0] = ce.x; fu.camera_pos[1] = ce.y; fu.camera_pos[2] = ce.z;
                    fu.finish[3] = 5;  // sky dome
                    fu.surface[1] = 1;
                    SDL_PushGPUFragmentUniformData(cmd, 0, &fu, sizeof fu);
                    SDL_DrawGPUPrimitives(pass, l3_dome_->parts[0].count, 1, 0, 0);
                }
                draw_items(pass, fvp, ce, 2, nullptr);
                SDL_EndGPURenderPass(pass);
            }
            SDL_GenerateMipmapsForGPUTexture(cmd, l3_cube_);
        }
        lu.l3a[1] = 1;
    }
    lu.l3a[3] = outdoor ? 1.f : 0.f;

    // 3. the scene in HDR (4x MSAA), opaque first, then glass far to near; resolved into tg.hdr
    {
        SDL_GPUColorTargetInfo ct{};
        ct.texture = l3_samples_ == 4 ? tg.hdr_ms : tg.hdr;
        ct.clear_color = {0, 0, 0, 0};  // the background is laid under in post.frag
        ct.load_op = SDL_GPU_LOADOP_CLEAR;
        ct.store_op = l3_samples_ == 4 ? SDL_GPU_STOREOP_RESOLVE : SDL_GPU_STOREOP_STORE;
        if (l3_samples_ == 4) ct.resolve_texture = tg.hdr;
        SDL_GPUDepthStencilTargetInfo dt{};
        dt.texture = tg.depth3;
        dt.clear_depth = 1;
        dt.load_op = SDL_GPU_LOADOP_CLEAR;
        dt.store_op = SDL_GPU_STOREOP_DONT_CARE;
        dt.stencil_load_op = SDL_GPU_LOADOP_DONT_CARE;
        dt.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;
        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &ct, 1, &dt);
        SDL_BindGPUGraphicsPipeline(pass, l3_scene_);
        SDL_PushGPUFragmentUniformData(cmd, 2, &lu, sizeof lu);
        std::vector<std::pair<float, std::pair<const Item*, size_t>>> glass;
        draw_items(pass, vp, eye, 0, &glass);
        if (!glass.empty()) {
            std::stable_sort(glass.begin(), glass.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
            SDL_BindGPUGraphicsPipeline(pass, l3_glass_);
            draw_items(pass, vp, eye, 1, &glass);
        }
        SDL_EndGPURenderPass(pass);
    }

    // 4. bloom chain (halving blits), then the tone map / sky pass into the view's texture
    const bool bloom = !std::getenv("GH_LOOK3_NO_BLOOM");
    if (bloom) {
        SDL_GPUTexture* src = tg.hdr;
        int sw = tg.w3, sh = tg.h3;
        for (int i = 0; i < 4; ++i) {
            const int dw = std::max(1, w >> (i + 1)), dh = std::max(1, h >> (i + 1));
            SDL_GPUBlitInfo bi{};
            bi.source.texture = src; bi.source.w = Uint32(sw); bi.source.h = Uint32(sh);
            bi.destination.texture = tg.bl[i]; bi.destination.w = Uint32(dw); bi.destination.h = Uint32(dh);
            bi.load_op = SDL_GPU_LOADOP_DONT_CARE;
            bi.filter = SDL_GPU_FILTER_LINEAR;
            SDL_BlitGPUTexture(cmd, &bi);
            src = tg.bl[i]; sw = dw; sh = dh;
        }
    }
    {
        SDL_GPUColorTargetInfo ct{};
        ct.texture = out_tex;
        ct.load_op = SDL_GPU_LOADOP_DONT_CARE;
        ct.store_op = SDL_GPU_STOREOP_STORE;
        SDL_GPURenderPass* pass = SDL_BeginGPURenderPass(cmd, &ct, 1, nullptr);
        SDL_BindGPUGraphicsPipeline(pass, l3_post_);
        SDL_GPUTextureSamplerBinding sb[5] = {{tg.hdr, l3_clamp_}, {tg.bl[1], l3_clamp_}, {tg.bl[2], l3_clamp_}, {tg.bl[3], l3_clamp_},
                                              {sky_tex ? sky_tex : l3_black_, l3_clamp_}};
        SDL_BindGPUFragmentSamplers(pass, 0, sb, 5);
        PostUniforms pu{};
        pu.p[0] = 0.85f;                   // exposure
        pu.p[1] = outdoor ? 0.22f : 0.30f;  // bloom strength (kept subtle)
        pu.p[2] = 1.0f;                    // bloom threshold: only light above white blooms
        pu.p[3] = sky_tex ? 1.f : 0.f;
        pu.texel[0] = 1.0f / float(std::max(1, w >> 2)); pu.texel[1] = 1.0f / float(std::max(1, h >> 2));
        pu.texel[2] = 1.0f / float(std::max(1, w >> 3)); pu.texel[3] = 1.0f / float(std::max(1, h >> 3));
        pu.texel2[0] = 1.0f / float(std::max(1, w >> 4)); pu.texel2[1] = 1.0f / float(std::max(1, h >> 4));
        pu.texel2[2] = std::clamp(float(std::lround(h * sky_frac)) / float(h), 0.0f, 1.0f);
        pu.texel2[3] = bloom ? 1.f : 0.f;
        for (int k = 0; k < 4; ++k) pu.bg[k] = clear[k];
        SDL_PushGPUFragmentUniformData(cmd, 0, &pu, sizeof pu);
        SDL_DrawGPUPrimitives(pass, 3, 1, 0, 0);
        SDL_EndGPURenderPass(pass);
    }
    SDL_SubmitGPUCommandBuffer(cmd);
    return tg.color;
}

}  // namespace gh
