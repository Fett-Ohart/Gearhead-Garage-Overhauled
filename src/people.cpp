// People made in 3D (Enhanced): see people.h.
#include "people.h"

#include <algorithm>
#include <cmath>
#include <functional>

#include "outdoor_build.h"

namespace gh {
namespace {

using outdoor::Builder;
using outdoor::Rng;
using outdoor::put;
using outdoor::blank;

constexpr float kPi = 3.14159265f;

struct Rgb { float r, g, b; };
Rgb rgb(uint32_t c) { return {float((c >> 16) & 255) / 255.0f, float((c >> 8) & 255) / 255.0f, float(c & 255) / 255.0f}; }
Rgb mix(Rgb a, Rgb b, float k) { return {a.r + (b.r - a.r) * k, a.g + (b.g - a.g) * k, a.b + (b.b - a.b) * k}; }
Rgb shade(Rgb a, float k) { return {a.r * k, a.g * k, a.b * k}; }
float smooth(float e0, float e1, float x) {
    const float t = std::clamp((x - e0) / (e1 - e0), 0.0f, 1.0f);
    return t * t * (3 - 2 * t);
}
// 0 -> 1 -> 0 over [a, d], flat at 1 from b to c
float bump(float x, float a, float b, float c, float d) { return smooth(a, b, x) * (1 - smooth(c, d, x)); }

// ---- body measurements ------------------------------------------------------------------------------------

struct Dims {
    float H, sh_hw, waist_hw, hip_hw, chest_rz, belly, bust, limb, stoop;
    float knee, hip, waist, chest, armpit, shoulder, neck, head_c, head_rx, head_ry, head_rz;
    float arm_x, sh_y, elbow_y, wrist_y, hand_len, leg_x, ankle;
};

Dims dims(const PersonLook& p) {
    Dims d{};
    const float w = std::clamp(float(p.build), 0.0f, 2.0f) * 0.5f;  // 0 slim .. 1 heavy
    if (!p.woman) {
        d.H = 178 - 3 * w; d.sh_hw = 20 + 2.5f * w; d.waist_hw = 13.5f + 6.5f * w; d.hip_hw = 15.5f + 4.5f * w;
        d.chest_rz = 10.5f + 3 * w; d.belly = 7 * w * w; d.bust = 0; d.limb = 0.95f + 0.35f * w;
        d.head_rx = 8.0f; d.head_ry = 11.6f; d.head_rz = 10.2f;
    } else {
        d.H = 165 - 2 * w; d.sh_hw = 17 + 2.5f * w; d.waist_hw = 11.5f + 6.5f * w; d.hip_hw = 17 + 5 * w;
        d.chest_rz = 9.5f + 3 * w; d.bust = 3.2f + 2 * w; d.belly = 4 * w * w; d.limb = 0.84f + 0.36f * w;
        d.head_rx = 7.6f; d.head_ry = 11.0f; d.head_rz = 9.7f;
    }
    if (p.age == 2) { d.H -= 6; d.stoop = 0.13f; d.belly += 1.5f; d.waist_hw += 1; }
    if (p.age == 0) { d.H += 1; d.belly *= 0.5f; }
    if (p.teen) { d.H -= 7; d.belly = 0; d.sh_hw -= 1.5f; d.waist_hw -= 1; d.limb *= 0.92f; }
    const float H = d.H;
    d.knee = 0.285f * H; d.hip = 0.525f * H; d.waist = 0.615f * H; d.chest = 0.715f * H; d.armpit = 0.762f * H;
    d.shoulder = 0.818f * H; d.neck = 0.845f * H;
    d.head_c = H - d.head_ry;
    d.arm_x = d.sh_hw + 0.2f; d.sh_y = d.shoulder - 2;
    d.elbow_y = d.sh_y - 0.186f * H; d.wrist_y = d.elbow_y - 0.146f * H; d.hand_len = 0.105f * H;
    d.leg_x = d.hip_hw * 0.46f; d.ankle = 0.048f * H;
    return d;
}

// ---- mesh helpers -----------------------------------------------------------------------------------------

struct Ring { Vec3 c; float ru, rv; };
using Keep = std::function<bool(Vec3)>;

// A tube through rings (each an ellipse about its center, radius ru along U and rv along V), angles a0..a1 around.
// Smooth normals. keep: a quad is made only when all four corners pass. urep/vrep: texture repeats.
void loft(Builder& b, const std::vector<Ring>& rings, Vec3 U, Vec3 V, int segs, const Keep& keep = nullptr,
          float a0 = 0, float a1 = 2 * kPi, float urep = 1, float vrep = 1) {
    const int nr = int(rings.size());
    if (nr < 2) return;
    const bool full = std::fabs(a1 - a0 - 2 * kPi) < 1e-3f;
    const int ns = segs + 1;
    std::vector<Vec3> P(size_t(nr * ns)), N(size_t(nr * ns));
    auto at = [&](int j, int i) -> Vec3& { return P[size_t(j * ns + i)]; };
    for (int j = 0; j < nr; ++j)
        for (int i = 0; i < ns; ++i) {
            const float a = a0 + (a1 - a0) * float(i) / float(segs);
            at(j, i) = rings[size_t(j)].c + U * (rings[size_t(j)].ru * std::cos(a)) + V * (rings[size_t(j)].rv * std::sin(a));
        }
    const Vec3 axis = normalize(cross(U, V));
    for (int j = 0; j < nr; ++j)
        for (int i = 0; i < ns; ++i) {
            const int ip = full ? (i + 1) % segs : std::min(i + 1, segs), im = full ? (i + segs - 1) % segs : std::max(i - 1, 0);
            const int jp = std::min(j + 1, nr - 1), jm = std::max(j - 1, 0);
            Vec3 n = cross(at(jp, i) - at(jm, i), at(j, ip) - at(j, im));
            const Vec3 radial = at(j, i) - rings[size_t(j)].c;
            if (length(n) < 1e-6f) {  // a closed end: point along the axis
                n = length(radial) > 1e-4f ? radial : axis * (j == 0 ? -1.0f : 1.0f) * (dot(at(jp, i) - at(jm, i), axis) >= 0 ? 1.0f : -1.0f);
                if (j == 0 && length(radial) <= 1e-4f) n = (rings[0].c - rings[1].c);
                if (j == nr - 1 && length(radial) <= 1e-4f) n = (rings[size_t(nr - 1)].c - rings[size_t(nr - 2)].c);
            }
            n = normalize(n);
            if (length(radial) > 1e-4f && dot(n, radial) < 0) n = n * -1.0f;
            N[size_t(j * ns + i)] = n;
        }
    for (int j = 0; j + 1 < nr; ++j)
        for (int i = 0; i < segs; ++i) {
            const int q[4][2] = {{j, i}, {j, i + 1}, {j + 1, i + 1}, {j + 1, i}};
            if (keep) {
                bool ok = true;
                for (const auto& c : q) ok = ok && keep(at(c[0], c[1]));
                if (!ok) continue;
            }
            auto v = [&](int k) {
                const int jj = q[k][0], ii = q[k][1];
                b.vert(at(jj, ii), N[size_t(jj * ns + ii)], float(ii) / float(segs) * urep, float(jj) / float(nr - 1) * vrep);
            };
            v(0); v(1); v(2);
            v(0); v(2); v(3);
        }
}

// An ellipsoid about c (radii rx, ry, rz along x, y, z).
void ellipsoid(Builder& b, Vec3 c, float rx, float ry, float rz, int segs = 14, int rings = 8, const Keep& keep = nullptr) {
    std::vector<Ring> rs;
    for (int j = 0; j <= rings; ++j) {
        const float e = -kPi / 2 + kPi * float(j) / float(rings);
        rs.push_back({c + Vec3{0, ry * std::sin(e), 0}, rx * std::cos(e), rz * std::cos(e)});
    }
    loft(b, rs, {1, 0, 0}, {0, 0, 1}, segs, keep);
}

// An upright tube: (y, center x offset, center z offset, rx, rz) per ring, about x0.
struct VRing { float y, dz, rx, rz; };
void vtube(Builder& b, float x0, const std::vector<VRing>& rs, int segs = 12, const Keep& keep = nullptr, float urep = 1, float vrep = 1) {
    std::vector<Ring> rings;
    for (const auto& r : rs) rings.push_back({{x0, r.y, r.dz}, r.rx, r.rz});
    loft(b, rings, {1, 0, 0}, {0, 0, 1}, segs, keep, 0, 2 * kPi, urep, vrep);
}

void begin(Builder& b, const std::string& node, Rgb c, int tex = -1) { b.begin(node, c.r, c.g, c.b, tex); }

Image plaid_image(Rgb base, uint32_t seed) {
    const int n = 32;
    Image im = blank(n, n);
    Rng r{seed * 7919u + 3};
    const Rgb dark = shade(base, 0.45f), light = mix(base, {0.95f, 0.93f, 0.88f}, 0.55f);
    const int w1 = 6 + int(r.next() * 4), w2 = 2;
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const bool bi = (i % 16) < w1, bj = (j % 16) < w1;
            const bool li = (i % 16) == 11 || (i % 16) == 11 + w2 - 1, lj = (j % 16) == 11 || (j % 16) == 11 + w2 - 1;
            Rgb c = base;
            if (bi && bj) c = dark;
            else if (bi || bj) c = mix(base, dark, 0.55f);
            if (li || lj) c = mix(c, light, 0.7f);
            put(im, i, j, c.r, c.g, c.b);
        }
    return im;
}

Image paddle_card(int number) {  // cream card, black number, red rim, round (transparent corners)
    const int n = 64;
    Image im = blank(n, n, 0);
    for (int j = 0; j < n; ++j)
        for (int i = 0; i < n; ++i) {
            const float dx = (i + 0.5f) / n - 0.5f, dy = (j + 0.5f) / n - 0.5f, r = std::sqrt(dx * dx + dy * dy);
            if (r > 0.49f) continue;
            if (r > 0.44f) put(im, i, j, 0.55f, 0.10f, 0.08f);
            else put(im, i, j, 0.92f, 0.88f, 0.76f);
        }
    const std::string t = std::to_string(number);
    int px = 3;
    while (px > 1 && outdoor::text_width(t, px) > n - 16) --px;
    outdoor::paint_text(im, t, (n - outdoor::text_width(t, px)) / 2, (n - 7 * px) / 2, px, 0.08f, 0.08f, 0.08f);
    return im;
}

bool is(const std::string& v, std::initializer_list<const char*> any) {
    for (const char* a : any) if (v == a) return true;
    return false;
}

std::string hex(uint32_t c) {
    char s[8];
    snprintf(s, sizeof s, "#%06x", c & 0xffffff);
    return s;
}
bool parse_hex(const nlohmann::json& j, uint32_t& out) {
    if (!j.is_string()) return false;
    std::string s = j.get<std::string>();
    if (!s.empty() && s[0] == '#') s.erase(0, 1);
    if (s.size() != 6 || s.find_first_not_of("0123456789abcdefABCDEF") != std::string::npos) return false;
    out = uint32_t(std::stoul(s, nullptr, 16));
    return true;
}

}  // namespace

