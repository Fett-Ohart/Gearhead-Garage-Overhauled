#include "import.h"

#include <SDL3/SDL.h>

#include <algorithm>
#include <array>
#include <functional>
#include <cctype>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>

#include <stb/stb_image.h>

#include "editor.h"
#include "tags.h"
#include "u8path.h"

namespace gh {

namespace fs = std::filesystem;
using json = nlohmann::json;

namespace {

std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string trim(std::string s) {
    while (!s.empty() && std::isspace(static_cast<unsigned char>(s.back()))) s.pop_back();
    size_t i = 0;
    while (i < s.size() && std::isspace(static_cast<unsigned char>(s[i]))) ++i;
    return s.substr(i);
}

bool read_file(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream f(u8path(path), std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), {});
    return true;
}

// A file beside another, whatever the case of its name (3ds files name textures in capitals or not).
std::string find_beside(const std::string& dir, const std::string& name) {
    std::string base = name;
    if (auto s = base.find_last_of("/\\"); s != std::string::npos) base = base.substr(s + 1);
    const std::string want = lower(base);
    std::error_code ec;
    for (const auto& e : fs::directory_iterator(u8path(dir), ec))
        if (lower(u8str(e.path().filename())) == want) return u8str(e.path());
    return "";
}

Image decode_image(const uint8_t* data, size_t size) {
    Image img;
    int w = 0, h = 0, n = 0;
    if (uint8_t* px = stbi_load_from_memory(data, int(size), &w, &h, &n, 4)) {
        img.width = w;
        img.height = h;
        img.rgba.assign(px, px + size_t(w) * size_t(h) * 4);
        stbi_image_free(px);
    }
    return img;
}

Image load_image_file(const std::string& path) {
    std::vector<uint8_t> b;
    if (path.empty() || !read_file(path, b)) return {};
    return decode_image(b.data(), b.size());
}

bool is_paint_name(const std::string& n) { return lower(n).find("paint") != std::string::npos; }

Vec3 face_normal(const Vec3& a, const Vec3& b, const Vec3& c) { return normalize(cross(b - a, c - a)); }

void push_corner(ImportMesh& m, Vec3 p, Vec3 n, float u, float v) {
    m.verts.push_back({{p.x, p.y, p.z}, {n.x, n.y, n.z}, {u, v}});
}

std::vector<int> parse_ids(const std::string& s) {
    std::vector<int> out;
    std::stringstream in(s);
    std::string item;
    while (std::getline(in, item, ',')) {
        item = trim(item);
        if (!item.empty() && std::isdigit(static_cast<unsigned char>(item[0]))) out.push_back(std::atoi(item.c_str()));
    }
    return out;
}

std::string quoted(const std::string& s, std::string* rest = nullptr) {
    auto a = s.find('"');
    auto b = a == std::string::npos ? std::string::npos : s.find('"', a + 1);
    if (b == std::string::npos) { if (rest) *rest = ""; return trim(s); }
    if (rest) *rest = trim(s.substr(b + 1));
    return s.substr(a + 1, b - a - 1);
}

}  // namespace

Image read_image_file(const std::string& path) { return load_image_file(path); }

// ---------------- SpecEd .spec ----------------

bool parse_spec(const std::string& text, SpecFile& out, std::string& error) {
    out = SpecFile{};
    std::stringstream in(text);
    std::string line;
    SpecPart* p = nullptr;
    while (std::getline(in, line)) {
        line = trim(line);
        if (line.empty() || line[0] == ';') continue;
        auto colon = line.find(':');
        if (colon == std::string::npos) continue;
        const std::string key = lower(trim(line.substr(0, colon)));
        const std::string val = trim(line.substr(colon + 1));
        if (key == "car") out.name = quoted(val);
        else if (key == "car3dfile") out.model_file = quoted(val);
        else if (key == "carid") out.id = std::atoi(val.c_str());
        else if (key == "carminskill") out.min_skill = std::clamp(std::atoi(val.c_str()), 0, 4);
        else if (key == "part#") { out.parts.push_back({}); p = &out.parts.back(); p->id = std::atoi(val.c_str()); }
        else if (!p) continue;
        else if (key == "name") { std::string rest; p->name = quoted(val, &rest); p->custom = lower(rest) == "custom"; }
        else if (key == "region") {
            std::string r = lower(val);
            p->region = r.rfind("engine", 0) == 0 ? 1 : r.rfind("body", 0) == 0 ? 2 : 3;
        }
        else if (key == "meshname") p->mesh = quoted(val);
        else if (key == "costrange") {
            auto ids = parse_ids(val);
            if (ids.size() >= 2) { p->cost_min = float(ids[0]); p->cost_max = float(std::max(ids[0], ids[1])); }
        }
        else if (key == "attachdep") p->attach = parse_ids(val);
        else if (key == "removedep") p->remove = parse_ids(val);
        else if (key == "mutualexc") p->mutex = uint64_t(std::strtoull(val.c_str(), nullptr, 10));
        else if (key == "vic") p->vic = lower(val) == "yes";
        else if (key == "special") {
            std::string s = lower(val);
            p->special = s == "block" ? 1 : s == "starter" ? 2 : s == "spinner" ? 3 : s == "accessory" ? 4 : 0;
        }
    }
    if (out.parts.empty()) { error = "no parts in the spec file"; return false; }
    return true;
}

// ---------------- 3D Studio .3ds ----------------

