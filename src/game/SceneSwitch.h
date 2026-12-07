#pragma once
// [NV4] Scene switching: keys 1 and 2 open Scene 1 (the living room) and Scene 2 (the bedroom) at any time,
// in any order, in every view and camera mode, without restarting. Both rooms are loaded at startup (G5) and
// stay two fixed Scene objects for the whole run (never in a vector that could move them: LightEffects keeps
// each room's light values by its address), so a switch never waits for models.
// A switch (team decision T7) ends a running interaction first (T11), leaves the old room with clean horror
// and interaction layers, and puts the player on the new room's spawn point with the camera already there.
// Horror mode, the current view (Top, Front and Side re-frame to the new room by themselves), first or third
// person, keys 7, 8 and 9 and the L look all stay as they are (LT5).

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

    // The room shown now. Pass it to everything that takes a Scene this frame.
    Scene& active() const { return *rooms[current]; }
    int activeIndex() const { return current; } // 0 = Scene 1, 1 = Scene 2

    // [NV4] 1 and 2, once per press (holding one down doesn't keep switching). Call once per frame, before
    // anything uses active(), with glfwGetTime().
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

    // [NV4] Opens room 0 or 1; the room already shown stays as it is. Returns true if the room changed.
    bool open(int room, double now, Player& player, PlayerCameras& cameras, Horror& horror,
              Interactions& interactions, Views& views)
    {
        if (room < 0 || room > 1 || room == current)
            return false;
        Scene& old = active();
        interactions.stop(old, player, horror, views); // [T11] the object and the lights reset, the keys unlock
        horror.leave(old);                              // [HR1] the old room's horror layers are cleared
        current = room;
        player.spawnAt(active());                       // at the new room's spawn point, looking ahead
        cameras.snap(player, active());                 // the camera jumps there, no blend across rooms
        switchedAt = now;
        return true;
    }

    // [NV4] The room's name in the top-left corner for 2 s after a switch, under the L look's name (LT6),
    // between Hud::begin() and end().
    void drawHud(Hud& hud, double now) const
    {
        if (switchedAt < 0.0 || now - switchedAt > 2.0)
            return;
        static const char* names[2] = {"SCENE 1: LIVING ROOM", "SCENE 2: BEDROOM"};
        const std::string label = std::string(names[current]) + " - PRESS 1 OR 2 TO SWITCH";
        const float dot = 3.0f, x = 16.0f, y = 16.0f + 13.0f * dot; // one line below the look's name
        hud.rect(x - 3 * dot, y - 2 * dot, Hud::textWidth(label, dot) + 6 * dot, 11 * dot, glm::vec4(0.0f, 0.0f, 0.0f, 0.6f));
        hud.text(label, x, y, dot, glm::vec4(0.85f, 0.9f, 1.0f, 0.9f));
    }

private:
    Scene* rooms[2];
    int current = 0; // the game starts in the living room
    bool keyWasDown[2] = {false, false};
    double switchedAt = -1.0;
};
