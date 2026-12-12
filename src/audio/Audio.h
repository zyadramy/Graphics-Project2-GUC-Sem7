#pragma once
// audio through miniaudio (external/miniaudio, public domain): engine wa7ed with global
// volume (0 le 10) w mute. music loop + horror loop + sfx (AU1, AU2)
// Kol sot gay men Synth.h w byetsallem le miniaudio men el memory b esm, fa mesh
// me7tageen sound files. Law el machine mafihash audio device, start() btefshal w ay
// call tanya mesh bte3mel 7aga: El game beyshta8al men 8eir sot badal ma ye2a3.
// miniaudio implementation is in audio/miniaudio.cpp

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

    // false = no audio device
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

        // horror layer loops the whole time at volume 0, setHorror() fades it in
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

    // fire and forget, same effect momken overlap m3 nafso
    void play(Sfx s) {
        if (!ready) return;
        ma_engine_play_sound(&engine, name(s), nullptr);
    }

    // every frame with Horror::strength(). music gets a bit quieter as the horror layer comes in
    void setHorror(float strength) {
        if (musicReady) ma_sound_set_volume(&music, MusicVolume * (1.0f - 0.4f * strength));
        if (horrorReady) ma_sound_set_volume(&horror, HorrorVolume * strength);
    }

    // volume/mute from Project 1 (not bound to any key here)
    void louder()     { level = std::min(level + 1, MaxLevel); muted = false; applyVolume(); }
    void quieter()    { level = std::max(level - 1, 0); applyVolume(); }
    void toggleMute() { muted = !muted; applyVolume(); }
    int  volumeLevel() const { return level; }
    bool isMuted() const { return muted; }
    bool available() const { return ready; }

private:
    static constexpr int SfxCount = int(Sfx::Count);
    static constexpr float MusicVolume = 0.6f, HorrorVolume = 0.8f;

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