namespace {

struct Reader3ds {
    const std::vector<uint8_t>& d;
    template <class T> T get(size_t p) const {
        T v{};
        if (p + sizeof(T) <= d.size()) std::memcpy(&v, d.data() + p, sizeof(T));
        return v;
    }
    std::string cstr(size_t p, size_t* after = nullptr) const {
        std::string s;
        while (p < d.size() && d[p]) s += char(d[p++]);
        if (after) *after = p + 1;
        return s;
    }
    // Calls f(id, start of data, end) for each chunk in [p, end).
    template <class F> void chunks(size_t p, size_t end, F f) const {
        end = std::min(end, d.size());
        while (p + 6 <= end) {
            uint16_t id = get<uint16_t>(p);
            uint32_t len = get<uint32_t>(p + 2);
            if (len < 6 || p + len > end) return;
            f(id, p + 6, p + len);
            p += len;
        }
    }
};

Vec3 yup(float x, float y, float z) { return {x, z, -y}; }  // 3ds z up -> y up, the same turn convert_3ds.py makes

struct Mat3ds { float m[12] = {1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0}; bool set = false; };
struct Key3ds { Vec3 pivot, pos; float rot[4] = {0, 0, 0, 1}; Vec3 scl{1, 1, 1}; int id = -1, parent = -1; };
struct Mesh3ds {
    std::string name;
    std::vector<Vec3> verts;
    std::vector<std::array<float, 2>> uvs;
    std::vector<std::array<uint16_t, 3>> faces;
    std::vector<std::pair<std::string, std::vector<uint16_t>>> facemats;
    std::vector<uint32_t> smooth;
    Mat3ds matrix;
};
struct Mat3dsMaterial { std::string name, map; float color[3] = {0.7f, 0.7f, 0.7f}; float us = 1, vs = 1, uo = 0, vo = 0; };

// convert_3ds.py's place(): mesh vertices -> where the keyframer puts the object at frame 0.
std::vector<Vec3> place3ds(const std::vector<Vec3>& verts, const Mat3ds& mx, const Key3ds* k) {
    if (!mx.set || !k) return verts;
    const float* m = mx.m;
    float a = m[0], b = m[1], c = m[2], dd = m[3], e = m[4], f = m[5], g = m[6], h = m[7], i = m[8];
    float det = a * (e * i - f * h) - b * (dd * i - f * g) + c * (dd * h - e * g);
    if (std::fabs(det) < 1e-12f) return verts;
    float inv[3][3] = {{(e * i - f * h) / det, -(b * i - c * h) / det, (b * f - c * e) / det},
                       {-(dd * i - f * g) / det, (a * i - c * g) / det, -(a * f - c * dd) / det},
                       {(dd * h - e * g) / det, -(a * h - b * g) / det, (a * e - b * dd) / det}};
    float ax = k->rot[1], ay = k->rot[2], az = k->rot[3];
    float l = std::sqrt(ax * ax + ay * ay + az * az);
    if (l <= 0) l = 1;
    ax /= l; ay /= l; az /= l;
    float an = -k->rot[0], cs = std::cos(an), sn = std::sin(an), t = 1 - cs;
    float r[3][3] = {{t * ax * ax + cs, t * ax * ay - sn * az, t * ax * az + sn * ay},
                     {t * ax * ay + sn * az, t * ay * ay + cs, t * ay * az - sn * ax},
                     {t * ax * az - sn * ay, t * ay * az + sn * ax, t * az * az + cs}};
    std::vector<Vec3> out;
    out.reserve(verts.size());
    const float t0[3] = {m[9], m[10], m[11]};
    const float piv[3] = {k->pivot.x, k->pivot.y, k->pivot.z}, scl[3] = {k->scl.x, k->scl.y, k->scl.z},
                pos[3] = {k->pos.x, k->pos.y, k->pos.z};
    for (const auto& v : verts) {
        float w[3] = {v.x - t0[0], v.y - t0[1], v.z - t0[2]}, loc[3];
        for (int q = 0; q < 3; ++q) loc[q] = (w[0] * inv[0][q] + w[1] * inv[1][q] + w[2] * inv[2][q] - piv[q]) * scl[q];
        float o[3];
        for (int q = 0; q < 3; ++q) o[q] = r[q][0] * loc[0] + r[q][1] * loc[1] + r[q][2] * loc[2] + pos[q];
        out.push_back({o[0], o[1], o[2]});
    }
    return out;
}

}  // namespace

