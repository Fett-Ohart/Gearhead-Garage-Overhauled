#include "editor.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <set>

#include "draw2d.h"
#include "font.h"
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
    picker_scroll = std::clamp(picker_scroll, 0, std::max(0, int(cars_.size()) - picker_rows()));
}

bool CarEditor::open(const AssetPack& from, const EditorCar& car, std::string& error) {
    auto j = from.load_json("cars/" + car.folder + "/car.json");
    CarDef d;
    if (!j || !load_cardef(from, car.folder, d, error)) {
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
    if (selected < 0) return;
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
    return i < int(cars_.size()) ? i : -1;
}

void CarEditor::picker_scroll_by(int rows) {
    picker_scroll = std::clamp(picker_scroll + rows, 0, std::max(0, int(cars_.size()) - picker_rows()));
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
        f.dialog.draw(d, f.dialog.fit(t, 380), float(240), float(18));
    }
    d.frame_rect({float(v.x - 1), float(v.y - 1), float(v.w + 2), float(v.h + 2)}, kBlue);

    // Parts list.
    const SDL_Rect l = kList;
    d.fill_rect(fr(l), kWhite);
    d.fill_rect({float(l.x), float(l.y), float(l.w), float(kHeaderH)}, kHeader);
    d.frame_rect(fr(l), kBlue);
    d.fill_rect({float(l.x), float(l.y + kHeaderH), float(l.w), 1}, kBlue);
    f.tiny_black.draw(d, has_car_ ? "PARTS (" + std::to_string(def_.parts.size()) + ")" : "PARTS", float(l.x + 6),
                      float(l.y + (kHeaderH - f.tiny_black.height()) / 2));
    const float top = float(l.y + kHeaderH + 2);
    for (int r = 0; r < rows_shown() && scroll + r < int(def_.parts.size()); ++r) {
        int i = scroll + r;
        const PartDef& p = def_.parts[size_t(i)];
        float y = top + float(r * kRowH);
        if (i == selected) d.fill_rect({float(l.x + 1), y, float(l.w - 2), float(kRowH)}, kPick);
        const char tag = p.region == Region::engine ? 'E' : p.region == Region::body ? 'B' : 'R';
        f.tiny_black.draw(d, std::string(1, tag), float(l.x + 5), y + 2);
        std::string name = p.name + (p.custom ? " *" : "");
        f.tiny_black.draw(d, f.tiny_black.fit(name, l.w - 28), float(l.x + 18), y + 2);
    }
    if (int(def_.parts.size()) > rows_shown()) {  // scroll bar
        float track = float(l.h - kHeaderH - 4);
        float h = std::max(10.0f, track * float(rows_shown()) / float(def_.parts.size()));
        float y = top + (track - h) * float(scroll) / float(std::max(1, int(def_.parts.size()) - rows_shown()));
        d.fill_rect({float(l.x + l.w - 5), y, 3, h}, kBlue);
    }

    // Info strip: the car, then the chosen part.
    const SDL_Rect in = kInfo;
    d.fill_rect(fr(in), kWhite);
    d.frame_rect(fr(in), kBlue);
    const float lh = float(f.dialog.height() + 2);
    if (has_car_) {
        int custom_parts = int(std::count_if(def_.parts.begin(), def_.parts.end(), [](const PartDef& p) { return p.custom; }));
        std::string line = "Car id " + std::to_string(def_.id) + "    for sale from skill level " +
                           std::to_string(def_.min_skill) + "    " + std::to_string(def_.parts.size()) + " parts (" +
                           std::to_string(custom_parts) + " aftermarket)";
        f.dialog.draw(d, f.dialog.fit(line, in.w - 12), float(in.x + 6), float(in.y + 4));
        if (selected >= 0) {
            const PartDef& p = def_.parts[size_t(selected)];
            std::string a = p.name + "  -  " + region_name(p.region) + "  -  " + money(p.cost_min) + " to " +
                            money(p.cost_max) + "  -  " + std::to_string(p.bolts.size()) + " bolts";
            f.dialog.draw(d, f.dialog.fit(a, in.w - 12), float(in.x + 6), float(in.y + 4) + lh);
            std::string b = "Part " + std::to_string(p.id) + "    model piece " + p.mesh;
            if (!p.attach_dep.empty()) b += "    needs " + std::to_string(p.attach_dep.size()) + " parts on first";
            f.dialog.draw(d, f.dialog.fit(b, in.w - 12), float(in.x + 6), float(in.y + 4) + 2 * lh);
        }
    }
    if (!status.empty()) f.tiny_black.draw(d, f.tiny_black.fit(status, 350), 12, 452);

}

void CarEditor::draw_picker(Draw2D& d, const Fonts& f) const {
    // Open Car list over everything.
    if (picker_open) {
        const SDL_Rect p = kPicker;
        d.fill_rect({0, 0, 640, 480}, {0, 0, 0, 90});
        d.fill_rect(fr(p), kWhite);
        d.fill_rect({float(p.x), float(p.y), float(p.w), float(kHeaderH)}, kHeader);
        d.frame_rect(fr(p), kBlue);
        f.tiny_black.draw(d, "OPEN CAR", float(p.x + 6), float(p.y + (kHeaderH - f.tiny_black.height()) / 2));
        const float ptop = float(p.y + kHeaderH + 4);
        for (int r = 0; r < picker_rows() && picker_scroll + r < int(cars_.size()); ++r) {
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
