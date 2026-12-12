#pragma once
// Player movement (NV1-NV5, SC4)
// W/S forward/back, A/D strafe, arrows turn and look up/down. Speeds are per second so fps doesn't matter.
// Stays inside the walkable area and slides along big furniture instead of walking through it.

#include <algorithm>
#include <cmath>

// nafs trick camera.h - include glad bas law main.cpp ma3amaloosh
#ifndef GLAD_GL_H_
#include <glad/gl.h>
#endif
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "../engine/Scene.h"

// yaw 0 = +x, yaw 90 = +z (like camera.h), positive pitch looks up
inline glm::vec3 directionFromAngles(float yawDegrees, float pitchDegrees)
{
    const float yaw = glm::radians(yawDegrees), pitch = glm::radians(pitchDegrees);
    return glm::vec3(std::cos(yaw) * std::cos(pitch), std::sin(pitch), std::sin(yaw) * std::cos(pitch));
}

// -> -180..180
inline float wrapDegrees(float degrees)
{
    degrees = std::fmod(degrees + 180.0f, 360.0f);
    if (degrees < 0.0f)
        degrees += 360.0f;
    return degrees - 180.0f;
}

struct FrameClock {
    double last = -1.0;

    float tick()
    {
        const double now = glfwGetTime();
        const float dt = last < 0.0 ? 0.0f : (float)(now - last);
        last = now;
        // lama bnes7ab el window el loop bey2af, men 8eir el cap el frame elly ba3do hayen2ez
        return dt > 0.1f ? 0.1f : dt;
    }
};

// held keys for this frame (separate from GLFW so tests can fake input)
struct PlayerInput {
    bool forward = false, back = false, left = false, right = false;          // WSAD
    bool turnLeft = false, turnRight = false, lookUp = false, lookDown = false; // arrows

    static PlayerInput read(GLFWwindow* window)
    {
        auto held = [window](int key) { return glfwGetKey(window, key) == GLFW_PRESS; };
        PlayerInput in;
        in.forward = held(GLFW_KEY_W);
        in.back = held(GLFW_KEY_S);
        in.left = held(GLFW_KEY_A);
        in.right = held(GLFW_KEY_D);
        in.turnLeft = held(GLFW_KEY_LEFT);
        in.turnRight = held(GLFW_KEY_RIGHT);
        in.lookUp = held(GLFW_KEY_UP);
        in.lookDown = held(GLFW_KEY_DOWN);
        return in;
    }
};

struct Player {
    glm::vec3 position{0.0f}; // feet
    float yaw = -90.0f;
    float pitch = 0.0f;

    float walkSpeed = 1.6f;  // m/s
    float turnSpeed = 90.0f; // deg/s
    float maxPitch = 89.0f;  // stop before 90 so the view doesn't flip
    float radius = 0.25f;    // for furniture collision
    bool locked = false;     // true during an interaction

    void spawnAt(const Scene& scene)
    {
        position = scene.spawn;
        yaw = scene.spawnYaw;
        pitch = 0.0f;
    }

    // flat 3al ard 3ashan lama tboss foo2 mate6la3sh fel hawa
    glm::vec3 front() const { return directionFromAngles(yaw, 0.0f); }
    glm::vec3 right() const { return glm::vec3(-std::sin(glm::radians(yaw)), 0.0f, std::cos(glm::radians(yaw))); }

    // with pitch, for the first person camera and the flashlight
    glm::vec3 lookDirection() const { return directionFromAngles(yaw, pitch); }

    void update(GLFWwindow* window, float dt, const Scene& scene) { step(PlayerInput::read(window), dt, scene); }

    void step(const PlayerInput& in, float dt, const Scene& scene)
    {
        if (!locked)
        {
            const float turn = turnSpeed * dt;
            if (in.turnLeft) yaw -= turn;
            if (in.turnRight) yaw += turn;
            if (in.lookUp) pitch += turn;
            if (in.lookDown) pitch -= turn;
            yaw = wrapDegrees(yaw);
            pitch = glm::clamp(pitch, -maxPitch, maxPitch);

            // normalize 3ashan el diagonal mayeb2ash asra3. law zero (W+S) mansh-normalize 3ashan NaN
            glm::vec3 move(0.0f);
            if (in.forward) move += front();
            if (in.back) move -= front();
            if (in.right) move += right();
            if (in.left) move -= right();
            if (glm::dot(move, move) > 1e-6f)
            {
                const glm::vec3 step = glm::normalize(move) * walkSpeed * dt;
                // x w z kol wa7ed lewa7do -> bt-slide m3 el furniture badal ma tetzana2 fiha
                walkAlong(0, step.x, scene);
                walkAlong(1, step.z, scene);
            }
        }

        // keep inside the room (walkMin/walkMax are x,z)
        position.x = glm::clamp(position.x, scene.walkMin.x, scene.walkMax.x);
        position.z = glm::clamp(position.z, scene.walkMin.y, scene.walkMax.y);
    }

    // move along x (axis 0) or z (axis 1) and stop at the first floor box in the way (grown by radius).
    // law e7na aslan gowa box bn-ignore-o 3ashan mantezene2sh
    void walkAlong(int axis, float distance, const Scene& scene)
    {
        const int across = 1 - axis;
        const glm::vec2 feet(position.x, position.z);
        float to = feet[axis] + distance;
        for (const FloorBox& box : scene.floorBoxes)
        {
            const glm::vec2 low = box.min - radius, high = box.max + radius;
            if (feet[across] <= low[across] || feet[across] >= high[across])
                continue;
            if (distance > 0.0f && feet[axis] <= low[axis])
                to = std::min(to, low[axis]);
            else if (distance < 0.0f && feet[axis] >= high[axis])
                to = std::max(to, high[axis]);
        }
        (axis == 0 ? position.x : position.z) = to;
    }
};