bool import_3ds(const std::string& path, ImportedModel& out, std::string& error) {
    out = ImportedModel{};
    out.game_units = true;
    std::vector<uint8_t> data;
    if (!read_file(path, data)) { error = "can't read " + path; return false; }
    Reader3ds r{data};
    if (r.get<uint16_t>(0) != 0x4D4D) { error = "not a 3D Studio file"; return false; }
    std::vector<Mat3dsMaterial> mats;
    std::vector<Mesh3ds> meshes;
    std::map<std::string, Key3ds> keys;
    std::vector<std::string> node_names;  // keyframer nodes in order (parents refer to these)
    r.chunks(0, data.size(), [&](uint16_t id, size_t p, size_t e) {
        if (id != 0x4D4D) return;
        r.chunks(p, e, [&](uint16_t c1, size_t p1, size_t e1) {
            if (c1 == 0x3D3D) {
                r.chunks(p1, e1, [&](uint16_t c2, size_t p2, size_t e2) {
                    if (c2 == 0xAFFF) {
                        Mat3dsMaterial m;
                        r.chunks(p2, e2, [&](uint16_t c3, size_t p3, size_t e3) {
                            if (c3 == 0xA000) m.name = r.cstr(p3);
                            else if (c3 == 0xA020)
                                r.chunks(p3, e3, [&](uint16_t c4, size_t p4, size_t) {
                                    if (c4 == 0x11 || c4 == 0x12)
                                        for (int k = 0; k < 3; ++k) m.color[k] = float(r.get<uint8_t>(p4 + size_t(k))) / 255.0f;
                                    else if (c4 == 0x10 || c4 == 0x13)
                                        for (int k = 0; k < 3; ++k) m.color[k] = r.get<float>(p4 + size_t(k) * 4);
                                });
                            else if (c3 == 0xA200)
                                r.chunks(p3, e3, [&](uint16_t c4, size_t p4, size_t) {
                                    if (c4 == 0xA300) m.map = r.cstr(p4);
                                    else if (c4 == 0xA354) m.us = r.get<float>(p4);
                                    else if (c4 == 0xA356) m.vs = r.get<float>(p4);
                                    else if (c4 == 0xA358) m.uo = r.get<float>(p4);
                                    else if (c4 == 0xA35A) m.vo = r.get<float>(p4);
                                });
                        });
                        mats.push_back(m);
                    } else if (c2 == 0x4000) {
                        size_t q = 0;
                        std::string name = r.cstr(p2, &q);
                        r.chunks(q, e2, [&](uint16_t c3, size_t p3, size_t e3) {
                            if (c3 != 0x4100) return;
                            Mesh3ds m;
                            m.name = name;
                            r.chunks(p3, e3, [&](uint16_t c4, size_t p4, size_t e4) {
                                if (c4 == 0x4110) {
                                    uint16_t n = r.get<uint16_t>(p4);
                                    for (size_t i = 0; i < n; ++i)
                                        m.verts.push_back({r.get<float>(p4 + 2 + i * 12), r.get<float>(p4 + 6 + i * 12), r.get<float>(p4 + 10 + i * 12)});
                                } else if (c4 == 0x4140) {
                                    uint16_t n = r.get<uint16_t>(p4);
                                    for (size_t i = 0; i < n; ++i) m.uvs.push_back({r.get<float>(p4 + 2 + i * 8), r.get<float>(p4 + 6 + i * 8)});
                                } else if (c4 == 0x4160) {
                                    for (int k = 0; k < 12; ++k) m.matrix.m[k] = r.get<float>(p4 + size_t(k) * 4);
                                    m.matrix.set = true;
                                } else if (c4 == 0x4120) {
                                    uint16_t n = r.get<uint16_t>(p4);
                                    for (size_t i = 0; i < n; ++i)
                                        m.faces.push_back({r.get<uint16_t>(p4 + 2 + i * 8), r.get<uint16_t>(p4 + 4 + i * 8), r.get<uint16_t>(p4 + 6 + i * 8)});
                                    r.chunks(p4 + 2 + size_t(n) * 8, e4, [&](uint16_t c5, size_t p5, size_t) {
                                        if (c5 == 0x4130) {
                                            size_t a = 0;
                                            std::string mn = r.cstr(p5, &a);
                                            uint16_t k = r.get<uint16_t>(a);
                                            std::vector<uint16_t> idx;
                                            for (size_t i = 0; i < k; ++i) idx.push_back(r.get<uint16_t>(a + 2 + i * 2));
                                            m.facemats.push_back({mn, idx});
                                        } else if (c5 == 0x4150) {
                                            for (size_t i = 0; i < n; ++i) m.smooth.push_back(r.get<uint32_t>(p5 + i * 4));
                                        }
                                    });
                                }
                            });
                            meshes.push_back(std::move(m));
                        });
                    }
                });
            } else if (c1 == 0xB000) {
                r.chunks(p1, e1, [&](uint16_t c2, size_t p2, size_t e2) {
                    if (c2 != 0xB002) return;
                    Key3ds k;
                    std::string name;
                    r.chunks(p2, e2, [&](uint16_t c3, size_t p3, size_t e3) {
                        if (c3 == 0xB030) k.id = r.get<uint16_t>(p3);
                        else if (c3 == 0xB010) {
                            size_t a = 0;
                            name = r.cstr(p3, &a);
                            uint16_t parent = r.get<uint16_t>(a + 4);
                            k.parent = parent == 0xFFFF ? -1 : int(parent);
                        } else if (c3 == 0xB013) k.pivot = {r.get<float>(p3), r.get<float>(p3 + 4), r.get<float>(p3 + 8)};
                        else if ((c3 == 0xB020 || c3 == 0xB021 || c3 == 0xB022) && e3 - p3 >= 20 && r.get<uint32_t>(p3 + 10)) {
                            size_t q = p3 + 20;
                            if (c3 == 0xB020) k.pos = {r.get<float>(q), r.get<float>(q + 4), r.get<float>(q + 8)};
                            else if (c3 == 0xB022) k.scl = {r.get<float>(q), r.get<float>(q + 4), r.get<float>(q + 8)};
                            else for (int i = 0; i < 4; ++i) k.rot[i] = r.get<float>(q + size_t(i) * 4);
                        }
                    });
                    if (k.id < 0) k.id = int(node_names.size());
                    node_names.push_back(name);
                    if (!name.empty() && !keys.count(name)) keys[name] = k;
                });
            }
        });
    });
    if (meshes.empty()) { error = "no objects in the 3ds file"; return false; }
    // Node ids -> names, for "bolt" objects linked to their part.
    std::map<int, std::string> by_id;
    for (const auto& [n, k] : keys) by_id[k.id] = n;

    const std::string dir = u8str(u8path(path).parent_path());
    std::map<std::string, int> mat_index;
    for (const auto& m : mats) {
        ImportMaterial im;
        im.name = m.name;
        for (int k = 0; k < 3; ++k) im.color[k] = m.color[k];
        im.paint = m.name == "MultiMatPaint" || is_paint_name(m.name);
        // SpecEd's rule (3DSNotes.txt): paintable parts have the texture "tex.jpg" (its contents don't matter).
        if (lower(u8str(u8path(m.map).filename())) == "tex.jpg") im.paint = true;
        if (!m.map.empty() && !im.paint) {
            im.image = load_image_file(find_beside(dir, m.map));
            if (!im.image.rgba.empty()) im.color[0] = im.color[1] = im.color[2] = 1;
        }
        mat_index[m.name] = int(out.materials.size());
        out.materials.push_back(std::move(im));
    }
    for (const auto& m3 : meshes) {
        auto kit = keys.find(m3.name);
        std::vector<Vec3> placed = place3ds(m3.verts, m3.matrix, kit == keys.end() ? nullptr : &kit->second);
        std::vector<Vec3> v;
        for (const auto& p : placed) v.push_back(yup(p.x, p.y, p.z));
        if (v.empty() || m3.faces.empty()) continue;
        if (lower(m3.name).rfind("bolt", 0) == 0) {  // SpecEd: a cube named bolt..., linked to its part
            // CarMake keeps the cube's own origin (its mesh matrix), not its vertices: copied bolts keep stale
            // vertex data. Checked against the official Mustang's bolts.
            Vec3 at;
            if (m3.matrix.set) {
                at = yup(m3.matrix.m[9], m3.matrix.m[10], m3.matrix.m[11]);
            } else {
                Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
                for (const auto& p : v) {
                    lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)};
                    hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
                }
                at = (lo + hi) * 0.5f;
            }
            std::string parent;
            if (kit != keys.end() && kit->second.parent >= 0 && by_id.count(kit->second.parent)) parent = by_id[kit->second.parent];
            if (!parent.empty()) out.bolts.push_back({parent, at});
            continue;
        }
        if (m3.matrix.set) out.axes[m3.name] = normalize(yup(m3.matrix.m[6], m3.matrix.m[7], m3.matrix.m[8]));
        // Corner normals: faces sharing a vertex and a smoothing group are averaged (convert_3ds.py's normals()).
        std::vector<Vec3> fn(m3.faces.size());
        std::vector<std::vector<size_t>> by_vert(v.size());
        for (size_t f = 0; f < m3.faces.size(); ++f) {
            const auto& fc = m3.faces[f];
            if (fc[0] >= v.size() || fc[1] >= v.size() || fc[2] >= v.size()) continue;
            fn[f] = cross(v[fc[1]] - v[fc[0]], v[fc[2]] - v[fc[0]]);
            for (auto i : fc) by_vert[i].push_back(f);
        }
        std::vector<int> face_mat(m3.faces.size(), -1);
        for (const auto& [mn, idx] : m3.facemats)
            for (auto f : idx)
                if (f < face_mat.size()) face_mat[f] = mat_index.count(mn) ? mat_index[mn] : -1;
        std::map<int, ImportMesh> bymat;
        for (size_t f = 0; f < m3.faces.size(); ++f) {
            const auto& fc = m3.faces[f];
            if (fc[0] >= v.size() || fc[1] >= v.size() || fc[2] >= v.size()) continue;
            ImportMesh& im = bymat[face_mat[f]];
            const uint32_t sg = f < m3.smooth.size() ? m3.smooth[f] : 0;
            const Mat3dsMaterial* mm = face_mat[f] >= 0 ? &mats[size_t(face_mat[f])] : nullptr;
            for (auto i : fc) {
                Vec3 n = fn[f];
                if (sg)
                    for (auto g : by_vert[i])
                        if (g != f && ((g < m3.smooth.size() ? m3.smooth[g] : 0) & sg)) n = n + fn[g];
                float u = i < m3.uvs.size() ? m3.uvs[i][0] : 0, vv = i < m3.uvs.size() ? m3.uvs[i][1] : 0;
                if (mm) { u = u * mm->us + mm->uo; vv = vv * mm->vs + mm->vo; }
                push_corner(im, v[i], normalize(n), u, 1.0f - vv);
            }
        }
        for (auto& [mat, im] : bymat) {
            im.name = m3.name;
            im.material = mat;
            out.meshes.push_back(std::move(im));
        }
    }
    if (out.meshes.empty()) { error = "no drawable objects in the 3ds file"; return false; }
    // CarMake drops trailing underscores from object names ("#crank_" in the 3ds is "#crank" in the game and the spec).
    auto strip = [](std::string n) { while (n.size() > 1 && n.back() == '_') n.pop_back(); return n; };
    for (auto& im : out.meshes) im.name = strip(im.name);
    for (auto& b : out.bolts) b.first = strip(b.first);
    std::map<std::string, Vec3> axes;
    for (auto& [n, a] : out.axes) axes[strip(n)] = a;
    out.axes = std::move(axes);
    // CarMake (SpecEd's model step) mirrors x and moves the car near the middle: the converted official cars are
    // the 3ds pieces with x negated (checked against the Mustang: every piece matches up to one shift). Do the
    // same, centered on the car without the photo model.
    Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    for (auto& im : out.meshes)
        for (auto& v : im.verts) {
            v.pos[0] = -v.pos[0];
            v.normal[0] = -v.normal[0];
            if (lower(im.name) == "model") continue;
            lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
            hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
        }
    const Vec3 shift{-(lo.x + hi.x) * 0.5f, 0, -(lo.z + hi.z) * 0.5f};
    for (auto& im : out.meshes)
        for (auto& v : im.verts) { v.pos[0] += shift.x; v.pos[2] += shift.z; }
    for (auto& b : out.bolts) b.second = Vec3{-b.second.x, b.second.y, b.second.z} + shift;
    for (auto& [n, ax] : out.axes) ax.x = -ax.x;
    return true;
}

