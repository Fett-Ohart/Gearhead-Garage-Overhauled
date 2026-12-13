#include "paintlayers.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>

#include "cardef.h"
#include "u8path.h"

namespace gh {

namespace {
const char* kKindNames[] = {"spray", "parts", "band", "tank", "weather", "fill", "style", "stamp"};

nlohmann::json rgb_json(const Rgb& c) { return {c[0], c[1], c[2]}; }
Rgb rgb_of(const nlohmann::json& j, const Rgb& def) {
    if (!j.is_array() || j.size() != 3) return def;
    Rgb c = def;
    for (size_t k = 0; k < 3; ++k)
        if (j[k].is_number()) c[k] = std::clamp(j[k].get<float>(), 0.0f, 1.0f);
    return c;
}
}  // namespace

std::string PaintStep::label() const {
    std::string t;
    switch (kind) {
        case Kind::spray: t = "Spray"; break;
        case Kind::parts: t = node_colors.empty() ? "Part" : "Donor Panels"; break;
        case Kind::band: t = a > 0.5f ? "Roof" : "Lower"; break;
        case Kind::tank: t = i == 0 ? "Stripe" : i == 1 ? "Scallops" : "Tank Top"; break;
        case Kind::weather: t = "Aged Respray"; break;
        case Kind::fill: t = "Respray"; break;
        case Kind::style: t = PaintTex::style_name(PaintTex::Style(i)); break;
        case Kind::stamp: t = "Sticker"; break;
    }
    if (kind == Kind::parts && node_colors.empty() && nodes.size() > 1) t = "Parts";
    return t;
}

nlohmann::json PaintStep::to_json() const {
    nlohmann::json j = {{"kind", kKindNames[int(kind)]}, {"c1", rgb_json(c1)}};
    if (kind == Kind::style) { j["c2"] = rgb_json(c2); j["c3"] = rgb_json(c3); }
    if (!dabs.empty()) {
        j["dabs"] = nlohmann::json::array();
        for (const auto& d : dabs) j["dabs"].push_back({d[0], d[1], d[2]});
    }
    if (!nodes.empty()) j["nodes"] = nodes;
    if (!node_colors.empty()) {
        j["node_colors"] = nlohmann::json::array();
        for (const auto& c : node_colors) j["node_colors"].push_back(rgb_json(c));
    }
    if (a != 0) j["a"] = a;
    if (b != 0) j["b"] = b;
    if (i != 0) j["i"] = i;
    if (seed) j["seed"] = seed;
    if (has_centre) j["centre_z"] = centre_z;
    if (has_line) j["line_y"] = line_y;
    if (kind == Kind::stamp) {
        j["u"] = u; j["v"] = v; j["scale"] = scale; j["turns"] = turns;
        j["flip_h"] = flip_h; j["flip_v"] = flip_v; j["tinted"] = tinted;
        if (!mask_node.empty()) j["mask_node"] = mask_node;
    }
    if (!taped.empty()) j["taped"] = taped;
    if (finish > -2) j["finish"] = finish;
    return j;
}

PaintStep PaintStep::from_json(const nlohmann::json& j) {
    PaintStep s;
    if (!j.is_object()) return s;
    const std::string k = j.value("kind", std::string("spray"));
    for (int n = 0; n < 8; ++n) if (k == kKindNames[n]) s.kind = Kind(n);
    s.c1 = rgb_of(j.value("c1", nlohmann::json()), s.c1);
    s.c2 = rgb_of(j.value("c2", nlohmann::json()), s.c2);
    s.c3 = rgb_of(j.value("c3", nlohmann::json()), s.c3);
    if (j.contains("dabs") && j["dabs"].is_array())
        for (const auto& d : j["dabs"])
            if (d.is_array() && d.size() == 3 && d[0].is_number() && d[1].is_number() && d[2].is_number())
                s.dabs.push_back({d[0].get<float>(), d[1].get<float>(), std::clamp(d[2].get<float>(), 0.5f, 64.0f)});
    if (j.contains("nodes") && j["nodes"].is_array())
        for (const auto& n : j["nodes"]) if (n.is_string()) s.nodes.push_back(n.get<std::string>());
    if (j.contains("node_colors") && j["node_colors"].is_array())
        for (const auto& c : j["node_colors"]) s.node_colors.push_back(rgb_of(c, s.c1));
    if (!s.node_colors.empty() && s.node_colors.size() != s.nodes.size()) s.node_colors.clear();
    auto num = [&](const char* key, float def) { return j.contains(key) && j[key].is_number() ? j[key].get<float>() : def; };
    s.a = num("a", 0); s.b = num("b", 0);
    s.i = int(num("i", 0));
    s.seed = j.contains("seed") && j["seed"].is_number_unsigned() ? j["seed"].get<uint32_t>() : 0;
    if (j.contains("centre_z")) { s.has_centre = true; s.centre_z = num("centre_z", 0); }
    if (j.contains("line_y")) { s.has_line = true; s.line_y = num("line_y", 0); }
    s.u = num("u", 0); s.v = num("v", 0); s.scale = std::clamp(num("scale", 1), 0.05f, 16.0f);
    s.turns = int(num("turns", 0));
    s.flip_h = j.value("flip_h", false); s.flip_v = j.value("flip_v", false); s.tinted = j.value("tinted", false);
    s.mask_node = j.value("mask_node", std::string());
    if (j.contains("taped") && j["taped"].is_array())
        for (const auto& n : j["taped"]) if (n.is_string()) s.taped.push_back(n.get<std::string>());
    s.finish = std::clamp(int(num("finish", -2)), -2, 13);
    return s;
}

void PaintLayers::apply(PaintTex& t, const PaintStep& s, const PaintReplay& r) {
    if (!r.model) return;
    const Model& m = *r.model;
    const Image before = s.taped.empty() ? Image{} : t.img;
    FinishMap* fin = s.finish > -2 || s.kind == PaintStep::Kind::fill || s.kind == PaintStep::Kind::weather ? r.fin : nullptr;
    const Image fin_before = fin && !s.taped.empty() ? fin->img : Image{};
    switch (s.kind) {
        case PaintStep::Kind::spray:
            for (const auto& d : s.dabs) {
                t.spray(d[0], d[1], d[2], s.c1);
                if (fin) fin->spray(d[0], d[1], d[2], s.finish);
            }
            break;
        case PaintStep::Kind::parts:
            for (size_t k = 0; k < s.nodes.size(); ++k) {
                const Rgb c = k < s.node_colors.size() ? s.node_colors[k] : s.c1;
                for (const auto& dp : m.parts)
                    if (dp.paint && dp.node == s.nodes[k]) {
                        t.fill_part(m, dp, c);
                        if (fin) fin->fill_part(m, dp, s.finish);
                    }
            }
            break;
        case PaintStep::Kind::band: t.fill_band(m, s.c1, s.a, s.b); break;
        case PaintStep::Kind::tank: t.fill_tank(m, s.c1, PaintTex::TankStyle(std::clamp(s.i, 0, 2))); break;
        case PaintStep::Kind::weather: t.weather(m, s.c1, s.a, s.seed); if (fin) fin->clear(); break;
        case PaintStep::Kind::fill: t.fill(s.c1); if (fin) fin->clear(); break;
        case PaintStep::Kind::style: {
            PaintTex::StyleGuide g;
            if (r.def) { g.zones = &r.def->paint_zones; g.roof = &r.def->roof; }
            g.has_centre = s.has_centre; g.centre_z = s.centre_z;
            g.has_line = s.has_line; g.line_y = s.line_y;
            if (s.i >= 0 && s.i < int(PaintTex::Style::count)) t.style(m, PaintTex::Style(s.i), s.c1, s.c2, s.c3, g);
            break;
        }
        case PaintStep::Kind::stamp: {
            const auto img = r.decal ? r.decal(s.i) : std::nullopt;
            if (!img) break;
            const std::vector<uint8_t> mask = s.mask_node.empty() ? std::vector<uint8_t>() : t.part_mask(m, s.mask_node);
            t.stamp(s.u, s.v, *img, s.scale, s.turns, s.flip_h, s.flip_v, s.tinted ? &s.c1 : nullptr, s.mask_node.empty() ? nullptr : &mask);
            break;
        }
    }
    if (!s.taped.empty()) t.keep_taped(before, m, s.taped);
    if (fin && !s.taped.empty()) fin->keep_taped(fin_before, m, s.taped);
}

void PaintLayers::push(const PaintStep& s, const PaintReplay& r) {
    if (!active()) return;
    steps.push_back(s);
    while (steps.size() > kMaxSteps) {  // the oldest step goes into the base
        PaintTex t;
        t.img = base;
        FinishMap f;
        f.img = base_fin;
        PaintReplay r2 = r;
        r2.fin = &f;
        apply(t, steps.front(), r2);
        base = t.img;
        base_fin = f.empty() ? Image{} : f.img;
        steps.erase(steps.begin());
    }
}

bool PaintLayers::extend(const std::array<float, 3>& dab, const Rgb& c) {
    if (!active() || steps.empty() || steps.back().kind != PaintStep::Kind::spray || steps.back().c1 != c) return false;
    steps.back().dabs.push_back(dab);
    return true;
}

void PaintLayers::replay(PaintTex& t, const PaintReplay& r) const {
    if (!active()) return;
    t.img = base;
    if (r.fin) r.fin->img = base_fin;
    for (const auto& s : steps) apply(t, s, r);
    if (r.fin && r.fin->empty()) r.fin->clear();
}

bool PaintLayers::undo(PaintTex& t, const PaintReplay& r) {
    if (!active() || steps.empty()) return false;
    steps.pop_back();
    replay(t, r);
    return true;
}

bool PaintLayers::remove(size_t k, PaintTex& t, const PaintReplay& r) {
    if (!active() || k >= steps.size()) return false;
    steps.erase(steps.begin() + long(k));
    replay(t, r);
    return true;
}

bool PaintLayers::recolor(size_t k, const Rgb& c, PaintTex& t, const PaintReplay& r) {
    if (!active() || k >= steps.size() || !steps[k].recolorable()) return false;
    if (steps[k].kind == PaintStep::Kind::style) steps[k].c2 = c;
    else steps[k].c1 = c;
    steps[k].node_colors.clear();
    replay(t, r);
    return true;
}

nlohmann::json PaintLayers::steps_json() const {
    nlohmann::json j = {{"version", 1}, {"steps", nlohmann::json::array()}};
    for (const auto& s : steps) j["steps"].push_back(s.to_json());
    return j;
}

bool PaintLayers::load_steps(const nlohmann::json& j) {
    steps.clear();
    if (!j.is_object() || !j.contains("steps") || !j["steps"].is_array()) return false;
    for (const auto& s : j["steps"]) {
        steps.push_back(PaintStep::from_json(s));
        if (steps.size() >= kMaxSteps) break;
    }
    return true;
}

bool PaintLayers::save(const std::string& png_path) const {
    std::error_code ec;
    const auto base_path = u8path(png_path + ".base.png"), steps_path = u8path(png_path + ".steps.json");
    if (!active()) {
        std::filesystem::remove(base_path, ec);
        std::filesystem::remove(steps_path, ec);
        std::filesystem::remove(u8path(png_path + ".base.finish.png"), ec);
        return true;
    }
    FinishMap bf;
    bf.img = base_fin;
    bf.save(png_path + ".base.finish.png");
    PaintTex bt;
    bt.img = base;
    if (!bt.save(png_path + ".base.png")) return false;
    std::ofstream f(steps_path, std::ios::binary);
    f << steps_json().dump();
    return bool(f);
}

bool PaintLayers::load(const std::string& png_path, int size) {
    clear();
    PaintTex bt;
    if (!bt.load(png_path + ".base.png") || bt.img.width != size) return false;
    std::ifstream f(u8path(png_path + ".steps.json"), std::ios::binary);
    if (!f) return false;
    const nlohmann::json j = nlohmann::json::parse(f, nullptr, false);
    if (j.is_discarded() || !load_steps(j)) return false;
    base = bt.img;
    FinishMap bf;
    bf.load(png_path + ".base.finish.png");
    base_fin = bf.img;
    return true;
}

}  // namespace gh
