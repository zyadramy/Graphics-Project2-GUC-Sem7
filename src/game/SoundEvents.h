#pragma once
// sound effect ids. GameSounds picks them, Audio.h plays them

enum class Sfx {
    StepLeft,    // left/right sound slightly different
    StepRight,
    Interact,    // E
    Bump,        // walked into a wall/furniture
    ViewSwitch,  // T F G P
    SceneSwitch, // 1 / 2
    HorrorOn,
    HorrorOff,
    LightSwitch, // 7 8 9 or L
    Count        // number of effects (mesh sot)
};
