#include "editor.h"

#include "autoparts.h"

#include "autocar.h"

#include "import.h"
#include "modeler.h"
#include "kinds.h"

#include <algorithm>
#include <functional>
#include <cctype>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>

#include "draw2d.h"
#include "font.h"
#include "tags.h"
#include "u8path.h"

namespace gh {

namespace fs = std::filesystem;

namespace {
// The sign-in screen's colors: white page, blue rules, dark ink.
// (New Design: warmer paper and brass, editor_warm_look)
SDL_Color kPage{242, 244, 252, 255}, kWhite{255, 255, 255, 255}, kBlue{92, 104, 200, 255},
    kHeader{214, 220, 246, 255}, kPick{196, 206, 246, 255}, kInk{24, 24, 32, 255}, kAddon{226, 244, 226, 255};

SDL_FRect fr(const SDL_Rect& r) { return {float(r.x), float(r.y), float(r.w), float(r.h)}; }

nlohmann::json id_list_json(const std::vector<int>& ids) {
    if (ids.empty()) return {{"bytes", 0}};  // how the converter writes an empty list
    return {{"ints", ids}, {"floats", std::vector<float>(ids.size(), 0.0f)}};
}

std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string money(float v) { return "$" + std::to_string(int(std::lround(v))); }
}  // namespace

void editor_warm_look(bool on) {
    kPage = on ? SDL_Color{222, 210, 182, 255} : SDL_Color{242, 244, 252, 255};
    kWhite = on ? SDL_Color{250, 244, 228, 255} : SDL_Color{255, 255, 255, 255};
    kBlue = on ? SDL_Color{150, 112, 48, 255} : SDL_Color{92, 104, 200, 255};
    kHeader = on ? SDL_Color{236, 214, 160, 255} : SDL_Color{214, 220, 246, 255};
    kPick = on ? SDL_Color{246, 206, 110, 255} : SDL_Color{196, 206, 246, 255};
    kInk = on ? SDL_Color{42, 33, 24, 255} : SDL_Color{24, 24, 32, 255};
    kAddon = on ? SDL_Color{222, 236, 200, 255} : SDL_Color{226, 244, 226, 255};
}

const char* region_name(Region r) {
    switch (r) {
        case Region::engine: return "Engine";
        case Region::body: return "Body";
        case Region::running_gear: return "Running Gear";
    }
    return "?";
}

int free_custom_id(const std::vector<EditorCar>& cars) {
    std::set<int> used;
    for (const auto& c : cars) used.insert(c.id);
    int id = 1000;
    while (used.count(id)) ++id;
    return id;
}

std::string custom_folder_name(const std::string& name, const std::vector<std::string>& taken) {
    std::string base;
    for (char ch : name) {
        unsigned char c = static_cast<unsigned char>(ch);
        if (std::isalnum(c) && c < 128) base += char(std::tolower(c));
        else if (!base.empty() && base.back() != '_') base += '_';
    }
    while (!base.empty() && base.back() == '_') base.pop_back();
    if (base.size() > 24) base.resize(24);
    if (base.empty()) base = "car";
    std::set<std::string> t;
    for (const auto& s : taken) t.insert(lower(s));
    std::string out = base;
    for (int n = 2; t.count(out); ++n) out = base + "_" + std::to_string(n);
    return out;
}

bool write_custom_index(const std::string& custom_root, std::string& error) {
    std::error_code ec;
    const fs::path root = u8path(custom_root);
    nlohmann::json index = nlohmann::json::array();
    std::vector<std::pair<std::string, nlohmann::json>> rows;
    for (const auto& e : fs::directory_iterator(root / "cars", ec)) {
        if (!e.is_directory(ec)) continue;
        std::ifstream f(e.path() / "car.json");
        if (!f) continue;
        nlohmann::json j = nlohmann::json::parse(f, nullptr, false);
        if (!j.is_object()) continue;
        const std::string folder = u8str(e.path().filename());
        rows.push_back({lower(j.value("name", folder)),
                        {{"folder", folder}, {"name", j.value("name", folder)}, {"id", j.value("id", -1)},
                         {"min_skill", j.value("min_skill", 0)}}});
        if (const std::string k = j.value("kind", std::string()); !k.empty() && k != "car") rows.back().second["kind"] = k;
        for (const char* key : {"year", "often", "tags", "class", "unlock", "months", "owner_roles", "surprise_owner"})  // vehicle settings (C5, C11) the lists need
            if (j.contains(key)) rows.back().second[key] = j[key];
    }
    std::sort(rows.begin(), rows.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    for (auto& r : rows) index.push_back(std::move(r.second));
    fs::create_directories(root / "cars", ec);
    {
        std::ofstream o(root / "cars" / "index.json", std::ios::trunc);
        if (!o) { error = "can't write " + u8str(root / "cars" / "index.json"); return false; }
        o << index.dump(1);
    }
    // MANIFEST.txt makes the folder open as an asset pack. The checksum column isn't checked, so it is left 0.
    std::vector<std::string> files;
    for (auto it = fs::recursive_directory_iterator(root, ec); !ec && it != fs::recursive_directory_iterator(); it.increment(ec))
        if (it->is_regular_file(ec)) {
            std::string rel = u8str(it->path().lexically_relative(root));
            std::replace(rel.begin(), rel.end(), '\\', '/');
            if (rel != "MANIFEST.txt") files.push_back(rel);
        }
    std::sort(files.begin(), files.end());
    std::ofstream m(root / "MANIFEST.txt", std::ios::trunc);
    if (!m) { error = "can't write " + u8str(root / "MANIFEST.txt"); return false; }
    for (const auto& f : files) m << std::string(64, '0') << "  " << f << "\n";
    return bool(m);
}

void CarEditor::refresh(const AssetPack& official, const AssetPack& custom) {
    cars_.clear();
    for (const auto& c : list_cars(official)) cars_.push_back({c.folder, c.name, c.id, false});
    if (custom.manifest_size() > 0)
        for (const auto& c : list_cars(custom)) cars_.push_back({c.folder, c.name, c.id, true});
    std::stable_sort(cars_.begin(), cars_.end(), [](const EditorCar& a, const EditorCar& b) {
        if (a.custom != b.custom) return !a.custom;  // official cars first, then yours
        return lower(a.name) < lower(b.name);
    });
    picker_scroll = std::clamp(picker_scroll, 0, std::max(0, picker_count() - picker_rows()));
}

bool CarEditor::open(const AssetPack& from, const EditorCar& car, std::string& error) {
    auto j = from.load_json("cars/" + car.folder + "/car.json");
    CarDef d;
    if (!j || !load_cardef(from, car.folder, d, error, false)) {  // as car.json has it (no parts kit)
        if (error.empty()) error = "can't read cars/" + car.folder + "/car.json";
        return false;
    }
    doc_ = std::move(*j);
    plain_doc_ = doc_;
    def_ = std::move(d);
    car_ = car;
    has_car_ = true;
    // Enhanced: an official car's add-on parts. The shipped kit first, then the player's overlay (kit.h, the same
    // merge the game does, removed parts kept to show and restore).
    addons_ = !car.custom && parts_kit();
    base_def_ = CarDef{};
    opened_def_ = CarDef{};
    opened_removed_.clear();
    base_ = Model{};
    if (addons_) {
        CarDef m;
        std::string err;
        cardef_from_json(doc_, car.folder, m, err);
        KitDoc kit;
        if (load_shipped_kit(from, car.folder, kit)) merge_kit(m, kit);
        base_def_ = m;
        if (const AssetPack* user = overlay_pack(); user && takes_overlay(from, *user)) {
            KitDoc ov;
            if (load_overlay(*user, car.folder, ov)) {
                merge_overlay(m, ov, true);
                for (int id : ov.removed)
                    if (const PartDef* p = m.part(id); p && p->kit && !ov.part(id)) opened_removed_.insert(id);
            }
        }
        add_auto_parts(from, m);  // the stance kits, tire types and big rims the game adds (autoparts.h)
        opened_def_ = m;
        // the document: car.json's records with the official parts' rules as merged, then the add-ons as records
        auto set_field = [](nlohmann::json& e, int t, const nlohmann::json& v) {
            for (auto& f : e["record"])
                if (f.is_object() && f.value("tag", -1) == t) { f["value"] = v; return; }
            e["record"].push_back({{"tag", t}, {"value", v}});
        };
        CarDef plain;
        cardef_from_json(doc_, car.folder, plain, err);
        for (auto& e : doc_["parts"]) {
            if (!e.is_object() || !e.contains("record") || !e["record"].is_array()) continue;
            int id = -1;
            for (const auto& f : e["record"])
                if (f.is_object() && f.value("tag", 0) == tag::PD_ID && f.contains("value") && f["value"].is_number_integer())
                    id = f["value"].get<int>();
            const PartDef *now = m.part(id), *was = plain.part(id);
            if (!now || !was || now->kit) continue;
            if (now->mutex != was->mutex) set_field(e, tag::PD_MUTEXCSET, now->mutex);
            if (now->remove_dep != was->remove_dep) set_field(e, tag::PD_REMOVEDEP, id_list_json(now->remove_dep));
            if (now->amea != was->amea) set_field(e, tag::PD_AMEA, now->amea ? 1 : 0);
        }
        for (const auto& p : m.parts)
            if (p.kit) {
                nlohmann::json e = {{"record", part_record(p)}};
                if (!p.stands_for.empty()) e["stands_for"] = p.stands_for;
                if (!p.about.empty()) e["about"] = p.about;
                if (!p.unlock.empty()) e["unlock"] = p.unlock;
                if (p.store_size > 0) e["store_size"] = p.store_size;
                if (p.has_perf) e["perf"] = {{"hp", p.perf_hp}, {"handling", p.perf_handling}, {"looks", p.perf_looks}};
                if (p.sizes) e["sizes"] = true;  // tire sizes, stance kits, whitewall styles (stance.h)
                if (!p.stance_step.empty()) e["stance_step"] = p.stance_step;
                if (!p.stripe.empty()) e["stripe"] = p.stripe;
                if (!p.lib.empty()) e["lib"] = p.lib;
                doc_["parts"].push_back(std::move(e));
            }
        doc_["_addons"] = {{"removed", opened_removed_}, {"place", nlohmann::json::object()},
                           {"copies", nlohmann::json::object()}};
    }
    selected = -1;
    scroll = 0;
    status.clear();
    undo_.clear();
    dirty_ = false;
    field_ = Field::none;
    rel_mode = Relation::none;
    bolt_mode = false;
    place_mode = false;
    held_bolt = -1;
    reparse();
    ++version_;
    return true;
}

// ---- changes ----

void CarEditor::reparse() {
    doc_index_.clear();
    const auto& parts = doc_["parts"];
    for (size_t k = 0; k < parts.size(); ++k) {
        int id = -1;
        if (parts[k].contains("record"))
            for (const auto& f : parts[k]["record"])
                if (f.value("tag", 0) == tag::PD_ID && f["value"].is_number_integer()) id = f["value"].get<int>();
        if (id >= 0) doc_index_.push_back(k);
    }
    std::string err;
    CarDef d;
    if (cardef_from_json(doc_, car_.folder, d, err)) def_ = std::move(d);
    for (auto& p : def_.parts) p.kit = addons_ && kit_part_id(p.id);  // stands_for: read by cardef_from_json
    if (selected >= int(def_.parts.size())) selected = -1;
    if (selected < 0 || !is_addon(selected)) place_mode = false;
    held_bolt = -1;
}

void CarEditor::begin_edit() {
    undo_.push_back(doc_);
    if (undo_.size() > 200) undo_.erase(undo_.begin());
}

bool CarEditor::undo() {
    if (undo_.empty() || !(editable() || addons())) return false;
    doc_ = std::move(undo_.back());
    undo_.pop_back();
    reparse();
    dirty_ = true;
    ++version_;
    status = "Undone.";
    return true;
}

void CarEditor::set_record(int part, int tag_id, const nlohmann::json& v) {
    if (part < 0 || part >= int(doc_index_.size())) return;
    auto& rec = doc_["parts"][doc_index_[size_t(part)]]["record"];
    for (auto& f : rec)
        if (f.value("tag", 0) == tag_id) { f["value"] = v; return; }
    rec.push_back({{"tag", tag_id}, {"value", v}});
}

namespace {
nlohmann::json bolt_json(const std::array<float, 3>& at) {
    // Like the converter: the floats, and the same bits as ints (the original stores raw 4-byte values).
    nlohmann::json ints = nlohmann::json::array(), floats = nlohmann::json::array();
    for (float v : at) {
        int32_t bits = 0;
        std::memcpy(&bits, &v, 4);
        ints.push_back(bits);
        floats.push_back(double(v));
    }
    return {{"ints", ints}, {"floats", floats}};
}
}  // namespace

#define GH_EDIT_GUARD(part) if (!can_edit(part)) return
#define GH_EDIT_DONE reparse(); dirty_ = true; ++version_

void CarEditor::set_car_name(const std::string& name) {
    if (!editable() || name.empty() || name == def_.name) return;
    begin_edit();
    doc_["name"] = name;
    GH_EDIT_DONE;
}

void CarEditor::set_vehicle_field(const std::string& key, const nlohmann::json& v) {
    if (!editable()) return;
    const bool has = doc_.contains(key);
    if (v.is_null() ? !has : has && doc_[key] == v) return;
    begin_edit();
    if (v.is_null()) doc_.erase(key);
    else doc_[key] = v;
    GH_EDIT_DONE;
}

void CarEditor::set_min_skill(int skill) {
    skill = std::clamp(skill, 0, 4);
    if (!editable() || skill == def_.min_skill) return;
    begin_edit();
    doc_["min_skill"] = skill;
    GH_EDIT_DONE;
}

void CarEditor::set_part_name(int part, const std::string& name) {
    GH_EDIT_GUARD(part);
    if (name.empty() || name == def_.parts[size_t(part)].name) return;
    begin_edit();
    set_record(part, tag::PD_NAME, name);
    GH_EDIT_DONE;
}

void CarEditor::set_region(int part, Region r) {
    GH_EDIT_GUARD(part);
    if (def_.parts[size_t(part)].region == r) return;
    begin_edit();
    set_record(part, tag::PD_REGION, int(r));
    GH_EDIT_DONE;
}

void CarEditor::set_cost(int part, float lo, float hi) {
    GH_EDIT_GUARD(part);
    lo = std::clamp(lo, 0.0f, 999999.0f);
    hi = std::clamp(hi, lo, 999999.0f);
    const PartDef& p = def_.parts[size_t(part)];
    if (p.cost_min == lo && p.cost_max == hi) return;
    begin_edit();
    set_record(part, tag::PD_COSTMIN, double(lo));
    set_record(part, tag::PD_COSTMAX, double(hi));
    GH_EDIT_DONE;
}

void CarEditor::set_special(int part, int special) {
    GH_EDIT_GUARD(part);
    special = std::clamp(special, 0, 4);
    if (def_.parts[size_t(part)].special == special) return;
    begin_edit();
    set_record(part, tag::PD_SPECIAL, special);
    GH_EDIT_DONE;
}

void CarEditor::set_custom(int part, bool aftermarket) {
    GH_EDIT_GUARD(part);
    if (def_.parts[size_t(part)].custom == aftermarket) return;
    begin_edit();
    set_record(part, tag::PD_CUSTOM, aftermarket ? 1 : 0);
    GH_EDIT_DONE;
}

bool CarEditor::add_bolt(int part, const std::array<float, 3>& at) {
    if (!can_edit(part)) return false;
    if (def_.parts[size_t(part)].bolts.size() >= 32) { status = "A part can have 32 bolts at most."; return false; }
    begin_edit();
    doc_["parts"][doc_index_[size_t(part)]]["record"].push_back({{"tag", tag::PD_BOLT}, {"value", bolt_json(at)}});
    GH_EDIT_DONE;
    return true;
}

namespace {
bool mesh_box(const Model& m, const std::string& node, Vec3& lo, Vec3& hi);
}

int CarEditor::partner_part(int part) const {
    if (part < 0 || part >= int(def_.parts.size())) return -1;
    std::vector<std::string> words;
    std::string w;
    for (char c : def_.parts[size_t(part)].name + " ") {
        if (c == ' ') { if (!w.empty()) words.push_back(w); w.clear(); }
        else w += c;
    }
    bool swapped = false;
    for (auto& x : words) {
        const std::string l = lower(x);
        if (l == "left") { x = x[0] == 'L' ? "Right" : "right"; swapped = true; }
        else if (l == "right") { x = x[0] == 'R' ? "Left" : "left"; swapped = true; }
        else if (x == "L") { x = "R"; swapped = true; }
        else if (x == "R") { x = "L"; swapped = true; }
        else if (l == "lh") { x = "RH"; swapped = true; }
        else if (l == "rh") { x = "LH"; swapped = true; }
    }
    if (!swapped) return -1;
    std::string other;
    for (const auto& x : words) other += (other.empty() ? "" : " ") + x;
    for (size_t i = 0; i < def_.parts.size(); ++i)
        if (int(i) != part && lower(def_.parts[i].name) == lower(other)) return int(i);
    return -1;
}

bool CarEditor::bolt_tool(int part, const std::string& tool, int n) {
    if (!can_edit(part)) { status = "This part can't be changed here."; return false; }
    const PartDef& pd = def_.parts[size_t(part)];
    const std::string pname = pd.name;  // def_ is read again after the change
    std::vector<std::array<float, 3>> bolts = pd.bolts;
    auto near = [&](const std::array<float, 3>& a) {
        for (const auto& b : bolts)
            if (std::abs(a[0] - b[0]) + std::abs(a[1] - b[1]) + std::abs(a[2] - b[2]) < 1.0f) return true;
        return false;
    };
    Vec3 lo, hi;
    const bool boxed = mesh_box(base_, source_mesh(pd.mesh), lo, hi);
    if (tool == "mirror") {
        for (const auto& b : pd.bolts) {
            const std::array<float, 3> m{b[0], b[1], -b[2]};
            if (!near(m)) bolts.push_back(m);
        }
        if (bolts.size() == pd.bolts.size()) { status = "Every bolt already has its other side."; return false; }
    } else if (tool == "other") {
        const int o = partner_part(part);
        if (o < 0 || def_.parts[size_t(o)].bolts.empty()) { status = "No matching part on the other side with bolts."; return false; }
        bolts.clear();
        for (const auto& b : def_.parts[size_t(o)].bolts) bolts.push_back({b[0], b[1], -b[2]});
    } else if (tool == "ring" || tool == "suggest") {
        if (!boxed) { status = "Can't find this part's shape."; return false; }
        const int region = pd.region == Region::engine ? 1 : pd.region == Region::body ? 2 : 3;
        bolts.clear();
        for (const Vec3& v : suggest_bolts(std::clamp(n, 1, 32), lo, hi, base_.min, base_.max, region, tool == "ring"))
            bolts.push_back({v.x, v.y, v.z});
    } else if (tool == "clear") {
        bolts.clear();
    } else {
        return false;
    }
    if (bolts.size() > 32) bolts.resize(32);
    begin_edit();
    auto& rec = doc_["parts"][doc_index_[size_t(part)]]["record"];
    nlohmann::json kept = nlohmann::json::array();
    for (const auto& f : rec) if (f.value("tag", 0) != tag::PD_BOLT) kept.push_back(f);
    for (const auto& b : bolts) kept.push_back({{"tag", tag::PD_BOLT}, {"value", bolt_json(b)}});
    rec = std::move(kept);
    GH_EDIT_DONE;
    status = std::to_string(bolts.size()) + " bolts on " + pname + ".";
    return true;
}

void CarEditor::remove_bolt(int part, int bolt) {
    GH_EDIT_GUARD(part);
    auto& rec = doc_["parts"][doc_index_[size_t(part)]]["record"];
    int n = 0;
    for (size_t k = 0; k < rec.size(); ++k) {
        if (rec[k].value("tag", 0) != tag::PD_BOLT) continue;
        if (n++ == bolt) {
            begin_edit();
            // begin_edit copied doc_, so find the record again in the live document
            auto& live = doc_["parts"][doc_index_[size_t(part)]]["record"];
            live.erase(live.begin() + std::ptrdiff_t(k));
            GH_EDIT_DONE;
            return;
        }
    }
}

bool CarEditor::related(int part, Relation rel, int other) const {
    if (part < 0 || other < 0 || part >= int(def_.parts.size()) || other >= int(def_.parts.size()) || part == other) return false;
    const PartDef& a = def_.parts[size_t(part)];
    const PartDef& b = def_.parts[size_t(other)];
    switch (rel) {
        case Relation::needs_first: return std::find(a.attach_dep.begin(), a.attach_dep.end(), b.id) != a.attach_dep.end();
        case Relation::off_first: return std::find(a.remove_dep.begin(), a.remove_dep.end(), b.id) != a.remove_dep.end();
        case Relation::swaps_with: return (a.mutex & b.mutex) != 0;
        case Relation::none: break;
    }
    return false;
}

void CarEditor::toggle(int part, Relation rel, int other) {
    GH_EDIT_GUARD(part);
    if (other < 0 || other >= int(def_.parts.size()) || other == part || rel == Relation::none) return;
    if (is_removed(other)) { status = def_.parts[size_t(other)].name + " is taken out. Restore it first."; return; }
    const PartDef& a = def_.parts[size_t(part)];
    const PartDef& b = def_.parts[size_t(other)];
    const bool on = related(part, rel, other);
    if (!on && (rel == Relation::needs_first || rel == Relation::off_first)) {
        // Refuse a loop (A needs B first while B, maybe through others, needs A first): neither part could ever go
        // on (or come off) and the car could never be finished.
        std::map<int, const PartDef*> by_id;
        for (const auto& q : def_.parts) by_id[q.id] = &q;
        std::set<int> seen;
        std::vector<int> todo{b.id};
        while (!todo.empty()) {
            const int id = todo.back();
            todo.pop_back();
            if (id == a.id) {
                status = b.name + " already waits on " + a.name + ", so this would make a loop.";
                return;
            }
            if (!seen.insert(id).second) continue;
            if (auto it = by_id.find(id); it != by_id.end())
                for (int n : rel == Relation::needs_first ? it->second->attach_dep : it->second->remove_dep) todo.push_back(n);
        }
    }
    begin_edit();
    if (rel == Relation::needs_first || rel == Relation::off_first) {
        std::vector<int> ids = rel == Relation::needs_first ? a.attach_dep : a.remove_dep;
        if (on) std::erase(ids, b.id);
        else ids.push_back(b.id);
        set_record(part, rel == Relation::needs_first ? tag::PD_ATTACHDEP : tag::PD_REMOVEDEP, id_list_json(ids));
    } else {
        // Swap groups (PD_MUTEXCSET): parts sharing a bit replace each other. Joining: the other part takes
        // this part's group (a new group if it has none); leaving: the other part drops this part's groups.
        uint64_t am = a.mutex, bm = b.mutex;
        // An upgrade joining a stock part (or the other way round): two stock parts must never share a group, or
        // the game leaves one of them off a stock car. So when an upgrade swaps with several stock parts, each stock
        // part gets a group of its own and the upgrade takes all of them.
        if (!on && a.custom != b.custom) {
            const bool a_up = a.custom;
            const PartDef& up = a_up ? a : b;
            const PartDef& stock = a_up ? b : a;
            uint64_t other_stock = 0, used = 0;  // groups held by the other stock parts, and by any part
            for (const auto& q : def_.parts) {
                used |= q.mutex;
                if (!q.custom && &q != &stock) other_stock |= q.mutex;
            }
            uint64_t bit = 0;
            for (uint64_t m : {stock.mutex & ~other_stock, up.mutex & ~other_stock})
                if (m) { bit = m & (~m + 1); break; }
            if (!bit)
                for (int k = 0; k < 64; ++k)
                    if (!(used & (uint64_t(1) << k))) { bit = uint64_t(1) << k; break; }
            if (!bit) { undo_.pop_back(); status = "No free swap groups left on this car."; return; }
            const bool own = (up.mutex & other_stock) != 0;  // the upgrade already swaps with another stock part
            set_record(a_up ? part : other, tag::PD_MUTEXCSET, up.mutex | bit);
            set_record(a_up ? other : part, tag::PD_MUTEXCSET, stock.mutex | bit);
            if (own) status = stock.name + " gets its own swap group, so it never swaps with the other stock parts.";
            GH_EDIT_DONE;
            return;
        }
        if (on) {
            bm &= ~am;
        } else {
            if (am == 0) {
                uint64_t used = 0;
                for (const auto& p : def_.parts) used |= p.mutex;
                for (int bit = 0; bit < 64; ++bit)
                    if (!(used & (uint64_t(1) << bit))) { am = uint64_t(1) << bit; break; }
                if (am == 0) { undo_.pop_back(); status = "No free swap groups left on this car."; return; }
                set_record(part, tag::PD_MUTEXCSET, am);
            }
            bm |= am & (~am + 1);  // the lowest of this part's groups
        }
        set_record(other, tag::PD_MUTEXCSET, bm);
    }
    GH_EDIT_DONE;
}

bool CarEditor::save(const std::string& custom_root, std::string& error) {
    if (!editable()) { error = "official cars can't be changed"; return false; }
    commit_typing();
    const fs::path file = u8path(custom_root) / "cars" / u8path(car_.folder) / "car.json";
    const fs::path tmp = u8path(u8str(file) + ".tmp");
    {
        std::ofstream o(tmp, std::ios::trunc);
        if (!o) { error = "can't write " + u8str(tmp); return false; }
        o << doc_.dump(1);
        if (!o) { error = "can't write " + u8str(tmp); return false; }
    }
    std::error_code ec;
    fs::rename(tmp, file, ec);
    if (ec) { error = "can't save " + u8str(file) + ": " + ec.message(); return false; }
    if (!write_custom_index(custom_root, error)) return false;
    for (auto& c : cars_)
        if (c.custom && c.folder == car_.folder) c.name = def_.name;
    car_.name = def_.name;
    dirty_ = false;
    return true;
}

// ---- add-on parts of an official car ----

bool PartPlace::identity() const {
    for (int k = 0; k < 3; ++k)
        if (move[k] != 0 || turn[k] != 0 || size[k] != 1) return false;
    return true;
}

namespace {
constexpr float kDeg = 3.14159265358979f / 180.0f;
Mat4 scale_m(Vec3 s) {
    Mat4 r;
    r.at(0, 0) = s.x; r.at(1, 1) = s.y; r.at(2, 2) = s.z;
    return r;
}
Mat4 turn_m(const std::array<float, 3>& t, float sign) {  // z first, then y, then x (sign -1: the way back)
    const Mat4 x = rotate({1, 0, 0}, sign * t[0] * kDeg), y = rotate({0, 1, 0}, sign * t[1] * kDeg),
               z = rotate({0, 0, 1}, sign * t[2] * kDeg);
    return sign > 0 ? x * y * z : z * y * x;
}
}  // namespace

Mat4 PartPlace::matrix(Vec3 pivot) const {
    return translate(pivot + Vec3{move[0], move[1], move[2]}) * turn_m(turn, 1) * scale_m({size[0], size[1], size[2]}) *
           translate(pivot * -1.0f);
}

Mat4 PartPlace::inverse(Vec3 pivot) const {
    auto inv = [](float v) { return std::fabs(v) > 1e-6f ? 1.0f / v : 1.0f; };
    return translate(pivot) * scale_m({inv(size[0]), inv(size[1]), inv(size[2])}) * turn_m(turn, -1) *
           translate((pivot + Vec3{move[0], move[1], move[2]}) * -1.0f);
}

std::string job_length_report(const CarDef& def, const OfficialStats& s) {
    int parts = 0, bolts = 0;
    for (const auto& p : def.parts) {  // the stock car, as the official cars are counted
        if (p.custom) continue;
        ++parts;
        bolts += int(p.bolts.size());
    }
    // Cars go by the official cars; other types by a typical one of their own type (data/kinds parts/bolts), so a
    // semi is not called long next to a car, nor a camper quick
    const KindProfile& kp = kind_profile(def.kind_id);
    OfficialStats r = s;
    const char* against = "official";
    if (kp.id != "car") {
        r.min_parts = kp.parts[0]; r.max_parts = kp.parts[1]; r.min_bolts = kp.bolts[0]; r.max_bolts = kp.bolts[1];
        against = "typical";
    }
    char buf[240];
    SDL_snprintf(buf, sizeof buf, "Stock %s %d parts, %d bolts (%s %d-%d parts, %d-%d bolts): %s.",
                 kp.noun.c_str(), parts, bolts, against,
                 r.min_parts, r.max_parts, r.min_bolts, r.max_bolts,
                 bolts > r.max_bolts * 5 / 4 ? "jobs will run long" : bolts < r.min_bolts * 3 / 4 ? "jobs will be quick"
                                                                                       : "jobs as long as theirs");
    return buf;
}

std::set<int> CarEditor::removed_ids() const {
    std::set<int> out;
    if (addons_ && doc_.contains("_addons"))
        for (const auto& v : doc_["_addons"]["removed"]) if (v.is_number_integer()) out.insert(v.get<int>());
    return out;
}

bool CarEditor::is_addon(int part) const {
    return addons() && part >= 0 && part < int(def_.parts.size()) && kit_part_id(def_.parts[size_t(part)].id);
}

bool CarEditor::is_removed(int part) const {
    return is_addon(part) && removed_ids().count(def_.parts[size_t(part)].id) != 0;
}

bool CarEditor::is_shipped(int part) const {
    if (!is_addon(part)) return false;
    const PartDef* b = base_def_.part(def_.parts[size_t(part)].id);
    return b && b->kit;
}

bool CarEditor::can_edit(int part) const {
    if (!has_car_ || part < 0 || part >= int(def_.parts.size())) return false;
    if (car_.custom) return true;
    return is_addon(part) && !is_removed(part);
}

std::string CarEditor::source_mesh(const std::string& mesh) const {
    if (addons_ && doc_.contains("_addons") && doc_["_addons"]["copies"].contains(mesh))
        return doc_["_addons"]["copies"][mesh].get<std::string>();
    return mesh;
}

namespace {
bool mesh_box(const Model& m, const std::string& node, Vec3& lo, Vec3& hi) {
    lo = {1e30f, 1e30f, 1e30f};
    hi = {-1e30f, -1e30f, -1e30f};
    for (const auto& p : m.parts) {
        if (p.node != node) continue;
        for (uint32_t i = p.first; i < p.first + p.count && i < m.vertices.size(); ++i) {
            const float* v = m.vertices[i].pos;
            lo = {std::min(lo.x, v[0]), std::min(lo.y, v[1]), std::min(lo.z, v[2])};
            hi = {std::max(hi.x, v[0]), std::max(hi.y, v[1]), std::max(hi.z, v[2])};
        }
    }
    return lo.x <= hi.x;
}
}  // namespace

Vec3 CarEditor::pivot_of(const std::string& mesh) const {
    Vec3 lo, hi;
    return mesh_box(base_, source_mesh(mesh), lo, hi) ? (lo + hi) * 0.5f : Vec3{0, 0, 0};
}

Vec3 CarEditor::extent_of(const std::string& mesh) const {
    Vec3 lo, hi;
    return mesh_box(base_, source_mesh(mesh), lo, hi) ? hi - lo : Vec3{0, 0, 0};
}

PartPlace CarEditor::place(int part) const {
    PartPlace p;
    if (!is_addon(part) || !doc_.contains("_addons")) return p;
    const auto& pl = doc_["_addons"]["place"];
    const std::string& mesh = def_.parts[size_t(part)].mesh;
    if (!pl.contains(mesh) || !pl[mesh].is_array() || pl[mesh].size() != 9) return p;
    for (int k = 0; k < 3; ++k) {
        p.move[size_t(k)] = pl[mesh][size_t(k)].get<float>();
        p.turn[size_t(k)] = pl[mesh][size_t(3 + k)].get<float>();
        p.size[size_t(k)] = pl[mesh][size_t(6 + k)].get<float>();
    }
    return p;
}

void CarEditor::set_place(int part, const PartPlace& np) {
    GH_EDIT_GUARD(part);
    if (!is_addon(part)) return;
    const PartPlace old = place(part);
    const std::string mesh = def_.parts[size_t(part)].mesh;
    if (mesh.empty()) { status = "This part has no piece to move."; return; }
    const Vec3 pivot = pivot_of(mesh);
    const Mat4 step = np.matrix(pivot) * old.inverse(pivot);  // where the bolts go: back to the loaded spot, then out
    begin_edit();
    auto& rec = doc_["parts"][doc_index_[size_t(part)]]["record"];
    for (auto& f : rec) {
        if (f.value("tag", 0) != tag::PD_BOLT || !f["value"].contains("floats")) continue;
        const auto& fl = f["value"]["floats"];
        if (!fl.is_array() || fl.size() != 3) continue;
        const Vec3 b = step.point({fl[0].get<float>(), fl[1].get<float>(), fl[2].get<float>()});
        f["value"] = bolt_json({b.x, b.y, b.z});
    }
    auto& pl = doc_["_addons"]["place"];
    if (np.identity()) pl.erase(mesh);
    else pl[mesh] = {np.move[0], np.move[1], np.move[2], np.turn[0], np.turn[1], np.turn[2], np.size[0], np.size[1], np.size[2]};
    GH_EDIT_DONE;
}

void CarEditor::nudge(int part, int what, int axis, float amount) {
    if (!can_edit(part) || !is_addon(part) || axis < 0 || axis > 2) return;
    PartPlace p = place(part);
    const size_t a = size_t(axis);
    if (what == 0) p.move[a] = std::round((p.move[a] + amount) * 100) / 100;
    else if (what == 1) {
        float t = std::fmod(p.turn[a] + amount, 360.0f);
        if (t > 180) t -= 360;
        if (t <= -180) t += 360;
        p.turn[a] = std::round(t * 100) / 100;
    } else {
        const Vec3 e = extent_of(def_.parts[size_t(part)].mesh);
        const float ext = axis == 0 ? e.x : axis == 1 ? e.y : e.z;
        if (ext > 0.01f) p.size[a] = std::max(1.0f, ext * p.size[a] + amount) / ext;  // in units, at least 1 unit
        else p.size[a] = std::max(0.05f, p.size[a] + amount * 0.01f);
        p.size[a] = std::clamp(p.size[a], 0.05f, 20.0f);
    }
    set_place(part, p);
}

bool CarEditor::move_bolt(int part, int bolt, const std::array<float, 3>& at) {
    if (!can_edit(part)) return false;
    auto& rec = doc_["parts"][doc_index_[size_t(part)]]["record"];
    int n = 0;
    for (size_t k = 0; k < rec.size(); ++k) {
        if (rec[k].value("tag", 0) != tag::PD_BOLT) continue;
        if (n++ == bolt) {
            begin_edit();
            doc_["parts"][doc_index_[size_t(part)]]["record"][k]["value"] = bolt_json(at);
            GH_EDIT_DONE;
            return true;
        }
    }
    return false;
}

void CarEditor::remove_addon(int part) {
    if (!can_edit(part) || !is_addon(part)) return;
    const PartDef& p = def_.parts[size_t(part)];
    const std::string name = p.name;
    begin_edit();
    if (is_shipped(part)) {
        doc_["_addons"]["removed"].push_back(p.id);
        status = name + " taken out of this car. RESTORE brings it back.";
    } else {  // the player's own: gone, with every rule naming it
        const int id = p.id;
        const std::string mesh = p.mesh;
        doc_["parts"].erase(doc_["parts"].begin() + std::ptrdiff_t(doc_index_[size_t(part)]));
        for (auto& e : doc_["parts"]) {
            if (!e.contains("record")) continue;
            for (auto& f : e["record"]) {
                const int t = f.value("tag", 0);
                if ((t == tag::PD_ATTACHDEP || t == tag::PD_REMOVEDEP) && f["value"].contains("ints")) {
                    std::vector<int> ids;
                    for (const auto& v : f["value"]["ints"]) if (v.is_number_integer() && v.get<int>() >= 0 && v.get<int>() != id) ids.push_back(v.get<int>());
                    f["value"] = id_list_json(ids);
                }
            }
            if (e.contains("stands_for") && e["stands_for"].is_array()) {
                nlohmann::json keep = nlohmann::json::array();
                for (const auto& v : e["stands_for"]) if (v != id) keep.push_back(v);
                e["stands_for"] = keep;
            }
        }
        doc_["_addons"]["place"].erase(mesh);
        doc_["_addons"]["copies"].erase(mesh);
        selected = -1;
        status = name + " deleted.";
    }
    GH_EDIT_DONE;
}

void CarEditor::restore_addon(int part) {
    if (!is_removed(part)) return;
    begin_edit();
    auto& r = doc_["_addons"]["removed"];
    const int id = def_.parts[size_t(part)].id;
    nlohmann::json keep = nlohmann::json::array();
    for (const auto& v : r) if (v != id) keep.push_back(v);
    r = keep;
    status = def_.parts[size_t(part)].name + " is back.";
    GH_EDIT_DONE;
}

int CarEditor::copy_addon(int part) {
    if (!can_edit(part) || !is_addon(part)) return -1;
    const PartDef& p = def_.parts[size_t(part)];
    // A free id in the kit range of its tab.
    const int lo = p.region == Region::engine ? 60 : p.region == Region::body ? 160 : 1060;
    int id = -1;
    for (int k = lo; k < lo + 40 && id < 0; ++k)
        if (!def_.part(k)) id = k;
    if (id < 0) { status = "No free part numbers left on this tab (40 add-ons at most)."; return -1; }
    // A new mesh name: the same piece, numbered.
    std::set<std::string> used;
    for (const auto& q : def_.parts) used.insert(q.mesh);
    for (const auto& dp : base_.parts) used.insert(dp.node);
    std::string mesh;
    for (int n = 2; mesh.empty() || used.count(mesh); ++n) mesh = p.mesh + "_" + std::to_string(n);
    const std::string src = source_mesh(p.mesh);
    const PartPlace pl = place(part);
    const std::string name = p.name.size() > 33 ? p.name.substr(0, 33) + " Copy" : p.name + " Copy";
    begin_edit();
    nlohmann::json e = doc_["parts"][doc_index_[size_t(part)]];
    auto& rec = e["record"];
    for (auto& f : rec) {
        const int t = f.value("tag", 0);
        if (t == tag::PD_ID) f["value"] = id;
        else if (t == tag::PD_MESHNAME) f["value"] = mesh;
        else if (t == tag::PD_NAME) f["value"] = name;
    }
    doc_["parts"].push_back(e);
    doc_["_addons"]["copies"][mesh] = src;
    if (!pl.identity())
        doc_["_addons"]["place"][mesh] = {pl.move[0], pl.move[1], pl.move[2], pl.turn[0], pl.turn[1], pl.turn[2], pl.size[0], pl.size[1], pl.size[2]};
    GH_EDIT_DONE;
    const int idx = int(def_.parts.size()) - 1;
    select(idx);
    status = "Made " + name + " (part " + std::to_string(id) + "). PLACE moves it.";
    return idx;
}

std::vector<std::string> CarEditor::unused_art() const {
    std::vector<std::string> out;
    if (!addons()) return out;
    std::set<std::string> used{"model", kFrameNode};
    for (const auto& p : def_.parts) { used.insert(p.mesh); used.insert(source_mesh(p.mesh)); }
    for (const auto& dp : base_.parts) {
        if (dp.open_state || dp.photo_model || used.count(dp.node) || dp.node.empty() || dp.count == 0) continue;
        // numbered nodes ($01, ^02...) are the car's fixed body and frame, always drawn: never parts
        int letters = 0;
        for (char c : dp.node) letters += std::isalpha(static_cast<unsigned char>(c)) != 0;
        if (letters < 2) continue;
        if (std::find(out.begin(), out.end(), dp.node) == out.end()) out.push_back(dp.node);
    }
    return out;
}

int CarEditor::promote_art(const std::string& node) {
    if (!addons()) { status = "Open an official car to use its unused art."; return -1; }
    const auto un = unused_art();
    if (std::find(un.begin(), un.end(), node) == un.end()) { status = "That art is a part already."; return -1; }
    PartDef p;
    p.region = node[0] == '#' ? Region::engine : node[0] == '^' ? Region::running_gear : Region::body;
    const int lo = p.region == Region::engine ? 60 : p.region == Region::body ? 160 : 1060;
    for (int k = lo; k < lo + 40 && p.id < 0; ++k)
        if (!def_.part(k)) p.id = k;
    if (p.id < 0) { status = "No free part numbers left on this tab (40 add-ons at most)."; return -1; }
    // "$Nithose" -> "Nithose", "#turbo_2" -> "Turbo 2"
    std::string name;
    bool up = true;
    for (char c : node) {
        if (c == '$' || c == '#' || c == '^' || c == '&' || c == '@') continue;
        if (c == '_' || c == '-' || c == ' ') { if (!name.empty() && name.back() != ' ') name += ' '; up = true; continue; }
        name += up ? char(std::toupper(static_cast<unsigned char>(c))) : c;
        up = false;
    }
    while (!name.empty() && name.back() == ' ') name.pop_back();
    if (name.empty()) name = "Extra";
    p.name = name.substr(0, 40);
    p.mesh = node;
    p.custom = true;  // an upgrade: bought, swapped in, hidden until fitted
    p.cost_min = 40;
    p.cost_max = 120;
    Vec3 lo3, hi3;
    if (mesh_box(base_, node, lo3, hi3)) {
        const int region = p.region == Region::engine ? 1 : p.region == Region::body ? 2 : 3;
        for (const Vec3& v : suggest_bolts(4, lo3, hi3, base_.min, base_.max, region, false)) p.bolts.push_back({v.x, v.y, v.z});
    }
    begin_edit();
    doc_["parts"].push_back({{"record", part_record(p)}});
    GH_EDIT_DONE;
    const int idx = int(def_.parts.size()) - 1;
    select(idx);
    status = "Made " + p.name + " (part " + std::to_string(p.id) + ") from unused art: an upgrade. Set its price and rules, then SAVE.";
    return idx;
}

void CarEditor::set_part_perf(int part, float hp, int handling, int looks, bool clear) {
    GH_EDIT_GUARD(part);
    begin_edit();
    auto& e = doc_["parts"][doc_index_[size_t(part)]];
    if (clear) e.erase("perf");
    else e["perf"] = {{"hp", std::clamp(hp, -0.5f, 1.0f)}, {"handling", std::clamp(handling, -20, 20)}, {"looks", std::clamp(looks, -20, 20)}};
    GH_EDIT_DONE;
}

void CarEditor::set_base_model(const Model& m) { base_ = m; }

void CarEditor::build_model(Model& out) const {
    out = base_;
    if (!addons_ || !doc_.contains("_addons")) return;
    for (const auto& [mesh, src] : doc_["_addons"]["copies"].items()) {
        const size_t n = out.parts.size();
        for (size_t k = 0; k < n; ++k) {
            if (out.parts[k].node != src.get<std::string>()) continue;
            DrawPart dp = out.parts[k];
            const uint32_t first = uint32_t(out.vertices.size());
            for (uint32_t i = dp.first; i < dp.first + dp.count && i < base_.vertices.size(); ++i) out.vertices.push_back(base_.vertices[i]);
            dp.first = first;
            dp.node = mesh;
            out.parts.push_back(dp);
        }
    }
    for (const auto& [mesh, v] : doc_["_addons"]["place"].items()) {
        if (!v.is_array() || v.size() != 9) continue;
        PartPlace p;
        for (size_t k = 0; k < 3; ++k) { p.move[k] = v[k].get<float>(); p.turn[k] = v[3 + k].get<float>(); p.size[k] = v[6 + k].get<float>(); }
        const Mat4 m = p.matrix(pivot_of(mesh));
        PartPlace nrm;  // normals: turned, and sized by the inverse
        nrm.turn = p.turn;
        for (size_t k = 0; k < 3; ++k) nrm.size[k] = std::fabs(p.size[k]) > 1e-6f ? 1.0f / p.size[k] : 1.0f;
        const Mat4 nm = nrm.matrix({0, 0, 0});
        for (auto& dp : out.parts) {
            if (dp.node != mesh) continue;
            for (uint32_t i = dp.first; i < dp.first + dp.count && i < out.vertices.size(); ++i) {
                Vertex& vx = out.vertices[i];
                const Vec3 q = m.point({vx.pos[0], vx.pos[1], vx.pos[2]});
                const Vec3 n = normalize(nm.direction({vx.normal[0], vx.normal[1], vx.normal[2]}));
                vx.pos[0] = q.x; vx.pos[1] = q.y; vx.pos[2] = q.z;
                vx.normal[0] = n.x; vx.normal[1] = n.y; vx.normal[2] = n.z;
            }
            dp.pivot = m.point(dp.pivot);
            dp.axis = normalize(m.direction(dp.axis));
        }
    }
}

std::string CarEditor::geometry_key() const {
    if (!addons_ || !doc_.contains("_addons")) return {};
    return doc_["_addons"]["place"].dump() + doc_["_addons"]["copies"].dump();
}

CarDef CarEditor::live_def() const {
    CarDef d = def_;
    drop_kit_parts(d, removed_ids());
    return d;
}

void CarEditor::apply_changes(PlayerOverlay& o, const Model& shown) const {
    if (!addons_) return;
    o.doc.car = car_.folder;
    const std::set<int> removed = removed_ids();
    std::set<std::string> geo;  // meshes moved, turned, sized or copied: written from the shown model
    for (const auto& [mesh, v] : doc_["_addons"]["place"].items()) geo.insert(mesh);
    for (const auto& [mesh, v] : doc_["_addons"]["copies"].items()) geo.insert(mesh);
    for (const auto& p : def_.parts) {
        const PartDef* was = opened_def_.part(p.id);
        if (kit_part_id(p.id)) {
            if (removed.count(p.id)) {
                if (!opened_removed_.count(p.id)) overlay_take_out(o, p.id);
                continue;
            }
            if (opened_removed_.count(p.id)) overlay_restore(o, p.id);
            const bool moved = geo.count(p.mesh) != 0;
            if (was && same_part(*was, p) && !moved) continue;  // as it was opened
            ImportedModel meshes;
            if (moved) {
                const std::set<std::string> only{p.mesh};
                meshes = model_to_meshes(shown, &only);
            }
            overlay_put(o, p, meshes);
            // the record holds the patched rules already: patches naming it would only add them again
            std::erase_if(o.doc.patches, [&](const KitPatch& k) { return k.id == p.id; });
        } else if (was && (was->mutex != p.mutex || was->remove_dep != p.remove_dep || was->amea != p.amea)) {
            KitPatch k;  // an official part's rules changed by an add-on's: given outright
            k.id = p.id;
            k.mutex = p.mutex;
            k.remove_dep = p.remove_dep;
            if (was->amea != p.amea) k.amea = p.amea ? 1 : 0;
            k.set = true;
            add_patch(o.doc.patches, k);
        }
    }
    for (const auto& p : opened_def_.parts)  // the player's own add-ons deleted here
        if (p.kit && !def_.part(p.id)) overlay_remove(o, p.id);
}

bool CarEditor::save_addons(const std::string& custom_root, const Model& shown, std::string& error) {
    if (!addons()) { error = "no add-on parts here"; return false; }
    commit_typing();
    PlayerOverlay o;  // what is on disk now (FIT CARS may have added parts since this car was opened)
    if (!open_overlay(custom_root, car_.folder, o, &error)) return false;
    apply_changes(o, shown);
    if (!save_overlay(custom_root, o, error)) return false;  // rewrites the custom index too
    dirty_ = false;
    return true;
}

// ---- the fields panel ----

namespace {
constexpr int kRowStep = 19;
const char* special_name(int s) {
    static const char* names[5] = {"Nothing special", "Engine block", "Starter", "Spins when running", "Accessory"};
    return names[std::clamp(s, 0, 4)];
}
}  // namespace

namespace {
const char* kPlaceRow[3] = {"Move", "Turn", "Size"};
}  // namespace

std::vector<CarEditor::Hot> CarEditor::hots() const {
    std::vector<Hot> h;
    if (!has_car_) return h;
    const int x = kInfo.x + 6, y = kInfo.y + 5;
    auto row = [&](int r) { return y + r * kRowStep; };
    if (addons()) {  // an official car: its name is fixed; its add-ons can go back to the shipped kit
        h.push_back({{x + 270, row(0), 116, 16}, "reset_addons"});
    } else {
        h.push_back({{x + 40, row(0), 200, 16}, "car_name"});
        h.push_back({{x + 300, row(0), 14, 16}, "skill-"});
        h.push_back({{x + 334, row(0), 14, 16}, "skill+"});
    }
    if (selected < 0) return h;
    const bool addon = is_addon(selected);
    if (addon && place_mode) {
        h.push_back({{x + 316, row(1), 60, 16}, "place"});
        for (int w = 0; w < 3; ++w)
            for (int a = 0; a < 3; ++a) {
                const int c = x + 44 + a * 112;
                const std::string id = std::string("p") + "mts"[w] + char('0' + a);
                h.push_back({{c + 10, row(2 + w), 14, 16}, id + "-"});
                h.push_back({{c + 82, row(2 + w), 14, 16}, id + "+"});
            }
        h.push_back({{x + 40, row(5), 96, 16}, "place_reset"});
        return h;
    }
    if (addon) {
        h.push_back({{x + 40, row(1), 196, 16}, "part_name"});
        h.push_back({{x + 242, row(1), 46, 16}, "copy"});
        h.push_back({{x + 294, row(1), 62, 16}, "remove"});
        h.push_back({{x + 334, row(3), 56, 16}, "place"});
    } else {
        h.push_back({{x + 40, row(1), 250, 16}, "part_name"});
    }
    h.push_back({{x + 40, row(2), 110, 16}, "region"});
    h.push_back({{x + 222, row(2), 56, 16}, "cost_min"});
    h.push_back({{x + 316, row(2), 56, 16}, "cost_max"});
    h.push_back({{x + 52, row(3), 150, 16}, "special"});
    h.push_back({{x + 310, row(3), 16, 16}, "custom"});
    h.push_back({{x + 334, row(3), 50, 16}, "store_size"});
    h.push_back({{x + 112, row(4), 60, 16}, "rel_needs"});
    h.push_back({{x + 316, row(4), 60, 16}, "rel_off"});
    h.push_back({{x + 112, row(5), 60, 16}, "rel_swaps"});
    h.push_back({{x + 316, row(5), 60, 16}, "bolts"});
    return h;
}

bool CarEditor::click(float px, float py) {
    if (!has_car_) return false;
    for (const auto& hot : hots()) {
        const SDL_Rect& r = hot.r;
        if (px < r.x || py < r.y || px >= r.x + r.w || py >= r.y + r.h) continue;
        commit_typing();
        const std::string& id = hot.id;
        if (id == "reset_addons") { pending = "reset_addons"; return true; }  // the game asks first
        if (!editable() && !(selected >= 0 && is_addon(selected) && id != "car_name" && id.rfind("skill", 0) != 0)) {
            status = addons() ? "Official parts can't be changed; add-on parts (green in the list) can. SAVE COPY makes a car of your own."
                              : "Official cars can't be changed. SAVE COPY makes one of your own.";
            return true;
        }
        if (selected >= 0 && is_removed(selected) && id != "remove") {
            status = def_.parts[size_t(selected)].name + " is taken out. RESTORE brings it back.";
            return true;
        }
        auto start = [&](Field f, std::string text) {
            field_ = f;
            buffer_ = std::move(text);
            fresh_ = true;  // the first key typed replaces the old text
            rel_mode = Relation::none;
        };
        const bool shift = (SDL_GetModState() & SDL_KMOD_SHIFT) != 0;
        const PartDef* p = selected >= 0 ? &def_.parts[size_t(selected)] : nullptr;
        if (id == "car_name") start(Field::car_name, def_.name);
        else if (id == "skill-") set_min_skill(def_.min_skill - 1);
        else if (id == "skill+") set_min_skill(def_.min_skill + 1);
        else if (!p) return true;
        else if (id == "part_name") start(Field::part_name, p->name);
        else if (id == "cost_min") start(Field::cost_min, std::to_string(int(std::lround(p->cost_min))));
        else if (id == "cost_max") start(Field::cost_max, std::to_string(int(std::lround(p->cost_max))));
        else if (id == "region") set_region(selected, Region(int(p->region) % 3 + 1));
        else if (id == "special") set_special(selected, (p->special + 1) % 5);
        else if (id == "custom") set_custom(selected, !p->custom);
        else if (id == "store_size") set_store_size(selected, (p->store_size + 1) % 4);  // M2: AUTO, 1, 2, 3 shelf spots
        else if (id == "bolts") { bolt_mode = !bolt_mode; held_bolt = -1; rel_mode = Relation::none; }
        else if (id == "copy") copy_addon(selected);
        else if (id == "remove") { if (is_removed(selected)) restore_addon(selected); else remove_addon(selected); }
        else if (id == "place") { place_mode = !place_mode; rel_mode = Relation::none; bolt_mode = false; held_bolt = -1; }
        else if (id == "place_reset") set_place(selected, PartPlace{});
        else if (id.size() == 4 && id[0] == 'p') {  // pm0- .. ps2+: Move / Turn / Size, X Y Z, - or +
            const int what = id[1] == 'm' ? 0 : id[1] == 't' ? 1 : 2;
            const float step = what == 1 ? (shift ? 5.0f : 15.0f) : (shift ? 1.0f : 5.0f);
            nudge(selected, what, id[2] - '0', id[3] == '+' ? step : -step);
        } else {
            Relation r = id == "rel_needs" ? Relation::needs_first : id == "rel_off" ? Relation::off_first : Relation::swaps_with;
            rel_mode = rel_mode == r ? Relation::none : r;
            bolt_mode = false;
        }
        return true;
    }
    if (px >= kInfo.x && py >= kInfo.y && px < kInfo.x + kInfo.w && py < kInfo.y + kInfo.h) { commit_typing(); return true; }
    return false;
}

void CarEditor::type(const char* utf8) {
    if (field_ == Field::none) return;
    const bool number = field_ == Field::cost_min || field_ == Field::cost_max;
    if (fresh_ && *utf8) buffer_.clear();
    fresh_ = false;
    for (const char* c = utf8; *c; ++c) {
        unsigned char u = static_cast<unsigned char>(*c);
        if (number ? (u >= '0' && u <= '9' && buffer_.size() < 6) : (u >= 32 && u < 127 && buffer_.size() < 40))
            buffer_ += char(u);
    }
}

void CarEditor::key(SDL_Keycode k) {
    if (field_ == Field::none) return;
    if (k == SDLK_BACKSPACE && fresh_) buffer_.clear();
    else if (k == SDLK_BACKSPACE && !buffer_.empty()) buffer_.pop_back();
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER || k == SDLK_TAB) commit_typing();
    else if (k == SDLK_ESCAPE) field_ = Field::none;
    fresh_ = false;
}

void CarEditor::commit_typing() {
    const Field f = field_;
    field_ = Field::none;
    if (f == Field::none) return;
    std::string text = buffer_;
    while (!text.empty() && text.back() == ' ') text.pop_back();
    while (!text.empty() && text.front() == ' ') text.erase(text.begin());
    if (f == Field::car_name) set_car_name(text);
    else if (selected < 0) return;
    else if (f == Field::part_name) set_part_name(selected, text);
    else {
        if (text.empty()) return;
        float v = float(std::atoi(text.c_str()));
        const PartDef& p = def_.parts[size_t(selected)];
        if (f == Field::cost_min) set_cost(selected, v, std::max(v, p.cost_max));
        else set_cost(selected, std::min(v, p.cost_min), v);
    }
}

namespace {
bool slurp(const std::string& path, std::vector<uint8_t>& out) {
    std::ifstream f(u8path(path), std::ios::binary);
    if (!f) return false;
    out.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    return true;
}
const char kB64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
std::string b64_encode(const std::vector<uint8_t>& in) {
    std::string out;
    out.reserve((in.size() + 2) / 3 * 4);
    for (size_t i = 0; i < in.size(); i += 3) {
        const uint32_t n = uint32_t(in[i]) << 16 | (i + 1 < in.size() ? uint32_t(in[i + 1]) << 8 : 0u) |
                           (i + 2 < in.size() ? uint32_t(in[i + 2]) : 0u);
        out += kB64[(n >> 18) & 63];
        out += kB64[(n >> 12) & 63];
        out += i + 1 < in.size() ? kB64[(n >> 6) & 63] : '=';
        out += i + 2 < in.size() ? kB64[n & 63] : '=';
    }
    return out;
}
bool b64_decode(const std::string& in, std::vector<uint8_t>& out) {
    out.clear();
    uint32_t n = 0;
    int bits = 0;
    for (char c : in) {
        if (c == '=') break;
        const char* p = std::strchr(kB64, c);
        if (!p || !c) return false;
        n = n << 6 | uint32_t(p - kB64);
        bits += 6;
        if (bits >= 8) { bits -= 8; out.push_back(uint8_t(n >> bits)); }
    }
    return true;
}
// A file name in a share file: plain, no folders or dots up front
bool plain_file_name(const std::string& f) {
    return !f.empty() && f.size() < 120 && f[0] != '.' && f.find('/') == std::string::npos && f.find('\\') == std::string::npos &&
           f.find(':') == std::string::npos;
}
}  // namespace

bool CarEditor::export_share(const std::string& custom_root, const std::string& out_dir, std::string& out_file,
                             std::string& error) const {
    if (!editable()) { error = "Only your own vehicles can be shared."; return false; }
    if (dirty_) { error = "Save your changes first, then share it."; return false; }
    std::error_code ec;
    const fs::path src = u8path(custom_root);
    nlohmann::json files = nlohmann::json::object();
    size_t total = 0;
    for (const std::string top : {"cars/", "hd/cars/"}) {
        const fs::path dir = src / u8path(top + car_.folder);
        if (!fs::is_directory(dir, ec)) continue;
        for (const auto& e : fs::directory_iterator(dir, ec)) {
            if (!e.is_regular_file(ec)) continue;
            const std::string name = u8str(e.path().filename());
            if (!plain_file_name(name)) continue;
            std::vector<uint8_t> b;
            if (!slurp(u8str(e.path()), b)) { error = "can't read " + u8str(e.path()); return false; }
            total += b.size();
            if (total > 200u << 20) { error = "This vehicle is too big to share (over 200 MB)."; return false; }
            files[top + name] = b64_encode(b);
        }
    }
    if (!files.contains("cars/car.json")) { error = "can't find this vehicle's car.json"; return false; }
    const nlohmann::json j = {{"gearhead_share", 1}, {"name", def_.name}, {"kind", def_.kind_id}, {"folder", car_.folder},
                              {"files", files}};
    fs::create_directories(u8path(out_dir), ec);
    const fs::path out = u8path(out_dir) / u8path(car_.folder + ".ghshare");
    std::ofstream o(out, std::ios::binary | std::ios::trunc);
    if (!o) { error = "can't write " + u8str(out); return false; }
    o << j.dump();
    if (!o) { error = "can't write " + u8str(out); return false; }
    out_file = u8str(out);
    return true;
}

bool CarEditor::import_car(const std::string& file, const std::string& custom_root, std::string& out_folder,
                           std::string& error) {
    if (lower(u8str(u8path(file).extension())) == ".ghshare") {  // C7: a shared vehicle
        std::vector<uint8_t> raw;
        if (!slurp(file, raw)) { error = "can't read " + file; return false; }
        const nlohmann::json j = nlohmann::json::parse(raw.begin(), raw.end(), nullptr, false);
        if (!j.is_object() || j.value("gearhead_share", 0) != 1 || !j.contains("files") || !j["files"].is_object()) {
            error = "not a Gearhead share file";
            return false;
        }
        const std::string old = j.value("folder", std::string());
        std::vector<std::pair<std::string, std::vector<uint8_t>>> got;  // path in the custom pack, bytes
        nlohmann::json car;
        std::error_code ec;
        std::vector<std::string> taken;
        for (const auto& c : cars_) taken.push_back(c.folder);
        for (const auto& e : fs::directory_iterator(u8path(custom_root) / "cars", ec)) taken.push_back(u8str(e.path().filename()));
        std::string name = j.value("name", u8str(u8path(file).stem()));
        if (name.empty() || name.size() > 60) name = u8str(u8path(file).stem());
        const std::string folder = custom_folder_name(name, taken);
        const int id = free_custom_id(cars_);
        for (const auto& [path, v] : j["files"].items()) {
            const bool hd = path.rfind("hd/cars/", 0) == 0;
            if (!hd && path.rfind("cars/", 0) != 0) continue;
            std::string f = path.substr(hd ? 8 : 5);
            if (!plain_file_name(f) || !v.is_string()) { error = "a file in it has a bad name: " + path; return false; }
            std::vector<uint8_t> b;
            if (!b64_decode(v.get<std::string>(), b)) { error = "a file in it is damaged: " + path; return false; }
            if (!hd && f == "car.json") {
                car = nlohmann::json::parse(b.begin(), b.end(), nullptr, false);
                continue;
            }
            if (!old.empty() && f == old + ".gltf") f = folder + ".gltf";
            got.push_back({(hd ? "hd/cars/" : "cars/") + folder + "/" + f, std::move(b)});
        }
        if (!car.is_object() || !car.contains("parts")) { error = "it has no car.json"; return false; }
        car["id"] = id;
        car["name"] = name;
        if (car.contains("model") && car["model"].is_string() && !old.empty() && car["model"] == old + ".gltf") car["model"] = folder + ".gltf";
        const fs::path root = u8path(custom_root);
        fs::create_directories(root / "cars" / u8path(folder), ec);
        if (ec) { error = "can't make the folder for " + name; return false; }
        for (const auto& [p, b] : got) {
            const fs::path to = root / u8path(p);
            fs::create_directories(to.parent_path(), ec);
            std::ofstream o(to, std::ios::binary | std::ios::trunc);
            o.write(reinterpret_cast<const char*>(b.data()), std::streamsize(b.size()));
            if (!o) { error = "can't write " + u8str(to); return false; }
        }
        {
            std::ofstream o(root / "cars" / u8path(folder) / "car.json", std::ios::trunc);
            o << car.dump(1);
            if (!o) { error = "can't write car.json for " + folder; return false; }
        }
        cars_.push_back({folder, name, id, true});
        if (!write_custom_index(custom_root, error)) return false;
        out_folder = folder;
        return true;
    }
    ImportedModel model;
    SpecFile spec;
    if (!load_import(file, model, spec, error)) return false;
    std::error_code ec;
    std::vector<std::string> taken;
    for (const auto& c : cars_) taken.push_back(c.folder);
    for (const auto& e : fs::directory_iterator(u8path(custom_root) / "cars", ec)) taken.push_back(u8str(e.path().filename()));
    const int id = free_custom_id(cars_);
    if (spec.name.empty()) spec.name = u8str(u8path(file).stem());
    const std::string folder = custom_folder_name(spec.name, taken);
    if (!write_imported_car(model, spec, id, custom_root, folder, error)) return false;
    cars_.push_back({folder, spec.name, id, true});  // until the next refresh, so a second import gets a new id
    out_folder = folder;
    return true;
}

bool CarEditor::save_copy(const AssetPack& from, const std::string& custom_root, std::string& out_folder,
                          std::string& error) {
    if (!has_car_) { error = "no car open"; return false; }
    std::error_code ec;
    const fs::path src = u8path(from.root()), dst = u8path(custom_root);
    std::vector<std::string> taken;
    for (const auto& c : cars_) taken.push_back(c.folder);
    for (const auto& e : fs::directory_iterator(dst / "cars", ec)) taken.push_back(u8str(e.path().filename()));
    const int id = free_custom_id(cars_);
    const std::string name = def_.name + " Copy";
    const std::string folder = custom_folder_name(name, taken);
    // The model, its textures and the upscaled textures. The model file is named after the folder.
    for (const std::string top : {"cars/", "hd/cars/"}) {
        const fs::path from_dir = src / u8path(top + car_.folder);
        if (!fs::is_directory(from_dir, ec)) continue;
        const fs::path to_dir = dst / u8path(top + folder);
        fs::create_directories(to_dir, ec);
        if (ec) { error = "can't make " + u8str(to_dir) + ": " + ec.message(); return false; }
        for (const auto& e : fs::directory_iterator(from_dir, ec)) {
            if (!e.is_regular_file(ec)) continue;
            std::string file = u8str(e.path().filename());
            if (file == car_.folder + ".gltf") file = folder + ".gltf";
            if (file == "car.json") continue;
            fs::copy_file(e.path(), to_dir / u8path(file), fs::copy_options::overwrite_existing, ec);
            if (ec) { error = "can't copy " + u8str(e.path()) + ": " + ec.message(); return false; }
        }
    }
    nlohmann::json j = addons_ ? plain_doc_ : doc_;  // an official car's copy: car.json as shipped, no add-ons
    j["name"] = name;
    j["id"] = id;
    {
        std::ofstream o(dst / "cars" / u8path(folder) / "car.json", std::ios::trunc);
        if (!o) { error = "can't write car.json for " + folder; return false; }
        o << j.dump(1);
        if (!o) { error = "can't write car.json for " + folder; return false; }
    }
    cars_.push_back({folder, name, id, true});  // so a second save before refresh() can't reuse the id or folder
    if (!write_custom_index(custom_root, error)) return false;
    out_folder = folder;
    return true;
}

int CarEditor::row_at(float x, float y) const {
    const float top = float(kList.y + kHeaderH + 2);
    if (x < kList.x || x >= kList.x + kList.w || y < top) return -1;
    int row = int((y - top) / kRowH);
    if (row >= rows_shown()) return -1;
    int i = scroll + row;
    return i < int(def_.parts.size()) ? i : -1;
}

void CarEditor::scroll_by(int rows) {
    scroll = std::clamp(scroll + rows, 0, std::max(0, int(def_.parts.size()) - rows_shown()));
}

void CarEditor::select(int part) {
    selected = (part >= 0 && part < int(def_.parts.size())) ? part : -1;
    if (selected < 0) { rel_mode = Relation::none; bolt_mode = false; return; }
    if (selected < scroll) scroll = selected;
    if (selected >= scroll + rows_shown()) scroll = selected - rows_shown() + 1;
}

void CarEditor::select_mesh(const std::string& mesh) {
    for (size_t i = 0; i < def_.parts.size(); ++i)
        if (def_.parts[i].mesh == mesh) { select(int(i)); return; }
    selected = -1;
}

void CarEditor::open_list(std::string title, std::vector<std::string> rows, std::vector<std::string> ids) {
    list_title = std::move(title);
    list_rows = std::move(rows);
    list_ids = std::move(ids);
    list_ids.resize(list_rows.size());
    picker_import = false;
    picker_scroll = 0;
    picker_find.clear();
    picker_open = true;
}

std::string CarEditor::picker_row_text(int i) const {
    if (i < 0 || i >= picker_count()) return {};
    if (!list_rows.empty()) return list_rows[size_t(i)];
    if (picker_import) return u8str(u8path(import_files[size_t(i)]).filename());
    return cars_[size_t(i)].name;
}

void CarEditor::open_about(int part) {
    if (part == kAboutVehicle || part == kAboutOwners) {
        if (!editable()) { status = "Official vehicles keep their text: SAVE AS OWN makes a copy to change."; return; }
        about_part = part;
        about_text = part == kAboutVehicle ? def_.about : def_.owners;
        show_about();
        return;
    }
    if (part < 0 || part >= int(def_.parts.size()) || !can_edit(part)) { status = "This part can't be changed here."; return; }
    about_part = part;
    about_text = def_.parts[size_t(part)].about;
    show_about();
}

void CarEditor::show_about() {
    const bool vehicle = about_part == kAboutVehicle || about_part == kAboutOwners;
    if (!vehicle && (about_part < 0 || about_part >= int(def_.parts.size()))) return;
    const int keep = about_part;
    const std::string text = about_text;
    // Rows: the text wrapped at about 60 letters (the last one shows where typing goes), then the buttons.
    std::vector<std::string> rows, ids;
    std::string line, word;
    auto flush_word = [&]() {
        if (!line.empty() && line.size() + 1 + word.size() > 60) { rows.push_back(line); line.clear(); }
        line += (line.empty() ? "" : " ") + word;
        word.clear();
    };
    for (char c : text) {
        if (c == ' ') flush_word();
        else word += c;
    }
    flush_word();
    rows.push_back(line + "_");
    ids.resize(rows.size(), "about:type");
    rows.push_back("");
    ids.push_back("about:type");
    rows.push_back("[ Keep it ]  (Enter)");
    ids.push_back("about:keep");
    rows.push_back("[ No description ]");
    ids.push_back("about:clear");
    if (keep == kAboutVehicle) open_list("DESCRIBE: " + def_.name, rows, ids);
    else if (keep == kAboutOwners) open_list("OWNER'S MANUAL: " + def_.name, rows, ids);
    else open_list("DESCRIBE: " + def_.parts[size_t(keep)].name, rows, ids);
}

void CarEditor::set_part_about(int part, const std::string& text) {
    if (part == kAboutVehicle || part == kAboutOwners) {
        std::string t = text.substr(0, part == kAboutVehicle ? kVehicleAboutMax : kOwnersMax);
        while (!t.empty() && t.back() == ' ') t.pop_back();
        if (t == (part == kAboutVehicle ? def_.about : def_.owners)) return;
        set_vehicle_field(part == kAboutVehicle ? "about" : "owners", t.empty() ? nlohmann::json() : nlohmann::json(t));
        return;
    }
    GH_EDIT_GUARD(part);
    std::string t = text.substr(0, 200);
    while (!t.empty() && t.back() == ' ') t.pop_back();
    if (t == def_.parts[size_t(part)].about) return;
    begin_edit();
    auto& e = doc_["parts"][doc_index_[size_t(part)]];
    if (t.empty()) e.erase("about");
    else e["about"] = t;
    GH_EDIT_DONE;
}

void CarEditor::set_store_size(int part, int spots) {
    GH_EDIT_GUARD(part);
    spots = std::clamp(spots, 0, 3);
    if (spots == def_.parts[size_t(part)].store_size) return;
    begin_edit();
    auto& e = doc_["parts"][doc_index_[size_t(part)]];
    if (spots == 0) e.erase("store_size");
    else e["store_size"] = spots;
    GH_EDIT_DONE;
}

void CarEditor::set_part_unlock(int part, const std::string& unlock) {
    GH_EDIT_GUARD(part);
    if (unlock == def_.parts[size_t(part)].unlock) return;
    begin_edit();
    auto& e = doc_["parts"][doc_index_[size_t(part)]];
    if (unlock.empty()) e.erase("unlock");
    else e["unlock"] = unlock.substr(0, 64);
    GH_EDIT_DONE;
}

void CarEditor::set_part_bin_turn(int part, bool clear, float turn, float tilt) {
    GH_EDIT_GUARD(part);
    auto& e = doc_["parts"][doc_index_[size_t(part)]];
    if (clear && !e.contains("bin_turn")) return;
    begin_edit();
    if (clear) e.erase("bin_turn");
    else e["bin_turn"] = {std::round(std::remainder(turn, 6.2831853f) * 100) / 100, std::round(std::clamp(tilt, -1.6f, 1.6f) * 100) / 100};
    GH_EDIT_DONE;
}

void CarEditor::find_type(const std::string& text) {
    if (about_part >= 0) {  // C6: typing a part's description
        if (text == "\\b") { if (!about_text.empty()) about_text.pop_back(); }
        else if (about_text.size() + text.size() <= (about_part == kAboutOwners ? kOwnersMax : about_part == kAboutVehicle ? kVehicleAboutMax : kAboutMax)) about_text += text;
        const int scroll = picker_scroll;
        show_about();
        picker_scroll = std::clamp(scroll, 0, std::max(0, picker_count() - picker_rows()));
        return;
    }
    if (text == "\\b") { if (!picker_find.empty()) picker_find.pop_back(); }
    else if (picker_find.size() < 24) picker_find += text;
    if (picker_find.empty()) return;
    const std::string want = lower(picker_find);
    for (int i = 0; i < picker_count(); ++i)
        if (lower(picker_row_text(i)).find(want) != std::string::npos) {
            picker_scroll = std::clamp(i, 0, std::max(0, picker_count() - picker_rows()));
            return;
        }
}

std::vector<TakeApartIssue> take_apart_check(const CarDef& def) {
    std::vector<TakeApartIssue> out;
    auto index_of = [&](int id) {
        for (size_t i = 0; i < def.parts.size(); ++i) if (def.parts[i].id == id) return int(i);
        return -1;
    };
    auto name_of = [&](int id) { const PartDef* p = def.part(id); return p ? p->name : "part " + std::to_string(id); };
    Auto a(def);
    a.fill_stock();
    std::vector<int> stock;
    for (const auto& f : a.fitted()) stock.push_back(f.id);
    if (stock.empty()) { out.push_back({-1, "No stock parts: nothing goes on the car."}); return out; }
    // Can a part go on at all? From a bare car, fit what it needs first (deepest
    // first), taking off whatever is in the way of each step.
    std::function<bool(Auto&, int, int)> fit = [&](Auto& c, int id, int depth) -> bool {
        if (c.is_fitted(id)) return true;
        const PartDef* d = def.part(id);
        if (!d || depth > 12) return false;
        for (int dep : d->attach_dep) {
            if (c.can_attach(id) || c.is_fitted(dep)) continue;
            if (d->amea) {  // any part sharing the dependency's mutex bits will do: try them in turn
                bool any = fit(c, dep, depth + 1);
                const PartDef* dd = def.part(dep);
                for (const auto& q : def.parts)
                    if (!any && dd && q.id != dep && (q.mutex & dd->mutex)) any = fit(c, q.id, depth + 1);
                if (!any) return false;
            } else if (!fit(c, dep, depth + 1)) {
                return false;
            }
        }
        for (int tries = 0; tries < 64 && c.conflict(id); ++tries) {  // what it swaps with comes off (and what blocks that)
            const int other = c.conflict(id)->id;
            if (c.remove(other)) continue;
            bool took = false;
            for (const auto& f : std::vector<FittedPart>(c.fitted()))
                if (f.id != other && c.remove(f.id)) { took = true; break; }
            if (!took) return false;
        }
        return c.attach(id, 3);
    };
    for (const auto& p : def.parts) {  // a stock part not on the stock car (nor swapping with one) must go on some way
        if (p.custom || a.is_fitted(p.id) || a.conflict(p.id)) continue;
        Auto c(def);
        if (fit(c, p.id, 0)) continue;  // it sits on an upgrade (the original's Hemi or monster kits)
        const FitCheck why = c.can_attach(p.id);
        std::string need;
        for (int o : why.parts) need += (need.empty() ? "" : " and ") + name_of(o);
        out.push_back({index_of(p.id), p.name + " can never go on" + (need.empty() ? "." : ": it needs " + need + " too.")});
    }
    // off, as many passes as it takes
    for (bool more = true; more;) {
        more = false;
        for (int id : stock)
            if (a.is_fitted(id) && a.remove(id)) more = true;
    }
    for (int id : stock)
        if (a.is_fitted(id)) {
            const FitCheck c = a.can_remove(id);
            std::string why;
            for (int o : c.parts) why += (why.empty() ? "" : ", ") + name_of(o);
            out.push_back({index_of(id), name_of(id) + " can't come off" + (why.empty() ? "." : " (waits on " + why + ").")});
        }
    // and back on
    for (bool more = true; more;) {
        more = false;
        for (int id : stock)
            if (!a.is_fitted(id) && a.attach(id, 3)) more = true;
    }
    for (int id : stock)
        if (!a.is_fitted(id)) {
            const FitCheck c = a.can_attach(id);
            std::string why;
            for (int o : c.parts) why += (why.empty() ? "" : ", ") + name_of(o);
            out.push_back({index_of(id), name_of(id) + " can't go back on" + (why.empty() ? "." : " (needs " + why + ").")});
        }
    for (const auto& p : def.parts) {
        if (!p.custom) continue;
        Auto c(def);
        if (!fit(c, p.id, 0)) {
            const FitCheck why = c.can_attach(p.id);
            std::string need;
            for (int o : why.parts) need += (need.empty() ? "" : " and ") + name_of(o);
            out.push_back({index_of(p.id), p.name + " (aftermarket) can never go on" + (need.empty() ? "." : ": it needs " + need + " too.")});
        }
    }
    return out;
}

int CarEditor::picker_at(float x, float y) const {
    const SDL_Rect& p = kPicker;
    if (x >= p.x + p.w - 80 && x < p.x + p.w - 10 && y >= p.y + p.h - 24 && y < p.y + p.h - 6) return -2;
    const float top = float(p.y + kHeaderH + 4);
    if (x < p.x || x >= p.x + p.w || y < top) return -1;
    int row = int((y - top) / kRowH);
    if (row >= picker_rows()) return -1;
    int i = picker_scroll + row;
    return i < picker_count() ? i : -1;
}

void CarEditor::picker_scroll_by(int rows) {
    picker_scroll = std::clamp(picker_scroll + rows, 0, std::max(0, picker_count() - picker_rows()));
}

void CarEditor::draw(Draw2D& d, const Fonts& f) const {
    // Page, title, frames. (The 3D view is drawn into kView by the game loop before this.)
    const SDL_Rect v = kView;
    d.fill_rect({0, 0, 640, float(v.y)}, kPage);
    d.fill_rect({0, float(v.y), float(v.x), float(v.h)}, kPage);
    d.fill_rect({float(v.x + v.w), float(v.y), float(640 - v.x - v.w), float(v.h)}, kPage);
    d.fill_rect({0, float(v.y + v.h), 640, float(480 - v.y - v.h)}, kPage);
    // the title is the CAR EDITOR mode tab (G7: the Editors' tabs along the top, drawn by the game)
    if (has_car_) {
        std::string t = def_.name + (car_.custom ? "" : "  (official)");
        f.dialog.draw(d, f.dialog.fit(t, 228), float(406), float(18));
    }
    d.frame_rect({float(v.x - 1), float(v.y - 1), float(v.w + 2), float(v.h + 2)}, kBlue);

    // Parts list.
    const SDL_Rect l = kList;
    d.fill_rect(fr(l), kWhite);
    d.fill_rect({float(l.x), float(l.y), float(l.w), float(kHeaderH)}, kHeader);
    d.frame_rect(fr(l), kBlue);
    d.fill_rect({float(l.x), float(l.y + kHeaderH), float(l.w), 1}, kBlue);
    std::string head = has_car_ ? "PARTS (" + std::to_string(def_.parts.size()) + ")" : "PARTS";
    if (addons()) {
        int n = 0;
        for (int i = 0; i < int(def_.parts.size()); ++i) n += is_addon(i) && !is_removed(i);
        head = "PARTS " + std::to_string(def_.parts.size()) + "   ADD-ONS " + std::to_string(n) + " (GREEN)";
    }
    if (rel_mode == Relation::needs_first) head = "NEEDS THESE ON FIRST";
    else if (rel_mode == Relation::off_first) head = "THESE COME OFF FIRST";
    else if (rel_mode == Relation::swaps_with) head = "SWAPS WITH THESE";
    f.tiny_black.draw(d, head, float(l.x + 6),
                      float(l.y + (kHeaderH - f.tiny_black.height()) / 2));
    const float top = float(l.y + kHeaderH + 2);
    for (int r = 0; r < rows_shown() && scroll + r < int(def_.parts.size()); ++r) {
        int i = scroll + r;
        const PartDef& p = def_.parts[size_t(i)];
        float y = top + float(r * kRowH);
        const bool addon = is_addon(i), gone = addon && is_removed(i);
        if (addon) d.fill_rect({float(l.x + 1), y, float(l.w - 2), float(kRowH)}, kAddon);
        if (i == selected) d.fill_rect({float(l.x + 1), y, float(l.w - 2), float(kRowH)}, kPick);
        const char tag = p.region == Region::engine ? 'E' : p.region == Region::body ? 'B' : 'R';
        if (rel_mode != Relation::none && i != selected) {  // tick boxes for the relation being changed
            SDL_FRect b{float(l.x + 4), y + 2, 9, 9};
            d.fill_rect(b, kWhite);
            d.frame_rect(b, kInk);
            if (related(selected, rel_mode, i)) d.fill_rect({b.x + 2, b.y + 2, 5, 5}, kInk);
        } else {
            f.tiny_black.draw(d, std::string(1, tag), float(l.x + 5), y + 2);
        }
        std::string name = p.name + (p.custom ? " *" : "") + (gone ? " (out)" : "");
        f.tiny_black.draw(d, f.tiny_black.fit(name, l.w - 28), float(l.x + 18), y + 2);
        if (gone) d.fill_rect({float(l.x + 18), y + 7, float(std::min(l.w - 28, f.tiny_black.width(name))), 1}, kInk);
    }
    if (int(def_.parts.size()) > rows_shown()) {  // scroll bar
        float track = float(l.h - kHeaderH - 4);
        float h = std::max(10.0f, track * float(rows_shown()) / float(def_.parts.size()));
        float y = top + (track - h) * float(scroll) / float(std::max(1, int(def_.parts.size()) - rows_shown()));
        d.fill_rect({float(l.x + l.w - 5), y, 3, h}, kBlue);
    }

    // Fields panel: the car, then the chosen part. Own cars get boxes to click; official ones just show values.
    const SDL_Rect in = kInfo;
    d.fill_rect(fr(in), kWhite);
    d.frame_rect(fr(in), kBlue);
    if (has_car_) {
        const BitmapFont& t = f.dialog;
        const int x = in.x + 6, y = in.y + 5;
        auto row = [&](int r) { return float(y + r * kRowStep); };
        const BitmapFont& lt = f.tiny_black;
        auto label = [&](const std::string& s, int dx, int r) { lt.draw(d, s, float(x + dx), row(r) + 5); };
        bool ed = editable();
        auto box = [&](const std::string& id, const std::string& value, bool active = false, bool small = false, bool on = false) {
            for (const auto& hot : hots())
                if (hot.id == id) {
                    SDL_FRect b = fr(hot.r);
                    if (ed || on) {
                        d.fill_rect(b, active ? kPick : kWhite);
                        d.frame_rect(b, active ? kInk : kBlue);
                    }
                    std::string v = value + (active && field_ != Field::none && (SDL_GetTicks() / 400) % 2 ? "_" : "");
                    if (v == "-" || v == "+") {  // the small font's - and + are dots: the dialog font's read better
                        if (v == "-") d.fill_rect({b.x + 3, b.y + 7, b.w - 6, 2}, kInk);
                        else { d.fill_rect({b.x + 3, b.y + 7, b.w - 6, 2}, kInk); d.fill_rect({b.x + b.w / 2 - 1, b.y + 4, 2, 8}, kInk); }
                    } else if (small) lt.draw(d, v, b.x + (b.w - float(lt.width(v))) / 2, b.y + 4);
                    else t.draw(d, t.fit(v, hot.r.w - 6), b.x + 3, b.y + 2);
                }
        };
        auto typed = [&](Field fl, const std::string& v) { return field_ == fl ? buffer_ : v; };
        label("Car", 0, 0);
        if (addons()) {
            t.draw(d, t.fit(def_.name, 220), float(x + 40), row(0) + 2);
            box("reset_addons", "RESET ADD-ONS", false, true, true);
        } else {
            box("car_name", typed(Field::car_name, def_.name), field_ == Field::car_name);
            label("Skill", 254, 0);
            box("skill-", "-", false, true);
            label(std::to_string(def_.min_skill), 320, 0);
            box("skill+", "+", false, true);
        }
        if (selected >= 0) {
            const PartDef& p = def_.parts[size_t(selected)];
            const bool addon = is_addon(selected), gone = is_removed(selected);
            ed = can_edit(selected);
            if (addon && place_mode && !gone) {
                label("Place " + p.name, 0, 1);
                box("place", "DONE", true, true);
                const PartPlace pl = place(selected);
                const Vec3 e = extent_of(p.mesh);
                const float ext[3] = {e.x, e.y, e.z};
                for (int w = 0; w < 3; ++w) {
                    label(kPlaceRow[w], 0, 2 + w);
                    for (int a = 0; a < 3; ++a) {
                        const int c = 44 + a * 112;
                        const std::string id = std::string("p") + "mts"[w] + char('0' + a);
                        label(std::string(1, "XYZ"[a]), c, 2 + w);
                        box(id + "-", "-", false, true);
                        const float v = w == 0 ? pl.move[size_t(a)] : w == 1 ? pl.turn[size_t(a)] : ext[a] * pl.size[size_t(a)];
                        const std::string vs = std::to_string(int(std::lround(v)));
                        lt.draw(d, vs, float(x + c + 53) - float(lt.width(vs)) / 2, row(2 + w) + 5);
                        box(id + "+", "+", false, true);
                    }
                }
                box("place_reset", "AS LOADED", false, true);
                label("Shift: small steps.  Arrows, PgUp/PgDn move it", 146, 5);
            } else {
                label("Part", 0, 1);
                box("part_name", typed(Field::part_name, p.name), field_ == Field::part_name);
                if (addon) {
                    const bool was = ed;
                    ed = true;
                    box("copy", "COPY", false, true);
                    box("remove", gone ? "RESTORE" : is_shipped(selected) ? "TAKE OUT" : "DELETE", gone, true);
                    ed = was;
                    if (!gone) box("place", "PLACE", false, true, true);
                }
                label("Tab", 0, 2);
                box("region", region_name(p.region));
                label("Price  $", 160, 2);
                box("cost_min", typed(Field::cost_min, std::to_string(int(std::lround(p.cost_min)))), field_ == Field::cost_min);
                label("to $", 284, 2);
                box("cost_max", typed(Field::cost_max, std::to_string(int(std::lround(p.cost_max)))), field_ == Field::cost_max);
                label("Special", 0, 3);
                box("special", special_name(p.special));
                label("Aftermarket", 220, 3);
                box("custom", p.custom ? "X" : "");
                box("store_size", p.store_size > 0 ? "SHELF " + std::to_string(p.store_size) : std::string("SHELF A"));
                auto count = [&](Relation r) {
                    int n = 0;
                    for (int i = 0; i < int(def_.parts.size()); ++i) n += related(selected, r, i);
                    return std::to_string(n);
                };
                label("Needs first  " + count(Relation::needs_first), 0, 4);
                box("rel_needs", rel_mode == Relation::needs_first ? "DONE" : "CHANGE", rel_mode == Relation::needs_first);
                label("Off first  " + count(Relation::off_first), 200, 4);
                box("rel_off", rel_mode == Relation::off_first ? "DONE" : "CHANGE", rel_mode == Relation::off_first);
                label("Swaps with  " + count(Relation::swaps_with), 0, 5);
                box("rel_swaps", rel_mode == Relation::swaps_with ? "DONE" : "CHANGE", rel_mode == Relation::swaps_with);
                label("Bolts  " + std::to_string(p.bolts.size()), 200, 5);
                box("bolts", bolt_mode ? "DONE" : "CHANGE", bolt_mode);
            }
        }
        std::string line;
        if (addons()) {  // the stock car as the game will have it: what job lengths go by
            const CarDef live = live_def();
            int stock = 0, bolts = 0;
            for (const auto& q : live.parts)
                if (!q.custom) { ++stock; bolts += int(q.bolts.size()); }
            // live job-length meter: the stock vehicle against a typical one of its type (data/kinds parts/bolts)
            const KindProfile& kp = kind_profile(def_.kind_id);
            const char* meter = bolts > kp.bolts[1] * 5 / 4 ? "  LONG JOBS" : bolts > kp.bolts[1] ? "  long-ish"
                                : bolts < kp.bolts[0] * 3 / 4 ? "  quick jobs" : "";
            line = (selected >= 0 ? "Part " + std::to_string(def_.parts[size_t(selected)].id) + "   " : std::string()) + "Stock " +
                   kp.noun + " " + std::to_string(stock) + " parts, " + std::to_string(bolts) + "/" + std::to_string(kp.bolts[1]) +
                   " bolts" + meter + "   skill " + std::to_string(def_.min_skill) + (dirty_ ? "   not saved" : "");
        } else {
            int custom_parts = int(std::count_if(def_.parts.begin(), def_.parts.end(), [](const PartDef& q) { return q.custom; }));
            std::string piece = selected >= 0 ? "Part " + std::to_string(def_.parts[size_t(selected)].id) + ", piece " +
                                                    def_.parts[size_t(selected)].mesh + "     " : "";
            line = piece + "Car id " + std::to_string(def_.id) + "   " + std::to_string(def_.parts.size()) + " parts (" +
                   std::to_string(custom_parts) + " aftermarket)" + (dirty_ ? "   not saved" : "");
        }
        f.tiny_black.draw(d, f.tiny_black.fit(line, in.w - 12), float(x), row(6) + 4);
    }
    if (!status.empty()) f.tiny_black.draw(d, f.tiny_black.fit(status, 170), 12, 452);

}

void CarEditor::draw_picker(Draw2D& d, const Fonts& f) const {
    // Open Car list over everything.
    if (picker_open) {
        const SDL_Rect p = kPicker;
        { Draw2D::RawScope raw(d); d.fill_rect({0, 0, float(d.layout.width()), 480}, {0, 0, 0, 90}); }  // the whole (wide) screen
        d.fill_rect(fr(p), kWhite);
        d.fill_rect({float(p.x), float(p.y), float(p.w), float(kHeaderH)}, kHeader);
        d.frame_rect(fr(p), kBlue);
        f.tiny_black.draw(d, !list_rows.empty() ? list_title : picker_import ? "IMPORT CAR" : "OPEN CAR", float(p.x + 6),
                          float(p.y + (kHeaderH - f.tiny_black.height()) / 2));
        if (about_part >= 0) {
            const std::string t = std::to_string(about_text.size()) + "/200";
            f.tiny_black.draw(d, t, float(p.x + p.w - 10 - f.tiny_black.width(t)), float(p.y + (kHeaderH - f.tiny_black.height()) / 2));
        } else if (!picker_find.empty()) {  // C9: what's been typed, and the rows that hold it are marked
            const std::string t = "Find: " + picker_find;
            f.tiny_black.draw(d, t, float(p.x + p.w - 10 - f.tiny_black.width(t)), float(p.y + (kHeaderH - f.tiny_black.height()) / 2));
        } else if (!list_rows.empty() || picker_count() > picker_rows()) {
            const std::string t = "Type to find";
            f.tiny_black.draw(d, t, float(p.x + p.w - 10 - f.tiny_black.width(t)), float(p.y + (kHeaderH - f.tiny_black.height()) / 2));
        }
        const float ptop = float(p.y + kHeaderH + 4);
        const std::string want = lower(picker_find);
        for (int r = 0; !want.empty() && r < picker_rows() && picker_scroll + r < picker_count(); ++r)
            if (lower(picker_row_text(picker_scroll + r)).find(want) != std::string::npos)
                d.fill_rect({float(p.x + 1), ptop + float(r * kRowH), 4, float(kRowH)}, kBlue);
        for (int r = 0; !list_rows.empty() && r < picker_rows() && picker_scroll + r < int(list_rows.size()); ++r)
            f.tiny_black.draw(d, f.tiny_black.fit(list_rows[size_t(picker_scroll + r)], p.w - 20), float(p.x + 8), ptop + float(r * kRowH) + 2);
        if (picker_import && list_rows.empty()) {
            if (import_files.empty()) {
                f.tiny_black.draw(d, "No .ghshare, .spec, .3ds, .gltf, .glb or .obj files in", float(p.x + 8), ptop + 2);
                f.tiny_black.draw(d, f.tiny_black.fit(import_dir, p.w - 16), float(p.x + 8), ptop + 2 + kRowH);
            }
            for (int r = 0; r < picker_rows() && picker_scroll + r < int(import_files.size()); ++r) {
                const fs::path fp = u8path(import_files[size_t(picker_scroll + r)]);
                std::error_code ec;
                std::string shown = u8str(fs::relative(fp, u8path(import_dir), ec));
                if (ec || shown.empty()) shown = u8str(fp.filename());
                const std::string ext = lower(u8str(fp.extension()));
                const char* kind = ext == ".ghshare" ? "Shared vehicle" : ext == ".spec" ? "SpecEd" : ext == ".3ds" ? "3D Studio" : ext == ".obj" ? "OBJ" : "glTF";
                float y = ptop + float(r * kRowH);
                f.tiny_black.draw(d, f.tiny_black.fit(shown, p.w - 120), float(p.x + 8), y + 2);
                f.tiny_black.draw(d, kind, float(p.x + p.w - 100), y + 2);
            }
        }
        for (int r = 0; !picker_import && list_rows.empty() && r < picker_rows() && picker_scroll + r < int(cars_.size()); ++r) {
            const EditorCar& c = cars_[size_t(picker_scroll + r)];
            float y = ptop + float(r * kRowH);
            if (has_car_ && c.folder == car_.folder && c.custom == car_.custom)
                d.fill_rect({float(p.x + 1), y, float(p.w - 2), float(kRowH)}, kPick);
            f.tiny_black.draw(d, f.tiny_black.fit(c.name, p.w - 120), float(p.x + 8), y + 2);
            f.tiny_black.draw(d, c.custom ? "yours" : "official", float(p.x + p.w - 100), y + 2);
        }
        SDL_FRect close{float(p.x + p.w - 80), float(p.y + p.h - 24), 70, 18};
        d.fill_rect(close, kWhite);
        d.frame_rect(close, kInk);
        int w = f.tiny_black.width("CLOSE");
        f.tiny_black.draw(d, "CLOSE", close.x + (close.w - float(w)) / 2, close.y + (close.h - float(f.tiny_black.height())) / 2);
    }
}

}  // namespace gh
