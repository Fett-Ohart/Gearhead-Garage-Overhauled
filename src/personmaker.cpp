// G6 Person maker: see personmaker.h.
#include "personmaker.h"

#include <algorithm>
#include <filesystem>
#include <fstream>

#include "modeler.h"
#include "u8path.h"

namespace gh {
namespace {

struct Named { uint32_t c; const char* name; };
const std::vector<Named>& hair_colors() {
    static const std::vector<Named> v = {{0x161210, "black"}, {0x3a2416, "dark brown"}, {0x5a3a22, "brown"}, {0x7a4a2a, "chestnut"},
                                         {0xc0904a, "blond"}, {0x8a3a1a, "red"}, {0x6a625a, "graying"}, {0xb8b4ae, "gray"},
                                         {0xd8d6d0, "white"}};
    return v;
}
const std::vector<Named>& cloth_colors() {
    static const std::vector<Named> v = {{0x3a5070, "blue"}, {0x24365a, "navy"}, {0x7a2a22, "red"}, {0x8a7a52, "khaki"},
                                         {0x4a5a30, "olive"}, {0x66666a, "gray"}, {0x2a2a2e, "black"}, {0xd8d2c0, "cream"},
                                         {0x5a3a26, "brown"}, {0xc86a1a, "orange"}, {0xd4a62a, "mustard"}, {0x3c6e6e, "teal"},
                                         {0x6e2e4a, "plum"}, {0x2c3a52, "denim"}, {0x9e9a8e, "stone"}};
    return v;
}
const std::vector<std::string>& hairs() {
    static const std::vector<std::string> v = {"short", "long", "ponytail", "bun", "curly", "slick", "spiky", "bob", "combover", "mohawk", "bald"};
    return v;
}
const std::vector<std::string>& hats() {
    static const std::vector<std::string> v = {"none", "cap", "cowboy", "flatcap", "beanie", "sunhat", "bandana", "hardhat", "police", "ranger"};
    return v;
}
const std::vector<std::string>& tops() {
    static const std::vector<std::string> v = {"tshirt", "flannel", "workjacket", "overalls", "coverall", "hoodie", "vest", "blouse",
                                               "blazer", "suit", "uniform", "racing"};
    return v;
}
const std::vector<std::string>& beards() {
    static const std::vector<std::string> v = {"none", "stubble", "full", "moustache", "handlebar", "goatee"};
    return v;
}
const std::vector<std::string>& glasses() { static const std::vector<std::string> v = {"none", "round", "shades"}; return v; }
const std::vector<std::string>& earrings() { static const std::vector<std::string> v = {"none", "gold", "silver", "pearl"}; return v; }

const char* kFirstM[] = {"Earl", "Dale", "Rusty", "Hank", "Lloyd", "Marty", "Wes", "Gus", "Roy", "Duane", "Leon", "Cal", "Vern", "Otis", "Ray", "Bud"};
const char* kFirstF[] = {"Darla", "June", "Peg", "Rita", "Lorene", "Bev", "Connie", "Faye", "Wanda", "Trish", "Dot", "Marla", "Jolene", "Nell", "Sue", "Gwen"};
const char* kLast[] = {"Haskins", "Pruitt", "Ledbetter", "Moody", "Spivey", "Tate", "Cobb", "Willard", "Dunlap", "Rucker", "Fenton", "Boggs",
                       "Mercer", "Sutter", "Coyle", "Ames"};

template <class T> int index_of(const std::vector<T>& v, const T& x) {
    for (size_t i = 0; i < v.size(); ++i) if (v[i] == x) return int(i);
    return 0;
}
int color_index(const std::vector<Named>& v, uint32_t c) {
    int best = 0;
    long long bd = 1LL << 40;  // long is 32-bit on Windows
    for (size_t i = 0; i < v.size(); ++i) {
        const long dr = long((v[i].c >> 16) & 255) - long((c >> 16) & 255), dg = long((v[i].c >> 8) & 255) - long((c >> 8) & 255),
                   db = long(v[i].c & 255) - long(c & 255);
        const long d = dr * dr + dg * dg + db * db;
        if (d < bd) { bd = d; best = int(i); }
    }
    return best;
}
int wrap(int i, int n) { return ((i % n) + n) % n; }
std::string nice(std::string s) {  // "workjacket" -> "Work jacket" for the rows
    static const std::map<std::string, std::string> m = {
        {"tshirt", "T-shirt"}, {"workjacket", "Work jacket"}, {"flatcap", "Flat cap"}, {"sunhat", "Sun hat"}, {"hardhat", "Hard hat"},
        {"combover", "Comb-over"}, {"none", "None"}, {"police", "Police cap"}, {"ranger", "Ranger hat"}, {"racing", "Racing jacket"},
        {"coverall", "Coveralls"}, {"cap", "Ball cap"}, {"cowboy", "Cowboy hat"}};
    if (auto it = m.find(s); it != m.end()) return it->second;
    if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0])));
    return s;
}
std::string cap_name(const char* s) { std::string t = s; if (!t.empty()) t[0] = char(std::toupper(static_cast<unsigned char>(t[0]))); return t; }
std::string made_up_name(bool woman, uint32_t seed) {
    const uint32_t h = seed * 2654435761u + 12345u;
    return std::string(woman ? kFirstF[h % 16] : kFirstM[h % 16]) + " " + kLast[(h >> 8) % 16];
}
}  // namespace

