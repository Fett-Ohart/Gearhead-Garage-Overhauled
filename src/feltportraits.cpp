#include "feltportraits.h"

#include <algorithm>
#include <cstdlib>
#include <vector>

#include "camera.h"
#include "render3d.h"

namespace gh {

std::pair<std::string, std::string> felt_portrait_parts(const std::string& rel_in) {
    std::string rel = rel_in;
    if (!rel.empty() && rel[0] == '!') rel.erase(0, 1);
    if (rel.rfind("hd/", 0) == 0) rel.erase(0, 3);
    static const std::string head = "faces/people/";
    if (rel.rfind(head, 0) != 0) return {};
    const size_t slash = rel.find('/', head.size());
    if (slash == std::string::npos || slash == head.size()) return {};
    const size_t dot = rel.rfind('.');
    if (dot == std::string::npos || dot <= slash + 1) return {};
    return {rel.substr(head.size(), slash - head.size()), rel.substr(slash + 1, dot - slash - 1)};
}

FeltPortraits::FeltPortraits(SDL_Renderer* r, const AssetPack& pack) : r_(r), pack_(pack) {
    if (std::getenv("GH_NO_FELT")) on_ = false;
}

FeltPortraits::~FeltPortraits() { release(); }

void FeltPortraits::release() {
    for (auto& [id, p] : people_) {
        p->gpu.reset();
        if (p->tex) SDL_DestroyTexture(p->tex);
    }
    people_.clear();
    if (r3d_) { r3d_->release(); r3d_.reset(); }
}

bool FeltPortraits::has(const std::string& id) const { return pack_.exists("faces3d/" + id + ".gltf"); }

void FeltPortraits::forget_old(uint64_t frame) {  // a handful stay loaded; people not shown for a while go
    if (people_.size() <= 8) return;
    auto oldest = people_.end();
    for (auto it = people_.begin(); it != people_.end(); ++it)
        if (it->second->frame + 2 < frame && (oldest == people_.end() || it->second->frame < oldest->second->frame)) oldest = it;
    if (oldest == people_.end()) return;
    oldest->second->gpu.reset();
    if (oldest->second->tex) SDL_DestroyTexture(oldest->second->tex);
    people_.erase(oldest);
}

SDL_Texture* FeltPortraits::picture(const std::string& rel, uint64_t frame) {
    static const bool dbg = std::getenv("GH_FELT_LOG") != nullptr;
    if (dbg) SDL_Log("felt picture %s on=%d broken=%d look3=%d", rel.c_str(), int(on_), int(broken_), int(look3_active()));
    if (!on_ || broken_ || !look3_active()) return nullptr;
    const auto [id, mood] = felt_portrait_parts(rel);
    if (id.empty()) return nullptr;
    auto it = people_.find(id);
    if (it == people_.end()) {
        if (missing_.count(id)) return nullptr;
        if (!has(id)) { missing_[id] = true; return nullptr; }
        if (!r3d_) {
            r3d_ = std::make_unique<Renderer3D>(r_);
            if (!r3d_->ok()) { SDL_Log("felt faces off: %s", r3d_->error().c_str()); broken_ = true; r3d_.reset(); return nullptr; }
        }
        auto p = std::make_unique<Person>();
        std::string err;
        if (!load_model(pack_, "faces3d/" + id + ".gltf", p->model, err)) {
            SDL_Log("felt face %s: %s", id.c_str(), err.c_str());
            missing_[id] = true;
            return nullptr;
        }
        p->gpu = r3d_->upload(p->model);
        p->tex = SDL_CreateTexture(r_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, kSize, kSize);
        if (!p->gpu || !p->tex) { missing_[id] = true; if (p->tex) SDL_DestroyTexture(p->tex); return nullptr; }
        SDL_SetTextureScaleMode(p->tex, SDL_SCALEMODE_LINEAR);
        p->face.bind(p->model);
        it = people_.emplace(id, std::move(p)).first;
        forget_old(frame);
        it = people_.find(id);
    }
    Person& p = *it->second;
    if (p.frame == frame && p.ticks) return p.tex;
    const Uint64 now = SDL_GetTicks();
    const bool back = !p.ticks || p.frame + 2 < frame;  // just showed up (again)
    if (mood != p.mood) {
        p.face.set_mood(mood);
        if (back) for (int k = 0; k < 30; ++k) p.face.update(1.0f / 30);  // already in the mood when it opens
        p.face.talk(back ? 1.6f : 1.1f);
        p.mood = mood;
    } else if (back) {
        p.face.talk(1.4f);
    }
    const float dt = back ? 1.0f / 30 : std::clamp(float(now - p.ticks) / 1000.0f, 0.0f, 0.1f);
    p.face.update(dt);
    p.ticks = now;
    p.frame = frame;

    std::map<std::string, Mat4> xf;
    std::vector<std::string> hidden;
    p.face.pose(xf, hidden);
    std::vector<Renderer3D::Item> items(1);
    items[0].model = p.gpu;
    items[0].node_xf = &xf;
    items[0].hidden_nodes = &hidden;
    // Head and shoulders filling the picture: a 400 view from 70 units, cropped to (85,72)-(315,302).
    Camera cam;
    const Vec3 hc = p.face.head_center();
    cam.yaw = 1.5708f - 0.04f;  // facing the player
    cam.distance = 70.f;
    cam.target = {hc.x, hc.y - 2.6f, hc.z};
    constexpr float kView = 400, kCropX = 85, kCropY = 72, kCrop = 230;
    const int w = int(kView * kSize / kCrop + 0.5f);
    const float k = float(w) / kView;
    const float bg[4] = {0.227f, 0.224f, 0.243f, 1};  // the New Design card
    SDL_Texture* out = r3d_->draw(w, w, cam, items, bg);
    if (!out) return nullptr;
    SDL_Texture* before = SDL_GetRenderTarget(r_);
    SDL_SetRenderTarget(r_, p.tex);
    const SDL_FRect src{kCropX * k, kCropY * k, kCrop * k, kCrop * k};
    SDL_RenderTexture(r_, out, &src, nullptr);
    SDL_SetRenderTarget(r_, before);
    SDL_FlushRenderer(r_);  // the next person's draw reuses the 3D target
    return p.tex;
}

}  // namespace gh