// ---- recipes ----------------------------------------------------------------------------------------------

PersonLook person_look(uint32_t seed) {
    Rng r{seed * 2654435761u + 977};
    auto pick = [&](int n) { return std::min(n - 1, int(r.next() * float(n))); };
    PersonLook p;
    p.woman = r.next() < 0.42f;
    p.build = pick(3);
    p.age = r.next() < 0.3f ? 0 : r.next() < 0.6f ? 1 : 2;
    p.skin = pick(6);
    static const uint32_t hair_young[] = {0x1c1410, 0x3a2416, 0x5a3a22, 0x7a4a2a, 0x9a6a3a, 0xc0904a, 0x2a1a10, 0x8a3a1a};
    static const uint32_t hair_old[] = {0x9a9590, 0xb8b4ae, 0xd8d6d0, 0x6a625a, 0x4a3a2e};
    p.hair_colour = p.age == 2 ? hair_old[pick(5)] : hair_young[pick(8)];
    if (p.skin >= 4 && r.next() < 0.7f && p.age < 2) p.hair_colour = 0x161210;
    if (p.woman) {
        static const char* hs[] = {"long", "ponytail", "bun", "bob", "curly", "short"};
        p.hair = hs[pick(6)];
    } else {
        static const char* hs[] = {"short", "short", "slick", "curly", "combover", "bald", "spiky", "short"};
        p.hair = hs[pick(8)];
        if (p.age == 2 && r.next() < 0.35f) p.hair = r.next() < 0.5f ? "bald" : "combover";
        if (p.age == 0 && (p.hair == "bald" || p.hair == "combover")) p.hair = "short";
    }
    static const uint32_t hats[] = {0x8a2a20, 0x24365a, 0xd8d2c0, 0x3a4a2a, 0x2a2a2c, 0xb08a4a, 0x6a4a2a, 0xc86a1a};
    const float hr = r.next();
    if (hr < 0.24f) p.hat = "cap";
    else if (hr < 0.33f) p.hat = p.woman ? "sunhat" : "cowboy";
    else if (hr < 0.40f) p.hat = p.woman ? "beanie" : "flatcap";
    else if (hr < 0.45f) p.hat = "beanie";
    p.hat_colour = hats[pick(8)];
    if (p.hat == "cowboy") { static const uint32_t cw[] = {0x6a4a2a, 0x3a2a1c, 0xb09a72, 0x1c1a18}; p.hat_colour = cw[pick(4)]; }
    static const uint32_t tops[] = {0x3a5070, 0x7a2a22, 0x8a7a52, 0x4a5a30, 0x66666a, 0x5a3a26, 0x2a2a2e, 0x9e9a8e,
                                    0x2e4a6a, 0xa0522d, 0x3c6e6e, 0x6e2e4a};
    p.top_colour = tops[pick(12)];
    if (p.woman) {
        static const char* ts[] = {"blouse", "tshirt", "flannel", "hoodie", "workjacket", "blazer"};
        p.top = ts[pick(6)];
    } else {
        static const char* ts[] = {"tshirt", "flannel", "flannel", "workjacket", "overalls", "hoodie", "blazer", "vest"};
        p.top = ts[pick(8)];
    }
    static const uint32_t legs[] = {0x2c3a52, 0x3a4660, 0x4a4238, 0x6a5e48, 0x2a2a2c, 0x5a5a5e};
    p.legs_colour = legs[pick(6)];
    if (p.top == "overalls") p.legs_colour = r.next() < 0.6f ? 0x34486a : 0x6a5a3a;
    const float gr = r.next();
    p.glasses = gr < (p.age == 2 ? 0.45f : 0.15f) ? "round" : gr > 0.95f ? "shades" : "none";
    if (!p.woman) {
        const float br = r.next();
        p.beard = br < 0.15f ? "stubble" : br < 0.27f ? "full" : br < 0.35f ? "moustache" : br < 0.38f ? "goatee" : "none";
    }
    if (p.woman && r.next() < 0.3f) p.earrings = r.next() < 0.5f ? "gold" : "silver";
    return p;
}

PersonLook person_look_from_json(const nlohmann::json& j) {
    PersonLook p;
    if (!j.is_object()) return p;
    auto str = [&](const char* k, std::string& out) { if (auto it = j.find(k); it != j.end() && it->is_string()) out = it->get<std::string>(); };
    auto col = [&](const char* k, uint32_t& out) { if (auto it = j.find(k); it != j.end()) parse_hex(*it, out); };
    str("id", p.id);
    std::string s;
    str("sex", s);
    p.woman = s == "f";
    s.clear(); str("build", s);
    if (s == "slim") p.build = 0; else if (s == "heavy") p.build = 2; else if (!s.empty()) p.build = 1;
    s.clear(); str("age", s);  // teen | young | adult | senior (young | middle | old also read)
    if (s == "teen" || s == "young") p.age = 0; else if (s == "senior" || s == "old") p.age = 2; else if (!s.empty()) p.age = 1;
    p.teen = s == "teen";
    for (auto it = j.begin(); it != j.end(); ++it)  // keys this builder doesn't use (name, roles, kind...) are kept
        if (!is(it.key(), {"id", "sex", "build", "age", "skin", "hair", "hat", "top", "beard", "earrings", "glasses", "hair_colour",
                           "hat_colour", "top_colour", "legs_colour", "beard_colour", "portrait"}))
            p.extra[it.key()] = it.value();
    if (auto it = j.find("skin"); it != j.end() && it->is_number_integer()) p.skin = std::clamp(it->get<int>(), 0, 5);
    str("hair", p.hair);
    str("hat", p.hat);
    str("top", p.top);
    str("beard", p.beard);
    str("earrings", p.earrings);
    if (auto it = j.find("glasses"); it != j.end()) {
        if (it->is_boolean()) p.glasses = it->get<bool>() ? "round" : "none";
        else if (it->is_string()) p.glasses = it->get<std::string>();
    }
    if (p.hat == "knit") p.hat = "beanie";
    col("hair_colour", p.hair_colour);
    col("hat_colour", p.hat_colour);
    col("top_colour", p.top_colour);
    col("legs_colour", p.legs_colour);
    col("beard_colour", p.beard_colour);
    if (auto it = j.find("portrait"); it != j.end() && it->is_object()) p.portrait = *it;
    return p;
}

nlohmann::json person_look_to_json(const PersonLook& p) {
    nlohmann::json j = p.extra.is_object() ? p.extra : nlohmann::json::object();
    if (!p.id.empty()) j["id"] = p.id;
    static const char* builds[] = {"slim", "average", "heavy"};
    static const char* ages[] = {"young", "adult", "senior"};
    j["sex"] = p.woman ? "f" : "m";
    j["build"] = builds[std::clamp(p.build, 0, 2)];
    j["age"] = p.teen ? "teen" : ages[std::clamp(p.age, 0, 2)];
    j["skin"] = p.skin;
    j["hair"] = p.hair;
    j["hair_colour"] = hex(p.hair_colour);
    j["hat"] = p.hat;
    j["hat_colour"] = hex(p.hat_colour);
    j["top"] = p.top;
    j["top_colour"] = hex(p.top_colour);
    j["legs_colour"] = hex(p.legs_colour);
    j["glasses"] = p.glasses;
    j["beard"] = p.beard;
    if (p.beard_colour) j["beard_colour"] = hex(p.beard_colour);
    j["earrings"] = p.earrings;
    if (p.portrait.is_object() && !p.portrait.empty()) j["portrait"] = p.portrait;
    return j;
}

