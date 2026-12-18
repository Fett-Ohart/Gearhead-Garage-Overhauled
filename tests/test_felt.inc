// Overhauled felt faces (tools/felt, src/feltface.h, src/feltportraits.h)
#include "../src/feltface.h"

TEST(felt_portrait_paths) {
    auto parts = [](const std::string& rel) { return gh::felt_portrait_parts(rel); };
    CHECK(parts("faces/people/annie/worried.jpg") == std::make_pair(std::string("annie"), std::string("worried")));
    CHECK(parts("hd/faces/people/cop/happy.jpg").first == "cop");
    // the old 1999 customer pictures stand for their felt person too
    CHECK(parts("jobs/random/joe-s.jpg") == std::make_pair(std::string("joe"), std::string("worried")));
    CHECK(parts("hd/jobs/random/Pickett-h.jpg") == std::make_pair(std::string("mrs_pickett"), std::string("happy")));
    CHECK(parts("jobs/cab/img001.png") == std::make_pair(std::string("cigar"), std::string("happy")));
    CHECK(parts("jobs/random/comments.txt").first.empty());
    CHECK(parts("mechanics/img000.png").first.empty());  // the player's own mechanic stays as drawn
    CHECK(parts("ui/nd/icons/wrench.png").first.empty());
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

#include "../src/babble.h"
// Player report on 1.3: the voice talked on for seconds after the box was closed. It now stops with the box.
TEST(babble_stops_when_its_box_closes) {
    using gh::babble::Cue;
    std::string said;
    CHECK(gh::babble::next_cue(false, "", said) == Cue::none);           // nothing said yet: nothing to stop
    CHECK(gh::babble::next_cue(true, "face|Hi there", said) == Cue::say);
    CHECK(gh::babble::next_cue(true, "face|Hi there", said) == Cue::none);  // same line: said once
    CHECK(gh::babble::next_cue(true, "face|Next line", said) == Cue::say);
    CHECK(gh::babble::next_cue(false, "", said) == Cue::hush);           // box closed: stop the voice
    CHECK(gh::babble::next_cue(false, "", said) == Cue::none);
    CHECK(gh::babble::next_cue(true, "face|Next line", said) == Cue::say);  // the same box again says it again
}

TEST(babble_voice_makes_a_short_quiet_clip) {
    gh::babble::Letters L;
    for (auto& v : L) { v.resize(4000); for (size_t k = 0; k < v.size(); ++k) v[k] = 0.5f * std::sin(float(k) * 0.1f); }
    const auto a = gh::babble::make(L, "Morning. My car makes a funny noise when I turn left.", "neutral", 0.95f, 1.0f);
    CHECK(a.size() > size_t(2 * gh::babble::kRate) && a.size() < size_t(12 * gh::babble::kRate));
    float pk = 0; for (float s : a) pk = std::max(pk, std::fabs(s));
    CHECK(pk > 0.01f && pk <= 0.9f);
    const auto slow = gh::babble::make(L, "Morning. My car makes a funny noise when I turn left.", "neutral", 0.95f, 0.5f);
    CHECK(slow.size() > a.size());  // Voice Speed slower = longer
    std::string longtext(2000, 'a');
    for (size_t k = 5; k < longtext.size(); k += 6) longtext[k] = ' ';
    CHECK(gh::babble::make(L, longtext, "happy", 1.0f, 1.0f).size() < size_t(15 * gh::babble::kRate));  // long lines babble only their start
    CHECK(gh::babble::make(L, "...!?", "happy", 1.0f, 1.0f).empty());
    CHECK(gh::babble::person_pitch("x", true, "teen", 1) <= 1.3f && gh::babble::person_pitch("y", false, "senior", 2) >= 0.75f);
}
