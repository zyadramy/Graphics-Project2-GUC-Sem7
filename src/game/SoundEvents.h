#pragma once
// [AU2] The sound effects the game can ask for. The game only names the event (GameSounds.h picks them
// each frame); audio/Audio.h turns it into sound, so the game code has no audio library.
// header-only: no CMakeLists.txt change needed

enum class Sfx {
    StepLeft,    // a footstep on the wooden floor (the two feet sound a little different)
    StepRight,
    Interact,    // E starts inspecting an object (IN2)
    Bump,        // walking into a wall or the furniture (SC4, NV5)
    ViewSwitch,  // T, F, G or P changes the view or the camera (VW1-VW5)
    SceneSwitch, // 1 or 2 changes the room (NV4)
    HorrorOn,    // H turns horror mode on: the sting (HR1)
    HorrorOff,   // H turns it off
    LightSwitch, // 7, 8, 9 or L changes the lights (LT5, LT6)
    Count        // number of effects (mesh sot)
};
