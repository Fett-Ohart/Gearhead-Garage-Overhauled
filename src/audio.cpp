#include "audio.h"

#include <algorithm>

namespace gh {

std::vector<std::string> sound_takes(const AssetPack& pack, const std::string& dir, const std::string& stem) {
    std::vector<std::string> out;
    for (char c = 'a'; c <= 'h'; ++c) {
        std::string rel = "sound/" + dir + "/" + stem + "_" + c + ".wav";
        if (pack.exists("hd/" + rel)) out.push_back(rel);
        else break;
    }
    return out;
}


bool Audio::open_device() {
    if (dev_) return true;
    if (failed_) return false;
    dev_ = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, nullptr);
    if (!dev_) {
        SDL_Log("no sound: %s", SDL_GetError());
        failed_ = true;
        return false;
    }
    return true;
}

const std::optional<Sound>& Audio::get(const std::string& rel) {
    auto it = cache_.find(rel);
    if (it == cache_.end()) {
        const bool hd = improved_ && pack_.exists("hd/" + rel);
        it = cache_.emplace(rel, pack_.load_sound(hd ? "hd/" + rel : rel)).first;  // failures cached too
        if (!it->second) SDL_Log("missing sound: %s", rel.c_str());
    }
    return it->second;
}

float Audio::length(const std::string& rel) {
    if (rel.empty()) return 0;
    const auto& s = get(rel);
    if (!s) return 0;
    int bytes = int(SDL_AUDIO_BYTESIZE(SDL_AudioFormat(s->format)));
    return float(s->data.size()) / float(std::max(1, s->freq * s->channels * bytes));
}

Audio::Voice* Audio::voice(const std::string& rel, const Sound& s) {
    if (!open_device()) return nullptr;
    Voice& v = voices_[rel];
    if (!v.stream) {
        SDL_AudioSpec spec{SDL_AudioFormat(s.format), s.channels, s.freq};
        v.stream = SDL_CreateAudioStream(&spec, nullptr);
        if (!v.stream || !SDL_BindAudioStream(dev_, v.stream)) {
            SDL_Log("sound %s: %s", rel.c_str(), SDL_GetError());
            if (v.stream) SDL_DestroyAudioStream(v.stream);
            voices_.erase(rel);
            return nullptr;
        }
    }
    SDL_SetAudioStreamGain(v.stream, rel == music_ ? music_vol_ : fx_vol_);
    return &v;
}

void Audio::feed(Voice& v, const Sound& s) {
    SDL_PutAudioStreamData(v.stream, s.data.data(), int(s.data.size()));
}

std::string Audio::variant(const std::string& rel) {
    if (!improved_ || variety_ <= 0) return rel;
    auto it = takes_.find(rel);
    if (it == takes_.end()) {
        std::string stem = rel.substr(rel.rfind('/') + 1);
        stem = stem.substr(0, stem.rfind('.'));
        it = takes_.emplace(rel, rel.rfind("sound/Sound16/", 0) == 0 ? sound_takes(pack_, "variety", stem)
                                                                     : std::vector<std::string>()).first;
    }
    if (it->second.empty() || SDL_randf() >= variety_) return rel;
    return it->second[size_t(SDL_rand(Sint32(it->second.size())))];
}

float Audio::play(const std::string& in, float pitch) {
    if (in.empty()) return 0;
    const std::string rel = variant(in);
    if (auto t = takes_.find(in); t != takes_.end() && !t->second.empty()) {  // one voice for a sound and its takes:
        if (rel != in) stop(in);                                            // playing it again still cuts itself off
        for (const auto& other : t->second)
            if (other != rel) stop(other);
    }
    const auto& s = get(rel);
    if (!s) return 0;
    if (Voice* v = voice(rel, *s)) {
        v->looping = false;
        SDL_ClearAudioStream(v->stream);
        SDL_SetAudioStreamFrequencyRatio(v->stream, pitch);
        feed(*v, *s);
    }
    return length(rel) / pitch;
}

void Audio::play_samples(const std::string& name, const std::vector<float>& mono, int freq, float gain) {
    if (!open_device()) return;
    Voice& v = voices_[name];
    if (!v.stream) {
        SDL_AudioSpec spec{SDL_AUDIO_F32, 1, freq};
        v.stream = SDL_CreateAudioStream(&spec, nullptr);
        if (!v.stream || !SDL_BindAudioStream(dev_, v.stream)) {
            if (v.stream) SDL_DestroyAudioStream(v.stream);
            voices_.erase(name);
            return;
        }
    }
    v.looping = false;
    SDL_ClearAudioStream(v.stream);
    SDL_SetAudioStreamGain(v.stream, fx_vol_ * gain);
    if (!mono.empty()) SDL_PutAudioStreamData(v.stream, mono.data(), int(mono.size() * sizeof(float)));
}

