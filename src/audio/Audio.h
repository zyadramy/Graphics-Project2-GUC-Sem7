#pragma once
// [AU1] audio through miniaudio (external/miniaudio, public domain): engine wa7ed with global
//       volume (0 le 10) w mute
// [AU2] The looping background music, the horror layer under it (its volume follows horror mode) and
//       the sound effects; several can play at once.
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
        if (horrorReady) ma_sound_uninit(&horror);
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
            ma_sound_set_volume(&music, MusicVolume); // awta shwaya men el effects
            ma_sound_start(&music);
        }

        // [AU2] The horror layer: it plays all the time, silent until setHorror() turns it up, so it
        // swells in and out smoothly with horror mode.
        horrorClip = Synth::horrorLoop();
        ma_resource_manager_register_decoded_data(sounds, "horror", horrorClip.data(), horrorClip.size(),
                                                  ma_format_f32, 1, Synth::SampleRate);
        if (ma_sound_init_from_file(&engine, "horror", 0, nullptr, nullptr, &horror) == MA_SUCCESS) {
            horrorReady = true;
            ma_sound_set_looping(&horror, MA_TRUE);
            ma_sound_set_volume(&horror, 0.0f);
            ma_sound_start(&horror);
        }
        applyVolume();
        return true;
    }

    // [AU2] fire and forget, same effect momken overlap m3 nafso (two footsteps close together, say).
    void play(Sfx s) {
        if (!ready) return;
        ma_engine_play_sound(&engine, name(s), nullptr);
    }

    // [AU2] [HR1] Horror mode's strength (Horror::strength(), 0 to 1), once per frame: the horror layer
    // swells with it and the music sinks a little under it.
    void setHorror(float strength) {
        if (musicReady) ma_sound_set_volume(&music, MusicVolume * (1.0f - 0.4f * strength));
        if (horrorReady) ma_sound_set_volume(&horror, HorrorVolume * strength);
    }

    // [AU1] the global volume and mute (from Project 1; not on a key in this game).
    void louder()     { level = std::min(level + 1, MaxLevel); muted = false; applyVolume(); }
    void quieter()    { level = std::max(level - 1, 0); applyVolume(); }
    void toggleMute() { muted = !muted; applyVolume(); }
    int  volumeLevel() const { return level; }
    bool isMuted() const { return muted; }
    bool available() const { return ready; }

private:
    static constexpr int SfxCount = int(Sfx::Count);
    static constexpr float MusicVolume = 0.6f, HorrorVolume = 0.8f; // [AU2]

    ma_engine engine{};
    ma_sound music{}, horror{};
    bool ready = false, musicReady = false, horrorReady = false;
    int level = 7;     // men 0 le MaxLevel
    bool muted = false;
    Synth::Clip clips[SfxCount];
    Synth::Clip musicClip, horrorClip;

    void applyVolume() {
        if (ready) ma_engine_set_volume(&engine, muted ? 0.0f : float(level) / float(MaxLevel));
    }

    // El esm elly kol clip bey-register beeh fe miniaudio.
    static const char* name(Sfx s) {
        static const char* names[SfxCount] = {"stepLeft", "stepRight", "interact", "bump", "viewSwitch",
                                               "sceneSwitch", "horrorOn", "horrorOff", "lightSwitch"};
        int i = int(s);
        return (i >= 0 && i < SfxCount) ? names[i] : names[0];
    }
};
