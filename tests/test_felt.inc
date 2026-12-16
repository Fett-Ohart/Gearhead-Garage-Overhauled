// Overhauled felt faces (tools/felt, src/feltface.h, src/feltportraits.h)
#include "../src/feltface.h"

TEST(felt_portrait_paths) {
    // the same split as src/feltportraits.cpp (kept free of GPU code here)
    auto parts = [](std::string rel) -> std::pair<std::string, std::string> {
        if (!rel.empty() && rel[0] == '!') rel.erase(0, 1);
        if (rel.rfind("hd/", 0) == 0) rel.erase(0, 3);
        const std::string head = "faces/people/";
        if (rel.rfind(head, 0) != 0) return {};
        const size_t slash = rel.find('/', head.size()), dot = rel.rfind('.');
        if (slash == std::string::npos || dot == std::string::npos || dot <= slash + 1) return {};
        return {rel.substr(head.size(), slash - head.size()), rel.substr(slash + 1, dot - slash - 1)};
    };
    CHECK(parts("faces/people/annie/worried.jpg") == std::make_pair(std::string("annie"), std::string("worried")));
    CHECK(parts("hd/faces/people/cop/happy.jpg").first == "cop");
    CHECK(parts("jobs/random/joe-s.png").first.empty());
}

TEST(felt_faces_in_pack) {  // when the pack has felt people, it has everyone, and each one has the whole rig
    gh::AssetPack p;
    if (!p.open(assets_dir()) || !p.exists("people/people.json") || !p.exists("faces3d/cop.gltf")) return;
    auto j = p.load_json("people/people.json");
    CHECK(j.has_value() && j->is_array());
    if (!j) return;
    int n = 0, checked = 0;
    for (const auto& e : *j) {
        const std::string id = e.value("id", std::string());
        ++n;
        CHECK(p.exists("faces3d/" + id + ".gltf"));
        if (n % 60 != 1 && id != "easter_bunny" && id != "santa") continue;  // a spread of people loaded in full
        gh::Model m;
        std::string err;
        CHECK(gh::load_model(p, "faces3d/" + id + ".gltf", m, err));
        std::set<std::string> nodes;
        for (const auto& part : m.parts) nodes.insert(part.node);
        for (const char* need : {"head_head", "eye_l", "eye_r", "lid_l", "lid_r", "iris_l", "pupil_r", "brow_l0", "brow_r4",
                                 "lipu0", "lipd3", "mouth_in", "teeth", "stream_l", "stream_r", "swd0", "puff_l0", "sweat"})
            CHECK(nodes.count(need));
        gh::FeltFace f;
        f.bind(m);
        f.set_mood("crying");
        for (int k = 0; k < 30; ++k) f.update(1.0f / 30);
        std::map<std::string, gh::Mat4> xf;
        std::vector<std::string> hidden;
        f.pose(xf, hidden);
        CHECK(!xf.empty());
        ++checked;
    }
    CHECK(n >= 700);
    CHECK(checked >= 10);
}