std::vector<PersonLook> people_from_json(const nlohmann::json& j) {
    std::vector<PersonLook> out;
    if (!j.is_array()) return out;
    for (const auto& e : j)
        if (e.is_object() && e.contains("id") && e["id"].is_string()) out.push_back(person_look_from_json(e));
    return out;
}

PersonLook auctioneer_look(bool woman) {
    PersonLook p;
    if (!woman) {  // the auctioneer: a big-voiced rancher type in a western hat and a sports coat
        p.id = "auctioneer_m"; p.woman = false; p.build = 2; p.age = 1; p.skin = 1;
        p.hair = "short"; p.hair_colour = 0x5a4632; p.hat = "cowboy"; p.hat_colour = 0xd8cdb0;
        p.top = "blazer"; p.top_colour = 0x5e3a24; p.legs_colour = 0x3a3e48; p.beard = "moustache"; p.beard_colour = 0x6a5440;
    } else {  // the ring worker: quick, sharp-eyed, in the auction house's red jacket
        p.id = "auctioneer_f"; p.woman = true; p.build = 1; p.age = 1; p.skin = 3;
        p.hair = "ponytail"; p.hair_colour = 0x24160e; p.hat = "none";
        p.top = "racing"; p.top_colour = 0x9a1e1a; p.legs_colour = 0x24262c; p.earrings = "gold";
    }
    return p;
}

float person_height(const PersonLook& p) { return dims(p).H; }

std::string person_prop_node(const std::string& prefix, const char* prop) { return prefix + ":" + prop; }

// ---- building a person ------------------------------------------------------------------------------------

