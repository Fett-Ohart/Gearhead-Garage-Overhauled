#include "intro.h"

#include <algorithm>
#include <cmath>

#include "assets.h"
#include "draw2d.h"

namespace gh {

namespace {

float clamp01(float v) { return std::clamp(v, 0.0f, 1.0f); }
float span(float t, float a, float b) { return clamp01((t - a) / (b - a)); }  // 0 before a, 1 after b
float ease_out(float p) { return 1 - (1 - p) * (1 - p) * (1 - p); }
float ease_back(float p) {  // overshoots a little, then settles
    const float c1 = 1.70158f, c3 = c1 + 1;
    return 1 + c3 * std::pow(p - 1, 3.0f) + c1 * std::pow(p - 1, 2.0f);
}
float ease_bounce(float p) {
    const float n = 7.5625f, d = 2.75f;
    if (p < 1 / d) return n * p * p;
    if (p < 2 / d) { p -= 1.5f / d; return n * p * p + 0.75f; }
    if (p < 2.5 / d) { p -= 2.25f / d; return n * p * p + 0.9375f; }
    p -= 2.625f / d;
    return n * p * p + 0.984375f;
}

// Timeline (ms from the start of the intro)
constexpr float kBgIn = 700;
constexpr float kDiscA = 150, kDiscB = 650;
constexpr float kWrenchA = 450, kWrenchB = 1150;
constexpr float kGearA = 850, kGearB = 1550;
constexpr float kLetterA = 1350, kLetterStep = 75, kLetterLen = 420;
constexpr float kRibbonA = 2450, kRibbonB = 2850;
constexpr float kRibbonTextA = 2700, kRibbonTextB = 3000;
constexpr float kGlintA = 3050, kGlintB = 3550;
constexpr float kGlint2A = 5400, kGlint2B = 5900;  // a second glint while the finished crest holds

}  // namespace

const std::vector<Intro::Cue>& Intro::cues() {
    static const std::vector<Cue> c = {
        {kWrenchB - 120, "sound/Sound16/ratchet/ratchet17.wav"},
        {kGearB - 150, "sound/Sound16/lock/lock10.wav"},
        {kRibbonA + 50, "sound/Sound16/klunk/klunk13.wav"},
    };
    return c;
}

bool Intro::load(const AssetPack& pack) {
    loaded_ = false;
    pieces_.clear();
    auto j = pack.load_json("intro/layout.json");
    if (!j || !j->contains("pieces")) return false;
    for (const auto& p : (*j)["pieces"]) {
        Piece q;
        q.name = p.value("name", "");
        q.x = p.value("x", 0.0f);
        q.y = p.value("y", 0.0f);
        q.angle = p.value("angle", 0.0f);
        q.w = p.value("w", 0.0f);
        q.h = p.value("h", 0.0f);
        if (!q.name.empty() && pack.exists("intro/" + q.name + ".png")) pieces_.push_back(q);
    }
    if (j->contains("crest")) crest_h_ = (*j)["crest"].value("h", 0.0f);
    credits_.clear();
    if (j->contains("credits") && (*j)["credits"].is_array())
        for (const auto& c : (*j)["credits"]) {
            Piece q;
            q.name = c.value("name", std::string());
            q.w = c.value("w", 0.0f);
            q.h = c.value("h", 0.0f);
            if (!q.name.empty() && q.h > 0 && pack.exists("intro/" + q.name + ".png")) credits_.push_back(q);
        }
    loaded_ = find("disc") && find("gear") && find("wrench") && find("ribbon") && pack.exists("intro/bg.jpg");
    return loaded_;
}

const Intro::Piece* Intro::find(const std::string& name) const {
    for (const auto& p : pieces_)
        if (p.name == name) return &p;
    return nullptr;
}

void Intro::draw(SDL_Renderer* r, Draw2D& d, float t, float alpha) const {
    if (!loaded_ || alpha <= 0) return;
    int lw = 0, lh = 0;
    SDL_RendererLogicalPresentation mode;
    SDL_GetRenderLogicalPresentation(r, &lw, &lh, &mode);
    if (lw <= 0 || lh <= 0) SDL_GetCurrentRenderOutputSize(r, &lw, &lh);
    const float W = float(lw), H = float(lh);
    const float k = H / 480.0f * 1.22f;              // view units -> render units (the crest a bit bigger than drawn)
    const float cx = W / 2, cy = H / 2 - 18 * k;     // the gear's middle
    alpha = clamp01(alpha);

    auto tex = [&](const std::string& name) {  // see-through edges and smooth turning, whatever the game's scaling
        SDL_Texture* t = d.image("intro/" + name + (name == "bg" ? ".jpg" : ".png"));
        if (t) {
            SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND);
            SDL_SetTextureScaleMode(t, SDL_SCALEMODE_LINEAR);
        }
        return t;
    };
    SDL_BlendMode piece_blend = SDL_BLENDMODE_BLEND;
    // one piece: centered at (x, y) view units from the crest center, scaled s, turned ang degrees (clockwise)
    auto piece = [&](const Piece& p, float x, float y, float s, float ang, float a, SDL_FlipMode flip = SDL_FLIP_NONE,
                     const SDL_FRect* src_frac = nullptr) {
        SDL_Texture* tx = tex(p.name);
        if (!tx || a <= 0 || s <= 0) return;
        float tw = 0, th = 0;
        SDL_GetTextureSize(tx, &tw, &th);
        SDL_FRect src{0, 0, tw, th};
        float w = p.w * s * k, h = p.h * s * k;
        float ox = 0;
        if (src_frac) {  // part of the piece (the ribbon unrolling from its middle)
            src = {src_frac->x * tw, src_frac->y * th, src_frac->w * tw, src_frac->h * th};
            ox = (src_frac->x + src_frac->w / 2 - 0.5f) * w;
            w *= src_frac->w;
            h *= src_frac->h;
        }
        SDL_FRect dst{cx + x * k + ox - w / 2, cy + y * k - h / 2, w, h};
        SDL_SetTextureAlphaModFloat(tx, clamp01(a) * alpha);
        SDL_SetTextureBlendMode(tx, piece_blend);
        SDL_RenderTextureRotated(r, tx, &src, &dst, ang, nullptr, flip);
        SDL_SetTextureAlphaModFloat(tx, 1.0f);
    };

