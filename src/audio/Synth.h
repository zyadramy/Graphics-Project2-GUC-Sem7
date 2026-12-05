#pragma once
// [AU2] [AU3] kol sound fel game is synthesized lama el game yebda2: simple waves (sine,
// square, triangle, noise) shaped by volume envelope. mafeesh sound files, so no license,
// wala 7aga to put in the zip, wala 7aga can go missing on another machine
// A clip is mono, with 32-bit float samples between -1 and 1 and SampleRate samples per second.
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

// A sound whose pitch can slide: freq(t) is the frequency at time t, and voice(t, phase) is the sample.
// The phase is added up step by step, so a sliding pitch stays smooth.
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

// --- [AU3] the effects

inline Clip laser() { // zap 3aly, going down from 1800 to 400 Hz
    const float soundLength = 0.18f;
    return sweep(soundLength, [&](float t) { return 1800.0f - 1400.0f * t / soundLength; },
                 [&](float t, float wave_phase) { return 0.30f * square(wave_phase) * envelope(t, 0.005f, soundLength); });
}

inline Clip alienShot() { // "blorp" beyheez w nazel
    const float soundLength = 0.25f;
    return sweep(soundLength, [&](float t) { return 260.0f - 140.0f * t / soundLength + 30.0f * std::sin(2.0f * Pi * 18.0f * t); },
                 [&](float t, float wave_phase) { return 0.35f * (sine(wave_phase) + 0.3f * square(wave_phase)) * envelope(t, 0.01f, soundLength); });
}

inline Clip drillHit() { // short metalic buzz with some grit
    const float soundLength = 0.12f;
    Noise noise;
    return sweep(soundLength, [](float) { return 140.0f; },
                 [&](float t, float wave_phase) { return (0.25f * square(wave_phase) + 0.35f * noise.next()) * envelope(t, 0.002f, soundLength); });
}

inline Clip crusherHit() { // heavy thump watya
    const float soundLength = 0.22f;
    Noise noise;
    return sweep(soundLength, [&](float t) { return 90.0f - 45.0f * t / soundLength; },
                 [&](float t, float wave_phase) {
                     float e = envelope(t, 0.003f, soundLength);
                     return 0.6f * sine(wave_phase) * e + 0.25f * noise.next() * e * e;
                 });
}

inline Clip alienDown() { // squelch nazel
    const float soundLength = 0.35f;
    Noise noise;
    return sweep(soundLength, [&](float t) { return 520.0f - 450.0f * t / soundLength; },
                 [&](float t, float wave_phase) { return (0.35f * triangle(wave_phase) + 0.15f * noise.next()) * envelope(t, 0.005f, soundLength); });
}

inline Clip crystal() { // chime men 2 notes (E6, w ba3daha B6)
    Clip c = silence(0.45f);
    auto chime = [](float wave_phase) { return sine(wave_phase) + 0.25f * sine(2.0f * wave_phase); };
    addNote(c, 1318.5f, 0.00f, 0.15f, 0.25f, chime, 0.003f);
    addNote(c, 1975.5f, 0.12f, 0.33f, 0.25f, chime, 0.003f);
    return limit(c);
}

inline Clip place() { // soft landing thud ma3 click
    const float soundLength = 0.15f;
    Noise noise;
    return sweep(soundLength, [&](float t) { return 180.0f - 70.0f * t / soundLength; },
                 [&](float t, float wave_phase) {
                     float click = t < 0.01f ? 0.2f * noise.next() : 0.0f;
                     return 0.5f * sine(wave_phase) * envelope(t, 0.003f, soundLength) + click;
                 });
}

inline Clip select() { //blip 2osayar
    Clip c = silence(0.06f);
    addNote(c, 1200.0f, 0.0f, 0.06f, 0.18f, square, 0.002f);
    return c;
}

inline Clip button() { // 2 notes sor3a tal3een
    Clip c = silence(0.08f);
    addNote(c, 880.0f, 0.000f, 0.04f, 0.25f, sine, 0.002f);
    addNote(c, 1320.0f, 0.035f, 0.045f, 0.25f, sine, 0.002f);
    return c;
}