void add_person(Model& into, const PersonLook& p, const std::string& prefix, const PersonProps& props) {
    const Dims d = dims(p);
    Builder b;
    std::vector<Image> tex;
    const int tex0 = int(into.textures.size());
    auto N = [&](const char* bone) { return prefix + ":" + bone; };

    const Rgb skin = rgb(kSkinTones[std::clamp(p.skin, 0, 5)]);
    const Rgb hair = rgb(p.hair_colour), hatc = rgb(p.hat_colour), top = rgb(p.top_colour);
    Rgb legs = rgb(p.legs_colour);
    const Rgb beard = p.beard_colour ? rgb(p.beard_colour) : hair;
    const bool coverall = p.top == "coverall";
    if (coverall) legs = top;
    const bool overalls = p.top == "overalls";
    const bool long_sleeves = !is(p.top, {"tshirt", "blouse", "vest", "overalls"});
    const bool jacket = is(p.top, {"workjacket", "blazer", "hoodie", "suit", "racing", "coverall"});
    Rgb sleeve = top, chest = top;
    if (overalls) { chest = mix(top, {0.9f, 0.88f, 0.84f}, 0.0f); sleeve = chest; }
    if (p.top == "vest") sleeve = {0.78f, 0.76f, 0.72f};
    int plaid = -1;
    if (p.top == "flannel") {
        tex.push_back(plaid_image(top, p.top_colour));
        plaid = tex0 + int(tex.size()) - 1;
    }
    const float bulk = jacket ? 1.2f : 0.4f;  // clothes stand off the body a little
    const Rgb shoe = p.hat == "cowboy" ? Rgb{0.36f, 0.22f, 0.12f} : (p.woman ? Rgb{0.16f, 0.12f, 0.10f} : Rgb{0.20f, 0.15f, 0.11f});

    // -- pelvis: hips and seat, in the trousers' color
    begin(b, N("pelvis"), legs);
    vtube(b, 0, {{d.hip - 9, 0.5f, d.hip_hw * 0.8f, 8.0f},
                 {d.hip - 4, 0.8f, d.hip_hw * 0.98f, 9.6f + d.belly * 0.2f},
                 {d.hip + 2, 0.6f, d.hip_hw, 10.2f + d.belly * 0.35f},
                 {d.waist - 3, -d.belly * 0.3f, (d.hip_hw + d.waist_hw) * 0.5f, 10.0f + d.belly * 0.6f},
                 {d.waist + 3, -d.belly * 0.55f, d.waist_hw, 9.5f + d.belly}}, 16);

    // -- spine: chest and shoulders in the top's color
    {
        const float sb = bulk;
        std::vector<VRing> rs;
        if (jacket) rs.push_back({d.hip - 5, 0.6f, d.hip_hw + sb + 0.6f, 10.6f + d.belly * 0.3f + sb});
        rs.push_back({d.waist - 4, -d.belly * 0.45f, (d.hip_hw + d.waist_hw) * 0.5f + sb, 10.2f + d.belly * 0.8f + sb});
        rs.push_back({d.waist + 2, -d.belly * 0.6f, d.waist_hw + sb, 9.7f + d.belly + sb});
        rs.push_back({(d.waist + d.chest) * 0.5f, -d.belly * 0.35f - d.bust * 0.2f, (d.waist_hw + d.sh_hw - 4) * 0.5f + sb, d.chest_rz - 0.5f + d.belly * 0.6f + sb});
        rs.push_back({d.chest, -d.bust * 0.75f, d.sh_hw - 5 + sb, d.chest_rz + d.bust + sb});
        rs.push_back({d.armpit, -d.bust * 0.3f, d.sh_hw - 4.0f + sb, d.chest_rz - 0.3f + d.bust * 0.4f + sb});
        rs.push_back({d.shoulder - 1.5f, 0.5f, d.sh_hw - 0.5f + sb * 0.5f, d.chest_rz - 2.0f + sb});
        rs.push_back({d.shoulder + 1.8f, 0.5f, d.sh_hw - 4, 7.2f});
        rs.push_back({d.neck, 0.6f, 6.5f, 6.0f});
        begin(b, N("spine"), chest, plaid);
        vtube(b, 0, rs, 18, nullptr, 3, 3);
    }
    if (overalls) {  // the bib and straps over a shirt
        begin(b, N("spine"), legs);
        loft(b, {{{0, d.waist - 3, -d.belly * 0.5f}, (d.hip_hw + d.waist_hw) * 0.5f + 1.0f, 10.6f + d.belly * 0.9f},
                 {{0, d.waist + 2, -d.belly * 0.6f}, d.waist_hw + 1.0f, 10.3f + d.belly + 0.3f}}, {1, 0, 0}, {0, 0, 1}, 16);
        loft(b, {{{0, d.waist, -d.belly * 0.6f}, 8, 10.3f + d.belly + 0.6f},
                 {{0, d.chest + 2, -d.bust * 0.7f}, 7, d.chest_rz + d.bust + 0.6f}}, {1, 0, 0}, {0, 0, 1}, 10, nullptr, kPi * 1.25f, kPi * 1.75f);
        for (float sx : {-1.0f, 1.0f}) {
            b.box({sx * 7 - 1.5f, d.chest, -d.chest_rz - 0.5f}, {sx * 7 + 1.5f, d.shoulder + 2.5f, -d.chest_rz + 4});
            b.box({sx * 7 - 1.5f, d.chest - 4, d.chest_rz - 3}, {sx * 7 + 1.5f, d.shoulder + 2.5f, d.chest_rz + 0.6f});
            b.box({sx * 7 - 1.5f, d.shoulder + 1.5f, -6}, {sx * 7 + 1.5f, d.shoulder + 3.5f, 6});
        }
    }
    if (p.top == "vest") {  // a dark leather vest: the back and sides, open at the front
        begin(b, N("spine"), top);
        loft(b, {{{0, d.waist - 2, -d.belly * 0.5f}, d.waist_hw + 1.2f, 10 + d.belly + 1.2f},
                 {{0, d.chest, -d.bust * 0.75f}, d.sh_hw - 2.6f, d.chest_rz + d.bust + 1.4f},
                 {{0, d.armpit, -d.bust * 0.3f}, d.sh_hw - 1.4f, d.chest_rz + d.bust * 0.4f + 1.1f},
                 {{0, d.shoulder + 1, 0.5f}, d.sh_hw - 2, d.chest_rz - 2.3f}}, {1, 0, 0}, {0, 0, 1}, 18, nullptr,
             -kPi * 0.35f, kPi * 1.35f);
    }
    if (p.top == "racing") {  // white stripes round the chest
        begin(b, N("spine"), {0.92f, 0.92f, 0.90f});
        for (float y : {d.chest - 3.0f, d.chest + 2.0f})
            vtube(b, 0, {{y - 1.2f, -d.bust * 0.75f, d.sh_hw - 4 + bulk + 0.35f, d.chest_rz + d.bust + bulk + 0.35f},
                         {y + 1.2f, -d.bust * 0.7f, d.sh_hw - 3.8f + bulk + 0.35f, d.chest_rz + d.bust * 0.95f + bulk + 0.35f}}, 18);
    }
    if (is(p.top, {"blazer", "suit"})) {  // shirt and lapels showing at the front, a tie with the suit
        const float z = -(d.chest_rz + d.bust + bulk) - 0.2f;
        begin(b, N("spine"), {0.93f, 0.92f, 0.88f});
        b.quad({-3.5f, d.shoulder + 2, z + 3}, {3.5f, d.shoulder + 2, z + 3}, {0.5f, d.chest - 6, z}, {-0.5f, d.chest - 6, z});
        begin(b, N("spine"), shade(top, 0.7f));
        for (float s : {-1.0f, 1.0f})
            b.quad({s * 3.5f, d.shoulder + 2, z + 2.9f}, {s * 7.5f, d.shoulder + 1, z + 2.5f}, {s * 2.0f, d.chest - 8, z - 0.1f}, {s * 0.6f, d.chest - 6, z - 0.1f});
        if (p.top == "suit") {
            begin(b, N("spine"), {0.45f, 0.10f, 0.12f});
            b.quad({-1.2f, d.shoulder, z + 2.4f - 0.3f}, {1.2f, d.shoulder, z + 2.4f - 0.3f}, {1.6f, d.chest - 7, z - 0.4f}, {-1.6f, d.chest - 7, z - 0.4f});
        }
    }
    if (is(p.top, {"flannel", "workjacket", "uniform", "blouse", "racing", "coverall", "blazer", "suit"})) {  // a collar
        begin(b, N("spine"), is(p.top, {"blazer", "suit"}) ? Rgb{0.93f, 0.92f, 0.88f} : p.top == "flannel" ? shade(top, 0.6f) : top);
        vtube(b, 0, {{d.neck - 1, 0.6f, 7.6f, 7.0f}, {d.neck + 2.5f, 0.9f, 6.6f, 6.4f}}, 14);
    }
    if (p.top == "uniform") {  // a badge
        begin(b, N("spine"), {0.85f, 0.70f, 0.25f});
        b.shiny();
        b.box({-d.sh_hw + 8, d.chest + 2, -(d.chest_rz + d.bust + bulk) - 0.6f}, {-d.sh_hw + 11, d.chest + 6, -(d.chest_rz + d.bust + bulk) + 1});
    }
    if (p.top == "hoodie") {  // the hood bunched at the back of the neck
        begin(b, N("spine"), shade(top, 0.92f));
        ellipsoid(b, {0, d.neck + 0.5f, 6.0f}, 11.0f, 4.2f, 4.6f, 14, 6);
    }

    // -- head: neck, head, face, hair, hat
    const Vec3 hc{0, d.head_c, 0};
    const float rx = d.head_rx, ry = d.head_ry, rz = d.head_rz;
    begin(b, N("head"), skin);
    vtube(b, 0, {{d.neck - 3, 0.6f, 5.6f, 5.4f}, {d.head_c - ry * 0.55f, 0.3f, 5.0f, 5.0f}}, 12);
    {
        std::vector<Ring> rs;  // the head, narrower at the jaw, chin a little forward
        for (int j = 0; j <= 10; ++j) {
            const float e = -kPi / 2 + kPi * float(j) / 10.0f, s = std::sin(e), c = std::cos(e);
            const float jaw = s < 0 ? 1 - 0.2f * (-s) : 1;
            rs.push_back({hc + Vec3{0, ry * s, s < 0 ? s * 1.2f : 0}, rx * c * jaw, rz * c * (s < 0 ? 1 - 0.08f * (-s) : 1)});
        }
        const bool balaclava = p.hat == "balaclava";
        loft(b, rs, {1, 0, 0}, {0, 0, 1}, 16);
        for (float sx : {-1.0f, 1.0f}) ellipsoid(b, hc + Vec3{sx * (rx - 0.2f), -0.5f, 0.8f}, 1.6f, 3.0f, 2.2f, 8, 5);  // ears
        // nose
        loft(b, {{hc + Vec3{0, -0.5f, -rz + 1.2f}, 1.6f, 2.2f}, {hc + Vec3{0, -2.5f, -rz - 1.6f}, 1.2f, 1.3f},
                 {hc + Vec3{0, -3.2f, -rz - 2.2f}, 0.01f, 0.01f}}, {1, 0, 0}, {0, 1, 0}, 8);
        b.begin(N("head"), 0.95f, 0.95f, 0.93f);  // eyes
        for (float sx : {-1.0f, 1.0f}) ellipsoid(b, hc + Vec3{sx * 3.1f, 1.6f, -rz + 1.4f}, 1.5f, 1.0f, 0.9f, 8, 4);
        b.begin(N("head"), 0.12f, 0.09f, 0.07f);
        for (float sx : {-1.0f, 1.0f}) ellipsoid(b, hc + Vec3{sx * 3.1f, 1.5f, -rz + 0.55f}, 0.75f, 0.75f, 0.5f, 6, 4);
        begin(b, N("head"), shade(hair, 0.85f));  // brows
        for (float sx : {-1.0f, 1.0f}) b.box({sx * 3.1f - 1.9f, d.head_c + 3.6f, -rz + 0.4f}, {sx * 3.1f + 1.9f, d.head_c + 4.4f, -rz + 1.6f});
        begin(b, N("head"), mix(skin, {0.55f, 0.22f, 0.20f}, 0.45f));  // mouth
        b.box({-2.3f, d.head_c - 6.2f, -rz + 1.0f}, {2.3f, d.head_c - 5.4f, -rz + 1.6f});
        if (balaclava) {
            begin(b, N("head"), hatc);
            std::vector<Ring> bs;
            for (const auto& r : rs) bs.push_back({r.c, r.ru * 1.06f + 0.3f, r.rv * 1.06f + 0.3f});
            loft(b, bs, {1, 0, 0}, {0, 0, 1}, 16, [&](Vec3 v) {
                return !(v.z < -4 && std::fabs(v.y - (d.head_c + 1.5f)) < 2.6f && std::fabs(v.x) < 6.2f);
            });
            vtube(b, 0, {{d.neck - 3, 0.6f, 6.0f, 5.8f}, {d.head_c - ry * 0.5f, 0.3f, 5.6f, 5.6f}}, 12);
        }
    }
    // hair: a shell over the head, cut at the hairline (lower at the back), and under any hat
    const bool brim = is(p.hat, {"cowboy", "ranger", "sunhat"});
    const float hat_line = p.hat == "none" ? 1e9f : brim ? d.head_c + 4.5f : is(p.hat, {"beanie", "bandana", "santa"}) ? d.head_c + 1.0f : d.head_c + 3.0f;
    if (p.hat != "balaclava" && p.hair != "bald") {
        begin(b, N("head"), hair);
        const bool tight = is(p.hair, {"slick", "combover"});
        const float g = p.hair == "curly" ? 1.14f : tight ? 1.03f : 1.07f;
        auto hairline = [&](Vec3 v, float back) {
            const float zn = std::clamp(v.z / rz, -1.0f, 1.0f), xn = std::fabs(v.x) / rx;
            float line = d.head_c + 4.8f + (back - 4.8f) * (zn + 1) * 0.5f;  // front: forehead, back: the nape
            if (zn < 0.2f && xn > 0.6f) line = std::min(line, d.head_c + 2.0f);  // the temples, down to the ears
            if (p.hair == "combover") line = std::max(line, d.head_c - 3);
            return v.y > line && v.y < hat_line;
        };
        const float back = is(p.hair, {"long", "bob"}) ? -ry * 0.9f : p.woman ? -7.0f : -6.0f;
        ellipsoid(b, hc + Vec3{0, 0.6f, 0.4f}, rx * g, ry * (g - 0.01f), rz * g, 18, 10, [&](Vec3 v) { return hairline(v, back); });
        if (p.hair == "long") {  // falling past the shoulders at the back
            loft(b, {{hc + Vec3{0, -2, 2.0f}, rx * 1.1f, rz * 0.95f}, {hc + Vec3{0, -ry, 4.0f}, rx * 1.05f, 6.5f},
                     {{0, d.shoulder - 4, 6.0f}, rx * 1.0f, 5.0f}, {{0, d.shoulder - 9, 7.0f}, rx * 0.7f, 2.5f}},
                 {1, 0, 0}, {0, 0, 1}, 12, nullptr, -kPi * 0.05f, kPi * 1.05f);
        }
        if (p.hair == "bob") {
            loft(b, {{hc + Vec3{0, -1, 0.8f}, rx * 1.12f, rz * 1.08f}, {hc + Vec3{0, -ry * 0.75f, 1.8f}, rx * 1.12f, rz * 0.9f}},
                 {1, 0, 0}, {0, 0, 1}, 14, nullptr, -kPi * 0.12f, kPi * 1.12f);
        }
        if (p.hair == "ponytail") {
            ellipsoid(b, hc + Vec3{0, 2.5f, rz + 1.0f}, 2.6f, 2.6f, 2.4f, 8, 5);
            loft(b, {{hc + Vec3{0, 2.5f, rz + 2.0f}, 2.2f, 2.0f}, {hc + Vec3{0, -6, rz + 3.8f}, 2.8f, 2.4f},
                     {hc + Vec3{0, -15, rz + 3.0f}, 1.8f, 1.6f}, {hc + Vec3{0, -20, rz + 2.0f}, 0.2f, 0.2f}},
                 {1, 0, 0}, {0, 0, 1}, 10);
        }
        if (p.hair == "bun") ellipsoid(b, hc + Vec3{0, 5.5f, rz * 0.75f}, 4.2f, 4.0f, 3.8f, 10, 6);
        if (p.hair == "spiky" && p.hat == "none")
            for (int k = 0; k < 9; ++k) {
                const float a = float(k) / 9.0f * kPi * 2, ex = std::cos(a) * rx * 0.5f, ez = std::sin(a) * rz * 0.5f;
                loft(b, {{hc + Vec3{ex, ry * 0.75f, ez}, 2.0f, 2.0f}, {hc + Vec3{ex * 1.5f, ry + 3.5f, ez * 1.5f}, 0.1f, 0.1f}},
                     {1, 0, 0}, {0, 0, 1}, 6);
            }
        if (p.hair == "mohawk" && p.hat == "none")
            loft(b, {{hc + Vec3{0, ry * 0.6f, -rz * 0.7f}, 1.6f, 0.1f}, {hc + Vec3{0, ry + 4, -rz * 0.2f}, 1.6f, 2},
                     {hc + Vec3{0, ry + 3.5f, rz * 0.5f}, 1.6f, 2}, {hc + Vec3{0, ry * 0.2f, rz * 1.05f}, 1.6f, 0.1f}},
                 {1, 0, 0}, {0, 1, 0}, 6);
    }
    // beard
    if (p.beard != "none" && p.hat != "balaclava") {
        const bool stubble = p.beard == "stubble";
        begin(b, N("head"), stubble ? mix(skin, beard, 0.4f) : beard);
        const float g = stubble ? 1.012f : 1.07f;
        auto chin = [&](Vec3 v) {
            const float y = v.y - d.head_c;
            if (p.beard == "goatee") return y < -5.5f && std::fabs(v.x) < 3.2f && v.z < -2;
            if (p.beard == "moustache" || p.beard == "handlebar") return false;
            return y < -1.5f && v.z < 3.5f && !(y > -7 && y < -4.6f && std::fabs(v.x) < 2.8f && v.z < -5);  // round the mouth
        };
        std::vector<Ring> rs;
        for (int j = 0; j <= 10; ++j) {
            const float e = -kPi / 2 + kPi * float(j) / 10.0f, s = std::sin(e), c = std::cos(e);
            const float jaw = s < 0 ? 1 - 0.2f * (-s) : 1;
            rs.push_back({hc + Vec3{0, ry * s * (s < 0 && !stubble ? 1.1f : 1.0f), s < 0 ? s * 1.6f : 0}, rx * c * jaw * g, rz * c * g});
        }
        loft(b, rs, {1, 0, 0}, {0, 0, 1}, 16, chin);
        if (is(p.beard, {"moustache", "full", "handlebar"})) {
            ellipsoid(b, hc + Vec3{0, -4.3f, -rz + 0.6f}, 3.4f, 1.1f, 1.0f, 8, 4);
            if (p.beard == "handlebar")
                for (float sx : {-1.0f, 1.0f})
                    loft(b, {{hc + Vec3{sx * 3, -4.3f, -rz + 0.8f}, 0.8f, 0.8f}, {hc + Vec3{sx * 4.6f, -5.5f, -rz + 1.6f}, 0.6f, 0.6f},
                             {hc + Vec3{sx * 4.8f, -3.2f, -rz + 2.0f}, 0.1f, 0.1f}}, {1, 0, 0}, {0, 0, 1}, 6);
        }
    }
    if (p.glasses != "none") {
        const bool shades = p.glasses == "shades";
        b.begin(N("head"), 0.10f, 0.09f, 0.09f);
        b.shiny();
        const float z = -rz - 0.6f, y = d.head_c + 1.6f;
        for (float sx : {-1.0f, 1.0f}) {
            const Vec3 c{sx * 3.2f, y, z};
            for (int k = 0; k < 12; ++k) {  // a ring (or a dark lens) round each eye
                const float a0 = float(k) / 12 * 2 * kPi, a1 = float(k + 1) / 12 * 2 * kPi;
                const float ro = shades ? 2.6f : 2.5f, ri = shades ? 0.0f : 2.0f;
                const Vec3 o0 = c + Vec3{ro * std::cos(a0) * 1.05f, ro * std::sin(a0) * 0.85f, 0}, o1 = c + Vec3{ro * std::cos(a1) * 1.05f, ro * std::sin(a1) * 0.85f, 0};
                const Vec3 i0 = c + Vec3{ri * std::cos(a0) * 1.05f, ri * std::sin(a0) * 0.85f, 0}, i1 = c + Vec3{ri * std::cos(a1) * 1.05f, ri * std::sin(a1) * 0.85f, 0};
                b.quad(i0, o0, o1, i1);
            }
            b.box({sx * (rx - 0.2f) - 0.3f, y - 0.3f, z}, {sx * (rx + 0.3f), y + 0.3f, 1.5f});  // the arm back to the ear
        }
        b.box({-0.7f, y - 0.2f, z - 0.2f}, {0.7f, y + 0.5f, z + 0.3f});
    }
    if (p.earrings != "none") {
        const Rgb e = p.earrings == "gold" ? Rgb{0.85f, 0.68f, 0.25f} : p.earrings == "pearl" ? Rgb{0.92f, 0.90f, 0.85f} : Rgb{0.78f, 0.79f, 0.82f};
        begin(b, N("head"), e);
        b.shiny();
        for (float sx : {-1.0f, 1.0f}) ellipsoid(b, hc + Vec3{sx * (rx + 0.2f), -3.8f, 0.6f}, 0.8f, 0.8f, 0.8f, 6, 4);
    }
    // hats
    if (p.hat != "none" && p.hat != "balaclava") {
        begin(b, N("head"), hatc);
        if (p.hat == "hardhat") b.shiny();
        auto crown = [&](float lift, float gx, float gy, float gz, float above, Vec3 shift = {0, 0, 0}) {
            ellipsoid(b, hc + Vec3{0, lift, 0} + shift, rx * gx, ry * gy, rz * gz, 18, 10, [&, above](Vec3 v) { return v.y > d.head_c + above; });
        };
        auto bill = [&](float y, float len, float w, Rgb c, float tilt = 0) {  // a peak to the front
            begin(b, N("head"), c);
            loft(b, {{{0, y, -rz + 2}, w, 0.6f}, {{0, y - tilt * 0.5f, -rz - len * 0.5f}, w * 0.95f, 0.6f},
                     {{0, y - tilt, -rz - len}, w * 0.6f, 0.4f}, {{0, y - tilt, -rz - len - 0.5f}, 0.05f, 0.05f}},
                 {1, 0, 0}, {0, 1, 0}, 12);
        };
        auto brim_ring = [&](float y, float r_in, float r_out, float curl, float droop) {  // a round brim, sides up (curl) or edge down (droop)
            const int segs = 28, rings = 4;
            for (int j = 0; j < rings; ++j)
                for (int i = 0; i < segs; ++i) {
                    auto P = [&](int jj, int ii) {
                        const float t = float(jj) / rings, a = float(ii) / segs * 2 * kPi;
                        const float r = r_in + (r_out - r_in) * t, ca = std::cos(a), sa = std::sin(a);
                        return Vec3{ca * r * (rx / rz), y + t * t * (curl * ca * ca - droop), sa * r * 1.08f};
                    };
                    b.quad(P(j, i), P(j, i + 1), P(j + 1, i + 1), P(j + 1, i));
                }
        };
        if (p.hat == "cap") {
            crown(1.0f, 1.10f, 0.92f, 1.08f, 3.0f);
            bill(d.head_c + 3.6f, 8.5f, 6.5f, hatc, 1.2f);
        } else if (p.hat == "police") {
            vtube(b, 0, {{d.head_c + 3, 0, rx * 1.08f, rz * 1.06f}, {d.head_c + 8, 0, rx * 1.12f, rz * 1.12f},
                         {d.head_c + 13, -1.2f, rx * 1.35f, rz * 1.35f}, {d.head_c + 13.4f, -1.2f, 0.05f, 0.05f}}, 18);
            bill(d.head_c + 3.4f, 6.5f, 7.0f, {0.08f, 0.08f, 0.09f}, 1.6f);
            b.begin(N("head"), 0.85f, 0.70f, 0.25f);
            b.shiny();
            b.box({-1.6f, d.head_c + 6, -rz * 1.14f - 0.6f}, {1.6f, d.head_c + 9.5f, -rz * 1.1f});
        } else if (p.hat == "flatcap") {
            crown(2.0f, 1.14f, 0.7f, 1.2f, 3.0f, {0, 0, -1.2f});
            bill(d.head_c + 3.6f, 4.5f, 7.0f, hatc, 0.8f);
        } else if (p.hat == "beanie") {
            crown(0.8f, 1.10f, 1.05f, 1.10f, 0.0f);
            begin(b, N("head"), shade(hatc, 0.85f));
            vtube(b, 0, {{d.head_c + 0.0f, 0.3f, rx * 1.14f, rz * 1.14f}, {d.head_c + 4.0f, 0.3f, rx * 1.13f, rz * 1.12f}}, 18);
        } else if (p.hat == "santa") {  // December (Enhanced): a floppy red cap, white fur band and pompom
            crown(0.8f, 1.10f, 1.05f, 1.10f, 0.0f);
            loft(b, {{{0, d.head_c + 5.5f, 0.6f}, rx * 0.98f, rz * 0.98f}, {{1.2f, d.head_c + 10.5f, 2.2f}, rx * 0.64f, rz * 0.64f},
                     {{4.0f, d.head_c + 14.0f, 3.6f}, rx * 0.34f, rz * 0.34f}, {{7.6f, d.head_c + 12.6f, 4.4f}, 1.0f, 1.0f},
                     {{8.2f, d.head_c + 12.2f, 4.5f}, 0.05f, 0.05f}},
                 {1, 0, 0}, {0, 0, 1}, 14);
            begin(b, N("head"), {0.96f, 0.95f, 0.92f});
            vtube(b, 0, {{d.head_c - 0.5f, 0.3f, rx * 1.18f, rz * 1.17f}, {d.head_c + 3.6f, 0.3f, rx * 1.17f, rz * 1.16f}}, 18);
            ellipsoid(b, Vec3{8.6f, d.head_c + 12.0f, 4.6f}, 2.1f, 2.1f, 2.1f, 8, 5);
        } else if (p.hat == "bandana") {
            crown(0.4f, 1.05f, 1.02f, 1.05f, 1.0f);
            ellipsoid(b, hc + Vec3{0, 0.5f, rz + 0.8f}, 1.8f, 1.6f, 1.4f, 8, 4);
            loft(b, {{hc + Vec3{0, 0.5f, rz + 1.5f}, 1.4f, 0.4f}, {hc + Vec3{1.5f, -5, rz + 2.6f}, 1.2f, 0.3f}}, {1, 0, 0}, {0, 0, 1}, 6);
        } else if (p.hat == "hardhat") {
            crown(1.6f, 1.22f, 0.98f, 1.22f, 2.5f);
            brim_ring(d.head_c + 2.6f, rz * 1.15f, rz * 1.45f, 0.0f, 0.4f);
            b.box({-1.2f, d.head_c + 6, -rz * 1.05f}, {1.2f, d.head_c + ry * 1.18f, rz * 1.05f});
        } else {  // brimmed: cowboy, ranger, sunhat
            const bool cowboy = p.hat == "cowboy", ranger = p.hat == "ranger";
            const float top = cowboy ? 12.5f : ranger ? 14.0f : 9.5f;
            std::vector<VRing> cr = {{d.head_c + 3.5f, 0, rx * 1.12f, rz * 1.10f}, {d.head_c + top - 3, 0, rx * 1.08f, rz * 1.10f},
                                     {d.head_c + top, 0, rx * (ranger ? 0.4f : 0.95f), rz * (ranger ? 0.4f : 1.0f)},
                                     {d.head_c + top - (cowboy ? 1.5f : 0), 0, 0.05f, 0.05f}};
            vtube(b, 0, cr, 18);
            brim_ring(d.head_c + 4.0f, rz * 1.05f, cowboy ? 19.0f : ranger ? 18.0f : 16.0f, cowboy ? 4.5f : 0.0f, p.hat == "sunhat" ? 3.0f : 0.0f);
            begin(b, N("head"), shade(hatc, 0.55f));  // the band
            vtube(b, 0, {{d.head_c + 4.2f, 0, rx * 1.14f, rz * 1.12f}, {d.head_c + 6.2f, 0, rx * 1.13f, rz * 1.12f}}, 18);
        }
    }

    // -- arms (sleeves, then skin), hands
    for (int side = 0; side < 2; ++side) {
        const float s = side == 0 ? -1.0f : 1.0f, x = s * d.arm_x, l = d.limb * 1.2f;
        const std::string arm = N(side == 0 ? "arm_l" : "arm_r"), fore = N(side == 0 ? "fore_l" : "fore_r");
        const float sb = long_sleeves ? bulk * 0.6f : 0.4f;
        // upper arm: sleeve to the elbow (or a short sleeve), skin below
        std::vector<VRing> up = {{d.sh_y + 4.0f, 0.5f, 2.0f, 2.4f}, {d.sh_y + 2.2f, 0.3f, 4.4f * l + sb, 4.9f * l + sb},
                                 {d.sh_y - 4, 0, 5.2f * l + sb, 5.4f * l + sb}};
        const float mid = (d.sh_y + d.elbow_y) * 0.5f;
        if (long_sleeves) {
            up.push_back({mid, 0, 4.4f * l + sb, 4.7f * l + sb});
            up.push_back({d.elbow_y, 0, 3.8f * l + sb, 4.0f * l + sb});
            begin(b, arm, sleeve, plaid);
            vtube(b, x, up, 12, nullptr, 1, 2);
        } else {
            up.push_back({d.sh_y - 10, 0, 5.0f * l + sb, 5.2f * l + sb});
            begin(b, arm, sleeve);
            vtube(b, x, up, 12);
            begin(b, arm, skin);
            vtube(b, x, {{d.sh_y - 8, 0, 4.6f * l, 4.8f * l}, {mid, 0, 4.0f * l, 4.3f * l}, {d.elbow_y, 0, 3.4f * l, 3.6f * l}}, 12);
        }
        std::vector<VRing> fo = {{d.elbow_y + 1.5f, 0, 3.6f * l + (long_sleeves ? sb : 0), 3.8f * l + (long_sleeves ? sb : 0)},
                                 {d.elbow_y - 6, -0.3f, 3.8f * l + (long_sleeves ? sb : 0), 4.0f * l + (long_sleeves ? sb : 0)},
                                 {d.wrist_y + 3, 0, 2.6f * l + (long_sleeves ? sb : 0), 2.9f * l + (long_sleeves ? sb : 0)}};
        if (long_sleeves) {
            fo.push_back({d.wrist_y + 0.5f, 0, 2.7f * l + sb, 3.0f * l + sb});
            begin(b, fore, sleeve, plaid);
        } else {
            fo.push_back({d.wrist_y, 0, 2.3f * l, 2.6f * l});
            begin(b, fore, skin);
        }
        vtube(b, x, fo, 12, nullptr, 1, 2);
        begin(b, fore, skin);
        const float hy = d.wrist_y - d.hand_len * 0.42f;
        vtube(b, x, {{d.wrist_y + 1.5f, 0, 2.2f * l, 2.5f * l}, {d.wrist_y - 1, 0, 1.8f * l, 3.2f * l}}, 10);
        ellipsoid(b, {x, hy, -0.3f}, 1.9f * l, d.hand_len * 0.5f, 3.9f * l, 10, 6);
        ellipsoid(b, {x - s * 0.5f, hy + 1.5f, -3.6f * l}, 1.3f * l, 3.4f, 1.3f * l, 6, 4);  // thumb
    }

    // -- legs and shoes
    for (int side = 0; side < 2; ++side) {
        const float s = side == 0 ? -1.0f : 1.0f, x = s * d.leg_x, l = d.limb;
        const std::string thigh = N(side == 0 ? "thigh_l" : "thigh_r"), shin = N(side == 0 ? "shin_l" : "shin_r");
        begin(b, thigh, legs);
        const float tr = std::max(8.6f * l, d.hip_hw * 0.56f);
        vtube(b, x, {{d.hip - 1, 0.6f, tr * 0.9f, tr * 0.92f}, {d.hip - 8, 0.4f, tr * 0.97f, tr},
                     {d.knee + 12, 0, 6.6f * l, 6.8f * l}, {d.knee, 0, 5.9f * l, 6.1f * l}}, 14);
        begin(b, shin, legs);
        vtube(b, x, {{d.knee + 1.5f, 0, 5.9f * l, 6.1f * l}, {d.knee - 10, 0.8f, 6.0f * l, 6.4f * l},
                     {d.ankle + 9, 0.3f, 4.8f * l, 5.0f * l}, {d.ankle + 1, 0, 4.8f * l, 5.0f * l}}, 14);
        begin(b, shin, shoe);
        if (p.hat == "cowboy") vtube(b, x, {{d.ankle + 9, 0.3f, 4.2f * l, 4.4f * l}, {d.ankle - 1, 0.3f, 4.1f * l, 4.4f * l}}, 12);
        loft(b, {{{x, 4.6f, 5.4f}, 3.0f, 2.8f}, {{x, 4.6f, 4.6f}, 4.0f, 4.6f}, {{x, 4.4f, -2}, 4.6f, 4.5f},
                 {{x, 3.6f, -11}, 5.0f, 3.6f}, {{x, 2.8f, -17.5f}, 4.0f, 2.7f}, {{x, 2.4f, -20.5f}, 0.4f, 0.6f}},
             {1, 0, 0}, {0, 1, 0}, 12);
    }

    // -- held things
    {
        const float x = d.arm_x, hy = d.wrist_y - d.hand_len * 0.42f;
        if (props.paddle > 0) {
            b.begin(N("paddle"), 0.42f, 0.28f, 0.16f);  // the handle, down from the hand (up once the arm is raised)
            vtube(b, x, {{hy + 3, 0, 0.9f, 0.9f}, {hy - 15, 0, 0.9f, 0.9f}}, 6);
            tex.push_back(paddle_card(props.paddle));
            b.begin(N("paddle"), 1, 1, 1, tex0 + int(tex.size()) - 1);
            const float c = hy - 25, r = 11;
            // the number reads upright once raised (the paddle turns over): v = 0 at the far end
            b.quad({x - r, c - r, 0.35f}, {x + r, c - r, 0.35f}, {x + r, c + r, 0.35f}, {x - r, c + r, 0.35f}, 1, 0, 0, 1);
            b.quad({x + r, c - r, -0.35f}, {x - r, c - r, -0.35f}, {x - r, c + r, -0.35f}, {x + r, c + r, -0.35f}, 1, 0, 0, 1);
        }
        if (props.gavel) {
            b.begin(N("gavel"), 0.36f, 0.20f, 0.10f);
            b.shiny();
            loft(b, {{{x, hy, 3}, 0.9f, 0.9f}, {{x, hy, -16}, 1.0f, 1.0f}}, {1, 0, 0}, {0, 1, 0}, 8);  // handle, forward
            loft(b, {{{x - 4.5f, hy, -17}, 0.05f, 0.05f}, {{x - 4.4f, hy, -17}, 2.3f, 2.3f}, {{x + 4.4f, hy, -17}, 2.3f, 2.3f},
                     {{x + 4.5f, hy, -17}, 0.05f, 0.05f}}, {0, 1, 0}, {0, 0, 1}, 12);  // head, across
        }
    }

    Model m = b.finish(prefix);
    const uint32_t base = uint32_t(into.vertices.size());
    for (auto& part : m.parts) { part.first += base; into.parts.push_back(part); }
    into.vertices.insert(into.vertices.end(), m.vertices.begin(), m.vertices.end());
    for (auto& t : tex) into.textures.push_back(std::move(t));
    for (const auto& v : m.vertices) {
        into.min.x = std::min(into.min.x, v.pos[0]); into.min.y = std::min(into.min.y, v.pos[1]); into.min.z = std::min(into.min.z, v.pos[2]);
        into.max.x = std::max(into.max.x, v.pos[0]); into.max.y = std::max(into.max.y, v.pos[1]); into.max.z = std::max(into.max.z, v.pos[2]);
    }
}

