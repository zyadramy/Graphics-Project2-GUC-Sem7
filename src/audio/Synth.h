#pragma once
// kol sound fel game is synthesized lama el game yebda2: simple waves (sine,
// square, triangle, noise) shaped by volume envelope. mafeesh sound files, so no license,
// wala 7aga to put in the zip, wala 7aga can go missing on another machine
// clip = mono float samples in -1..1 at SampleRate
// Header-only: mesh me7tageen net8ayar 7aga fe CMakeLists.txt

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>
#include "../game/SoundEvents.h"

namespace Synth {

constexpr int SampleRate = 44100;
constexpr float Pi = 3.14159265f;
using Clip = std::vector<float>;

// --- el 4 waves. `phase` bey3od el cycles: men 0 le 1 wave wa7da
inline float sine(float phase) { return std::sin(2.0f * Pi * phase); }
inline float square(float phase) { return phase - std::floor(phase) < 0.5f ? 1.0f : -1.0f; }
inline float triangle(float phase) {
    float p = phase - std::floor(phase);
    return 4.0f * std::fabs(p - 0.5f) - 1.0f;
}
struct Noise { // white noise men formula basita, nafs el natiga f kol run
    std::uint32_t state = 12345u;
    float next() {
        state = state * 1664525u + 1013904223u;
        return float(state >> 8) / float(1u << 23) - 1.0f; // -1 to 1
    }
};

// volume over time: byetla3 in `attack` seconds, w ba3den fades smooth le7ad silence at `length`
inline float envelope(float t, float attack, float length) {
    if (t < attack) return t / attack;
    float k = (t - attack) / (length - attack); // men 0 le 1 tool el fade
    return (1.0f - k) * (1.0f - k);
}

inline Clip silence(float seconds) { return Clip(std::size_t(seconds * SampleRate), 0.0f); }

// sliding pitch: freq(t) gives the Hz, voice(t, phase) the sample. phase is accumulated so slides stay smooth
template <typename Freq, typename Voice>
Clip sweep(float seconds, Freq freq, Voice voice) {
    Clip clip = silence(seconds);
    float phase = 0.0f;
    for (std::size_t i = 0; i < clip.size(); ++i) {
        float t = float(i) / SampleRate;
        clip[i] = voice(t, phase);
        phase += freq(t) / SampleRate;
        phase -= std::floor(phase); //keep it so8ayar 3ashan long sound stays accurate
    }
    return clip;
}

// adds note wa7da to the clip: `wave` at `freq` Hz, men `start` for `length` seconds
template <typename Wave>
void addNote(Clip& clip, float freq, float start, float length, float note_volume, Wave wave, float attack = 0.01f) {
    std::size_t first = std::size_t(start * SampleRate), count = std::size_t(length * SampleRate);
    for (std::size_t i = 0; i < count && first + i < clip.size(); ++i) {
        float t = float(i) / SampleRate;
        clip[first + i] += note_volume * wave(freq * t) * envelope(t, attack, length);
    }
}

inline Clip limit(Clip clip) { // bey5alli kol sample ben -1 w 1
    for (float& s : clip) s = std::clamp(s, -1.0f, 1.0f);
    return clip;
}

// envelope but 0 after length (otherwise it comes back up)
inline float burst(float t, float attack, float length) { return t >= length ? 0.0f : envelope(t, attack, length); }

// one-pole low pass
struct LowPass {
    float y = 0.0f;
    float run(float x, float cutoff) {
        const float a = 1.0f - std::exp(-2.0f * Pi * cutoff / SampleRate);
        y += a * (x - y);
        return y;
    }
};

// scale so the loudest sample = peak
inline Clip normalize(Clip clip, float peak) {
    float loudest = 0.0f;
    for (float s : clip) loudest = std::max(loudest, std::fabs(s));
    if (loudest > 0.0f)
        for (float& s : clip) s *= peak / loudest;
    return clip;
}

// seamless loop: render `fade` sec extra and crossfade the tail into the start (no click)
inline Clip loopSeamless(Clip clip, float fade) {
    const std::size_t n = std::size_t(fade * SampleRate), loop = clip.size() - n;
    for (std::size_t i = 0; i < n; ++i) {
        const float k = float(i) / float(n);
        clip[i] = clip[i] * k + clip[loop + i] * (1.0f - k);
    }
    clip.resize(loop);
    return clip;
}

// bell / music box note - 3 inharmonic partials, higher ones decay faster
inline void addBell(Clip& clip, float freq, float start, float length, float volume) {
    const float ratio[3] = {1.0f, 2.76f, 5.40f}, level[3] = {1.0f, 0.45f, 0.2f};
    const std::size_t first = std::size_t(start * SampleRate), count = std::size_t(length * SampleRate);
    for (std::size_t i = 0; i < count && first + i < clip.size(); ++i) {
        const float t = float(i) / SampleRate;
        float s = 0.0f;
        for (int k = 0; k < 3; ++k)
            s += level[k] * std::sin(2.0f * Pi * freq * ratio[k] * t) * std::exp(-t * (4.0f + 6.0f * float(k)) / length);
        const float ends = std::min(1.0f, (length - t) / (0.05f * length)); // last 5% -> 0
        clip[first + i] += volume * s * std::min(1.0f, t / 0.003f) * ends;
    }
}

// low knock (heartbeat, door). octave on top because laptop speakers can't do the low one
inline void addThump(Clip& clip, float start, float freq, float length, float volume) {
    const std::size_t first = std::size_t(start * SampleRate), count = std::size_t(length * SampleRate);
    float phase = 0.0f;
    for (std::size_t i = 0; i < count && first + i < clip.size(); ++i) {
        const float t = float(i) / SampleRate;
        clip[first + i] += volume * (sine(phase) + 0.4f * sine(2.0f * phase)) * envelope(t, 0.004f, length);
        phase += freq * (1.0f - 0.3f * t / length) / SampleRate;
        phase -= std::floor(phase);
    }
}

// --- sound effects

// footstep on wood. left/right slightly different pitch so it doesn't sound like a loop
inline Clip footstep(int foot) {
    const float length = 0.16f, pitch = foot == 0 ? 82.0f : 74.0f;
    Noise noise;
    noise.state = foot == 0 ? 777u : 4242u;
    LowPass scuff;
    return normalize(sweep(length, [&](float t) { return pitch - 25.0f * t / length; },
                           [&](float t, float wave_phase) {
                               const float knock = (sine(wave_phase) + 0.5f * sine(2.0f * wave_phase)) * envelope(t, 0.004f, length);
                               const float grit = 1.2f * scuff.run(noise.next(), 1800.0f) * burst(t, 0.002f, 0.05f);
                               return knock + grit;
                           }),
                     0.35f);
}

// E: two bells a half step apart (E5 + F5) so it sounds a bit wrong, plus a hum
inline Clip interact() {
    Clip c = silence(1.4f);
    addBell(c, 659.25f, 0.00f, 1.30f, 0.30f);
    addBell(c, 698.46f, 0.09f, 1.25f, 0.20f);
    addNote(c, 110.0f, 0.0f, 1.2f, 0.10f, sine, 0.15f);
    return normalize(c, 0.45f);
}

// bump
inline Clip bump() {
    const float length = 0.22f;
    Noise noise;
    LowPass muffle;
    return normalize(sweep(length, [&](float t) { return 62.0f - 22.0f * t / length; },
                           [&](float t, float wave_phase) {
                               return (sine(wave_phase) + 0.5f * sine(2.0f * wave_phase)) * envelope(t, 0.003f, length) +
                                      1.5f * muffle.run(noise.next(), 600.0f) * burst(t, 0.002f, 0.07f);
                           }),
                     0.6f);
}

// view switch whoosh
inline Clip viewSwitch() {
    const float length = 0.32f;
    Noise noise;
    LowPass a, b;
    Clip c = silence(length);
    for (std::size_t i = 0; i < c.size(); ++i) {
        const float t = float(i) / SampleRate, cutoff = 300.0f + 2500.0f * t / length;
        c[i] = b.run(a.run(noise.next(), cutoff), cutoff) * envelope(t, 0.12f, length);
    }
    return normalize(c, 0.25f);
}

// room switch: door creak + shut. creak = lots of tiny clicks with wobbling rate/pitch
inline Clip sceneSwitch() {
    Clip c = silence(1.3f);
    Noise noise;
    const float creak = 0.85f;
    for (float at = 0.0f; at < creak;) {
        const float rate = 38.0f + 22.0f * std::sin(2.0f * Pi * 1.7f * at) + 8.0f * noise.next(); // clicks/s
        const float ping = 650.0f + 250.0f * std::sin(2.0f * Pi * 0.9f * at);
        const float swell = std::sin(Pi * at / creak);
        const std::size_t first = std::size_t(at * SampleRate), count = std::size_t(0.012f * SampleRate);
        for (std::size_t i = 0; i < count && first + i < c.size(); ++i) {
            const float t = float(i) / SampleRate;
            c[first + i] += 0.5f * swell * std::sin(2.0f * Pi * ping * t) * std::exp(-t / 0.003f);
        }
        at += 1.0f / std::max(rate, 15.0f);
    }
    addThump(c, 0.92f, 70.0f, 0.35f, 0.9f); // shut
    return normalize(c, 0.5f);
}

// horror on sting: falling boom + Bb5/B5/C6 cluster + hiss
inline Clip horrorOn() {
    Clip c = sweep(2.2f, [](float t) { return 58.0f - 26.0f * std::min(t / 1.2f, 1.0f); },
                   [](float t, float wave_phase) { return 0.9f * (sine(wave_phase) + 0.4f * sine(2.0f * wave_phase)) * envelope(t, 0.01f, 2.2f); });
    auto shrill = [](float wave_phase) { return 0.6f * triangle(wave_phase) + 0.4f * sine(wave_phase); };
    const float cluster[3] = {932.33f, 987.77f, 1046.5f};
    for (float f : cluster) addNote(c, f, 0.0f, 1.9f, 0.14f, shrill, 0.03f);
    Noise noise;
    LowPass hiss;
    for (std::size_t i = 0; i < c.size(); ++i) {
        const float t = float(i) / SampleRate;
        c[i] += 1.5f * hiss.run(noise.next(), 3000.0f) * burst(t, 0.002f, 0.25f);
    }
    return normalize(c, 0.85f);
}

// horror off
inline Clip horrorOff() {
    const float length = 1.0f;
    return normalize(sweep(length, [&](float t) { return 330.0f * std::pow(1.0f / 3.0f, t / length); },
                           [&](float t, float wave_phase) { return (sine(wave_phase) + 0.3f * triangle(wave_phase)) * envelope(t, 0.05f, length); }),
                     0.3f);
}

// light switch click
inline Clip lightSwitch() {
    const float length = 0.05f;
    Noise noise;
    LowPass snap;
    return normalize(sweep(length, [](float) { return 2200.0f; },
                           [&](float t, float wave_phase) {
                               return 0.4f * sine(wave_phase) * burst(t, 0.0005f, 0.02f) +
                                      2.0f * snap.run(noise.next(), 5000.0f) * burst(t, 0.0005f, 0.008f);
                           }),
                     0.3f);
}

// --- background music, 24s loop
// drone on A (2 oscillators 0.25Hz apart so it beats) + fifth + wind + detuned music box in A minor
inline Clip music() {
    const float loop = 24.0f, fade = 1.0f;
    Clip c = silence(loop + fade);
    Noise noise;
    LowPass wind1, wind2;
    auto at = [](double freq, double t) { return float(std::sin(2.0 * 3.14159265358979 * freq * t)); }; // double so it doesn't drift
    for (std::size_t i = 0; i < c.size(); ++i) {
        const double t = double(i) / SampleRate;
        const float drone = 0.30f * (at(55.0, t) + 0.35f * at(110.0, t) + 0.15f * at(165.0, t)) +
                            0.30f * (at(55.25, t) + 0.35f * at(110.5, t)) +
                            0.12f * at(82.5, t) * (0.6f + 0.4f * at(1.0 / 8.0, t));
        const float cutoff = 400.0f + 300.0f * at(1.0 / 12.0, t);
        const float wind = 3.0f * wind2.run(wind1.run(noise.next(), cutoff), cutoff) * (0.5f + 0.5f * at(1.0 / 6.0, t));
        c[i] = drone + 0.25f * wind;
    }
    const float box[8][2] = {{1.0f, 440.0f},  {3.5f, 523.25f},  {6.0f, 659.25f},  {8.5f, 587.33f * 0.985f},
                             {12.0f, 493.88f}, {14.5f, 523.25f}, {17.0f, 440.0f}, {20.0f, 329.63f * 0.985f}};
    for (const auto& note : box) addBell(c, note[1], note[0], 3.0f, 0.18f);
    return normalize(loopSeamless(c, fade), 0.5f);
}

// --- horror layer, 8s loop: heartbeat at 75bpm + high whine
inline Clip horrorLoop() {
    const float loop = 8.0f, fade = 0.5f;
    Clip c = silence(loop + fade);
    for (int beat = 0; beat < 10; ++beat) {
        const float start = 0.8f * float(beat);
        addThump(c, start, 55.0f, 0.14f, 0.9f);         // lub
        addThump(c, start + 0.28f, 48.0f, 0.12f, 0.6f); // dub
    }
    for (std::size_t i = 0; i < c.size(); ++i) {
        const float t = float(i) / SampleRate;
        c[i] += 0.03f * (std::sin(2.0f * Pi * 932.0f * t) + std::sin(2.0f * Pi * 988.0f * t)) *
                (0.6f + 0.4f * std::sin(2.0f * Pi * t / 4.0f));
    }
    return normalize(loopSeamless(c, fade), 0.6f);
}

inline Clip make(Sfx s) {
    switch (s) {
        case Sfx::StepLeft:    return footstep(0);
        case Sfx::StepRight:   return footstep(1);
        case Sfx::Interact:    return interact();
        case Sfx::Bump:        return bump();
        case Sfx::ViewSwitch:  return viewSwitch();
        case Sfx::SceneSwitch: return sceneSwitch();
        case Sfx::HorrorOn:    return horrorOn();
        case Sfx::HorrorOff:   return horrorOff();
        case Sfx::LightSwitch: return lightSwitch();
        default:               return silence(0.01f);
    }
}

} // namespace Synth