// ---------------- glTF / GLB (Blender) ----------------

namespace {

std::vector<uint8_t> base64_decode(const std::string& s) {
    static const std::string chars = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::vector<uint8_t> out;
    uint32_t buf = 0;
    int bits = 0;
    for (char c : s) {
        auto p = chars.find(c);
        if (p == std::string::npos) continue;
        buf = (buf << 6) | uint32_t(p);
        bits += 6;
        if (bits >= 8) { bits -= 8; out.push_back(uint8_t((buf >> bits) & 0xFF)); }
    }
    return out;
}

Mat4 node_matrix(const json& n) {
    Mat4 m;
    if (n.contains("matrix")) {
        for (int i = 0; i < 16; ++i) m.m[i] = n["matrix"].at(i).get<float>();
        return m;
    }
    Vec3 t, s{1, 1, 1};
    float q[4] = {0, 0, 0, 1};
    if (n.contains("translation")) t = {n["translation"][0].get<float>(), n["translation"][1].get<float>(), n["translation"][2].get<float>()};
    if (n.contains("scale")) s = {n["scale"][0].get<float>(), n["scale"][1].get<float>(), n["scale"][2].get<float>()};
    if (n.contains("rotation")) for (int i = 0; i < 4; ++i) q[i] = n["rotation"][i].get<float>();
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    Mat4 r;
    r.at(0, 0) = 1 - 2 * (y * y + z * z); r.at(0, 1) = 2 * (x * y - z * w);     r.at(0, 2) = 2 * (x * z + y * w);
    r.at(1, 0) = 2 * (x * y + z * w);     r.at(1, 1) = 1 - 2 * (x * x + z * z); r.at(1, 2) = 2 * (y * z - x * w);
    r.at(2, 0) = 2 * (x * z - y * w);     r.at(2, 1) = 2 * (y * z + x * w);     r.at(2, 2) = 1 - 2 * (x * x + y * y);
    Mat4 sc;
    sc.at(0, 0) = s.x; sc.at(1, 1) = s.y; sc.at(2, 2) = s.z;
    return translate(t) * r * sc;
}

}  // namespace