Model make_person(const PersonLook& p, const std::string& prefix, const PersonProps& props) {
    Model m;
    m.name = prefix;
    add_person(m, p, prefix, props);
    return m;
}

// ---- posing -----------------------------------------------------------------------------------------------

void person_pose_nodes(const PersonLook& p, const std::string& prefix, const PersonPose& q, std::map<std::string, Mat4>& out) {
    const Dims d = dims(p);
    auto N = [&](const char* bone) { return prefix + ":" + bone; };
    const Vec3 X{1, 0, 0}, Y{0, 1, 0}, Z{0, 0, 1};
    auto joint = [](const Mat4& parent, Vec3 pivot, const Mat4& r) { return parent * translate(pivot) * r * translate(pivot * -1.0f); };
    auto upright = [&](float pitch, float yaw, float roll) { return rotate(Y, yaw) * rotate(X, -pitch) * rotate(Z, -roll); };
    const Mat4 root = translate(q.offset) * rotate(Y, q.yaw);
    const Mat4 pelvis = joint(root, {0, d.hip, 0}, rotate(X, -q.pelvis_pitch));
    const Mat4 spine = joint(pelvis, {0, d.waist, 0}, upright(q.spine_pitch + d.stoop, q.spine_yaw, q.spine_roll));
    const Mat4 head = joint(spine, {0, d.neck, 0}, upright(q.head_pitch + d.stoop * 0.3f, q.head_yaw, q.head_roll));
    out[N("pelvis")] = pelvis;
    out[N("spine")] = spine;
    out[N("head")] = head;
    for (int side = 0; side < 2; ++side) {
        const float s = side == 0 ? -1.0f : 1.0f;
        const Mat4 r = rotate(Y, s * q.arm_swing[side]) * rotate(Z, s * q.arm_out[side]) * rotate(X, q.arm_fwd[side]) * rotate(Y, s * q.arm_twist[side]);
        const Mat4 arm = joint(spine, {s * d.arm_x, d.sh_y, 0}, r);
        const Mat4 fore = joint(arm, {s * d.arm_x, d.elbow_y, 0}, rotate(X, q.elbow[side]));
        out[N(side == 0 ? "arm_l" : "arm_r")] = arm;
        out[N(side == 0 ? "fore_l" : "fore_r")] = fore;
        if (side == 1) { out[N("paddle")] = fore; out[N("gavel")] = fore; }
        const Mat4 thigh = joint(pelvis, {s * d.leg_x, d.hip, 0}, rotate(Z, s * q.leg_out[side]) * rotate(X, q.leg_fwd[side]));
        const Mat4 shin = joint(thigh, {s * d.leg_x, d.knee, 0}, rotate(X, -q.knee[side]));
        out[N(side == 0 ? "thigh_l" : "thigh_r")] = thigh;
        out[N(side == 0 ? "shin_l" : "shin_r")] = shin;
    }
}

