#pragma once
// [VW1] The four views. T, F and G switch to Top, Front and Side; the same key again goes back to normal
// navigation. P is Perspective: in normal navigation it calls togglePerspective() (first/third person,
// CM2); in Top, Front or Side it goes back to normal navigation, in the mode used last (key map, T3).
// A click on a button does the same as its key. Only the camera changes, so the player can move in
// every view.
// [VW2] Top: straight down on the whole room, with the back wall at the top of the screen.
// [VW3] Front: from the front wall toward the back wall (-z).
// [VW4] Side: from the right wall toward the left wall (-x).
// Top, Front and Side are orthographic. They frame the current Scene's room box (roomMin, roomMax) at
// the window's aspect, above the buttons, so they re-frame after a resize or a scene switch (T5, T7).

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

    // [VW2-VW4] The objects each view hides, by id, so walls don't block its camera: the ceiling in Top,
    // the front wall in Front and the right wall in Side. Empty until the room shells exist (SC3); then
    // list both rooms' ids here. An id the current room doesn't have is skipped.
    std::vector<std::string> hideInTop, hideInFront, hideInSide;

    // [VW1] P's first/third-person switch belongs to the cameras (CM2). Until they're joined, this stub
    // only prints a line; then main.cpp sets it to the camera's own switch.
    std::function<void()> togglePerspective = [] { std::cout << "[VW1] P: first/third person comes with CM2" << std::endl; };

    bool ortho() const { return mode != View::Normal; }

    // [VW1] Reads the view keys and the mouse. Call it once per frame, before drawing.
    void update(GLFWwindow* window, int width, int height)
    {
        buttons.layout(width, height);

        static const int keys[4] = {GLFW_KEY_T, GLFW_KEY_F, GLFW_KEY_G, GLFW_KEY_P};
        for (int i = 0; i < 4; ++i)
        {
            const bool down = glfwGetKey(window, keys[i]) == GLFW_PRESS;
            if (down && !keyWasDown[i]) // once per press, not every frame while it's held
                press(i);
            keyWasDown[i] = down;
        }

        // The cursor is in window coordinates and the buttons in framebuffer pixels (more on high-DPI screens).
        double mouseX = 0.0, mouseY = 0.0;
        int windowW = 0, windowH = 0;
        glfwGetCursorPos(window, &mouseX, &mouseY);
        glfwGetWindowSize(window, &windowW, &windowH);
        hovered = (windowW > 0 && windowH > 0)
                      ? buttons.at(float(mouseX * width / windowW), float(mouseY * height / windowH))
                      : -1;
        const bool mouseDown = glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS;
        if (mouseDown && !mouseWasDown && hovered >= 0)
            press(hovered);
        mouseWasDown = mouseDown;
    }

    // [VW1] Button 0-3 (Top, Front, Side, Perspective) was pressed, by its key or by a click.
    void press(int button)
    {
        flashUntil[button] = glfwGetTime() + 0.15;
        if (button == 3) // Perspective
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

    // [VW2-VW4] The view matrix: a camera outside the room, looking at its centre.
    glm::mat4 view(const Scene& scene) const
    {
        const glm::vec3 centre = (scene.roomMin + scene.roomMax) * 0.5f;
        const float distance = glm::length(scene.roomMax - scene.roomMin); // outside the room on every side
        glm::vec3 out, up;
        axes(out, up);
        return glm::lookAt(centre + out * distance, centre, up);
    }

    // [VW2-VW4] The orthographic projection that fits the whole room box in the window above the
    // buttons, with a margin, at the window's aspect (nothing is stretched).
    glm::mat4 projection(const Scene& scene, int width, int height) const
    {
        // The room box's 8 corners in the camera's coordinates give its width, height and depth on screen.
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

        // Metres per pixel: whichever the room's width or height needs more of.
        const float margin = 4.0f * buttons.dot;
        const float freeHeight = height - buttons.reserved; // the part of the window above the buttons
        const float perPixel = std::max((hi.x - lo.x) / std::max(width - 2.0f * margin, 1.0f),
                                        (hi.y - lo.y) / std::max(freeHeight - 2.0f * margin, 1.0f));
        // The room's centre goes to the middle of that part, freeHeight / 2 pixels below the window's top.
        const glm::vec2 centre((lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f);
        const float left = centre.x - width * 0.5f * perPixel, right = centre.x + width * 0.5f * perPixel;
        const float top = centre.y + freeHeight * 0.5f * perPixel, bottom = top - height * perPixel;
        // The camera looks down -z, so the room is -hi.z to -lo.z in front of it; 1 m spare on each side.
        return glm::ortho(left, right, bottom, top, -hi.z - 1.0f, -lo.z + 1.0f);
    }

    // [VW2-VW4] Call before drawing the player and the room, and endDraw() after them. It hides this
    // view's objects, and in Top, Front and Side it shows the player model even if first person hid it
    // (PL2). endDraw() puts back only what this changed, so it never undoes anything else that hid them.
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

    // [VW1] The buttons, plus a caption in Top, Front and Side saying how to go back. Call it between
    // Hud::begin() and Hud::end().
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
    int hovered = -1;              // the button under the mouse, or -1
    double flashUntil[4] = {};     // a pressed button flashes until this time
    std::vector<SceneObject*> hiddenNow; // what beginDraw() hid, for endDraw()
    PlayerModel* shownPlayer = nullptr;  // the player model if beginDraw() showed it

    // Which way the camera is from the room's centre, and which way is up on the screen.
    void axes(glm::vec3& out, glm::vec3& up) const
    {
        switch (mode)
        {
        case View::Top:   out = {0, 1, 0}; up = {0, 0, -1}; break; // above; the back wall (-z) at the top of the screen
        case View::Front: out = {0, 0, 1}; up = {0, 1, 0};  break; // past the front wall (+z)
        default:          out = {1, 0, 0}; up = {0, 1, 0};  break; // Side: past the right wall (+x)
        }
    }

    const std::vector<std::string>& hiddenIds() const
    {
        static const std::vector<std::string> none;
        return mode == View::Top ? hideInTop : mode == View::Front ? hideInFront : mode == View::Side ? hideInSide : none;
    }
};