bool import_gltf(const std::string& path, ImportedModel& out, std::string& error) {
    out = ImportedModel{};
    std::vector<uint8_t> file;
    if (!read_file(path, file)) { error = "can't read " + path; return false; }
    json g;
    std::vector<uint8_t> glb_bin;
    if (file.size() >= 12 && std::memcmp(file.data(), "glTF", 4) == 0) {  // binary glTF: JSON chunk, then BIN chunk
        size_t p = 12;
        while (p + 8 <= file.size()) {
            uint32_t len = 0, type = 0;
            std::memcpy(&len, file.data() + p, 4);
            std::memcpy(&type, file.data() + p + 4, 4);
            if (p + 8 + len > file.size()) break;
            if (type == 0x4E4F534A) g = json::parse(file.begin() + std::ptrdiff_t(p + 8), file.begin() + std::ptrdiff_t(p + 8 + len), nullptr, false);
            else if (type == 0x004E4942) glb_bin.assign(file.begin() + std::ptrdiff_t(p + 8), file.begin() + std::ptrdiff_t(p + 8 + len));
            p += 8 + len;
        }
    } else {
        g = json::parse(file.begin(), file.end(), nullptr, false);
    }
    if (!g.is_object() || !g.contains("meshes")) { error = "not a glTF model (or it has no meshes)"; return false; }
    const std::string dir = u8str(u8path(path).parent_path());
    try {
        std::vector<std::vector<uint8_t>> buffers;
        for (const auto& b : g.value("buffers", json::array())) {
            std::string uri = b.value("uri", "");
            if (uri.empty()) buffers.push_back(glb_bin);
            else if (uri.rfind("data:", 0) == 0) buffers.push_back(base64_decode(uri.substr(uri.find(',') + 1)));
            else {
                std::vector<uint8_t> d;
                if (!read_file(u8str(u8path(dir) / u8path(uri)), d)) throw std::runtime_error("missing " + uri);
                buffers.push_back(std::move(d));
            }
        }
        auto view_bytes = [&](int vi, size_t& off, size_t& len, size_t& stride) -> const std::vector<uint8_t>& {
            const auto& v = g.at("bufferViews").at(vi);
            off = v.value("byteOffset", size_t(0));
            len = v.at("byteLength").get<size_t>();
            stride = v.value("byteStride", size_t(0));
            const auto& b = buffers.at(v.at("buffer").get<size_t>());
            if (off + len > b.size()) throw std::runtime_error("buffer view past end");
            return b;
        };
        // Any accessor as floats (or indices), comps per element.
        auto read_acc = [&](int ai, int comps) {
            const auto& a = g.at("accessors").at(ai);
            size_t count = a.at("count").get<size_t>();
            int ct = a.at("componentType").get<int>();
            size_t csize = ct == 5126 || ct == 5125 ? 4 : ct == 5123 || ct == 5122 ? 2 : 1;
            std::vector<float> outv(count * size_t(comps), 0.0f);
            if (!a.contains("bufferView")) return outv;
            size_t off, len, stride;
            const auto& b = view_bytes(a["bufferView"].get<int>(), off, len, stride);
            off += a.value("byteOffset", size_t(0));
            if (!stride) stride = csize * size_t(comps);
            const bool norm = a.value("normalized", false);
            for (size_t i = 0; i < count; ++i)
                for (int c = 0; c < comps; ++c) {
                    size_t p = off + i * stride + size_t(c) * csize;
                    if (p + csize > b.size()) throw std::runtime_error("accessor past end");
                    float v = 0;
                    if (ct == 5126) std::memcpy(&v, &b[p], 4);
                    else if (ct == 5125) { uint32_t x; std::memcpy(&x, &b[p], 4); v = float(x); }
                    else if (ct == 5123) { uint16_t x; std::memcpy(&x, &b[p], 2); v = norm ? float(x) / 65535.0f : float(x); }
                    else if (ct == 5122) { int16_t x; std::memcpy(&x, &b[p], 2); v = norm ? std::max(-1.0f, float(x) / 32767.0f) : float(x); }
                    else if (ct == 5121) { v = norm ? float(b[p]) / 255.0f : float(b[p]); }
                    else { v = norm ? std::max(-1.0f, float(int8_t(b[p])) / 127.0f) : float(int8_t(b[p])); }
                    outv[i * size_t(comps) + size_t(c)] = v;
                }
            return outv;
        };
        // Images (files, data URIs or inside the GLB).
        std::vector<Image> images;
        for (const auto& im : g.value("images", json::array())) {
            if (im.contains("bufferView")) {
                size_t off, len, stride;
                const auto& b = view_bytes(im["bufferView"].get<int>(), off, len, stride);
                images.push_back(decode_image(b.data() + off, len));
            } else {
                std::string uri = im.value("uri", "");
                if (uri.rfind("data:", 0) == 0) {
                    auto d = base64_decode(uri.substr(uri.find(',') + 1));
                    images.push_back(decode_image(d.data(), d.size()));
                } else {
                    images.push_back(load_image_file(u8str(u8path(dir) / u8path(uri))));
                }
            }
        }
        for (const auto& m : g.value("materials", json::array())) {
            ImportMaterial im;
            im.name = m.value("name", "");
            im.paint = is_paint_name(im.name);
            const auto pbr = m.value("pbrMetallicRoughness", json::object());
            if (pbr.contains("baseColorFactor")) for (int i = 0; i < 4; ++i) im.color[i] = pbr["baseColorFactor"][i].get<float>();
            else for (int i = 0; i < 3; ++i) im.color[i] = 1;
            if (pbr.contains("baseColorTexture")) {
                int t = pbr["baseColorTexture"].value("index", -1);
                const auto& texs = g.value("textures", json::array());
                if (t >= 0 && t < int(texs.size())) {
                    int src = texs[size_t(t)].value("source", -1);
                    if (src >= 0 && src < int(images.size())) im.image = images[size_t(src)];
                }
            }
            out.materials.push_back(std::move(im));
        }
        const auto& nodes = g.value("nodes", json::array());
        // Walk the scene from its roots so parent transforms apply; nodes named bolt... become bolts of their parent.
        std::vector<int> roots;
        if (g.contains("scenes") && !g["scenes"].empty())
            for (const auto& n : g["scenes"][size_t(g.value("scene", 0))].value("nodes", json::array())) roots.push_back(n.get<int>());
        if (roots.empty()) {
            std::set<int> children;
            for (const auto& n : nodes) for (const auto& c : n.value("children", json::array())) children.insert(c.get<int>());
            for (int i = 0; i < int(nodes.size()); ++i) if (!children.count(i)) roots.push_back(i);
        }
        int guard = 0;
        std::function<void(int, const Mat4&, const std::string&)> walk = [&](int ni, const Mat4& parent_m, const std::string& parent_name) {
            if (ni < 0 || ni >= int(nodes.size()) || ++guard > 100000) return;
            const auto& n = nodes[size_t(ni)];
            const Mat4 m = parent_m * node_matrix(n);
            std::string name = n.value("name", "");
            if (name.empty() && n.contains("mesh")) name = g["meshes"][n["mesh"].get<size_t>()].value("name", "piece" + std::to_string(ni));
            const bool bolt = lower(name).rfind("bolt", 0) == 0;
            if (n.contains("mesh")) {
                const auto& mesh = g.at("meshes").at(n["mesh"].get<size_t>());
                Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
                for (const auto& prim : mesh.at("primitives")) {
                    if (prim.value("mode", 4) != 4) continue;  // triangles only
                    const auto& at = prim.at("attributes");
                    auto pos = read_acc(at.at("POSITION").get<int>(), 3);
                    size_t nv = pos.size() / 3;
                    auto nrm = at.contains("NORMAL") ? read_acc(at["NORMAL"].get<int>(), 3) : std::vector<float>();
                    auto uv = at.contains("TEXCOORD_0") ? read_acc(at["TEXCOORD_0"].get<int>(), 2) : std::vector<float>();
                    std::vector<uint32_t> idx;
                    if (prim.contains("indices")) for (float f : read_acc(prim["indices"].get<int>(), 1)) idx.push_back(uint32_t(f));
                    else for (uint32_t i = 0; i < nv; ++i) idx.push_back(i);
                    ImportMesh im;
                    im.name = name;
                    im.material = prim.value("material", -1);
                    for (size_t t = 0; t + 2 < idx.size(); t += 3) {
                        Vec3 p[3], q[3];
                        bool ok = true;
                        for (int c = 0; c < 3; ++c) {
                            uint32_t i = idx[t + size_t(c)];
                            if (i >= nv) { ok = false; break; }
                            p[c] = m.point({pos[i * 3], pos[i * 3 + 1], pos[i * 3 + 2]});
                            q[c] = nrm.size() == nv * 3 ? normalize(m.direction({nrm[i * 3], nrm[i * 3 + 1], nrm[i * 3 + 2]})) : Vec3{};
                        }
                        if (!ok) continue;
                        Vec3 fnorm = face_normal(p[0], p[1], p[2]);
                        for (int c = 0; c < 3; ++c) {
                            uint32_t i = idx[t + size_t(c)];
                            float u = uv.size() == nv * 2 ? uv[i * 2] : 0, v = uv.size() == nv * 2 ? uv[i * 2 + 1] : 0;
                            push_corner(im, p[c], nrm.size() == nv * 3 ? q[c] : fnorm, u, v);
                            lo = {std::min(lo.x, p[c].x), std::min(lo.y, p[c].y), std::min(lo.z, p[c].z)};
                            hi = {std::max(hi.x, p[c].x), std::max(hi.y, p[c].y), std::max(hi.z, p[c].z)};
                        }
                    }
                    if (!bolt && !im.verts.empty()) out.meshes.push_back(std::move(im));
                }
                if (bolt && !parent_name.empty() && lo.x <= hi.x) out.bolts.push_back({parent_name, (lo + hi) * 0.5f});
                else if (!bolt) out.axes[name] = normalize(m.direction({0, 0, 1}));
            } else if (bolt && !parent_name.empty()) {  // an empty named bolt...: its position
                out.bolts.push_back({parent_name, m.point({0, 0, 0})});
            }
            for (const auto& c : n.value("children", json::array())) walk(c.get<int>(), m, bolt ? parent_name : (n.contains("mesh") ? name : parent_name));
        };
        for (int rnode : roots) walk(rnode, Mat4{}, "");
    } catch (const std::exception& e) {
        error = std::string("glTF: ") + e.what();
        return false;
    }
    if (out.meshes.empty()) { error = "no triangles in the model"; return false; }
    return true;
}

// ---------------- Wavefront .obj ----------------

