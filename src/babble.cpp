#include "babble.h"

#include <algorithm>
#include <cctype>
#include <cmath>

namespace gh::babble {

namespace {
constexpr float kPi = 3.14159265f;
constexpr float kRateUp = 2.2f;         // letter sounds play this much faster (and higher)
constexpr float kLetterSec = 0.125f;    // the most of each letter sound used
constexpr float kGapSec = 0.056f;       // between letters, at speed 1
constexpr float kWordGapSec = 0.135f;   // between words, at speed 1
constexpr size_t kMaxLetters = 80;      // a long request only babbles its start (about 8 seconds)

float mood_pitch(const std::string& mood, float u, int i) {
    if (mood == "happy") return 1.12f + 0.08f * float(i % 2);
    if (mood == "angry") return 0.8f + (i % 3 == 0 ? 0.04f : 0.0f);
    if (mood == "sad") return 0.85f - 0.12f * u;
    if (mood == "worried") return 1.08f + 0.07f * std::sin(float(i) * 1.9f);
    if (mood == "shocked") return 1.15f + 0.35f * std::sin(kPi * std::min(1.0f, u * 1.5f));
    if (mood == "crying") return 1.2f + 0.15f * std::sin(float(i) * 0.9f) - 0.25f * u;
    if (mood == "embarrassed") return 1.0f - 0.15f * u;
    return 1.0f + 0.04f * std::sin(float(i) * 0.7f);
}

struct Biquad {  // RBJ cookbook 2nd-order filter
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
    static Biquad make(bool high, float hz) {
        const float w = 2 * kPi * hz / float(kRate), c = std::cos(w), al = std::sin(w) / (2 * 0.7071f), a0 = 1 + al;
        Biquad q;
        if (high) { q.b0 = (1 + c) / 2; q.b1 = -(1 + c); q.b2 = (1 + c) / 2; }
        else { q.b0 = (1 - c) / 2; q.b1 = 1 - c; q.b2 = (1 - c) / 2; }
        q.b0 /= a0; q.b1 /= a0; q.b2 /= a0; q.a1 = -2 * c / a0; q.a2 = (1 - al) / a0;
        return q;
    }
    float run(float x) {
        const float y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
        x2 = x1; x1 = x; y2 = y1; y1 = y;
        return y;
    }
};
}  // namespace

std::vector<float> make(const Letters& letters, const std::string& text, const std::string& mood, float pitch, float speed) {
    speed = std::clamp(speed, 0.4f, 2.0f);
    std::vector<std::string> words;
    std::string w;
    size_t count = 0;
    for (char c : text) {
        const unsigned char uc = static_cast<unsigned char>(c);
        if (std::isalpha(uc) && uc < 128) {
            w += char(std::tolower(uc));
        } else if (!w.empty()) {
            if (count + w.size() > kMaxLetters && !words.empty()) { w.clear(); break; }
            count += w.size();
            words.push_back(w);
            w.clear();
        }
    }
    if (!w.empty() && (words.empty() || count + w.size() <= kMaxLetters)) { count += w.size(); words.push_back(w); }
    if (count == 0) return {};

    std::vector<float> out(size_t(0.1f * kRate), 0.0f);
    static const float kMelody[4] = {1.0f, 1.08f, 0.94f, 1.15f};  // a little tune: each word a step up or down
    int i = 0;
    const size_t gap = size_t(kGapSec / speed * kRate), word_gap = size_t(kWordGapSec / speed * kRate);
    for (const auto& word : words) {
        int h = 0;
        for (char c : word) h += static_cast<unsigned char>(c);
        for (char c : word) {
            const auto& src = letters[size_t(c - 'a')];
            const float u = float(i) / float(std::max<size_t>(1, count - 1));
            const float f = kRateUp * pitch * mood_pitch(mood, u, i) * kMelody[h % 4];
            const size_t n = std::min(src.size(), size_t(kLetterSec * kRate));
            if (n > 2) {
                const size_t start = out.size(), len = size_t(float(n - 1) / f);
                const size_t fade = std::min(len / 3, size_t(0.008f * kRate));
                const float vol = (mood == "sad" || mood == "embarrassed") ? 1.0f - 0.5f * u : 1.0f;
                out.resize(start + len, 0.0f);
                for (size_t k = 0; k < len; ++k) {
                    const float p = float(k) * f;
                    const size_t a = size_t(p);
                    const float t = p - float(a);
                    float y = src[a] * (1 - t) + src[std::min(a + 1, n - 1)] * t;
                    if (mood == "angry") y = std::tanh(y * 3) / std::tanh(3.0f);
                    float env = 1;
                    if (k < fade) env = float(k) / float(fade);
                    if (len - k <= fade) env = std::min(env, float(len - k) / float(fade));
                    out[start + k] = y * env * vol;
                }
            }
            out.resize(out.size() + gap, 0.0f);
            ++i;
        }
        out.resize(out.size() + word_gap, 0.0f);
    }
    out.resize(out.size() + size_t(0.3f * kRate), 0.0f);

    Biquad hp = Biquad::make(true, 160), lp = Biquad::make(false, 7000);
    for (float& s : out) s = lp.run(hp.run(s));
    // level: the loudest 300 ms to -27 dB (angry and shocked a touch under), peaks under -1 dB
    const size_t win = size_t(0.3f * kRate);
    float loud = 0;
    for (size_t a = 0; a < out.size(); a += win / 4) {
        double sum = 0;
        const size_t b = std::min(out.size(), a + win);
        for (size_t k = a; k < b; ++k) sum += double(out[k]) * out[k];
        loud = std::max(loud, float(std::sqrt(sum / double(std::max<size_t>(1, b - a)))));
        if (b == out.size()) break;
    }
    const float target = std::pow(10.0f, (mood == "angry" || mood == "shocked" ? -29.0f : -27.0f) / 20.0f);
    float gain = loud > 1e-6f ? target / loud : 0.0f;
    float peak = 0;
    for (float s : out) peak = std::max(peak, std::fabs(s) * gain);
    if (peak > 0.89f) gain *= 0.89f / peak;
    for (float& s : out) s *= gain;
    return out;
}

float person_pitch(const std::string& id, bool woman, const std::string& age, int build) {
    float p = woman ? 1.15f : 0.95f;
    if (age == "teen") p = woman ? 1.25f : 1.18f;
    else if (age == "young") p += 0.04f;
    else if (age == "senior") p -= 0.06f;
    if (!woman && build >= 2) p -= 0.1f;  // big guys a notch lower
    unsigned h = 2166136261u;
    for (char c : id) h = (h ^ static_cast<unsigned char>(c)) * 16777619u;
    p *= 0.96f + 0.08f * float(h % 1000) / 1000.0f;  // a little of their own
    return std::clamp(p, 0.75f, 1.3f);
}

Cue next_cue(bool face_box_open, const std::string& key, std::string& said) {
    if (!face_box_open) {
        if (said.empty()) return Cue::none;
        said.clear();
        return Cue::hush;
    }
    if (key == said) return Cue::none;
    said = key;
    return Cue::say;
}

}  // namespace gh::babble
