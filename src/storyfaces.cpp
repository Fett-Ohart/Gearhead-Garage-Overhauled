#include "storyfaces.h"

#include <cctype>
#include <cstdlib>
#include <map>
#include <vector>

namespace gh {

namespace {
// The first chapter's pictures, two per customer (img000 sad, img001 happy, img002 the next customer...).
const std::map<std::string, std::vector<const char*>>& chapter_faces() {
    static const std::map<std::string, std::vector<const char*>> m = {
        {"cab", {"cigar", "raul", "cap", "pat"}},
        {"ecoline", {"sailor", "biker", "shaft", "drcranky", "biff"}},
        {"escort", {"julie", "meat", "cop", "burgle", "frizz", "granny2"}},
        {"f150", {"fatboy"}},
        {"fairmont", {"leia", "cowboy"}},
        {"mustang", {"granny", "worker"}},
        {"tbird", {"sneed", "fonz"}},
        {"tutorial", {"annie", "pat", "mort", "bach", "joe", "jack", "foxy", "meat", "granny2"}},
    };
    return m;
}
// Old face names whose painted person has another id.
std::string person_id(const std::string& face) {
    if (face == "hank") return "old_hank";
    if (face == "pickett") return "mrs_pickett";
    return face;
}
}  // namespace

OldFace old_face(const std::string& image) {
    std::string s = image;
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    if (s.rfind("jobs/random/", 0) == 0 && s.size() > 18) {
        const std::string f = s.substr(12);
        const size_t dash = f.rfind('-');
        if (dash == std::string::npos || dash + 1 >= f.size()) return {};
        return {person_id(f.substr(0, dash)), f[dash + 1] == 'h' ? "happy" : "worried"};
    }
    if (s.rfind("jobs/", 0) == 0) {
        const size_t slash = s.find('/', 5);
        if (slash == std::string::npos || s.compare(slash + 1, 3, "img") != 0) return {};
        const auto it = chapter_faces().find(s.substr(5, slash - 5));
        if (it == chapter_faces().end()) return {};
        const int n = std::atoi(s.c_str() + slash + 4);
        if (n < 0 || size_t(n / 2) >= it->second.size()) return {};
        return {person_id(it->second[size_t(n / 2)]), n % 2 ? "happy" : "worried"};
    }
    return {};
}

std::string painted_for_old(const std::string& image, const std::function<bool(const std::string&)>& exists) {
    const OldFace f = old_face(image);
    if (f.id.empty()) return {};
    const std::string dir = "faces/people/" + f.id + "/";
    for (const std::string& m : {f.mood, std::string(f.mood == "happy" ? "happy" : "neutral"), std::string("neutral")})
        if (exists(dir + m + ".jpg")) return dir + m + ".jpg";
    return {};
}

std::string painted_for_person(const std::string& person, const std::string& image, const std::function<bool(const std::string&)>& exists,
                               const std::string& request_mood) {
    if (person.empty()) return {};
    std::string s = image;
    for (char& c : s) c = char(std::tolower(static_cast<unsigned char>(c)));
    const bool happy = s.find("-h.") != std::string::npos || old_face(image).mood == "happy";
    const std::string dir = "faces/people/" + person + "/";
    for (const std::string& m : {happy ? std::string("happy") : (request_mood.empty() ? std::string("worried") : request_mood),
                                 std::string(happy ? "happy" : "neutral"), std::string("neutral")})
        if (exists(dir + m + ".jpg")) return dir + m + ".jpg";
    return {};
}

std::pair<std::string, std::string> felt_portrait_parts(const std::string& rel_in) {
    std::string rel = rel_in;
    if (!rel.empty() && rel[0] == '!') rel.erase(0, 1);
    if (rel.rfind("hd/", 0) == 0) rel.erase(0, 3);
    static const std::string head = "faces/people/";
    if (rel.rfind(head, 0) != 0) {
        const OldFace f = old_face(rel);
        return {f.id, f.mood};
    }
    const size_t slash = rel.find('/', head.size());
    if (slash == std::string::npos || slash == head.size()) return {};
    const size_t dot = rel.rfind('.');
    if (dot == std::string::npos || dot <= slash + 1) return {};
    return {rel.substr(head.size(), slash - head.size()), rel.substr(slash + 1, dot - slash - 1)};
}

}  // namespace gh