bool import_obj(const std::string& path, ImportedModel& out, std::string& error) {
    out = ImportedModel{};
    std::vector<uint8_t> file;
    if (!read_file(path, file)) { error = "can't read " + path; return false; }
    const std::string dir = u8str(u8path(path).parent_path());
    std::vector<Vec3> vp, vn;
    std::vector<std::array<float, 2>> vt;
    std::map<std::string, int> mat_index;
    auto load_mtl = [&](const std::string& name) {
        std::vector<uint8_t> m;
        if (!read_file(find_beside(dir, name), m)) return;
        std::stringstream in(std::string(m.begin(), m.end()));
        std::string line;
        ImportMaterial* cur = nullptr;
        while (std::getline(in, line)) {
            std::stringstream ls(line);
            std::string k;
            ls >> k;
            if (k == "newmtl") {
                ImportMaterial im;
                std::getline(ls, im.name);
                im.name = trim(im.name);
                im.paint = is_paint_name(im.name);
                mat_index[im.name] = int(out.materials.size());
                out.materials.push_back(std::move(im));
                cur = &out.materials.back();
            } else if (cur && k == "Kd") {
                ls >> cur->color[0] >> cur->color[1] >> cur->color[2];
            } else if (cur && k == "map_Kd") {
                std::string f;
                std::getline(ls, f);
                f = trim(f);
                if (auto sp = f.find_last_of(' '); sp != std::string::npos) f = f.substr(sp + 1);  // options before the name
                cur->image = load_image_file(find_beside(dir, f));
                if (!cur->image.rgba.empty()) cur->color[0] = cur->color[1] = cur->color[2] = 1;
            }
        }
    };
    std::string obj_name = "piece1";
    int material = -1, pieces = 1;
    std::map<std::pair<std::string, int>, size_t> mesh_of;
    auto mesh_for = [&]() -> ImportMesh& {
        auto key = std::make_pair(obj_name, material);
        auto it = mesh_of.find(key);
        if (it != mesh_of.end()) return out.meshes[it->second];
        out.meshes.push_back({obj_name, {}, material});
        mesh_of[key] = out.meshes.size() - 1;
        return out.meshes.back();
    };
    std::stringstream in(std::string(file.begin(), file.end()));
    std::string line;
    while (std::getline(in, line)) {
        std::stringstream ls(line);
        std::string k;
        ls >> k;
        if (k == "v") { Vec3 p; ls >> p.x >> p.y >> p.z; vp.push_back(p); }
        else if (k == "vt") { std::array<float, 2> t{}; ls >> t[0] >> t[1]; vt.push_back({t[0], 1.0f - t[1]}); }
        else if (k == "vn") { Vec3 n; ls >> n.x >> n.y >> n.z; vn.push_back(normalize(n)); }
        else if (k == "o" || k == "g") { std::string n; std::getline(ls, n); n = trim(n); obj_name = n.empty() ? "piece" + std::to_string(++pieces) : n; }
        else if (k == "usemtl") { std::string n; std::getline(ls, n); n = trim(n); material = mat_index.count(n) ? mat_index[n] : -1; }
        else if (k == "mtllib") { std::string n; std::getline(ls, n); load_mtl(trim(n)); }
        else if (k == "f") {
            struct C { int v = -1, t = -1, n = -1; };
            std::vector<C> poly;
            std::string tok;
            while (ls >> tok) {
                C c;
                int vals[3] = {0, 0, 0}, slot = 0;
                std::string num;
                for (size_t i = 0; i <= tok.size(); ++i) {
                    if (i == tok.size() || tok[i] == '/') {
                        if (!num.empty() && slot < 3) vals[slot] = std::atoi(num.c_str());
                        num.clear();
                        ++slot;
                    } else {
                        num += tok[i];
                    }
                }
                auto fix = [](int i, size_t n) { return i > 0 ? i - 1 : i < 0 ? int(n) + i : -1; };
                c.v = fix(vals[0], vp.size());
                c.t = fix(vals[1], vt.size());
                c.n = fix(vals[2], vn.size());
                if (c.v >= 0 && c.v < int(vp.size())) poly.push_back(c);
            }
            ImportMesh& m = mesh_for();
            for (size_t i = 1; i + 1 < poly.size(); ++i) {  // fan
                const C tri[3] = {poly[0], poly[i], poly[i + 1]};
                Vec3 fnorm = face_normal(vp[size_t(tri[0].v)], vp[size_t(tri[1].v)], vp[size_t(tri[2].v)]);
                for (const C& c : tri) {
                    Vec3 n = c.n >= 0 && c.n < int(vn.size()) ? vn[size_t(c.n)] : fnorm;
                    float u = c.t >= 0 && c.t < int(vt.size()) ? vt[size_t(c.t)][0] : 0, v = c.t >= 0 && c.t < int(vt.size()) ? vt[size_t(c.t)][1] : 0;
                    push_corner(m, vp[size_t(c.v)], n, u, v);
                }
            }
        }
    }
    std::erase_if(out.meshes, [](const ImportMesh& m) { return m.verts.empty(); });
    if (out.meshes.empty()) { error = "no faces in the .obj file"; return false; }
    // Bolts: pieces named bolt... (no links in .obj files) go to the nearest other piece.
    std::vector<ImportMesh> keep;
    std::vector<std::pair<Vec3, std::string>> loose;
    for (auto& m : out.meshes) {
        if (lower(m.name).rfind("bolt", 0) == 0) {
            Vec3 c;
            for (const auto& v : m.verts) c = c + Vec3{v.pos[0], v.pos[1], v.pos[2]};
            loose.push_back({c * (1.0f / float(m.verts.size())), m.name});
        } else {
            keep.push_back(std::move(m));
        }
    }
    out.meshes = std::move(keep);
    for (const auto& [at, nm] : loose) {
        float best = 1e30f;
        std::string who;
        for (const auto& m : out.meshes)
            for (const auto& v : m.verts) {
                float d = length(Vec3{v.pos[0], v.pos[1], v.pos[2]} - at);
                if (d < best) { best = d; who = m.name; }
            }
        if (!who.empty()) out.bolts.push_back({who, at});
    }
    if (out.meshes.empty()) { error = "only bolts in the .obj file"; return false; }
    return true;
}

// ---------------- into the game ----------------

void fit_to_game(ImportedModel& m) {
    if (m.game_units) return;
    Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
    for (const auto& im : m.meshes)
        for (const auto& v : im.verts) {
            lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
            hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
        }
    if (lo.x > hi.x) return;
    const bool turn = (hi.z - lo.z) > (hi.x - lo.x);  // the official cars are long along x
    const float length = std::max(hi.x - lo.x, hi.z - lo.z);
    const float k = length > 0 ? 315.0f / length : 1.0f;  // the original Mustang is about 315 units long
    const Vec3 c{(lo.x + hi.x) * 0.5f, lo.y, (lo.z + hi.z) * 0.5f};
    const float ground = -41.15f;  // where the official cars' wheels touch the ground
    auto tf = [&](Vec3 p) {
        p = (p - c) * k;
        if (turn) p = {p.z, p.y, -p.x};
        p.y += ground;
        return p;
    };
    auto tn = [&](Vec3 n) { return turn ? Vec3{n.z, n.y, -n.x} : n; };
    for (auto& im : m.meshes)
        for (auto& v : im.verts) {
            Vec3 p = tf({v.pos[0], v.pos[1], v.pos[2]}), n = tn({v.normal[0], v.normal[1], v.normal[2]});
            v.pos[0] = p.x; v.pos[1] = p.y; v.pos[2] = p.z;
            v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
        }
    for (auto& b : m.bolts) b.second = tf(b.second);
    for (auto& [n, a] : m.axes) a = tn(a);
    m.game_units = true;
}

SpecFile spec_from_model(const ImportedModel& m, const std::string& name) {
    SpecFile s;
    s.name = name;
    std::set<std::string> seen;
    int next[4] = {0, 1, 101, 1001};  // engine 1.., body 101.., running gear 1001.. (the official cars' numbering)
    for (const auto& im : m.meshes) {
        if (!seen.insert(im.name).second) continue;
        const std::string low = lower(im.name);
        if (low == "model" || low.rfind("bolt", 0) == 0) continue;
        if (im.name.size() >= 2 && im.name[1] == '0' && (im.name[0] == '#' || im.name[0] == '$' || im.name[0] == '^')) continue;
        SpecPart p;
        p.region = im.name[0] == '#' ? 1 : im.name[0] == '^' ? 3 : 2;
        p.id = next[p.region]++;
        p.mesh = im.name;
        std::string nm = im.name;
        while (!nm.empty() && (nm[0] == '#' || nm[0] == '$' || nm[0] == '^')) nm.erase(nm.begin());
        p.name = nm.empty() ? "Part " + std::to_string(p.id) : nm;
        if (!p.name.empty()) p.name[0] = char(std::toupper(static_cast<unsigned char>(p.name[0])));
        s.parts.push_back(std::move(p));
    }
    return s;
}

