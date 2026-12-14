#include <cstdio>
#include <set>
// Enhanced painted portraits (faces thread): every person in people.json has all 16 moods in the pack, the old
// customer pictures map to their painted person, and a painted buyer finds their 3D recipe.
#include "storyfaces.h"

TEST(painted_faces_old_pictures) {
    auto f = gh::old_face("jobs/random/cop-h.jpg");
    CHECK(f.id == "cop" && f.mood == "happy");
    f = gh::old_face("jobs/random/Granny2-s.jpg");
    CHECK(f.id == "granny2" && f.mood == "worried");
    CHECK(gh::old_face("jobs/random/hank-s.jpg").id == "old_hank");
    CHECK(gh::old_face("jobs/random/pickett-h.jpg").id == "mrs_pickett");
    f = gh::old_face("jobs/cab/img000.png");
    CHECK(f.id == "cigar" && f.mood == "worried");
    f = gh::old_face("jobs/tutorial/img017.png");
    CHECK(f.id == "granny2" && f.mood == "happy");
    CHECK(gh::old_face("jobs/tutorial/img018.png").id.empty());
    CHECK(gh::old_face("jobs/nowhere/img000.png").id.empty());
    CHECK(gh::old_face("gfx/Gfx24/logo.png").id.empty());
    CHECK(gh::old_face("").id.empty());
    CHECK(gh::old_face("jobs/random/").id.empty());
    CHECK(gh::painted_for_old("jobs/random/cop-h.jpg", [](const std::string&) { return false; }).empty());
    CHECK(gh::painted_for_old("jobs/random/cop-h.jpg", [](const std::string& s) { return s == "faces/people/cop/neutral.jpg"; }) ==
          "faces/people/cop/neutral.jpg");
}

TEST(painted_faces_in_pack) {
    gh::AssetPack p;
    if (!p.open(assets_dir()) || !p.exists("people/people.json") || !p.exists("faces/people/cop/neutral.jpg")) return;
    auto j = p.load_json("people/people.json");
    CHECK(j.has_value() && j->is_array());
    if (!j) return;
    static const char* moods[] = {"neutral", "happy", "angry", "worried", "embarrassed", "excited", "sad", "crying", "smug",
                                  "panicked", "shocked", "shifty", "tears", "starstruck", "exhausted", "unimpressed"};
    std::set<std::string> names, ids;
    int n = 0, oneoffs = 0, crew = 0;
    for (const auto& e : *j) {
        if (!e.contains("portrait")) continue;
        ++n;
        const std::string id = e.value("id", std::string());
        CHECK(!id.empty() && ids.insert(id).second);
        CHECK(names.insert(e.value("name", std::string())).second);  // every name once
        oneoffs += e.value("kind", std::string()) == "oneoff";
        crew += e.value("kind", std::string()) == "crew";
        for (const char* m : moods) {
            CHECK(p.exists("faces/people/" + id + "/" + m + ".jpg"));
            CHECK(p.exists("hd/faces/people/" + id + "/" + m + ".jpg"));
        }
    }
    CHECK(n >= 400);
    CHECK(oneoffs == 403);
    CHECK(crew >= 51);
    // every old customer picture of the story has its painted person
    for (const char* face : {"cop", "granny", "granny2", "cigar", "raul", "hank", "pickett", "teen", "worker", "fonz", "sneed"})
        CHECK(!gh::painted_for_old(std::string("jobs/random/") + face + "-s.jpg", [&](const std::string& s) { return p.exists(s); }).empty());
    for (const char* car : {"cab", "ecoline", "escort", "f150", "fairmont", "mustang", "tbird", "tutorial"})
        for (int i = 0; i < 2; ++i) {
            char b[64];
            std::snprintf(b, sizeof b, "jobs/%s/img%03d.png", car, i);
            if (p.exists(b)) CHECK(!gh::painted_for_old(b, [&](const std::string& s) { return p.exists(s); }).empty());
        }
    // a painted buyer's 3D look (L4) comes from the same entry
    const auto people = gh::people_from_json(*j);
    const gh::PersonLook* b = gh::customer_for_face(people, "faces/people/nurse/happy.jpg");
    CHECK(b && b->id == "nurse");
    CHECK(gh::customer_for_face(people, "faces/people/nobody/happy.jpg") == nullptr);
}

#include "talk.h"
TEST(painted_faces_staff_never_walk_in) {
    // shop staff (crew), one-of-a-kind visitors (unique) and story people are never random customers or buyers
    gh::talk::Person p;
    for (const char* k : {"crew", "unique", "story"}) { p.kind = k; CHECK(!p.walks_in()); }
    for (const char* k : {"regular", "variant", "oneoff"}) { p.kind = k; CHECK(p.walks_in()); }
    gh::AssetPack pack;
    gh::CommentBook book;
    gh::talk::Library lib;
    std::string err;
    if (!pack.open(assets_dir()) || !gh::load_comments(pack, book) || !gh::talk::load_library(pack, book, lib, err)) return;
    for (const char* id : {"crew_001", "hire_stray_teen", "mgr_001", "drv_001", "dsp_001", "insp_001", "rival", "yardman"})
        if (const gh::talk::Person* q = lib.person(id)) CHECK(!q->walks_in());
}
