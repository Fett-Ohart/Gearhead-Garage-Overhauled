// Overhauled customer babble: an animal-style made-up voice. Every letter of what a customer says becomes its own
// tiny sped-up letter sound (hd/sound/babble/a.wav .. z.wav), each person at their own pitch, the mood bending the
// pitch and pace. Built once per line as one mono clip; nothing is recorded per line.
#pragma once

#include <array>
#include <string>
#include <vector>

namespace gh::babble {

constexpr int kRate = 44100;

// The 26 letter sounds as mono floats at kRate (empty = that letter is silent).
using Letters = std::array<std::vector<float>, 26>;

// speed: 1 = the picked pace; 0.5..1.5 from the Voice Speed setting (higher = faster).
// pitch: the person's voice (1 = middle; big older men ~0.8, women ~1.15, teens ~1.22).
std::vector<float> make(const Letters& letters, const std::string& text, const std::string& mood, float pitch, float speed);

// A person's voice pitch from people.json fields (sex "f"/"m", age "teen"/"young"/"adult"/"senior", build 0..2),
// nudged a little by their id so no two sound alike.
float person_pitch(const std::string& id, bool woman, const std::string& age, int build);

}  // namespace gh::babble
