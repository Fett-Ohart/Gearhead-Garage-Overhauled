#include "editor.h"

#include "import.h"

#include <algorithm>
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
// The sign-in screen's colours: white page, blue rules, dark ink.
constexpr SDL_Color kPage{242, 244, 252, 255}, kWhite{255, 255, 255, 255}, kBlue{92, 104, 200, 255},
    kHeader{214, 220, 246, 255}, kPick{196, 206, 246, 255}, kInk{24, 24, 32, 255};

SDL_FRect fr(const SDL_Rect& r) { return {float(r.x), float(r.y), float(r.w), float(r.h)}; }

std::string lower(std::string s) {
    for (auto& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    return s;
}

std::string money(float v) { return "$" + std::to_string(int(std::lround(v))); }
}  // namespace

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
        if (j.value("kind", std::string()) == "bike") rows.back().second["kind"] = "bike";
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
    def_ = std::move(d);
    car_ = car;
    has_car_ = true;
    selected = -1;
    scroll = 0;
    status.clear();
    undo_.clear();
    dirty_ = false;
    field_ = Field::none;
    rel_mode = Relation::none;
    bolt_mode = false;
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
    if (selected >= int(def_.parts.size())) selected = -1;
}

void CarEditor::begin_edit() {
    undo_.push_back(doc_);
    if (undo_.size() > 200) undo_.erase(undo_.begin());
}

bool CarEditor::undo() {
    if (undo_.empty() || !editable()) return false;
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
nlohmann::json id_list_json(const std::vector<int>& ids) {
    if (ids.empty()) return {{"bytes", 0}};  // how the converter writes an empty list
    return {{"ints", ids}, {"floats", std::vector<float>(ids.size(), 0.0f)}};
}
}  // namespace

#define GH_EDIT_GUARD(part) if (!editable() || (part) < 0 || (part) >= int(def_.parts.size())) return
#define GH_EDIT_DONE reparse(); dirty_ = true; ++version_

