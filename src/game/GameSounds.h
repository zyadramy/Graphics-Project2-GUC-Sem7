#pragma once
// [AU2] Picks the game's sounds. Once per frame it compares the game with the last frame (the player's
// position, the view and camera, the room, horror mode, the lights, E) and returns the sounds of what
// just changed. main.cpp plays them through Audio (src/audio/Audio.h), so none of the game's files
// needs to know about sound, and a test can check the sounds without an audio device.

#include <vector>

#include <glm/glm.hpp>

#include "../engine/Scene.h"
#include "Cameras.h"
#include "Horror.h"
#include "Interactions.h"
#include "Player.h"
#include "SoundEvents.h"
#include "Views.h"

class GameSounds {
public:
    float stride = 0.7f;  // metres walked between two footsteps
    float bumpGap = 0.5f; // seconds: at most one bump this often while pushing against something

    // Call once per frame after the player has moved (Player::update), with the keys held this frame
    // (PlayerInput::read), that frame's dt and glfwGetTime(). lightLook is LightEffects::look.
    std::vector<Sfx> update(const PlayerInput& in, float dt, double now, const Player& player, const Scene& scene,
                            const Views& views, const PlayerCameras& cameras, const Horror& horror,
                            const Interactions& interactions, const bool lightsOn[3], int lightLook)
    {
        std::vector<Sfx> sounds;
        if (started)
        {
            const bool newRoom = &scene != room; // [NV4] 1 or 2
            if (newRoom)
                sounds.push_back(Sfx::SceneSwitch);
            if (views.mode != view || cameras.mode != camera) // [VW1-VW5] T, F, G, P and the buttons
                sounds.push_back(Sfx::ViewSwitch);
            if (horror.on != horrorOn) // [HR1] H
                sounds.push_back(horror.on ? Sfx::HorrorOn : Sfx::HorrorOff);
            if (lightLook != look || lightsOn[0] != lights[0] || lightsOn[1] != lights[1] || lightsOn[2] != lights[2])
                sounds.push_back(Sfx::LightSwitch); // [LT5] 7, 8, 9 and [LT6] L
            if (interactions.running() && !inspecting) // [IN2] E on an object in reach
                sounds.push_back(Sfx::Interact);

            // Footsteps and bumps, from how far the player meant to walk this frame and how far they got.
            // The jump to a new room's spawn point isn't a walk.
            const glm::vec3 moved = player.position - position;
            const float got = glm::length(glm::vec2(moved.x, moved.z));
            const float meant = wantsToWalk(in, player) ? player.walkSpeed * dt : 0.0f;
            if (newRoom || meant <= 0.0f)
                walked = 0.6f * stride; // standing still: the first step comes soon after starting to walk
            else if ((walked += got) >= stride)
            {
                walked -= stride;
                sounds.push_back(leftFoot ? Sfx::StepLeft : Sfx::StepRight);
                leftFoot = !leftFoot;
            }
            // [SC4] [NV5] Stopped by a wall or the furniture: one thud when the player runs into it, not
            // one every frame they keep pushing. Sliding along furniture still moves them, so it's no bump.
            const bool blocked = !newRoom && meant > 0.0f && got < 0.3f * meant;
            if (blocked && !wasBlocked && now - lastBump >= bumpGap)
            {
                sounds.push_back(Sfx::Bump);
                lastBump = now;
            }
            wasBlocked = blocked;
        }
        started = true;
        room = &scene;
        view = views.mode;
        camera = cameras.mode;
        horrorOn = horror.on;
        look = lightLook;
        for (int i = 0; i < 3; ++i)
            lights[i] = lightsOn[i];
        inspecting = interactions.running();
        position = player.position;
        return sounds;
    }

private:
    bool started = false; // the first frame only remembers how things are
    const Scene* room = nullptr;
    View view = View::Normal;
    PlayerCameras::Mode camera = PlayerCameras::ThirdPerson;
    bool horrorOn = false;
    int look = 0;
    bool lights[3] = {true, true, true};
    bool inspecting = false;
    glm::vec3 position{0.0f};
    float walked = 0.0f;
    bool leftFoot = true;
    bool wasBlocked = false;
    double lastBump = -1e9;

    // The held keys add up to a direction, as in Player::step (W and S together cancel out).
    static bool wantsToWalk(const PlayerInput& in, const Player& player)
    {
        if (player.locked)
            return false;
        glm::vec3 move(0.0f);
        if (in.forward) move += player.front();
        if (in.back) move -= player.front();
        if (in.right) move += player.right();
        if (in.left) move -= player.right();
        return glm::dot(move, move) > 1e-6f;
    }
};
