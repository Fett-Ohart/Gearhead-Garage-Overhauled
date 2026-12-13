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
    if (!p.exists("hd/sound/engine/v8_classic_start_a.wav")) { SDL_Log("no refresh sounds in the pack, skipped"); return; }
    using gh::EngineStart;
    auto starts = gh::sound_takes(p, "engine", "v8_classic_start");
    CHECK(starts.size() == 2 && starts[0] == "sound/engine/v8_classic_start_a.wav");
    for (unsigned r = 0; r < 4; ++r) {
        CHECK(gh::engine_start_sound(p, "v8_classic", EngineStart::runs, 3, r).find("v8_classic_start_") != std::string::npos);
        CHECK(gh::engine_start_sound(p, "v8_classic", EngineStart::runs, 2, r).find("v8_classic_rough_") != std::string::npos);
        CHECK(gh::engine_start_sound(p, "race", EngineStart::runs, 1, r).find("race_start_") != std::string::npos);  // no rough take
        CHECK(gh::engine_start_sound(p, "v8_classic", EngineStart::false_start, 3, r).find("any_false_") != std::string::npos);
        CHECK(gh::engine_start_sound(p, "v8_classic", EngineStart::no_starter, 3, r).find("any_click_") != std::string::npos);
        CHECK(gh::engine_start_sound(p, "sleigh", EngineStart::false_start, 3, r) == "sound/engine/sleigh_false_a.wav");
        CHECK(gh::engine_start_sound(p, "sleigh", EngineStart::no_starter, 3, r) == "sound/engine/sleigh_click_a.wav");
        CHECK(gh::engine_start_sound(p, "", EngineStart::runs, 3, r).empty());
        CHECK(gh::engine_start_sound(p, "vtwin_unbuilt", EngineStart::runs, 3, r).empty());
    }
    std::set<std::string> vw;  // the VW's own crank joins the generic ones
    for (unsigned r = 0; r < 12; ++r) vw.insert(gh::engine_start_sound(p, "flat4_vw", EngineStart::false_start, 3, r));
    CHECK(vw.count("sound/engine/flat4_vw_false_a.wav") == 1 && vw.size() == 6);
    // Every engine type has starts, the bike ones too (placeholder bike takes until Fett picks).
    for (const auto& t : gh::engine_types()) CHECK(!gh::sound_takes(p, "engine", t + "_start").empty());
    CHECK(gh::sound_takes(p, "engine", "vtwin_start").size() == 4 && gh::sound_takes(p, "engine", "ptwin_start").size() == 2);
    std::set<std::string> vt;  // a V-twin's own no-start joins the generic ones
    for (unsigned r = 0; r < 12; ++r) vt.insert(gh::engine_start_sound(p, "vtwin", EngineStart::false_start, 3, r));
    CHECK(vt.count("sound/engine/vtwin_false_a.wav") == 1);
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
        CHECK(a.play("sound/engine/v8_classic_start_a.wav") > 4);  // hd-only sounds play in Enhanced
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}