void CarEditor::set_car_name(const std::string& name) {
    if (!editable() || name.empty() || name == def_.name) return;
    begin_edit();
    doc_["name"] = name;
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
    if (!editable() || part < 0 || part >= int(def_.parts.size())) return false;
    if (def_.parts[size_t(part)].bolts.size() >= 32) { status = "A part can have 32 bolts at most."; return false; }
    begin_edit();
    // Like the converter: the floats, and the same bits as ints (the original stores raw 4-byte values).
    nlohmann::json ints = nlohmann::json::array(), floats = nlohmann::json::array();
    for (float v : at) {
        int32_t bits = 0;
        std::memcpy(&bits, &v, 4);
        ints.push_back(bits);
        floats.push_back(double(v));
    }
    doc_["parts"][doc_index_[size_t(part)]]["record"].push_back(
        {{"tag", tag::PD_BOLT}, {"value", {{"ints", ints}, {"floats", floats}}}});
    GH_EDIT_DONE;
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
        uint32_t am = a.mutex, bm = b.mutex;
        if (on) {
            bm &= ~am;
        } else {
            if (am == 0) {
                uint32_t used = 0;
                for (const auto& p : def_.parts) used |= p.mutex;
                for (int bit = 0; bit < 32; ++bit)
                    if (!(used & (1u << bit))) { am = 1u << bit; break; }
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

// ---- the fields panel ----

namespace {
constexpr int kRowStep = 19;
const char* special_name(int s) {
    static const char* names[5] = {"Nothing special", "Engine block", "Starter", "Spins when running", "Accessory"};
    return names[std::clamp(s, 0, 4)];
}
}  // namespace

std::vector<CarEditor::Hot> CarEditor::hots() const {
    std::vector<Hot> h;
    if (!has_car_) return h;
    const int x = kInfo.x + 6, y = kInfo.y + 5;
    auto row = [&](int r) { return y + r * kRowStep; };
    h.push_back({{x + 40, row(0), 200, 16}, "car_name"});
    h.push_back({{x + 300, row(0), 14, 16}, "skill-"});
    h.push_back({{x + 334, row(0), 14, 16}, "skill+"});
    if (selected < 0) return h;
    h.push_back({{x + 40, row(1), 250, 16}, "part_name"});
    h.push_back({{x + 40, row(2), 110, 16}, "region"});
    h.push_back({{x + 222, row(2), 56, 16}, "cost_min"});
    h.push_back({{x + 316, row(2), 56, 16}, "cost_max"});
    h.push_back({{x + 52, row(3), 150, 16}, "special"});
    h.push_back({{x + 310, row(3), 16, 16}, "custom"});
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
        if (!editable()) { status = "Official cars can't be changed. SAVE COPY makes one of your own."; return true; }
        const std::string& id = hot.id;
        auto start = [&](Field f, std::string text) {
            field_ = f;
            buffer_ = std::move(text);
            fresh_ = true;  // the first key typed replaces the old text
            rel_mode = Relation::none;
        };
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
        else if (id == "bolts") { bolt_mode = !bolt_mode; rel_mode = Relation::none; }
        else {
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

bool CarEditor::import_car(const std::string& file, const std::string& custom_root, std::string& out_folder,
                           std::string& error) {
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
    nlohmann::json j = doc_;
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
    f.signin.draw(d, "CAR EDITOR", 12, 14);
    if (has_car_) {
        std::string t = def_.name + (car_.custom ? "" : "  (official)");
        f.dialog.draw(d, f.dialog.fit(t, 250), float(220), float(18));
    }
    d.frame_rect({float(v.x - 1), float(v.y - 1), float(v.w + 2), float(v.h + 2)}, kBlue);

    // Parts list.
    const SDL_Rect l = kList;
    d.fill_rect(fr(l), kWhite);
    d.fill_rect({float(l.x), float(l.y), float(l.w), float(kHeaderH)}, kHeader);
    d.frame_rect(fr(l), kBlue);
    d.fill_rect({float(l.x), float(l.y + kHeaderH), float(l.w), 1}, kBlue);
    std::string head = has_car_ ? "PARTS (" + std::to_string(def_.parts.size()) + ")" : "PARTS";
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
        std::string name = p.name + (p.custom ? " *" : "");
        f.tiny_black.draw(d, f.tiny_black.fit(name, l.w - 28), float(l.x + 18), y + 2);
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
        const bool ed = editable();
        const BitmapFont& t = f.dialog;
        const int x = in.x + 6, y = in.y + 5;
        auto row = [&](int r) { return float(y + r * kRowStep); };
        const BitmapFont& lt = f.tiny_black;
        auto label = [&](const std::string& s, int dx, int r) { lt.draw(d, s, float(x + dx), row(r) + 5); };
        auto box = [&](const std::string& id, const std::string& value, bool active = false, bool small = false) {
            for (const auto& hot : hots())
                if (hot.id == id) {
                    SDL_FRect b = fr(hot.r);
                    if (ed) {
                        d.fill_rect(b, active ? kPick : kWhite);
                        d.frame_rect(b, active ? kInk : kBlue);
                    }
                    std::string v = value + (active && field_ != Field::none && (SDL_GetTicks() / 400) % 2 ? "_" : "");
                    if (small) lt.draw(d, v, b.x + (b.w - float(lt.width(v))) / 2, b.y + 4);
                    else t.draw(d, t.fit(v, hot.r.w - 6), b.x + 3, b.y + 2);
                }
        };
        auto typed = [&](Field fl, const std::string& v) { return field_ == fl ? buffer_ : v; };
        label("Car", 0, 0);
        box("car_name", typed(Field::car_name, def_.name), field_ == Field::car_name);
        label("Skill", 254, 0);
        box("skill-", "-", false, true);
        label(std::to_string(def_.min_skill), 320, 0);
        box("skill+", "+", false, true);
        if (selected >= 0) {
            const PartDef& p = def_.parts[size_t(selected)];
            label("Part", 0, 1);
            box("part_name", typed(Field::part_name, p.name), field_ == Field::part_name);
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
        int custom_parts = int(std::count_if(def_.parts.begin(), def_.parts.end(), [](const PartDef& q) { return q.custom; }));
        std::string piece = selected >= 0 ? "Part " + std::to_string(def_.parts[size_t(selected)].id) + ", piece " +
                                                def_.parts[size_t(selected)].mesh + "     " : "";
        f.tiny_black.draw(d, piece + "Car id " + std::to_string(def_.id) + "   " + std::to_string(def_.parts.size()) + " parts (" +
                                 std::to_string(custom_parts) + " aftermarket)" + (dirty_ ? "   not saved" : ""),
                          float(x), row(6) + 4);
    }
    if (!status.empty()) f.tiny_black.draw(d, f.tiny_black.fit(status, 170), 12, 452);

}

void CarEditor::draw_picker(Draw2D& d, const Fonts& f) const {
    // Open Car list over everything.
    if (picker_open) {
        const SDL_Rect p = kPicker;
        d.fill_rect({0, 0, 640, 480}, {0, 0, 0, 90});
        d.fill_rect(fr(p), kWhite);
        d.fill_rect({float(p.x), float(p.y), float(p.w), float(kHeaderH)}, kHeader);
        d.frame_rect(fr(p), kBlue);
        f.tiny_black.draw(d, picker_import ? "IMPORT CAR" : "OPEN CAR", float(p.x + 6), float(p.y + (kHeaderH - f.tiny_black.height()) / 2));
        const float ptop = float(p.y + kHeaderH + 4);
        if (picker_import) {
            if (import_files.empty()) {
                f.tiny_black.draw(d, "No .spec, .3ds, .gltf, .glb or .obj files in", float(p.x + 8), ptop + 2);
                f.tiny_black.draw(d, f.tiny_black.fit(import_dir, p.w - 16), float(p.x + 8), ptop + 2 + kRowH);
            }
            for (int r = 0; r < picker_rows() && picker_scroll + r < int(import_files.size()); ++r) {
                const fs::path fp = u8path(import_files[size_t(picker_scroll + r)]);
                std::error_code ec;
                std::string shown = u8str(fs::relative(fp, u8path(import_dir), ec));
                if (ec || shown.empty()) shown = u8str(fp.filename());
                const std::string ext = lower(u8str(fp.extension()));
                const char* kind = ext == ".spec" ? "SpecEd" : ext == ".3ds" ? "3D Studio" : ext == ".obj" ? "OBJ" : "glTF";
                float y = ptop + float(r * kRowH);
                f.tiny_black.draw(d, f.tiny_black.fit(shown, p.w - 120), float(p.x + 8), y + 2);
                f.tiny_black.draw(d, kind, float(p.x + p.w - 100), y + 2);
            }
        }
        for (int r = 0; !picker_import && r < picker_rows() && picker_scroll + r < int(cars_.size()); ++r) {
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
