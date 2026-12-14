#include "render3d.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include <vector>

#include "shaders/model.frag.h"
#include "shaders/model.hlsl.h"
#include "shaders/model.vert.h"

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
bool compile_hlsl(const char* entry, const char* target, std::vector<uint8_t>& out, std::string& err) {
    static SDL_SharedObject* lib = SDL_LoadObject("d3dcompiler_47.dll");
    if (!lib) { err = "d3dcompiler_47.dll not found"; return false; }
    auto compile = reinterpret_cast<D3DCompileFn>(SDL_LoadFunction(lib, "D3DCompile"));
    if (!compile) { err = "D3DCompile not found in d3dcompiler_47.dll"; return false; }
    ID3DBlob* code = nullptr;
    ID3DBlob* msgs = nullptr;
    HRESULT hr = compile(model_hlsl, sizeof model_hlsl - 1, "model.hlsl", nullptr, nullptr, entry, target,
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
};

namespace {

bool g_enhanced3d = false;
struct VertUniforms { float view_proj[16]; float model[16]; float deform[8] = {0, 0, 0, 0, 1, 1, 0, 0}; };  // deform: stance.h TyreDeform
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
    std::memcpy(SDL_MapGPUTransferBuffer(dev, tb, false), rgba, size_t(w) * h * 4);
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

Renderer3D::Renderer3D(SDL_Renderer* r2d) : r2d_(r2d) {
    dev_ = SDL_GetGPURendererDevice(r2d);
    if (!dev_) { error_ = "no GPU device (3D needs the Vulkan or Direct3D 12 renderer)"; return; }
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
}

Renderer3D::~Renderer3D() { release(); }

void Renderer3D::release() {
    if (!dev_) return;
    SDL_WaitForGPUIdle(dev_);
    for (auto& t : targets_) {
        if (t.color) SDL_DestroyTexture(t.color);
        if (t.depth) SDL_ReleaseGPUTexture(dev_, t.depth);
        if (t.big) SDL_ReleaseGPUTexture(dev_, t.big);
        t = Target{};
    }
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
    if (!t.color || !t.depth || (ss > 1 && !t.big)) { error_ = SDL_GetError(); return false; }
    SDL_SetTextureScaleMode(t.color, SDL_SCALEMODE_LINEAR);
    return true;
}

SDL_Texture* Renderer3D::draw(int w, int h, const Camera& cam, const std::vector<Item>& items, const float clear[4],
                              SDL_Texture* sky, float sky_frac, int target_index) {
    cur_ = target_index == 1 ? 1 : 0;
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
            if (mv || posed || dfm) {  // this node opened, posed or a sized tire: its own uniforms, then back to the item's
                VertUniforms mu = vu;
                if (mv || posed) {
                    const Mat4 mm = posed ? it.transform * *posed : it.transform * node_move_matrix(*mv, it.open);
                    std::memcpy(mu.model, mm.m, sizeof mu.model);
                }
                if (dfm) std::memcpy(mu.deform, dfm->data(), sizeof mu.deform);
                SDL_PushGPUVertexUniformData(cmd, 0, &mu, sizeof mu);
            }
            SDL_DrawGPUPrimitives(pass, p.count, 1, p.first, 0);
            if (mv || posed || dfm) SDL_PushGPUVertexUniformData(cmd, 0, &vu, sizeof vu);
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

}  // namespace gh