std::string person_name(const PersonLook& p) {
    if (p.extra.is_object())
        if (auto it = p.extra.find("name"); it != p.extra.end() && it->is_string()) return it->get<std::string>();
    return {};
}

static bool has_role(const PersonLook& p, const char* role) {
    if (!p.extra.is_object()) return false;
    auto it = p.extra.find("roles");
    if (it == p.extra.end() || !it->is_array()) return false;
    for (const auto& r : *it) if (r.is_string() && r.get<std::string>() == role) return true;
    return false;
}
bool person_in_crowd(const PersonLook& p) { return has_role(p, "crowd"); }
bool person_in_crew(const PersonLook& p) { return has_role(p, "crew"); }

std::vector<PersonRow> person_rows(const PersonLook& p) {
    static const char* ages[] = {"Young", "Grown-up", "Senior"};
    static const char* builds[] = {"Slim", "Average", "Heavy"};
    const bool crowd = person_in_crowd(p), crew = person_in_crew(p);
    std::vector<PersonRow> v = {
        {"name", "Name", person_name(p).empty() ? "(none)" : person_name(p)},
        {"sex", "Man or woman", p.woman ? "Woman" : "Man"},
        {"age", "Age", p.teen ? "Teen" : ages[std::clamp(p.age, 0, 2)]},
        {"build", "Build", builds[std::clamp(p.build, 0, 2)]},
        {"skin", "Skin", std::to_string(p.skin + 1) + " of 6"},
        {"hair", "Hair", nice(p.hair)},
        {"hair_color", "Hair color", cap_name(hair_colors()[size_t(color_index(hair_colors(), p.hair_colour))].name)},
    };
    if (!p.woman) v.push_back({"beard", "Beard", nice(p.beard)});
    v.push_back({"glasses", "Glasses", nice(p.glasses)});
    v.push_back({"earrings", "Earrings", nice(p.earrings)});
    v.push_back({"hat", "Hat", nice(p.hat)});
    if (p.hat != "none") v.push_back({"hat_color", "Hat color", cap_name(cloth_colors()[size_t(color_index(cloth_colors(), p.hat_colour))].name)});
    v.push_back({"top", "Top", nice(p.top)});
    v.push_back({"top_color", "Top color", cap_name(cloth_colors()[size_t(color_index(cloth_colors(), p.top_colour))].name)});
    v.push_back({"legs_color", "Pants color", cap_name(cloth_colors()[size_t(color_index(cloth_colors(), p.legs_colour))].name)});
    v.push_back({"use", "Shows up in", crowd && crew ? "Auction crowd and crew ads" : crew ? "Crew ads" : crowd ? "Auction crowd" : "Nowhere yet"});
    v.push_back({"random", "Random look", "(keeps the name)"});
    return v;
}

bool person_step(PersonLook& p, const std::string& id, int dir, uint32_t seed) {
    dir = dir < 0 ? -1 : 1;
    auto step_str = [&](const std::vector<std::string>& list, std::string& v) { v = list[size_t(wrap(index_of(list, v) + dir, int(list.size())))]; };
    auto step_col = [&](const std::vector<Named>& list, uint32_t& c) { c = list[size_t(wrap(color_index(list, c) + dir, int(list.size())))].c; };
    if (!p.extra.is_object()) p.extra = nlohmann::json::object();
    if (id == "name") p.extra["name"] = made_up_name(p.woman, seed);
    else if (id == "sex") {
        p.woman = !p.woman;
        if (p.woman) p.beard = "none";
    } else if (id == "age") {  // teen, young, grown-up, senior
        int a = p.teen ? 0 : p.age + 1;
        a = wrap(a + dir, 4);
        p.teen = a == 0;
        p.age = a == 0 ? 0 : a - 1;
    } else if (id == "build") p.build = wrap(p.build + dir, 3);
    else if (id == "skin") p.skin = wrap(p.skin + dir, 6);
    else if (id == "hair") step_str(hairs(), p.hair);
    else if (id == "hair_color") step_col(hair_colors(), p.hair_colour);
    else if (id == "beard") step_str(beards(), p.beard);
    else if (id == "glasses") step_str(glasses(), p.glasses);
    else if (id == "earrings") step_str(earrings(), p.earrings);
    else if (id == "hat") step_str(hats(), p.hat);
    else if (id == "hat_color") step_col(cloth_colors(), p.hat_colour);
    else if (id == "top") step_str(tops(), p.top);
    else if (id == "top_color") step_col(cloth_colors(), p.top_colour);
    else if (id == "legs_color") step_col(cloth_colors(), p.legs_colour);
    else if (id == "use") {  // crowd -> crew -> both -> crowd
        const bool crowd = person_in_crowd(p), crew = person_in_crew(p);
        const int now = crowd && crew ? 2 : crew ? 1 : 0;
        const int next = wrap(now + dir, 3);
        nlohmann::json roles = nlohmann::json::array();
        if (next != 1) roles.push_back("crowd");
        if (next != 0) roles.push_back("crew");
        p.extra["roles"] = roles;
    } else if (id == "random") {
        PersonLook r = person_look(seed);
        r.id = p.id;
        r.extra = p.extra;
        if (r.woman != p.woman && person_name(p).empty() == false) r.woman = p.woman;  // keep who the name belongs to
        if (r.woman) r.beard = "none";
        p = r;
    } else return false;
    return true;
}

