#pragma once
// Top / Front / Side / Perspective views (VW1-VW5)
// T, F, G toggle the ortho views (same key again goes back). P swaps first/third person, or leaves an
// ortho view. Buttons do the same as the keys. Only the camera changes so you can still walk around.
// The ortho cameras fit the room box (roomMin/roomMax) above the buttons, recomputed every frame
// so resizing and switching rooms just work.

#include <algorithm>
#include <functional>
#include <iostream>
#include <string>
#include <vector>

#ifndef GLAD_GL_H_
#include <glad/gl.h>
#endif
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../engine/Scene.h"
#include "../ui/Hud.h"
#include "../ui/ViewButtons.h"
#include "PlayerModel.h"

enum class View { Normal, Top, Front, Side };

struct Views {
    View mode = View::Normal;

    // ids hidden per view so walls don't block the camera (ceiling / front wall / right wall).
    // filled in by hideShellInViews() in RoomShell.h
    std::vector<std::string> hideInTop, hideInFront, hideInSide;

    // placeholder, main.cpp replaces it with the camera's toggle
    std::function<void()> togglePerspective = [] { std::cout << "[VW1] P: first/third person comes with CM2" << std::endl; };

    bool ortho() const { return mode != View::Normal; }

    // keys + mouse, once per frame before drawing
    void update(GLFWwindow* window, int width, int height)
    {
        buttons.layout(width, height);

        static const int keys[4] = {GLFW_KEY_T, GLFW_KEY_F, GLFW_KEY_G, GLFW_KEY_P};
        for (int i = 0; i < 4; ++i)
        {
            const bool down = glfwGetKey(window, keys[i]) == GLFW_PRESS;
            if (down && !keyWasDown[i])
                press(i);
            keyWasDown[i] = down;
        }

        // el cursor b window coords w el buttons b framebuffer pixels (bey5telfo 3ala high DPI)
        double mx = 0.0, my = 0.0;
        int winW = 0, winH = 0;
        glfwGetCursorPos(window, &mx, &my);
        glfwGetWindowSize(window, &winW, &winH);
        hovered = (winW > 0 && winH > 0)
                      ? buttons.at(float(mx * width / winW), float(my * height / winH))
                      : -1;
        const bool mouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (mouseDown && !mouseWasDown && hovered >= 0)
            press(hovered);
        mouseWasDown = mouseDown;
    }

    // 0 top, 1 front, 2 side, 3 perspective
    void press(int button)
    {
        flashUntil[button] = glfwGetTime() + 0.15;
        if (button == 3)
        {
            if (ortho())
                mode = View::Normal;
            else
                togglePerspective();
            return;
        }
        const View pressed = View(button + 1);
        mode = (mode == pressed) ? View::Normal : pressed;
    }

    glm::mat4 view(const Scene& scene) const
    {
        const glm::vec3 centre = (scene.roomMin + scene.roomMax) * 0.5f;
        const float dist = glm::length(scene.roomMax - scene.roomMin); // far enough to be outside on every side
        glm::vec3 out, up;
        axes(out, up);
        return glm::lookAt(centre + out * dist, centre, up);
    }

    // ortho projection bey-fit el room kollaha foo2 el buttons men 8eir stretching
    glm::mat4 projection(const Scene& scene, int width, int height) const
    {
        // room corners in view space -> size on screen
        const glm::mat4 v = view(scene);
        glm::vec3 lo(1e9f), hi(-1e9f);
        for (int i = 0; i < 8; ++i)
        {
            const glm::vec3 corner(i & 1 ? scene.roomMax.x : scene.roomMin.x, i & 2 ? scene.roomMax.y : scene.roomMin.y,
                                   i & 4 ? scene.roomMax.z : scene.roomMin.z);
            const glm::vec3 p = glm::vec3(v * glm::vec4(corner, 1.0f));
            lo = glm::min(lo, p);
            hi = glm::max(hi, p);
        }

        // metres per pixel, bna5od el axis el adya2
        const float margin = 4.0f * buttons.dot;
        const float freeH = height - buttons.reserved; // space above the buttons
        const float perPixel = std::max((hi.x - lo.x) / std::max(width - 2.0f * margin, 1.0f),
                                        (hi.y - lo.y) / std::max(freeH - 2.0f * margin, 1.0f));
        const glm::vec2 c((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f);
        const float left = c.x - width * 0.5f * perPixel, right = c.x + width * 0.5f * perPixel;
        const float top = c.y + freeH * 0.5f * perPixel, bottom = top - height * perPixel;
        // camera looks down -z, +1m spare on near/far
        return glm::ortho(left, right, bottom, top, -hi.z - 1.0f, -lo.z + 1.0f);
    }

    // nendahlha abl el rasm w endDraw() ba3do. bt5abby 7etan el view w bt-show el player fel ortho views.
    // endDraw btraga3 bas elly beginDraw 8ayarto
    void beginDraw(Scene& scene, PlayerModel& player)
    {
        for (const std::string& id : hiddenIds())
            if (SceneObject* object = scene.find(id); object && object->visible)
            {
                object->visible = false;
                hiddenNow.push_back(object);
            }
        if (ortho() && !player.visible)
        {
            player.visible = true;
            shownPlayer = &player;
        }
    }
    void endDraw()
    {
        for (SceneObject* object : hiddenNow)
            object->visible = true;
        hiddenNow.clear();
        if (shownPlayer)
            shownPlayer->visible = false;
        shownPlayer = nullptr;
    }

    // between Hud::begin() and Hud::end()
    void drawHud(Hud& hud, int width) const
    {
        const double now = glfwGetTime();
        bool flashing[4];
        for (int i = 0; i < 4; ++i)
            flashing[i] = now < flashUntil[i];
        const int active = mode == View::Top ? 0 : mode == View::Front ? 1 : mode == View::Side ? 2 : 3;
        buttons.draw(hud, active, hovered, flashing);

        if (mode == View::Top)
            buttons.caption(hud, width, "TOP VIEW - PRESS T AGAIN TO GO BACK");
        else if (mode == View::Front)
            buttons.caption(hud, width, "FRONT VIEW - PRESS F AGAIN TO GO BACK");
        else if (mode == View::Side)
            buttons.caption(hud, width, "SIDE VIEW - PRESS G AGAIN TO GO BACK");
    }

private:
    ViewButtons buttons;
    bool keyWasDown[4] = {};
    bool mouseWasDown = false;
    int hovered = -1;
    double flashUntil[4] = {};
    std::vector<SceneObject*> hiddenNow;
    PlayerModel* shownPlayer = nullptr;

    void axes(glm::vec3& out, glm::vec3& up) const
    {
        switch (mode)
        {
        case View::Top:   out = {0, 1, 0}; up = {0, 0, -1}; break; // back wall at the top of the screen
        case View::Front: out = {0, 0, 1}; up = {0, 1, 0};  break;
        default:          out = {1, 0, 0}; up = {0, 1, 0};  break; // side, from the right wall
        }
    }

    const std::vector<std::string>& hiddenIds() const
    {
        static const std::vector<std::string> none;
        return mode == View::Top ? hideInTop : mode == View::Front ? hideInFront : mode == View::Side ? hideInSide : none;
    }
};
