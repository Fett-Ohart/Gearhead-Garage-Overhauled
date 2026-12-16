#include "keepsakes.h"

#include <algorithm>
#include <cmath>

#include "achievements.h"
#include "ranks.h"

namespace gh::keepsakes {

namespace {
bool has_title(const Mechanic& m, const char* t) { return std::find(m.titles.begin(), m.titles.end(), std::string(t)) != m.titles.end(); }
}  // namespace

const std::vector<Keepsake>& all() {
    static const std::vector<Keepsake> v = {
        {"first_dollar", "First Dollar", "Finish your first job", Kind::frame, 0.35f, 0.55f, 0.30f},
        {"mystery_egg", "Mystery Easter Egg", "Save Easter morning for the Easter Bunny", Kind::egg, 0.75f, 0.62f, 0.86f},
        {"track_day", "Track Day Plaque", "Track Day Tuner (Chapter 3)", Kind::plaque, 0.20f, 0.45f, 0.25f},
        {"legends_poster", "Signed Poster", "Fix a racing legend's car", Kind::poster, 0.80f, 0.20f, 0.15f},
        {"two_wheel", "Two-Wheel Legend Plaque", "Finish Chapter 3", Kind::plaque, 0.12f, 0.12f, 0.13f},
        {"mud_cup", "Mud Season Cup", "Finish Chapter 4", Kind::cup, 0.55f, 0.42f, 0.25f},
        {"fair_ribbon", "County Fair Ribbon", "County Fair Champ", Kind::rosette, 0.15f, 0.30f, 0.75f},
        {"best_show", "Best of Show Cup", "Best of Show (Chapter 5)", Kind::cup, 0.78f, 0.78f, 0.82f},
        {"marshal", "Grand Marshal Rosette", "A Fourth of July parade", Kind::rosette, 0.80f, 0.12f, 0.15f},
        {"king_road", "King of the Road Plaque", "Finish Chapter 5", Kind::plaque, 0.70f, 0.52f, 0.18f},
    };
    return v;
}

bool earned(const Mechanic& m, const Keepsake& k) {
    const std::string id = k.id;
    if (id == "first_dollar") return m.random_done + m.completed_job_count() > 0;
    if (id == "track_day") return has_title(m, "Track Day Tuner");
    if (id == "legends_poster") return has_title(m, "Legends Mechanic");
    if (id == "two_wheel") return has_title(m, "Two-Wheel Legend");
    if (id == "mud_cup") return has_title(m, "Mud Season Champion");
    if (id == "fair_ribbon") return has_title(m, "County Fair Champ");
    if (id == "best_show") return has_title(m, "Best of Show");
    if (id == "marshal") return has_title(m, "Grand Marshal");
    if (id == "king_road") return has_title(m, "King of the Road");
    if (id == "mystery_egg") return has_title(m, "Some Bunny Special");  // nobody saw who left it
    return false;
}

std::vector<const Keepsake*> shelf(const Mechanic& m) {
    std::vector<const Keepsake*> out;
    for (const auto& k : all())
        if (earned(m, k) && int(out.size()) < kShelfMax) out.push_back(&k);
    return out;
}

bool vintage_chest(const Mechanic& m) { return has_title(m, "Hank's Pick"); }
bool racing_lift(const Mechanic& m) { return has_title(m, "Pit Crew Legend"); }

const std::vector<SignStyle>& sign_styles() {
    static const std::vector<SignStyle> v = {
        {"classic", "Classic", "Open from the start"},
        {"gas", "Old Gas Station", "Finish the original story"},
        {"neon", "Neon", "Reach Expert"},
        {"gold", "Owner Gold", "Beat Owner mode once"},
    };
    return v;
}

bool sign_open(const Mechanic& m, const std::string& id, bool owner) {
    if (id == "classic") return true;
    if (m.sandbox) return id != "gold" || owner;
    if (id == "gas") return badge_earned(m, "chapter_one");
    if (id == "neon") return m.skill >= 3;
    if (id == "gold") return owner;
    return false;
}

std::string sign(const Mechanic& m, bool owner) {
    if (m.office.is_object() && m.office.contains("sign") && m.office["sign"].is_string()) {
        const std::string s = m.office["sign"].get<std::string>();
        if (sign_open(m, s, owner)) return s;
    }
    std::string best = "classic";  // not chosen: the newest earned
    for (const auto& st : sign_styles())
        if (sign_open(m, st.id, owner)) best = st.id;
    return best;
}

void set_sign(Mechanic& m, const std::string& id) {
    if (!m.office.is_object()) m.office = nlohmann::json::object();
    m.office["sign"] = id;
}

std::string next_sign(const Mechanic& m, bool owner) {
    const auto& v = sign_styles();
    const std::string cur = sign(m, owner);
    size_t at = 0;
    for (size_t i = 0; i < v.size(); ++i) if (cur == v[i].id) at = i;
    for (size_t k = 1; k <= v.size(); ++k) {
        const auto& st = v[(at + k) % v.size()];
        if (sign_open(m, st.id, owner)) return st.id;
    }
    return cur;
}

bool lot_pump(const Mechanic& m) { return badge_earned(m, "every_last_job"); }
bool lot_clock(const Mechanic& m) { return m.random_done >= 100; }
bool lot_tow(const Mechanic& m) { return badge_earned(m, "king_of_the_road"); }

const std::vector<Uniform>& uniforms() {
    static const std::vector<Uniform> v = {
        {"gray", "Shop Gray", "Open from the start", 0.55f, 0.56f, 0.58f},
        {"navy", "Navy", "Reach Novice", 0.14f, 0.20f, 0.40f},
        {"red", "Pit Red", "Reach Handy", 0.62f, 0.12f, 0.10f},
        {"green", "Garage Green", "Reach Expert", 0.18f, 0.38f, 0.22f},
        {"black", "Black", "Reach Mekada", 0.10f, 0.10f, 0.11f},
        {"white", "Master White", "Reach Master Mekada", 0.92f, 0.92f, 0.90f},
        {"gold", "Gold Trim", "Beat Owner mode once", 0.16f, 0.30f, 0.20f},
    };
    return v;
}
const std::vector<Patch>& patches() {
    static const std::vector<Patch> v = {
        {"wrench", "Wrench", "Open from the start"}, {"gear", "Gear", "Reach Handy"}, {"piston", "Piston", "Reach Expert"},
        {"star", "Star", "Reach Mekada"}, {"crown", "Crown", "Reach Master Mekada"}, {"laurel", "Laurel", "Reach Grand Mekada"},
        {"crest", "Owner Crest", "Beat Owner mode once"},
    };
    return v;
}

namespace {
int need_tier(const std::string& id) {  // the rank tier each color or patch opens at (-1: Owner mode, 0 open)
    static const std::vector<std::pair<std::string, int>> t = {
        {"gray", 0}, {"navy", 1}, {"red", 2}, {"green", 3}, {"black", 4}, {"white", 5}, {"gold", -1},
        {"wrench", 0}, {"gear", 2}, {"piston", 3}, {"star", 4}, {"crown", 5}, {"laurel", 6}, {"crest", -1}};
    for (const auto& [k, v] : t) if (k == id) return v;
    return 99;
}
bool rank_open(const Mechanic& m, const std::string& id, bool owner) {
    const int n = need_tier(id);
    if (n < 0) return owner;
    return m.sandbox || ranks::tier(m) >= n;
}
std::string chosen(const Mechanic& m, const char* key) {
    if (!m.crew.is_object() || !m.crew.contains("uniform") || !m.crew["uniform"].is_object()) return {};
    return m.crew["uniform"].value(key, std::string());
}
void choose(Mechanic& m, const char* key, const std::string& id) {
    if (!m.crew.is_object()) m.crew = nlohmann::json::object();
    if (!m.crew.contains("uniform") || !m.crew["uniform"].is_object()) m.crew["uniform"] = nlohmann::json::object();
    m.crew["uniform"][key] = id;
}
template <class T>
const T& pick(const std::vector<T>& v, const Mechanic& m, bool owner, const char* key) {
    const std::string c = chosen(m, key);
    const T* best = &v.front();
    for (const auto& x : v) {
        if (!rank_open(m, x.id, owner)) continue;
        if (c == x.id) return x;
        best = &x;
    }
    return *best;
}
template <class T>
void step(const std::vector<T>& v, Mechanic& m, bool owner, const char* key, const std::string& cur) {
    size_t at = 0;
    for (size_t i = 0; i < v.size(); ++i) if (cur == v[i].id) at = i;
    for (size_t k = 1; k <= v.size(); ++k) {
        const auto& x = v[(at + k) % v.size()];
        if (rank_open(m, x.id, owner)) { choose(m, key, x.id); return; }
    }
}
}  // namespace

bool uniform_open(const Mechanic& m, const std::string& id, bool owner) { return rank_open(m, id, owner); }
bool patch_open(const Mechanic& m, const std::string& id, bool owner) { return rank_open(m, id, owner); }
const Uniform& uniform(const Mechanic& m, bool owner) { return pick(uniforms(), m, owner, "color"); }
const Patch& patch(const Mechanic& m, bool owner) { return pick(patches(), m, owner, "patch"); }
void next_uniform(Mechanic& m, bool owner) { step(uniforms(), m, owner, "color", uniform(m, owner).id); }
void next_patch(Mechanic& m, bool owner) { step(patches(), m, owner, "patch", patch(m, owner).id); }

std::vector<unsigned char> patch_picture(const std::string& id, int size) {
    std::vector<unsigned char> out(size_t(size) * size_t(size) * 4, 0);
    const bool crest = id == "crest";
    const float bg[3] = {crest ? 0.10f : 0.12f, crest ? 0.32f : 0.18f, crest ? 0.20f : 0.38f};
    const float rim[3] = {0.88f, 0.70f, 0.22f}, ink[3] = {0.95f, 0.93f, 0.86f};
    constexpr int kSub = 3;  // 3x3 samples a pixel: smooth edges
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            float acc[4] = {0, 0, 0, 0};
            for (int sy = 0; sy < kSub; ++sy)
                for (int sx = 0; sx < kSub; ++sx) {
                    // u, v in -1..1 from the badge's middle, v up
                    const float u = (float(x) + (float(sx) + 0.5f) / kSub) / float(size) * 2 - 1;
                    const float v = 1 - (float(y) + (float(sy) + 0.5f) / kSub) / float(size) * 2;
                    const float r = std::hypot(u, v), a = std::atan2(v, u);
                    if (r > 0.98f) continue;
                    const float* c = r > 0.84f ? rim : bg;
                    bool mark = false;
                    if (id == "wrench") {  // a wrench on the slant, an open jaw at the top right
                        const float p = (u + v) * 0.7071f, q = (v - u) * 0.7071f;
                        mark = (std::fabs(q) < 0.11f && p > -0.55f && p < 0.35f) ||
                               (std::hypot(p - 0.42f, q) < 0.24f && !(std::hypot(p - 0.52f, q) < 0.12f || (p > 0.5f && std::fabs(q) < 0.08f))) ||
                               std::hypot(p + 0.55f, q) < 0.15f;
                    } else if (id == "gear") {
                        const float tooth = std::fmod(a + 6.2831853f, 6.2831853f / 8) < 6.2831853f / 16 ? 0.62f : 0.5f;
                        mark = r < tooth && r > 0.2f;
                    } else if (id == "piston") {
                        mark = (std::fabs(u) < 0.32f && v > -0.05f && v < 0.5f && !(std::fabs(v - 0.3f) < 0.03f)) ||
                               (std::fabs(u) < 0.08f && v > -0.55f && v <= -0.05f) || std::hypot(u, v + 0.58f) < 0.13f;
                    } else if (id == "star" || id == "crest") {  // a five-point star (the crest: on a gold shield outline)
                        bool in = false;
                        for (int i = 0, j = 9; i < 10; j = i++) {
                            const float ai = 1.5708f + float(i) * 0.6283185f, aj = 1.5708f + float(j) * 0.6283185f;
                            const float ri = i % 2 ? 0.25f : 0.6f, rj = j % 2 ? 0.25f : 0.6f;
                            const float xi = ri * std::cos(ai), yi = ri * std::sin(ai) + (crest ? 0.06f : 0), xj = rj * std::cos(aj), yj = rj * std::sin(aj) + (crest ? 0.06f : 0);
                            if ((yi > v) != (yj > v) && u < (xj - xi) * (v - yi) / (yj - yi) + xi) in = !in;
                        }
                        mark = in;
                        if (crest) {  // the shield's outline round the star
                            const float half = v > -0.1f ? 0.55f : 0.55f * (v + 0.75f) / 0.65f;
                            const bool inside = v < 0.68f && v > -0.75f && std::fabs(u) < half;
                            const bool inner = v < 0.6f && v > -0.62f && std::fabs(u) < half - 0.08f;
                            mark = mark || (inside && !inner);
                        }
                    } else if (id == "crown") {
                        const float zig = 0.15f + 0.3f * std::fabs(std::fmod(u * 2.5f + 10.25f, 1.0f) - 0.5f) * 2;
                        mark = std::fabs(u) < 0.5f && v > -0.35f && v < zig;
                    } else if (id == "laurel") {  // two laurel branches curving up round the middle, leaves along the tangent
                        const float th0 = std::atan2(v, std::fabs(u));  // the angle up the branch on this side
                        if (std::fabs(r - 0.48f) < 0.025f && th0 > -1.25f && th0 < 1.0f) mark = true;  // the stem
                        for (int side = -1; side <= 1; side += 2)
                            for (int lf = 0; lf < 12; ++lf) {
                                const float th = -1.15f + float(lf / 2) * 0.38f;
                                const float out = lf % 2 ? 0.07f : -0.07f;  // leaves either side of the stem
                                const float lx = float(side) * (0.48f + out) * std::cos(th), ly = (0.48f + out) * std::sin(th) + 0.05f;
                                const float tilt = th + 1.5708f + (lf % 2 ? -0.5f : 0.5f);
                                const float tx = float(side) * std::cos(tilt), ty = std::sin(tilt);
                                const float du = u - lx, dv = v - ly, along = du * tx + dv * ty, across = -du * ty + dv * tx;
                                mark = mark || (along * along / 0.009f + across * across / 0.0025f < 1);
                            }
                        mark = mark || (std::fabs(u) < 0.08f && v < -0.42f && v > -0.6f);
                    }
                    if (mark) c = crest ? rim : ink;
                    for (int k = 0; k < 3; ++k) acc[k] += c[k];
                    acc[3] += 1;
                }
            unsigned char* d = &out[(size_t(y) * size_t(size) + size_t(x)) * 4];
            const float n = float(kSub * kSub);
            for (int k = 0; k < 3; ++k) d[k] = (unsigned char)(std::clamp(acc[3] > 0 ? acc[k] / acc[3] : 0.0f, 0.0f, 1.0f) * 255 + 0.5f);
            d[3] = (unsigned char)(acc[3] / n * 255 + 0.5f);
        }
    return out;
}

}  // namespace gh::keepsakes
