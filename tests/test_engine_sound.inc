#include "engine_sound.h"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <set>
#include <nlohmann/json.hpp>

// Sound refresh: engine starts per engine type, worn engines, no-starts, variety takes (Enhanced only).
TEST(engine_sound_types) {
    gh::CarDef d;
    d.folder = "Mustang";
    CHECK(gh::engine_type(d) == "v8_classic");      // official cars by folder, car.json untouched
    d.folder = "F350";
    CHECK(gh::engine_type(d) == "diesel");
    d.folder = "santa";
    CHECK(gh::engine_type(d) == "sleigh");
    d.engine = "v6_modern";
    CHECK(gh::engine_type(d) == "v6_modern");       // car.json "engine" wins
    d = gh::CarDef{};
    d.folder = "someone_elses";
    CHECK(gh::engine_type(d).empty());              // no type: the original sounds
    CHECK(gh::engine_type_name("v8_modern") == "Modern V8" && gh::engine_type_name("odd") == "odd");
    std::string err;
    gh::AssetPack p;
    if (p.open(assets_dir())) {
        nlohmann::json doc = p.load_json("cars/Mustang/car.json").value_or(nlohmann::json());
        doc["engine"] = "hybrid";
        gh::CarDef j;
        CHECK(gh::cardef_from_json(doc, "Mustang", j, err));
        CHECK(j.engine == "hybrid" && gh::engine_type(j) == "hybrid");
    }
    // Every model on the 2002-2010 list has a known engine type.
    std::ifstream f(std::string(GH_SOURCE_DIR) + "/data/sound/model_engines.json");
    nlohmann::json m = nlohmann::json::parse(f, nullptr, false);
    CHECK(!m.is_discarded() && m["models"].size() >= 79);
    const auto& types = gh::engine_types();
    for (const auto& [name, type] : m["models"].items())
        CHECK(std::find(types.begin(), types.end(), type.get<std::string>()) != types.end());
}