bool write_car_model(const ImportedModel& m, const std::string& dir_s, const std::string& folder,
                     const std::string& scene_name, std::string& error) {
    std::error_code ec;
    const fs::path dir = u8path(dir_s);
    fs::create_directories(dir, ec);
    if (ec) { error = "can't make " + u8str(dir) + ": " + ec.message(); return false; }
    // Textures as texNN.png.
    json images = json::array(), textures = json::array(), materials = json::array();
    std::map<std::string, int> texture_of_key;
    for (size_t i = 0; i < m.materials.size(); ++i) {
        const ImportMaterial& im = m.materials[i];
        json pbr = {{"baseColorFactor", {im.color[0], im.color[1], im.color[2], im.color[3]}}, {"metallicFactor", 0.0}, {"roughnessFactor", 0.9}};
        if (auto it = texture_of_key.find(im.image_key); !im.image_key.empty() && it != texture_of_key.end()) {
            pbr["baseColorTexture"] = {{"index", it->second}};
        } else if (!im.image.rgba.empty()) {
            char fn[16];
            SDL_snprintf(fn, sizeof fn, "tex%02d.png", int(images.size()));
            SDL_Surface* s = SDL_CreateSurfaceFrom(im.image.width, im.image.height, SDL_PIXELFORMAT_RGBA32,
                                                   const_cast<uint8_t*>(im.image.rgba.data()), im.image.width * 4);
            bool ok = s && SDL_SavePNG(s, u8str(dir / fn).c_str());
            if (s) SDL_DestroySurface(s);
            if (ok) {
                if (!im.image_key.empty()) texture_of_key[im.image_key] = int(textures.size());
                pbr["baseColorTexture"] = {{"index", int(textures.size())}};
                textures.push_back({{"source", int(images.size())}});
                images.push_back({{"uri", fn}});
            }
        }
        json mat = {{"name", im.paint ? std::string("MultiMatPaint") : im.name}, {"pbrMetallicRoughness", pbr}, {"doubleSided", true}};
        if (!im.tag.empty()) mat["extras"]["gh_material"] = im.tag;
        if (!im.lamp.empty()) mat["extras"]["gh_lamp"] = im.lamp;
        materials.push_back(std::move(mat));
    }
    // Geometry: one node per piece name, stored around the piece's center (so engine parts spin about it).
    std::vector<std::string> names;
    for (const auto& im : m.meshes)
        if (std::find(names.begin(), names.end(), im.name) == names.end()) names.push_back(im.name);
    std::vector<uint8_t> bin;
    json accessors = json::array(), views = json::array(), meshes = json::array(), nodes = json::array();
    auto add = [&](const std::vector<float>& f, int comps, bool minmax) {
        while (bin.size() % 4) bin.push_back(0);
        size_t off = bin.size();
        bin.resize(off + f.size() * 4);
        std::memcpy(bin.data() + off, f.data(), f.size() * 4);
        views.push_back({{"buffer", 0}, {"byteOffset", off}, {"byteLength", f.size() * 4}, {"target", 34962}});
        json a = {{"bufferView", int(views.size()) - 1}, {"componentType", 5126}, {"count", f.size() / size_t(comps)},
                  {"type", comps == 2 ? "VEC2" : "VEC3"}};
        if (minmax) {
            float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
            for (size_t i = 0; i < f.size(); ++i) { lo[i % 3] = std::min(lo[i % 3], f[i]); hi[i % 3] = std::max(hi[i % 3], f[i]); }
            a["min"] = {lo[0], lo[1], lo[2]};
            a["max"] = {hi[0], hi[1], hi[2]};
        }
        accessors.push_back(a);
        return int(accessors.size()) - 1;
    };
    for (const auto& name : names) {
        Vec3 lo{1e30f, 1e30f, 1e30f}, hi{-1e30f, -1e30f, -1e30f};
        for (const auto& im : m.meshes)
            if (im.name == name)
                for (const auto& v : im.verts) {
                    lo = {std::min(lo.x, v.pos[0]), std::min(lo.y, v.pos[1]), std::min(lo.z, v.pos[2])};
                    hi = {std::max(hi.x, v.pos[0]), std::max(hi.y, v.pos[1]), std::max(hi.z, v.pos[2])};
                }
        Vec3 c = (lo + hi) * 0.5f;
        if (auto it = m.pivots.find(name); it != m.pivots.end()) c = it->second;
        // The node's axes: z along the piece's own z axis when known (from the 3ds or glTF), else the car's z.
        Vec3 z{0, 0, 1};
        if (auto it = m.axes.find(name); it != m.axes.end() && length(it->second) > 0.5f) z = normalize(it->second);
        Vec3 x = std::fabs(z.y) < 0.9f ? normalize(cross({0, 1, 0}, z)) : normalize(cross(z, {1, 0, 0}));
        Vec3 y = cross(z, x);
        json prims = json::array();
        for (const auto& im : m.meshes) {
            if (im.name != name || im.verts.empty()) continue;
            std::vector<float> pos, nor, uv;
            for (const auto& v : im.verts) {
                Vec3 p = Vec3{v.pos[0], v.pos[1], v.pos[2]} - c, n{v.normal[0], v.normal[1], v.normal[2]};
                pos.insert(pos.end(), {dot(p, x), dot(p, y), dot(p, z)});
                nor.insert(nor.end(), {dot(n, x), dot(n, y), dot(n, z)});
                uv.insert(uv.end(), {v.uv[0], v.uv[1]});
            }
            json prim = {{"attributes", {{"POSITION", add(pos, 3, true)}, {"NORMAL", add(nor, 3, false)}, {"TEXCOORD_0", add(uv, 2, false)}}}};
            if (im.material >= 0 && im.material < int(materials.size())) prim["material"] = im.material;
            prims.push_back(prim);
        }
        meshes.push_back({{"name", name}, {"primitives", prims}});
        nodes.push_back({{"name", name}, {"mesh", int(meshes.size()) - 1},
                         {"matrix", {x.x, x.y, x.z, 0, y.x, y.y, y.z, 0, z.x, z.y, z.z, 0, c.x, c.y, c.z, 1}}});
    }
    json scene_nodes = json::array();
    for (size_t i = 0; i < nodes.size(); ++i) scene_nodes.push_back(int(i));
    json gl = {{"asset", {{"version", "2.0"}, {"generator", "gearhead-rebuild car editor import"}}},
               {"scene", 0}, {"scenes", {{{"name", scene_name}, {"nodes", scene_nodes}}}},
               {"nodes", nodes}, {"meshes", meshes}, {"materials", materials}, {"accessors", accessors},
               {"bufferViews", views}, {"buffers", {{{"uri", folder + ".bin"}, {"byteLength", bin.size()}}}},
               {"images", images}, {"textures", textures}};
    {
        std::ofstream o(dir / u8path(folder + ".bin"), std::ios::binary | std::ios::trunc);
        o.write(reinterpret_cast<const char*>(bin.data()), std::streamsize(bin.size()));
        if (!o) { error = "can't write the model"; return false; }
    }
    {
        std::ofstream o(dir / u8path(folder + ".gltf"), std::ios::trunc);
        o << gl.dump(-1, ' ', false, nlohmann::json::error_handler_t::replace);
        if (!o) { error = "can't write the model"; return false; }
    }
    return true;
}

