// Sound effects and music (DirectSound in the original, vsound.cpp). Each sound file has its own voice like
// the original's one DirectSound buffer per sound: playing a sound again restarts it, different sounds
// play over each other. Loops keep going until stopped. Music is one more voice (one tune at a time).
#pragma once

#include <SDL3/SDL.h>
#include <map>
#include <optional>
#include <string>

#include "assets.h"

namespace gh {

class Audio {
public:
    explicit Audio(const AssetPack& pack) : pack_(pack) {}
    ~Audio() { close(); }
    Audio(const Audio&) = delete;
    Audio& operator=(const Audio&) = delete;

    // Plays a sound from the start (cutting off only itself); returns its length in seconds, 0 if missing.
    float play(const std::string& rel);
    void loop(const std::string& rel);      // plays it over and over until stop()
    void stop(const std::string& rel);
    bool playing(const std::string& rel) const;
    void stop_all();
    // Music: one tune at a time; loop = keep repeating (the original's loop1/2/4), else play once.
    void music(const std::string& rel, bool loop);
    void stop_music();
    const std::string& music_now() const { return music_; }
    // Keeps loops fed; call once a frame.
    void update();
    void close();
    // Volume 0..1 for effects and for music (settings.ini).
    void set_volumes(float effects, float music);
    float length(const std::string& rel);   // seconds, 0 if missing
    // Improved sounds (part 5.8): play hd/<path> instead of <path> when the pack has it (Enhanced mode).
    void set_improved(bool on);
    bool improved() const { return improved_; }

private:
    struct Voice {
        SDL_AudioStream* stream = nullptr;
        bool looping = false;
    };
    const std::optional<Sound>& get(const std::string& rel);
    Voice* voice(const std::string& rel, const Sound& s);
    void feed(Voice& v, const Sound& s);
    bool open_device();

    const AssetPack& pack_;
    SDL_AudioDeviceID dev_ = 0;
    bool failed_ = false;
    std::map<std::string, std::optional<Sound>> cache_;
    std::map<std::string, Voice> voices_;
    std::string music_;
    bool music_loop_ = false;
    float fx_vol_ = 1, music_vol_ = 1;
    bool improved_ = false;
};

}  // namespace gh
