#pragma once
// Decides which sounds to play (AU2). Compares this frame to the last one and returns what changed,
// main.cpp then plays them. Keeps the audio library out of the game code.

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
    float stride = 0.7f;  // m per footstep
    float bumpGap = 0.5f; // min seconds between bumps

    // call after Player::update
    std::vector<Sfx> update(const PlayerInput& in, float dt, double now, const Player& player, const Scene& scene,
                            const Views& views, const PlayerCameras& cameras, const Horror& horror,
                            const Interactions& interactions, const bool lightsOn[3], int lightLook)
    {
        std::vector<Sfx> sounds;
        if (started)
        {
            const bool newRoom = &scene != room;
            if (newRoom)
                sounds.push_back(Sfx::SceneSwitch);
            if (views.mode != view || cameras.mode != camera)
                sounds.push_back(Sfx::ViewSwitch);
            if (horror.on != horrorOn)
                sounds.push_back(horror.on ? Sfx::HorrorOn : Sfx::HorrorOff);
            if (lightLook != look || lightsOn[0] != lights[0] || lightsOn[1] != lights[1] || lightsOn[2] != lights[2])
                sounds.push_back(Sfx::LightSwitch);
            if (interactions.running() && !inspecting)
                sounds.push_back(Sfx::Interact);

            // steps/bumps: bn-compare el masafa elly el player 3ayez yemsheeha b elly mesheeha fe3lan.
            // el teleport lel spawn point mesh bey-et7seb
            const glm::vec3 moved = player.position - position;
            const float got = glm::length(glm::vec2(moved.x, moved.z));
            const float meant = wantsToWalk(in, player) ? player.walkSpeed * dt : 0.0f;
            if (newRoom || meant <= 0.0f)
                walked = 0.6f * stride; // so the first step comes quickly
            else if ((walked += got) >= stride)
            {
                walked -= stride;
                sounds.push_back(leftFoot ? Sfx::StepLeft : Sfx::StepRight);
                leftFoot = !leftFoot;
            }
            // thud wa7da lama te5bat fe 7aga, mesh kol frame w enta betzo2.
            // el slide 3al furniture lessa bey7arakak fa mesh bump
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
    bool started = false; // first frame just records the state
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

    // same as in Player::step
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