bool write_imported_car(const ImportedModel& m, const SpecFile& spec, int id, const std::string& custom_root,
                        const std::string& folder, std::string& error) {
    const fs::path dir = u8path(custom_root) / "cars" / u8path(folder);
    if (!write_car_model(m, u8str(dir), folder, spec.name, error)) return false;
    std::vector<std::string> names;
    for (const auto& im : m.meshes)
        if (std::find(names.begin(), names.end(), im.name) == names.end()) names.push_back(im.name);
    // car.json in the converter's tag layout. Piece names from the spec are matched to the model's in any case.
    std::map<std::string, std::string> real_name;
    for (const auto& n : names) real_name[lower(n)] = n;
    json parts = json::array();
    // AMEA ("either will do"): when a part needs two parts that swap with each other (handlebars or clip-ons, the
    // cylinder or the big bore kit), either one meets it; without the flag it could never go on (take-apart check).
    auto either_will_do = [&](const SpecPart& p) {
        std::vector<uint64_t> bits;
        for (int dep : p.attach)
            for (const auto& q : spec.parts)
                if (q.id == dep) { bits.push_back(q.mutex); break; }
        for (size_t i = 0; i < bits.size(); ++i)
            for (size_t k = i + 1; k < bits.size(); ++k)
                if (bits[i] & bits[k]) return true;
        return false;
    };
    for (const auto& p : spec.parts) {
        std::string mesh = real_name.count(lower(p.mesh)) ? real_name[lower(p.mesh)] : p.mesh;
        auto ids = [](const std::vector<int>& v) -> json {
            if (v.empty()) return {{"bytes", 0}};
            return {{"ints", v}, {"floats", std::vector<float>(v.size(), 0.0f)}};
        };
        json rec = json::array({{{"tag", tag::PD_ID}, {"value", p.id}}, {{"tag", tag::PD_NAME}, {"value", p.name}},
                                {{"tag", tag::PD_CUSTOM}, {"value", p.custom ? 1 : 0}}, {{"tag", tag::PD_REGION}, {"value", p.region}},
                                {{"tag", tag::PD_MESHNAME}, {"value", mesh}}, {{"tag", tag::PD_COSTMIN}, {"value", double(p.cost_min)}},
                                {{"tag", tag::PD_COSTMAX}, {"value", double(p.cost_max)}}, {{"tag", tag::PD_ATTACHDEP}, {"value", ids(p.attach)}},
                                {{"tag", tag::PD_REMOVEDEP}, {"value", ids(p.remove)}}, {{"tag", tag::PD_MUTEXCSET}, {"value", p.mutex}},
                                {{"tag", tag::PD_AMEA}, {"value", either_will_do(p) ? 1 : 0}}, {{"tag", tag::PD_VIC}, {"value", p.vic ? 1 : 0}},
                                {{"tag", tag::PD_SPECIAL}, {"value", p.special}}});
        int nb = 0;
        for (const auto& [parent, at] : m.bolts) {
            if (lower(parent) != lower(mesh) || nb >= 32) continue;
            ++nb;
            float f[3] = {at.x, at.y, at.z};
            int32_t bits[3];
            std::memcpy(bits, f, 12);
            rec.push_back({{"tag", tag::PD_BOLT}, {"value", {{"ints", {bits[0], bits[1], bits[2]}}, {"floats", {f[0], f[1], f[2]}}}}});
        }
        parts.push_back({{"record", rec}});
    }
    json car = {{"name", spec.name}, {"id", id}, {"min_skill", spec.min_skill}, {"sounds", json::object()},
                {"source", spec.model_file.empty() ? "import" : spec.model_file}, {"parts", parts}};
    if (!spec.engine.empty()) car["engine"] = spec.engine;
    if (!spec.kind.empty() && spec.kind != "car") car["kind"] = spec.kind;
    if (!spec.kind.empty() && spec.kind != "car" && spec.upright) car["upright"] = true;
    if (spec.extra.is_object())
        for (const auto& [k, v] : spec.extra.items())
            if (!car.contains(k)) car[k] = v;
    std::ofstream o(dir / "car.json", std::ios::trunc);
    o << car.dump(1, ' ', false, nlohmann::json::error_handler_t::replace);
    if (!o) { error = "can't write car.json"; return false; }
    o.close();
    return write_custom_index(custom_root, error);
}

std::vector<std::string> importable_files(const std::string& dir) {
    std::vector<std::string> out, models;
    std::set<std::string> named_by_spec;
    std::error_code ec;
    for (const auto& e : fs::recursive_directory_iterator(u8path(dir), ec)) {
        if (!e.is_regular_file(ec)) continue;
        const std::string ext = lower(u8str(e.path().extension()));
        const std::string p = u8str(e.path());
        if (ext == ".spec") {
            out.push_back(p);
            std::vector<uint8_t> b;
            SpecFile s;
            std::string err;
            if (read_file(p, b) && parse_spec(std::string(b.begin(), b.end()), s, err) && !s.model_file.empty())
                named_by_spec.insert(lower(u8str(e.path().parent_path() / u8path(s.model_file))));
        } else if (ext == ".3ds" || ext == ".gltf" || ext == ".glb" || ext == ".obj") {
            models.push_back(p);
        } else if (ext == ".ghshare") {  // C7: a vehicle another player shared (the Car Editor's share file)
            out.push_back(p);
        }
    }
    for (const auto& m : models)
        if (!named_by_spec.count(lower(m))) out.push_back(m);
    std::sort(out.begin(), out.end(), [](const std::string& a, const std::string& b) { return lower(a) < lower(b); });
    return out;
}

bool load_import(const std::string& path, ImportedModel& model, SpecFile& spec, std::string& error) {
    const std::string ext = lower(u8str(u8path(path).extension()));
    const std::string stem = u8str(u8path(path).stem());
    if (ext == ".spec") {
        std::vector<uint8_t> b;
        if (!read_file(path, b)) { error = "can't read " + path; return false; }
        if (!parse_spec(std::string(b.begin(), b.end()), spec, error)) return false;
        std::string model_path = find_beside(u8str(u8path(path).parent_path()), spec.model_file);
        if (model_path.empty()) { error = "the spec's model " + spec.model_file + " isn't beside it"; return false; }
        if (!import_3ds(model_path, model, error)) return false;
        if (spec.name.empty()) spec.name = stem;
        return true;
    }
    bool ok = ext == ".3ds" ? import_3ds(path, model, error) : (ext == ".gltf" || ext == ".glb") ? import_gltf(path, model, error)
            : ext == ".obj" ? import_obj(path, model, error) : (error = "can't import " + ext + " files", false);
    if (!ok) return false;
    fit_to_game(model);
    spec = spec_from_model(model, stem);
    if (spec.parts.empty()) { error = "the model has no pieces to make parts from"; return false; }
    return true;
}

}  // namespace gh