void Audio::loop(const std::string& rel) {
    if (rel.empty()) return;
    const auto& s = get(rel);
    if (!s) return;
    if (Voice* v = voice(rel, *s)) {
        if (v->looping) return;  // already going
        v->looping = true;
        SDL_ClearAudioStream(v->stream);
        SDL_SetAudioStreamFrequencyRatio(v->stream, 1.0f);
        feed(*v, *s);
    }
}

void Audio::stop(const std::string& rel) {
    auto it = voices_.find(rel);
    if (it == voices_.end() || !it->second.stream) return;
    it->second.looping = false;
    SDL_ClearAudioStream(it->second.stream);
}

bool Audio::playing(const std::string& rel) const {
    auto it = voices_.find(rel);
    return it != voices_.end() && it->second.stream &&
           (it->second.looping || SDL_GetAudioStreamQueued(it->second.stream) > 0);
}

void Audio::stop_all() {
    for (auto& [rel, v] : voices_) {
        if (rel == music_) continue;
        v.looping = false;
        if (v.stream) SDL_ClearAudioStream(v.stream);
    }
}

void Audio::music(const std::string& rel, bool repeat, int fade_ms) {
    if (rel == music_ && repeat && music_loop_ && playing(rel)) return;
    const Uint64 now = SDL_GetTicks();
    std::erase_if(fades_, [&](const Fade& f) { return f.rel == rel; });
    if (fade_ms > 0 && !music_.empty() && music_ != rel && playing(music_)) {
        fades_.push_back({music_, now, fade_ms, false});  // the old tune keeps playing while it fades out
        music_.clear();
        music_loop_ = false;
    } else {
        stop_music();
    }
    music_ = rel;
    music_loop_ = repeat;
    if (repeat) loop(rel);
    else play(rel);
    if (fade_ms > 0) {
        fades_.push_back({rel, now, fade_ms, true});
        if (auto it = voices_.find(rel); it != voices_.end() && it->second.stream) SDL_SetAudioStreamGain(it->second.stream, 0.0f);
    }
}

void Audio::stop_music() {
    for (const auto& f : fades_)
        if (!f.in) stop(f.rel);
    fades_.clear();
    if (!music_.empty()) stop(music_);
    music_.clear();
    music_loop_ = false;
}

void Audio::update() {
    if (!fades_.empty()) {
        const Uint64 now = SDL_GetTicks();
        std::erase_if(fades_, [&](const Fade& f) {
            const float t = std::clamp(float(now - f.start) / float(f.ms), 0.0f, 1.0f);
            auto it = voices_.find(f.rel);
            if (it != voices_.end() && it->second.stream) SDL_SetAudioStreamGain(it->second.stream, music_vol_ * (f.in ? t : 1 - t));
            if (t >= 1 && !f.in) stop(f.rel);
            return t >= 1;
        });
    }
    for (auto& [rel, v] : voices_) {
        if (!v.looping || !v.stream) continue;
        const auto& s = get(rel);
        if (!s || s->data.empty()) continue;
        // Keep at least one more copy queued behind what is playing, so there's no gap.
        if (SDL_GetAudioStreamQueued(v.stream) < int(s->data.size())) feed(v, *s);
    }
}

void Audio::set_improved(bool on) {
    if (on == improved_) return;
    improved_ = on;
    const std::string tune = music_;
    const bool tune_loop = music_loop_;
    for (auto& [rel, v] : voices_)  // voices are made for one sound's format; start fresh
        if (v.stream) SDL_DestroyAudioStream(v.stream);
    voices_.clear();
    cache_.clear();
    takes_.clear();
    music_.clear();
    music_loop_ = false;
    if (!tune.empty() && tune_loop) music(tune, true);  // the background music carries on in the new version
}

void Audio::set_volumes(float effects, float music) {
    fx_vol_ = std::clamp(effects, 0.0f, 1.0f);
    music_vol_ = std::clamp(music, 0.0f, 1.0f);
    for (auto& [rel, v] : voices_)
        if (v.stream) SDL_SetAudioStreamGain(v.stream, rel == music_ ? music_vol_ : fx_vol_);
}

void Audio::close() {
    for (auto& [rel, v] : voices_)
        if (v.stream) SDL_DestroyAudioStream(v.stream);
    voices_.clear();
    if (dev_) SDL_CloseAudioDevice(dev_);
    dev_ = 0;
}

}  // namespace gh