inline Clip waveHorn() { // alarm horn, 2 notes (A3 then E4)
    Clip c = silence(0.95f);
    auto horn = [](float wave_phase) { return 0.6f * triangle(wave_phase) + 0.4f * square(wave_phase); };
    addNote(c, 220.0f, 0.00f, 0.40f, 0.30f, horn, 0.03f);
    addNote(c, 329.6f, 0.30f, 0.65f, 0.30f, horn, 0.03f);
    return limit(c);
}

inline Clip win() { // arpeggio going up: C5 E5 G5, w ba3daha C6 held
    Clip c = silence(1.2f);
    auto bright = [](float wave_phase) { return 0.5f * square(wave_phase) + 0.5f * sine(wave_phase); };
    const float notes[3] = {523.25f, 659.25f, 783.99f};
    for (int i = 0; i < 3; ++i) addNote(c, notes[i], 0.15f * float(i), 0.2f, 0.3f, bright, 0.005f);
    addNote(c, 1046.5f, 0.45f, 0.75f, 0.3f, bright, 0.005f);
    return limit(c);
}

inline Clip lose() { // slow line nazel: G4 E4 C4, then G3 watya
    Clip c = silence(1.65f);
    const float notes[3] = {392.0f, 329.63f, 261.63f};
    for (int i = 0; i < 3; ++i) addNote(c, notes[i], 0.25f * float(i), 0.3f, 0.35f, triangle, 0.01f);
    addNote(c, 196.0f, 0.75f, 0.9f, 0.35f, triangle, 0.01f);
    return limit(c);
}

// --- [AU2] The background music: a 16 second loop fe A minor, 4 chords, kol wa7ed 4 seconds
// (Am, F, C, G). Triangle bass every second, sine arpeggio hady 4 notes per second,
// and a soft pad. Kol note btentehy inside the loop, so it repeats without a click.
inline Clip music() {
    Clip c = silence(16.0f);
    const float bass[4] = {110.0f, 87.31f, 130.81f, 98.0f};  // A2, F2, C3, G2
    const float melody[4][4] = {{440.0f, 523.25f, 659.25f, 523.25f},   // Am: A4 C5 E5 C5
                             {349.23f, 440.0f, 523.25f, 440.0f},    // F:  F4 A4 C5 A4
                             {523.25f, 659.25f, 783.99f, 659.25f},  // C:  C5 E5 G5 E5
                             {392.0f, 493.88f, 587.33f, 493.88f}};  // G:  G4 B4 D5 B4
    for (int chord = 0; chord < 4; ++chord) {
        float start = 4.0f * float(chord);
        for (int beat = 0; beat < 4; ++beat)
            addNote(c, bass[chord], start + float(beat), 0.95f, 0.22f, triangle, 0.02f);
        for (int step = 0; step < 16; ++step)
            addNote(c, melody[chord][step % 4], start + 0.25f * float(step), 0.24f, 0.08f, sine, 0.005f);
        for (int tone = 0; tone < 3; ++tone) // The pad plays the three notes of the chord, swelling and fading.
            addNote(c, melody[chord][tone] * 0.5f, start, 4.0f, 0.03f, sine, 0.8f);
    }
    return limit(c);
}

// El clip beta3 effect wa7ed.
inline Clip make(Sfx s) {
    switch (s) {
        case Sfx::Laser:      return laser();
        case Sfx::AlienShot:  return alienShot();
        case Sfx::DrillHit:   return drillHit();
        case Sfx::CrusherHit: return crusherHit();
        case Sfx::AlienDown:  return alienDown();
        case Sfx::Crystal:    return crystal();
        case Sfx::Place:      return place();
        case Sfx::Select:     return select();
        case Sfx::Button:     return button();
        case Sfx::Wave:       return waveHorn();
        case Sfx::Win:        return win();
        case Sfx::Lose:       return lose();
        default:              return silence(0.01f);
    }
}

} // namespace Synth