    // backdrop: covers the whole canvas
    if (SDL_Texture* bg = tex("bg")) {
        float tw = 0, th = 0;
        SDL_GetTextureSize(bg, &tw, &th);
        const float s = std::max(W / tw, H / th);
        SDL_FRect dst{(W - tw * s) / 2, (H - th * s) / 2, tw * s, th * s};
        SDL_SetTextureAlphaModFloat(bg, span(t, 0, kBgIn) * alpha);
        SDL_RenderTexture(r, bg, nullptr, &dst);
        SDL_SetTextureAlphaModFloat(bg, 1.0f);
    }

    if (const Piece* p = find("disc")) {
        const float q = span(t, kDiscA, kDiscB);
        piece(*p, 0, 0, 0.35f + 0.65f * ease_back(q), 0, q * 2);
    }
    if (const Piece* p = find("wrench")) {
        const float q = ease_back(span(t, kWrenchA, kWrenchB));
        const float a = span(t, kWrenchA, kWrenchA + 180);
        const float ang = 100 + (p->angle - 100) * q;  // swings down from upright into the X
        piece(*p, 0, 0, 1, ang, a);
        piece(*p, 0, 0, 1, -ang, a, SDL_FLIP_HORIZONTAL);
    }
    if (const Piece* p = find("gear")) {
        const float q = span(t, kGearA, kGearB);
        const float spin = -300 * (1 - ease_out(q)) + std::max(0.0f, t - kGearB) * 0.012f;  // then turns slowly
        piece(*p, 0, 0, ease_back(q), spin, q * 3);
    }
    int li = 0;
    for (const auto& p : pieces_) {
        if (p.name.size() != 3 || p.name[0] != 'l') continue;
        const float a0 = kLetterA + kLetterStep * float(li++);
        const float q = span(t, a0, a0 + kLetterLen);
        if (q <= 0) continue;
        // drops in from further out along its own line from the center, bouncing to rest
        const float len = std::sqrt(p.x * p.x + p.y * p.y);
        const float out = 46 * (1 - ease_bounce(q));
        const float ux = len > 0 ? p.x / len : 0, uy = len > 0 ? p.y / len : -1;
        piece(p, p.x + ux * out, p.y + uy * out, 1, p.angle, span(t, a0, a0 + 120));
    }
    if (const Piece* p = find("ribbon")) {
        const float q = ease_out(span(t, kRibbonA, kRibbonB));
        if (q > 0) {
            SDL_FRect part{0.5f - q / 2, 0, q, 1};
            piece(*p, p->x, p->y, 1, 0, 1, SDL_FLIP_NONE, &part);
        }
    }
    if (const Piece* p = find("ribbon_text")) {
        const float q = span(t, kRibbonTextA, kRibbonTextB);
        piece(*p, p->x, p->y, 1.35f - 0.35f * ease_out(q), 0, q);
    }
    // The 1999 loading screen's logos and credits fade in one at a time, left to right along the bottom,
    // starting as the wrenches swing in.
    for (size_t i = 0; i < credits_.size(); ++i) {
        const Piece& c = credits_[i];
        SDL_Texture* tx = tex(c.name);
        const float a0 = kWrenchA + 380.0f * float(i);
        const float q = span(t, a0, a0 + 500);
        if (!tx || q <= 0) continue;
        const float u = H / 480.0f;                                   // screen units
        const float h = (c.name == "credit_snapon" ? 40.0f : 50.0f) * u, w = c.w / c.h * h;
        const float x = W * float(i + 1) / float(credits_.size() + 1) - w / 2;
        const float y = H - 14 * u - h + 8 * u * (1 - ease_out(q));
        SDL_FRect dst{x, y, w, h};
        SDL_SetTextureAlphaModFloat(tx, ease_out(q) * 0.92f * alpha);
        SDL_RenderTexture(r, tx, nullptr, &dst);
        SDL_SetTextureAlphaModFloat(tx, 1.0f);
    }
    const bool glint1 = t > kGlintA && t < kGlintB, glint2 = t > kGlint2A && t < kGlint2B;
    if (const Piece* rb = find("ribbon"); rb && (glint1 || glint2)) {  // the glint runs over the ribbon
        if (const Piece* g = find("glint"); g) {
            if (tex("glint")) {
                const float q = glint1 ? span(t, kGlintA, kGlintB) : span(t, kGlint2A, kGlint2B);
                SDL_Rect clip{int(cx + (rb->x - rb->w * 0.36f) * k), int(cy + (rb->y - rb->h * 0.5f) * k), int(rb->w * 0.72f * k),
                              int(rb->h * 0.9f * k)};
                SDL_SetRenderClipRect(r, &clip);
                piece_blend = SDL_BLENDMODE_ADD;
                piece(*g, rb->x - rb->w * 0.42f + rb->w * 0.84f * q, g->y, 1, 0, std::sin(q * 3.14159f));
                piece_blend = SDL_BLENDMODE_BLEND;
                SDL_SetRenderClipRect(r, nullptr);
            }
        }
    }
}

}  // namespace gh
