// Sound effects and music (DirectSound in the original, vsound.cpp). Each sound file has its own voice like
// the original's one DirectSound buffer per sound: playing a sound again restarts it, different sounds
// play over each other. Loops keep going until stopped. Music is one more voice (one tune at a time).
#pragma once

#include <SDL3/SDL.h>
#include <map>
#include <optional>
#include <string>
#include <vector>

#include "assets.h"

namespace gh {

// Takes of one sound that the pack has: hd/sound/<dir>/<stem>_a.wav, _b ... up to _h (paths without "hd/").
std::vector<std::string> sound_takes(const AssetPack& pack, const std::string& dir, const std::string& stem);

class Audio {
public:
    explicit Audio(const AssetPack& pack) : pack_(pack) {}
    ~Audio() { close(); }
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    // Plays a sound from the start (cutting off only itself); returns its length in seconds, 0 if missing.
    float play(const std::string& rel) { return play(rel, 1.0f); }
    // Same at another speed: pitch 1.03 = 3% faster and higher (engine starts nudge it so no two sound alike).
    float play(const std::string& rel, float pitch);
    void loop(const std::string& rel);      // plays it over and over until stop()
    void stop(const std::string& rel);
    bool playing(const std::string& rel) const;
    void stop_all();
    // Music: one tune at a time; loop = keep repeating (the original's loop1/2/4), else play once.
    // fade_ms > 0: the tune playing now fades out while the new one fades in over that long (a crossfade).
    void music(const std::string& rel, bool loop, int fade_ms = 0);
    void stop_music();
    const std::string& music_now() const { return music_; }
    // Keeps loops fed; call once a frame.
    void update();
    void close();
    // Volume 0..1 for effects and for music (settings.ini).
    void set_volumes(float effects, float music);
    float length(const std::string& rel);   // seconds, 0 if missing
    // A clip made in the game (the customer babble): mono floats, played on its own voice at effects volume x gain.
    void play_samples(const std::string& name, const std::vector<float>& mono, int freq, float gain);
    // Improved sounds (part 5.8): play hd/<path> instead of <path> when the pack has it (Enhanced mode).
    void set_improved(bool on);
    bool improved() const { return improved_; }
    // Variety (sound refresh, Enhanced only): an original sound with extra takes in hd/sound/variety/<stem>_a.wav..
    // plays one of them instead this often (0..1); the original the rest of the time. Loops and music never vary.
    void set_variety(float chance) { variety_ = chance; }

private:
    struct Voice {
        SDL_AudioStream* stream = nullptr;
        bool looping = false;
    };
    const std::optional<Sound>& get(const std::string& rel);
    Voice* voice(const std::string& rel, const Sound& s);
    void feed(Voice& v, const Sound& s);
    std::string variant(const std::string& rel);
    bool open_device();

    const AssetPack& pack_;
    SDL_AudioDeviceID dev_ = 0;
    bool failed_ = false;
    std::map<std::string, std::optional<Sound>> cache_;
    std::map<std::string, Voice> voices_;
    std::string music_;
    bool music_loop_ = false;
    struct Fade { std::string rel; Uint64 start = 0; int ms = 0; bool in = false; };
    std::vector<Fade> fades_;  // crossfading tunes: the old one going out, the new one coming in
    float fx_vol_ = 1, music_vol_ = 1;
    bool improved_ = false;
    float variety_ = 0.35f;
    std::map<std::string, std::vector<std::string>> takes_;
};

}  // namespace gh
