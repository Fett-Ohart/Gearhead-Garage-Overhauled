#include "audio.h"

TEST(audio_mixer) {
    // The dummy driver: nothing comes out, but the voices queue and loop like on a real device.
    SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    if (!SDL_InitSubSystem(SDL_INIT_AUDIO)) { SDL_Log("no dummy audio: %s", SDL_GetError()); return; }
    gh::AssetPack p;
    if (!p.open(assets_dir())) { CHECK(false); return; }
    {
        gh::Audio a(p);
        const std::string field = "sound/Sound16/ambient/field1.wav", crow = "sound/Sound16/ambient/crow1.wav";
        CHECK(a.length(crow) > 0.1f);
        CHECK(a.play("sound/Sound16/nope.wav") == 0);
        a.loop(field);
        a.play(crow);
        CHECK(a.playing(field) && a.playing(crow));  // different sounds play together
        a.update();
        a.stop(field);
        CHECK(!a.playing(field) && a.playing(crow));
        a.music("sound/Sound16/music/loop1.wav", true);
        CHECK(a.music_now() == "sound/Sound16/music/loop1.wav" && a.playing(a.music_now()));
        a.stop_all();  // effects only
        CHECK(!a.playing(crow) && a.playing(a.music_now()));
        a.stop_music();
        CHECK(a.music_now().empty());
        a.set_volumes(2, -1);  // clamped
    }
    SDL_QuitSubSystem(SDL_INIT_AUDIO);
}