TEST(engine_sound_picks) {
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    if (!p.exists("hd/sound/engine/v8_start_a.wav")) { SDL_Log("no refresh sounds in the pack, skipped"); return; }
    using gh::EngineStart;
    // Types share their group's sounds.
    CHECK(gh::engine_group("v8_classic") == "v8" && gh::engine_group("v8_modern") == "v8");
    CHECK(gh::engine_group("four_small") == "small" && gh::engine_group("hybrid") == "small");
    CHECK(gh::engine_group("diesel_modern") == "diesel" && gh::engine_group("v8_oldtruck") == "truck");
    CHECK(gh::engine_group("sleigh") == "sleigh" && gh::engine_group("vtwin") == "vtwin");
    std::set<std::string> v8no, smallno;
    for (unsigned r = 0; r < 16; ++r) {
        CHECK(gh::engine_start_sound(p, "v8_classic", EngineStart::runs, 3, r).find("v8_start_") != std::string::npos);
        CHECK(gh::engine_start_sound(p, "v8_modern", EngineStart::runs, 1, r).find("v8_start_") != std::string::npos);  // no rough take
        CHECK(gh::engine_start_sound(p, "four_small", EngineStart::runs, 3, r).find("small_start_") != std::string::npos);
        CHECK(gh::engine_start_sound(p, "v8_classic", EngineStart::no_starter, 3, r).empty());  // the original click
        CHECK(gh::engine_start_sound(p, "sleigh", EngineStart::false_start, 3, r).find("sleigh_false_") != std::string::npos);
        CHECK(gh::engine_start_sound(p, "sleigh", EngineStart::no_starter, 3, r) == "sound/engine/sleigh_click_a.wav");
        CHECK(gh::engine_start_sound(p, "sleigh", EngineStart::runs, 3, r).find("sleigh_start_") != std::string::npos);
        CHECK(gh::engine_start_sound(p, "", EngineStart::runs, 3, r).empty());
        CHECK(gh::engine_start_sound(p, "vtwin_unbuilt", EngineStart::runs, 3, r).empty());
        v8no.insert(gh::engine_start_sound(p, "v8_classic", EngineStart::false_start, 3, r));
        smallno.insert(gh::engine_start_sound(p, "four_small", EngineStart::false_start, 3, r));
    }
    // Big engines also get the deeper clunk; every car gets the clunk-and-crank takes.
    CHECK(v8no.size() == 4 && v8no.count("sound/engine/big_false_a.wav") == 1);
    CHECK(smallno.size() == 3 && smallno.count("sound/engine/any_false_a.wav") == 1);
    CHECK(gh::sound_takes(p, "engine", "sleigh_start").size() == 6);
    CHECK(gh::sound_takes(p, "extra", "ice_cream_jingle").size() == 3);  // the ice-cream truck's jingle horn
    CHECK(gh::sound_takes(p, "engine", "v8_start").size() == 4 && gh::sound_takes(p, "engine", "truck_start").size() == 3);
    // Every engine type has starts through its group, the bike ones too (Fett's approved bike takes).
    for (const auto& t : gh::engine_types()) CHECK(!gh::sound_takes(p, "engine", gh::engine_group(t) + "_start").empty());
    CHECK(gh::sound_takes(p, "engine", "vtwin_start").size() == 3 && gh::sound_takes(p, "engine", "ptwin_start").size() == 3);
    std::set<std::string> vt;  // a V-twin plays only its own no-starts, never the cars' clunk-and-crank takes
    for (unsigned r = 0; r < 12; ++r) vt.insert(gh::engine_start_sound(p, "vtwin", EngineStart::false_start, 3, r));
    CHECK(vt.count("sound/engine/vtwin_false_a.wav") == 1 && vt.size() == 3);
    for (const auto& s : vt) CHECK(s.find("any_false") == std::string::npos);
    // Pitch: a few percent either way; a worn engine a little slower.
    for (unsigned r = 0; r < 2000; r += 37) {
        float good = gh::engine_start_pitch(3, r), worn = gh::engine_start_pitch(1, r);
        CHECK(good >= 0.97f && good <= 1.04f && worn >= 0.93f && worn <= 0.98f);
    }
    // Worn: the average condition of the engine parts.
    gh::CarDef def;
    std::string err;
    CHECK(gh::load_cardef(p, "Mustang", def, err, false));
    gh::Auto car(def);
    car.fill_stock(3);
    CHECK(gh::engine_condition(car) == 3.0f);
    car.fill_stock(1);
    CHECK(gh::engine_condition(car) < 2.5f);
}

TEST(audio_variety) {
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) return;
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    if (p.exists("hd/sound/variety/ratchet23_a.wav")) {
        gh::Audio a(p);
        const std::string r = "sound/Sound16/ratchet/ratchet23.wav";
        const float orig = a.length(r);
        a.set_variety(1);
        CHECK(a.play(r) == orig);                   // Original mode: never varies
        a.set_improved(true);
        const float hd = a.length(r);
        bool other = false;
        for (int i = 0; i < 8; ++i) other = other || std::fabs(a.play(r) - hd) > 0.01f;
        CHECK(other);                               // a variety take instead
        int going = 0;                              // still one voice: a new take cuts the last one off
        for (const auto& t : gh::sound_takes(p, "variety", "ratchet23")) going += a.playing(t);
        CHECK(going + int(a.playing(r)) == 1);
        a.set_variety(0);
        for (int i = 0; i < 8; ++i) CHECK(a.play(r) == hd);
        a.set_variety(1);
        a.loop(r);                                  // loops never vary
        CHECK(a.playing(r));
        CHECK(a.play("sound/engine/v8_start_a.wav") > 3);  // hd-only sounds play in Enhanced
        float len = a.length("sound/engine/v8_start_a.wav");    // a faster start is that much shorter
        CHECK(std::abs(a.play("sound/engine/v8_start_a.wav", 1.04f) - len / 1.04f) < 0.01f);
        CHECK(a.playing("sound/engine/v8_start_a.wav"));
        CHECK(std::abs(a.play("sound/Sound16/misc/carstart.wav") - a.length("sound/Sound16/misc/carstart.wav")) < 0.01f);
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}
