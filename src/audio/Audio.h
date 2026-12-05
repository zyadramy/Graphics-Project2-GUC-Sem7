#pragma once
// [AU1] audio through miniaudio (external/miniaudio, public domain): engine wa7ed with global
//       volume (0 le 10) w mute
// [AU2] Looping background music. [AU3] Sound effects, and several can play at once.
// Kol sot gay men Synth.h w byetsallem le miniaudio men el memory b esm, fa mesh
// me7tageen sound files. Law el machine mafihash audio device, start() btefshal w ay
// call tanya mesh bte3mel 7aga: El game beyshta8al men 8eir sot badal ma ye2a3.
// The implementation of miniaudio is compiled once, in audio/miniaudio.cpp. This file only needs
// its declarations.

#include <algorithm>
#include "miniaudio.h"
#include "../game/SoundEvents.h"
#include "Synth.h"

class Audio {
public:
    static constexpr int MaxLevel = 10;

    Audio() = default;
    Audio(const Audio&) = delete; // el engine mamnoo3 yetnesa5
    Audio& operator=(const Audio&) = delete;

    ~Audio() {
        if (musicReady) ma_sound_uninit(&music);
        if (ready) ma_engine_uninit(&engine); // kaman removes the registered clips
    }

    // Opens the default audio device, builds every sound and starts the music. False means no sound.
    bool start() {
        if (ma_engine_init(nullptr, &engine) != MA_SUCCESS) return false;
        ready = true;

        ma_resource_manager* sounds = ma_engine_get_resource_manager(&engine);
        for (int i = 0; i < SfxCount; ++i) {
            clips[i] = Synth::make(Sfx(i));
            ma_resource_manager_register_decoded_data(sounds, name(Sfx(i)), clips[i].data(), clips[i].size(),
                                                      ma_format_f32, 1, Synth::SampleRate);
        }

        musicClip = Synth::music();
        ma_resource_manager_register_decoded_data(sounds, "music", musicClip.data(), musicClip.size(),
                                                  ma_format_f32, 1, Synth::SampleRate);
        if (ma_sound_init_from_file(&engine, "music", 0, nullptr, nullptr, &music) == MA_SUCCESS) {
            musicReady = true;
            ma_sound_set_looping(&music, MA_TRUE);
            ma_sound_set_volume(&music, 0.6f); // awta shwaya men el effects
            ma_sound_start(&music);
        }
        applyVolume();
        return true;
    }

    // AU3: fire and forget, same effect momken overlap m3 nafso. el laser is the exception: kaza
    // Ranger m3 ba3d would be constant buzz, so it plays marra wa7da max every LaserGapMs
    void play(Sfx s) {
        if (!ready) return;
        if (s == Sfx::Laser) {
            ma_uint64 now = ma_engine_get_time_in_milliseconds(&engine);
            if (now < nextLaser) return;
            nextLaser = now + LaserGapMs;
        }
        ma_engine_play_sound(&engine, name(s), nullptr);
    }

    // AU1 / AU4: the global volume and mute.
    void louder()     { level = std::min(level + 1, MaxLevel); muted = false; applyVolume(); }
    void quieter()    { level = std::max(level - 1, 0); applyVolume(); }
    void toggleMute() { muted = !muted; applyVolume(); }
    int  volumeLevel() const { return level; }
    bool isMuted() const { return muted; }
    bool available() const { return ready; }

private:
    static constexpr int SfxCount = int(Sfx::Count);
    static constexpr ma_uint64 LaserGapMs = 500;

    ma_engine engine{};
    ma_sound music{};
    bool ready = false, musicReady = false;
    int level = 7;     // men 0 le MaxLevel
    bool muted = false;
    ma_uint64 nextLaser = 0; // engine time (ms) when laser can play agian
    Synth::Clip clips[SfxCount];
    Synth::Clip musicClip;

    void applyVolume() {
        if (ready) ma_engine_set_volume(&engine, muted ? 0.0f : float(level) / float(MaxLevel));
    }

    // El esm elly kol clip bey-register beeh fe miniaudio.
    static const char* name(Sfx s) {
        static const char* names[SfxCount] = {"laser", "alienShot", "drillHit", "crusherHit", "alienDown", "crystal",
                                               "place", "select", "button", "wave", "win", "lose"};
        int i = int(s);
        return (i >= 0 && i < SfxCount) ? names[i] : names[0];
    }
};