PersonPose pose_standing(float t, uint32_t seed) {
    PersonPose q;
    const float ph = float(seed % 97) * 0.37f;
    const float shift = std::sin(t * 0.45f + ph);                       // weight from foot to foot, slowly
    q.offset.x = shift * 0.8f;
    q.spine_roll = -shift * 0.025f;
    q.spine_pitch = 0.012f * std::sin(t * 1.7f + ph);                    // breathing
    q.head_yaw = 0.12f * std::sin(t * 0.31f + ph * 1.3f);
    q.head_pitch = 0.03f * std::sin(t * 0.53f + ph);
    q.knee[shift > 0 ? 0 : 1] = 0.08f * std::fabs(shift);
    q.arm_out[0] = q.arm_out[1] = 0.08f;
    q.elbow[0] = q.elbow[1] = 0.18f;
    return q;
}

PersonPose pose_seated(const PersonLook& p, float seat) {
    const Dims d = dims(p);
    PersonPose q;
    q.offset = {0, seat + 9 - d.hip, 0};
    q.leg_fwd[0] = q.leg_fwd[1] = kPi / 2;
    q.knee[0] = q.knee[1] = kPi / 2;
    q.leg_out[0] = q.leg_out[1] = 0.10f;
    q.arm_fwd[0] = q.arm_fwd[1] = 0.45f;  // hands on the thighs
    q.elbow[0] = q.elbow[1] = 0.95f;
    q.arm_out[0] = q.arm_out[1] = 0.12f;
    q.spine_pitch = 0.05f;
    return q;
}

