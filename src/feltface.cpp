#include "feltface.h"

#include <algorithm>
#include <cmath>

#include "model.h"

namespace gh {

namespace {

constexpr float kKit = 8.0f;  // model units per Blender kit unit (the exporter scales the face by 8)

Mat4 scale_about(Vec3 p, float sx, float sy, float sz) {
    Mat4 s;
    s.at(0, 0) = sx; s.at(1, 1) = sy; s.at(2, 2) = sz;
    return translate(p) * s * translate(p * -1.0f);
}
float approach(float v, float to, float rate, float dt) { return to + (v - to) * std::exp(-rate * dt); }
float smooth01(float x) { x = std::clamp(x, 0.0f, 1.0f); return x * x * (3 - 2 * x); }

}  // namespace

FeltMood felt_mood(const std::string& n) {
    FeltMood m;
    if (n == "happy") { m.bi = 0.03f; m.bm = 0.05f; m.bo = 0.03f; m.lid = 0.42f; m.corner = 0.3f; }
    else if (n == "excited" || n == "starstruck") { m.bi = 0.1f; m.bm = 0.12f; m.bo = 0.08f; m.lid = 0.06f; m.corner = 0.24f; m.open = 0.07f; m.sway = 1.6f; }
    else if (n == "angry") { m.bi = -0.14f; m.bm = -0.05f; m.bo = 0.02f; m.bx = 0.045f; m.lid = 0.42f; m.corner = -0.12f; m.blush = 1; m.furrow = 1; m.steam = 1; }
    else if (n == "sad" || n == "exhausted") { m.bi = 0.1f; m.bm = 0.03f; m.bo = -0.04f; m.lid = n == "sad" ? 0.5f : 0.62f; m.corner = -0.14f; m.look_y = -0.03f; m.sway = 0.5f; }
    else if (n == "crying" || n == "tears") { m.bi = 0.13f; m.bm = 0.04f; m.bo = -0.05f; m.lid = 0.6f; m.corner = -0.16f; m.open = 0.03f; m.tears = 1; m.look_y = -0.02f; }
    else if (n == "embarrassed") { m.bi = 0.07f; m.bm = 0.04f; m.lid = 0.4f; m.corner = 0.08f; m.blush = 1; m.look_x = -0.035f; m.look_y = -0.02f; }
    else if (n == "worried") { m.bi = 0.12f; m.bm = 0.06f; m.lid = 0.12f; m.corner = -0.08f; m.sweat = 1; m.fwrinkle = 1; m.sway = 1.5f; }
    else if (n == "panicked" || n == "shocked") { m.bi = 0.14f; m.bm = 0.12f; m.bo = 0.06f; m.lid = 0.0f; m.corner = -0.1f; m.open = 0.08f; m.sweat = n == "panicked"; m.fwrinkle = 1; m.sway = 1.8f; }
    else if (n == "smug") { m.bi = -0.02f; m.bm = 0.02f; m.bo = 0.06f; m.lid = 0.55f; m.corner = 0.18f; m.look_x = 0.02f; }
    else if (n == "shifty") { m.bi = -0.05f; m.lid = 0.5f; m.corner = -0.04f; m.look_x = 0.04f; m.sway = 1.4f; }
    else if (n == "unimpressed") { m.bi = -0.03f; m.bo = -0.02f; m.lid = 0.6f; m.corner = -0.06f; m.sway = 0.6f; }
    return m;
}

void FeltFace::bind(const Model& m) {
    pivot_.clear(); nodes_.clear();
    for (const auto& p : m.parts)
        if (!pivot_.count(p.node)) { pivot_[p.node] = p.pivot; nodes_.push_back(p.node); }
    Vec3 a = pivot_.count("eye_l") ? pivot_["eye_l"] : Vec3{0, 0, 0}, b = pivot_.count("eye_r") ? pivot_["eye_r"] : a;
    head_c_ = (a + b) * 0.5f;
    cur_ = target_ = felt_mood("neutral");
}

void FeltFace::set_mood(const std::string& name) {
    if ((name == "panicked" || name == "shocked") && mood_ != name) pop_t_ = 0;  // the cap jumps off his head
    mood_ = name; target_ = felt_mood(name);
}
void FeltFace::talk(float s) { talk_left_ = std::max(talk_left_, s); }
void FeltFace::set_mouth(float open) { mouth_voice_ = open; }
void FeltFace::react(const std::string& what) {
    if (what == "pop") { pop_t_ = 0; return; }
    react_ = what; react_t_ = 0;
}

void FeltFace::update(float dt) {
    t_ += dt;
    const float r = 9.0f;  // mood blend rate (~0.3 s)
    float* c[] = {&cur_.bi, &cur_.bm, &cur_.bo, &cur_.bx, &cur_.lid, &cur_.corner, &cur_.open, &cur_.look_x, &cur_.look_y,
                  &cur_.blush, &cur_.tears, &cur_.sweat, &cur_.furrow, &cur_.fwrinkle, &cur_.sway, &cur_.steam};
    const float* g[] = {&target_.bi, &target_.bm, &target_.bo, &target_.bx, &target_.lid, &target_.corner, &target_.open,
                        &target_.look_x, &target_.look_y, &target_.blush, &target_.tears, &target_.sweat, &target_.furrow,
                        &target_.fwrinkle, &target_.sway, &target_.steam};
    for (size_t i = 0; i < std::size(c); ++i) *c[i] = approach(*c[i], *g[i], r, dt);
    // blinks: every 2-5.5 s, now and then a double blink; a blink takes ~0.2 s
    if (blink_t_ < 0 && t_ >= blink_at_) blink_t_ = 0;
    if (blink_t_ >= 0) {
        blink_t_ += dt;
        if (blink_t_ > 0.21f) {
            blink_t_ = -1;
            if (double_blink_) { double_blink_ = false; blink_at_ = t_ + 0.1f; }
            else { double_blink_ = rnd(0, 1) < 0.2f; blink_at_ = t_ + (double_blink_ ? 0.1f : rnd(2.0f, 5.5f)); }
        }
    }
    // glances: a quick eye move to a new spot every 0.8-3 s (worried / shifty: more often)
    if (t_ >= look_at_) {
        const float busy = std::max(1.0f, cur_.sway);
        gtx_ = rnd(-0.03f, 0.03f) * busy; gty_ = rnd(-0.015f, 0.012f);
        if (rnd(0, 1) < 0.35f) gtx_ = gty_ = 0;  // back to you
        look_at_ = t_ + rnd(0.8f, 3.0f) / busy;
    }
    gx_ = approach(gx_, gtx_, 28, dt); gy_ = approach(gy_, gty_, 28, dt);
    // talking: a new mouth opening every syllable (~0.11-0.2 s)
    if (talk_left_ > 0) {
        talk_left_ -= dt;
        if (t_ >= syllable_at_) {
            mouth_target_ = rnd(0, 1) < 0.2f ? 0.0f : rnd(0.025f, 0.07f);
            if (mouth_target_ > 0) ++syll_;
            syllable_at_ = t_ + rnd(0.11f, 0.2f);
        }
    } else mouth_target_ = 0;
    mouth_ = mouth_voice_ >= 0 ? approach(mouth_, mouth_voice_, 30, dt) : approach(mouth_, mouth_target_, 22, dt);
    if (react_t_ >= 0) { react_t_ += dt; if (react_t_ > 1.2f) react_t_ = -1; }
    if (pop_t_ >= 0) { pop_t_ += dt; if (pop_t_ > 1.1f) pop_t_ = -1; }
}

void FeltFace::pose(std::map<std::string, Mat4>& xf, std::vector<std::string>& hidden) const {
    xf.clear(); hidden.clear();
    const float K = kKit;
    const float sw = cur_.sway;
    // breathing and head motion
    const float breath = std::sin(t_ * 1.6f);
    float yaw = (0.05f * std::sin(t_ * 0.53f) + 0.025f * std::sin(t_ * 1.31f + 1.0f)) * sw;
    float nod = (0.02f * std::sin(t_ * 0.71f + 2.0f) + 0.01f * breath) * sw;
    float tilt = 0.03f * std::sin(t_ * 0.43f + 0.5f) * sw;
    if (talk_left_ > 0) nod += mouth_ * 0.6f;  // the head bobs a little with the words
    if (cur_.tears > 0.5f) { tilt += 0.05f; nod += 0.06f + 0.015f * std::sin(t_ * 17.0f); }  // crying: head down, sobbing
    if (cur_.lid > 0.55f && cur_.bi > 0.05f) nod += 0.05f;  // sad: head lowered
    if (react_t_ >= 0) {
        const float e = std::sin(std::min(react_t_ / 1.2f, 1.0f) * 3.14159f);  // in and out
        if (react_ == "nod") nod += 0.16f * std::sin(react_t_ * 13.0f) * e;
        else if (react_ == "shake") yaw += 0.18f * std::sin(react_t_ * 15.0f) * e;
        else if (react_ == "shrug") { tilt += 0.1f * e; }
    }
    if (cur_.steam > 0.3f) { yaw += 0.012f * cur_.steam * std::sin(t_ * 53.0f); tilt += 0.008f * cur_.steam * std::sin(t_ * 41.0f); }  // fuming: a tremble
    const Vec3 neck{0, -1.1f * K, -0.05f * K};
    const Mat4 H = translate(neck + Vec3{0, 0.04f * breath, 0}) * rotate({0, 1, 0}, yaw) * rotate({1, 0, 0}, nod) *
                   rotate({0, 0, 1}, tilt) * translate(neck * -1.0f);
    float shrug = react_t_ >= 0 && react_ == "shrug" ? std::sin(std::min(react_t_ / 1.2f, 1.0f) * 3.14159f) : 0;
    float sob = cur_.tears > 0.5f ? std::max(0.0f, std::sin(t_ * 17.0f)) * 0.012f : 0;
    const Mat4 B = translate({0, (0.06f + 0.0f) * breath + shrug * 0.5f + sob * K, 0}) *
                   scale_about({0, -2.4f * K, 0}, 1 + 0.006f * breath, 1 + 0.012f * breath, 1 + 0.008f * breath);
    auto pv = [&](const std::string& n) { auto f = pivot_.find(n); return f == pivot_.end() ? Vec3{0, 0, 0} : f->second; };
    auto hide = [&](const std::string& n) { hidden.push_back(n); };
    // shown extras grow in (scale about their own center) rather than pop
    auto extra = [&](const std::string& n, float amount) {
        if (amount < 0.04f) { hide(n); return; }
        xf[n] = H * scale_about(pv(n), smooth01(amount), smooth01(amount), smooth01(amount));
    };
    // blink: shut over 0.07 s, hold 0.04 s, open over 0.1 s
    float bl = 0;
    if (blink_t_ >= 0) bl = blink_t_ < 0.07f ? blink_t_ / 0.07f : blink_t_ < 0.11f ? 1.0f : 1.0f - (blink_t_ - 0.11f) / 0.1f;
    const float lid = cur_.lid + (1.0f - cur_.lid) * smooth01(bl);
    for (const auto& n : nodes_) {
        if (n.rfind("body_", 0) == 0) { xf[n] = B; continue; }
        const bool left = !n.empty() && n.back() == 'l';
        if (n.rfind("lid_", 0) == 0) {
            const Vec3 c = pv(n);
            xf[n] = H * translate(c) * rotate({1, 0, 0}, (lid - 0.32f) * 2.618f) * translate(c * -1.0f);
        } else if (n.rfind("lash_", 0) == 0) {
            if (lid < 0.9f) hide(n); else xf[n] = H;
        } else if (n.rfind("iris_", 0) == 0 || n.rfind("pupil_", 0) == 0) {
            const float k = n[0] == 'p' ? 1.15f : 1.0f;
            xf[n] = H * translate(Vec3{(cur_.look_x + gx_) * k, (cur_.look_y + gy_) * k, 0} * K);
            if (lid > 0.9f) hide(n);
        } else if (n.rfind("brow_", 0) == 0 && n.size() == 7) {
            const float u = float(n[6] - '0') / 4.0f, sx = left ? -1.0f : 1.0f;
            const float off = cur_.bi * (1 - u) * (1 - u) + 2 * cur_.bm * u * (1 - u) + cur_.bo * u * u;
            // a lowered brow rides out over the brow ridge instead of sinking into it
            xf[n] = H * translate(Vec3{sx * cur_.bx * (1 - u), off, std::max(0.0f, -off) * 0.7f + cur_.bx * (1 - u) * 0.4f} * K);
        } else if (n.rfind("lipu", 0) == 0 || n.rfind("lipd", 0) == 0) {
            const Vec3 c = pv(n);
            const float x = c.x / K, w = std::pow(std::abs(x) / 0.2f, 2.0f);
            const float open = cur_.open + mouth_;
            float dy = cur_.corner * w;
            if (n[3] == 'd') dy -= open - 0.05f;           // the rig's lower lip sits 0.05 down
            else dy += open * 0.15f;
            xf[n] = H * translate(Vec3{0, dy, 0} * K);
        } else if (n == "mouth_in" || n == "teeth") {
            const float open = cur_.open + mouth_;
            if (open < 0.012f) hide(n);
            else { const Vec3 c = pv(n); xf[n] = H * translate(Vec3{0, -(open - 0.05f) * 0.5f * K, 0}) * scale_about(c, 1, std::min(open / 0.05f, 1.6f), 1); }
        } else if (n.rfind("blush_", 0) == 0) extra(n, cur_.blush);
        else if (n.rfind("tear_", 0) == 0) extra(n, cur_.tears);
        else if (n == "sweat") {
            if (cur_.sweat < 0.04f) hide(n);
            else xf[n] = H * translate({0, -std::fmod(t_ * 0.08f, 0.12f) * K, 0}) * scale_about(pv(n), smooth01(cur_.sweat), smooth01(cur_.sweat), smooth01(cur_.sweat));
        } else if (n.rfind("drop_", 0) == 0 && n.size() == 7) {  // crying: tears spurt out in arcs, a fountain each side
            if (cur_.tears < 0.5f || n[6] > '2') { hide(n); continue; }  // three drops a side, spaced apart
            const float sx = n[5] == 'l' ? -1.0f : 1.0f, P = 0.85f;
            // the drops break off the stream's tip (tau 0.6) and fall on along the same arc
            const float tau = 0.58f + std::fmod(t_ + float(n[6] - '0') * P / 3.0f + (sx > 0 ? 0.07f : 0.0f), P) * 0.35f / P;
            const float push = 1.0f + 0.25f * std::sin(t_ * 17.0f);  // in time with the sobs
            const Vec3 d{sx * 1.1f * tau, (0.85f - 2.3f * tau) * tau, 0.35f * tau};
            const float sc = smooth01((tau - 0.58f) / 0.05f) * (1.0f - smooth01((tau - 0.8f) / 0.13f)) * smooth01((cur_.tears - 0.5f) * 2);
            xf[n] = H * translate(d * K) * scale_about(pv(n), 1.3f * sc, 1.3f * sc * (1 + tau), 1.3f * sc);
        } else if (n.rfind("stream_", 0) == 0) {  // crying: a steady arcing stream from each eye, gushing with the sobs
            if (cur_.tears < 0.5f) { hide(n); continue; }
            const float sc = smooth01((cur_.tears - 0.5f) * 2) * (0.92f + 0.1f * std::sin(t_ * 17.0f) + 0.03f * std::sin(t_ * 29.0f));
            const float w = 1.0f + 0.15f * std::sin(t_ * 23.0f + (n.back() == 'l' ? 0.0f : 1.3f));  // the water wobbles thicker / thinner
            xf[n] = H * scale_about(pv(n), sc * w, sc, sc * w);
        } else if (n.rfind("swd", 0) == 0) {  // worried: a steady trickle of sweat down the temple and cheek
            if (cur_.sweat < 0.04f) { hide(n); continue; }
            const float P = 1.6f, u = std::fmod(t_ + float(n[3] - '0') * P / 4.0f, P) / P;
            const Vec3 d{0.06f * u, -0.8f * u * u, -0.12f * u};
            const float sc = smooth01(u / 0.15f) * (1.0f - smooth01((u - 0.8f) / 0.2f)) * smooth01(cur_.sweat);
            xf[n] = H * translate(d * K) * scale_about(pv(n), 1.6f * sc, 1.6f * sc * (1 + 0.4f * u), 1.6f * sc);
        } else if (n.rfind("puff_", 0) == 0 && n.size() == 7) {  // fuming: felt steam puffs from the ears
            if (cur_.steam < 0.04f) { hide(n); continue; }
            const float sx = n[5] == 'l' ? -1.0f : 1.0f, P = 1.0f;
            const float u = std::fmod(t_ + float(n[6] - '0') * P / 3.0f + (sx > 0 ? 0.15f : 0.0f), P) / P;
            const Vec3 d{sx * 0.3f * u, 0.65f * u, 0.05f * u};
            const float sc = std::sin(3.14159f * u) * (0.6f + 0.8f * u) * smooth01(cur_.steam);
            xf[n] = H * translate(d * K) * scale_about(pv(n), sc, sc, sc);
        } else if (n.rfind("cap_", 0) == 0) {  // shocked: the cap jumps up and drops back with a little bounce
            Mat4 m = H;
            if (pop_t_ >= 0) {
                const float a = pop_t_ < 0.55f ? std::sin(3.14159f * pop_t_ / 0.55f) : 0.18f * std::sin(3.14159f * (pop_t_ - 0.55f) / 0.25f) * (pop_t_ < 0.8f ? 1.0f : 0.0f);
                const Vec3 cc{0, 1.15f * K, -0.1f * K};
                m = H * translate(Vec3{0, 0.4f * a, 0} * K) * translate(cc) * rotate({1, 0, 0}, -0.35f * a) * rotate({0, 0, 1}, 0.12f * a) * translate(cc * -1.0f);
            }
            xf[n] = m;
        } else if (n == "furrow") extra(n, cur_.furrow);
        else if (n == "fwr") extra(n, cur_.fwrinkle);
        else xf[n] = H;
    }
    // the model keeps each part around its own origin (the pivot): place it there first
}

}  // namespace gh
