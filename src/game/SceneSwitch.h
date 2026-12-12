#pragma once
// Room switching with 1 / 2 (NV4).
// el 2 rooms bey-load fel awel fa el switch instant. lazem yefdalo fe nafs el address
// 3ashan LightEffects 7afza el values b Scene* - mat7otohomsh fe vector.
// On a switch: stop any interaction, clear the old room's horror layers, spawn the player in the new room.
// Horror on/off, the view, 1st/3rd person, 7/8/9 and the L look all carry over.

#include <string>

#ifndef GLAD_GL_H_
#include <glad/gl.h>
#endif
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "../engine/Scene.h"
#include "../ui/Hud.h"
#include "Cameras.h"
#include "Horror.h"
#include "Interactions.h"
#include "Player.h"
#include "Views.h"

class SceneSwitch {
public:
    SceneSwitch(Scene& first, Scene& second) : rooms{&first, &second} {}

    Scene& active() const { return *rooms[current]; }
    int activeIndex() const { return current; } // 0 or 1

    // call every frame before anything uses active()
    void handleKeys(GLFWwindow* window, double now, Player& player, PlayerCameras& cameras, Horror& horror,
                    Interactions& interactions, Views& views)
    {
        for (int i = 0; i < 2; ++i)
        {
            const bool down = glfwGetKey(window, GLFW_KEY_1 + i) == GLFW_PRESS;
            if (down && !keyWasDown[i])
                open(i, now, player, cameras, horror, interactions, views);
            keyWasDown[i] = down;
        }
    }

    // returns false if it's already the current room
    bool open(int room, double now, Player& player, PlayerCameras& cameras, Horror& horror,
              Interactions& interactions, Views& views)
    {
        if (room < 0 || room > 1 || room == current)
            return false;
        Scene& old = active();
        interactions.stop(old, player, horror, views);
        horror.leave(old);
        current = room;
        player.spawnAt(active());
        cameras.snap(player, active()); // no blend between rooms
        switchedAt = now;
        return true;
    }

    // room name for 2s, one line under the L look label
    void drawHud(Hud& hud, double now) const
    {
        if (switchedAt < 0.0 || now - switchedAt > 2.0)
            return;
        static const char* names[2] = {"SCENE 1: LIVING ROOM", "SCENE 2: BEDROOM"};
        const std::string label = std::string(names[current]) + " - PRESS 1 OR 2 TO SWITCH";
        const float dot = 3.0f, x = 16.0f, y = 16.0f + 26.0f * dot;
        hud.rect(x - 3 * dot, y - 2 * dot, Hud::textWidth(label, dot) + 6 * dot, 11 * dot, glm::vec4(0.0f, 0.0f, 0.0f, 0.6f));
        hud.text(label, x, y, dot, glm::vec4(0.85f, 0.9f, 1.0f, 0.9f));
    }

private:
    Scene* rooms[2];
    int current = 0;
    bool keyWasDown[2] = {false, false};
    double switchedAt = -1.0;
};