float person_stride(const PersonLook& p) { return dims(p).H * 0.78f; }

PersonPose pose_walking(float phase, float height) {
    PersonPose q;
    const float a = phase * 2 * kPi, sw = std::sin(a);
    q.leg_fwd[0] = 0.42f * sw;
    q.leg_fwd[1] = -0.42f * sw;
    // the knee bends as the leg swings through, straight as it plants
    q.knee[0] = 0.15f + 0.55f * std::max(0.0f, std::sin(a - 1.9f));
    q.knee[1] = 0.15f + 0.55f * std::max(0.0f, std::sin(a + kPi - 1.9f));
    q.arm_fwd[0] = -0.32f * sw;  // arms swing against the legs
    q.arm_fwd[1] = 0.32f * sw;
    q.elbow[0] = 0.25f + 0.15f * std::max(0.0f, -sw);
    q.elbow[1] = 0.25f + 0.15f * std::max(0.0f, sw);
    q.arm_out[0] = q.arm_out[1] = 0.08f;
    // the hips drop as the legs spread, so the planted foot stays on the floor; a little bob on top
    const float leg = 0.525f * height;
    const float plant = std::min(leg * (1 - std::cos(q.leg_fwd[0])) + leg * 0.5f * (1 - std::cos(q.knee[0])) * 0.15f,
                                 leg * (1 - std::cos(q.leg_fwd[1])) + leg * 0.5f * (1 - std::cos(q.knee[1])) * 0.15f);
    q.offset.y = -plant - 0.6f * (1 + std::cos(2 * a)) * 0.5f;
    q.spine_yaw = 0.06f * sw;
    q.pelvis_pitch = 0.0f;
    q.spine_pitch = 0.05f;
    return q;
}

PersonPose pose_mix(const PersonPose& a, const PersonPose& b, float k) {
    auto L = [k](float x, float y) { return x + (y - x) * k; };
    PersonPose q;
    q.offset = a.offset + (b.offset - a.offset) * k;
    q.yaw = L(a.yaw, b.yaw);
    q.pelvis_pitch = L(a.pelvis_pitch, b.pelvis_pitch);
    q.spine_pitch = L(a.spine_pitch, b.spine_pitch); q.spine_yaw = L(a.spine_yaw, b.spine_yaw); q.spine_roll = L(a.spine_roll, b.spine_roll);
    q.head_pitch = L(a.head_pitch, b.head_pitch); q.head_yaw = L(a.head_yaw, b.head_yaw); q.head_roll = L(a.head_roll, b.head_roll);
    for (int i = 0; i < 2; ++i) {
        q.arm_fwd[i] = L(a.arm_fwd[i], b.arm_fwd[i]); q.arm_out[i] = L(a.arm_out[i], b.arm_out[i]);
        q.arm_swing[i] = L(a.arm_swing[i], b.arm_swing[i]); q.arm_twist[i] = L(a.arm_twist[i], b.arm_twist[i]);
        q.elbow[i] = L(a.elbow[i], b.elbow[i]);
        q.leg_fwd[i] = L(a.leg_fwd[i], b.leg_fwd[i]); q.leg_out[i] = L(a.leg_out[i], b.leg_out[i]); q.knee[i] = L(a.knee[i], b.knee[i]);
    }
    return q;
}