PersonLook new_own_person(uint32_t seed) {
    PersonLook p = person_look(seed);
    p.extra = nlohmann::json::object();
    p.extra["name"] = made_up_name(p.woman, seed);
    p.extra["kind"] = "own";
    p.extra["roles"] = nlohmann::json::array({"crowd"});
    return p;
}

Model person_display_model(const PersonLook& p) {
    Model m = make_person(p, "person");
    std::map<std::string, Mat4> xf;
    person_pose_nodes(p, "person", pose_standing(0), xf);
    // people face -z, x to their right; turned to face +x (a car's front) and scaled to car units on the ground
    const Mat4 place = translate({0, kGroundY, 0}) * rotate({0, 1, 0}, -1.5707963f);
    Mat4 s;
    s.at(0, 0) = s.at(1, 1) = s.at(2, 2) = kPersonScale;
    const Mat4 base = place * s;
    m.min = {1e30f, 1e30f, 1e30f};
    m.max = {-1e30f, -1e30f, -1e30f};
    for (const auto& dp : m.parts) {
        const auto it = xf.find(dp.node);
        const Mat4 t = it != xf.end() ? base * it->second : base;
        for (uint32_t i = dp.first; i < dp.first + dp.count && i < m.vertices.size(); ++i) {
            Vertex& v = m.vertices[i];
            const Vec3 q = t.point({v.pos[0], v.pos[1], v.pos[2]});
            const Vec3 n = normalize(t.direction({v.normal[0], v.normal[1], v.normal[2]}));
            v.pos[0] = q.x; v.pos[1] = q.y; v.pos[2] = q.z;
            v.normal[0] = n.x; v.normal[1] = n.y; v.normal[2] = n.z;
            m.min = {std::min(m.min.x, q.x), std::min(m.min.y, q.y), std::min(m.min.z, q.z)};
            m.max = {std::max(m.max.x, q.x), std::max(m.max.y, q.y), std::max(m.max.z, q.z)};
        }
    }
    for (auto& dp : m.parts) dp.node = "~" + dp.node;  // not pickable as model pieces
    return m;
}

bool save_own_person(const std::string& dir, const std::string& stem, const PersonLook& p, std::string& error) {
    std::error_code ec;
    std::filesystem::create_directories(u8path(dir), ec);
    PersonLook q = p;
    if (q.id.empty()) q.id = "own_" + stem;
    std::ofstream out(u8path(dir) / u8path(stem + ".json"), std::ios::binary);
    if (!out) { error = "can't write " + stem + ".json"; return false; }
    out << person_look_to_json(q).dump(1) << "\n";
    return bool(out);
}

bool load_own_person(const std::string& dir, const std::string& stem, PersonLook& out, std::string& error) {
    std::ifstream in(u8path(dir) / u8path(stem + ".json"), std::ios::binary);
    const nlohmann::json j = nlohmann::json::parse(in, nullptr, false);
    if (j.is_discarded() || !j.is_object()) { error = "can't read " + stem + ".json"; return false; }
    out = person_look_from_json(j);
    return true;
}

std::vector<std::string> own_people_files(const std::string& dir) {
    std::vector<std::string> v;
    std::error_code ec;
    for (const auto& e : std::filesystem::directory_iterator(u8path(dir), ec))
        if (e.is_regular_file() && e.path().extension() == ".json") v.push_back(u8str(e.path().stem()));
    std::sort(v.begin(), v.end());
    return v;
}

std::vector<PersonLook> own_crowd_people(const std::string& dir) {
    std::vector<PersonLook> v;
    for (const auto& s : own_people_files(dir)) {
        PersonLook p;
        std::string err;
        if (load_own_person(dir, s, p, err) && person_in_crowd(p)) v.push_back(p);
    }
    return v;
}

}  // namespace gh