PersonPose crowd_pose(const PersonLook& p, float seat, float t, uint32_t seed, float raise, float look) {
    PersonPose q = pose_seated(p, seat);
    const float ph = float(seed % 89) * 0.61f;
    q.spine_pitch += 0.012f * std::sin(t * 1.6f + ph);  // breathing
    // now and then a look round: every 6..11 s, for about two seconds, to one side or the other
    const float period = 6.0f + float(seed % 6);
    const float local = std::fmod(t + ph * 3.1f, period);
    const int cycle = int((t + ph * 3.1f) / period);
    Rng r{uint32_t(cycle) * 7477u + seed * 131u + 1};
    const float side = r.next() < 0.5f ? -1.0f : 1.0f, amount = 0.35f + 0.5f * r.next();
    float turn = side * amount * bump(local, 0.0f, 0.5f, 1.7f, 2.3f);
    q.head_pitch += 0.06f * bump(local, 0.0f, 0.5f, 1.7f, 2.3f) * (r.next() - 0.3f);
    // glancing at someone who bid wins over the idle look
    const float lk = std::min(1.0f, std::fabs(look) * 3);
    turn = turn * (1 - lk) + look;
    q.head_yaw = turn;
    q.spine_yaw = turn * 0.18f;
    if (raise > 0) {  // the paddle goes up, held high, and comes down
        const float u = kPaddleUp - raise;
        const float k = smooth(0.0f, 0.22f, u) * (1 - smooth(kPaddleUp - 0.35f, kPaddleUp, u));
        q.arm_fwd[1] += (2.75f - q.arm_fwd[1]) * k;
        q.elbow[1] += (0.25f - q.elbow[1]) * k;
        q.arm_out[1] += (0.15f - q.arm_out[1]) * k;
        q.spine_roll -= 0.05f * k;
        q.head_pitch -= 0.06f * k;
    }
    return q;
}

// ---- the auctioneers --------------------------------------------------------------------------------------

void AuctionStaff::bid(float podium_dir, float ring_dir) { point_at = t; point_dir_p = podium_dir; point_dir_r = ring_dir; }
void AuctionStaff::car(float podium_dir, float ring_dir) { sweep_at = t; sweep_dir_p = podium_dir; sweep_dir_r = ring_dir; }
void AuctionStaff::call(Call c) { gavel_target = c == Call::none ? 0.0f : c == Call::once ? 0.6f : 1.0f; }
void AuctionStaff::sold() { bang = t; gavel_target = 0; }
void AuctionStaff::tick(float dt) {
    t += dt;
    const float rate = bang >= 0 && t - bang < 0.1f ? 14.0f : 3.0f;
    gavel_up += (gavel_target - gavel_up) * std::min(1.0f, dt * rate);
}

PersonPose AuctionStaff::podium_pose() const {
    PersonPose q = pose_standing(t, 11);
    // hands on the podium's top
    q.arm_fwd[0] = q.arm_fwd[1] = 0.75f;
    q.elbow[0] = q.elbow[1] = 0.85f;
    q.arm_out[0] = q.arm_out[1] = 0.14f;
    if (talking) {  // calling the bids: the head bobs fast, the free hand keeps time
        q.head_pitch += 0.05f * std::sin(t * 9.0f) + 0.03f * std::sin(t * 5.3f);
        q.head_yaw += 0.10f * std::sin(t * 0.9f);
        q.arm_fwd[0] += 0.12f + 0.14f * std::sin(t * 4.5f);
        q.elbow[0] += 0.2f + 0.1f * std::sin(t * 4.5f + 0.5f);
        q.spine_pitch += 0.04f;
    }
    // the gavel raised for going once / twice, and the bang
    float g = gavel_up;
    float strike = 0;
    if (bang >= 0) {
        const float u = t - bang;
        strike = bump(u, 0.0f, 0.04f, 0.12f, 0.5f);
        if (u < 0.06f) g = std::max(g, 1 - u / 0.06f);
    }
    q.arm_fwd[1] += (1.10f - q.arm_fwd[1]) * g;
    q.elbow[1] += (1.60f - q.elbow[1]) * g;
    q.arm_out[1] += (0.55f - q.arm_out[1]) * g;
    q.arm_twist[1] += (-0.6f - q.arm_twist[1]) * g;
    q.spine_pitch += 0.10f * strike;
    // pointing at a bidder with the gavel hand
    const float pk = bump(t - point_at, 0.0f, 0.18f, 0.9f, 1.4f);
    if (pk > 0) {
        const float dir = point_dir_p;
        const bool left = dir > 0.5f;
        const int a = left ? 0 : 1;
        q.arm_out[a] += (1.55f - q.arm_out[a]) * pk;
        q.arm_fwd[a] *= 1 - pk;
        q.arm_swing[a] += ((left ? kPi / 2 - dir : kPi / 2 + dir) - q.arm_swing[a]) * pk;
        q.elbow[a] += (0.12f - q.elbow[a]) * pk;
        q.head_yaw += (dir * 0.7f - q.head_yaw) * pk;
        q.yaw += dir * 0.2f * pk;
    }
    // sweeping the free hand toward the car on the block
    const float sk = bump(t - sweep_at, 0.0f, 0.3f, 1.5f, 2.1f);
    if (sk > 0) {
        const float dir = sweep_dir_p;
        const int a = dir > 0 ? 0 : 1;
        const float travel = smooth(0.0f, 1.2f, t - sweep_at);
        const float target = (a == 0 ? kPi / 2 - dir : kPi / 2 + dir);
        q.arm_out[a] += (1.15f - q.arm_out[a]) * sk;
        q.arm_fwd[a] *= 1 - sk;
        q.arm_swing[a] += ((kPi / 2) * (1 - travel) + target * travel - q.arm_swing[a]) * sk;
        q.arm_twist[a] += -0.9f * sk;  // palm up, presenting
        q.elbow[a] += (0.3f - q.elbow[a]) * sk;
        q.head_yaw += (dir * 0.5f * travel - q.head_yaw) * sk;
    }
    return q;
}

PersonPose AuctionStaff::ring_pose() const {
    PersonPose q = pose_standing(t, 29);
    // hands loosely together in front, waiting
    q.arm_fwd[0] = q.arm_fwd[1] = 0.42f;
    q.elbow[0] = q.elbow[1] = 1.25f;
    q.arm_out[0] = q.arm_out[1] = -0.10f;
    q.head_yaw += 0.35f * std::sin(t * 0.37f) * std::sin(t * 0.11f + 1);  // watching the floor
    // a bid spotted: lean in, arm out at them
    const float pk = bump(t - point_at, 0.0f, 0.12f, 1.0f, 1.5f);
    if (pk > 0) {
        const float dir = point_dir_r;
        const int a = dir > 0 ? 0 : 1;
        q.arm_out[a] += (1.62f - q.arm_out[a]) * pk;
        q.arm_fwd[a] *= 1 - pk;
        q.arm_swing[a] += ((a == 0 ? kPi / 2 - dir : kPi / 2 + dir) - q.arm_swing[a]) * pk;
        q.elbow[a] += (0.05f - q.elbow[a]) * pk;
        q.head_yaw += (dir * 0.8f - q.head_yaw) * pk;
        q.yaw += dir * 0.3f * pk;  // turning from the feet keeps the jacket over the belt
        q.spine_pitch += 0.10f * pk;
        q.knee[0] += 0.12f * pk;
        q.knee[1] += 0.12f * pk;
        q.offset.y -= 1.5f * pk;
    }
    const float sk = bump(t - sweep_at, 0.0f, 0.3f, 1.5f, 2.1f);
    if (sk > 0) {
        const float dir = sweep_dir_r;
        const int a = dir > 0 ? 0 : 1;
        const float travel = smooth(0.0f, 1.2f, t - sweep_at);
        q.arm_out[a] += (1.1f - q.arm_out[a]) * sk;
        q.arm_fwd[a] *= 1 - sk;
        q.arm_swing[a] += ((kPi / 2) * (1 - travel) + (a == 0 ? kPi / 2 - dir : kPi / 2 + dir) * travel - q.arm_swing[a]) * sk;
        q.arm_twist[a] += -0.9f * sk;
        q.elbow[a] += (0.3f - q.elbow[a]) * sk;
        q.head_yaw += (dir * 0.6f * travel - q.head_yaw) * sk;
    }
    if (bang >= 0) {  // sold: a clap
        const float u = t - bang;
        const float ck = bump(u, 0.05f, 0.25f, 0.7f, 1.0f);
        q.arm_fwd[0] += (1.15f - q.arm_fwd[0]) * ck;
        q.arm_fwd[1] += (1.15f - q.arm_fwd[1]) * ck;
        q.elbow[0] += (1.0f - q.elbow[0]) * ck;
        q.elbow[1] += (1.0f - q.elbow[1]) * ck;
        q.arm_out[0] += (0.05f + 0.12f * std::fabs(std::sin(u * 18)) - q.arm_out[0]) * ck;
        q.arm_out[1] += (0.05f + 0.12f * std::fabs(std::sin(u * 18)) - q.arm_out[1]) * ck;
    }
    return q;
}

}  // namespace gh
