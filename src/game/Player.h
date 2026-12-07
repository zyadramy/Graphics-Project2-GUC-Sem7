#pragma once
// [NV1] [NV2] [NV3] [SC4] The player: where they stand and where they look, moved with the keyboard.
// W/S walk forward and back, A/D step left and right, the arrow keys turn and look up or down.
// Walking stays on the floor and inside the room's walkable area. Every speed is per second (G9), so
// the player moves and turns at the same speed at any frame rate.
// [NV5] The player can't walk through the large furniture: they slide along it instead.

#include <algorithm>
#include <cmath>

// GLAD before GLFW, and only if main.cpp hasn't included it yet (as in src/model/camera.h).
#ifndef GLAD_GL_H_
#include <glad/gl.h>
#endif
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "../engine/Scene.h"

// The direction for a yaw and a pitch in degrees: yaw 0 looks along +x, yaw 90 along +z, as in
// camera.h; a positive pitch looks up.
inline glm::vec3 directionFromAngles(float yawDegrees, float pitchDegrees)
{
    const float yaw = glm::radians(yawDegrees), pitch = glm::radians(pitchDegrees);
    return glm::vec3(std::cos(yaw) * std::cos(pitch), std::sin(pitch), std::sin(yaw) * std::cos(pitch));
}

// An angle in degrees, moved into -180..180 (so 350 becomes -10).
inline float wrapDegrees(float degrees)
{
    degrees = std::fmod(degrees + 180.0f, 360.0f);
    if (degrees < 0.0f)
        degrees += 360.0f;
    return degrees - 180.0f;
}

// [G9] The time since the last frame, in seconds, from glfwGetTime(). Call tick() once per frame.
struct FrameClock {
    double last = -1.0;

    float tick()
    {
        const double now = glfwGetTime();
        const float dt = last < 0.0 ? 0.0f : (float)(now - last);
        last = now;
        // Dragging the window pauses the loop. Without a cap the first frame after it would make one
        // huge step, so a step is never longer than 0.1 s.
        return dt > 0.1f ? 0.1f : dt;
    }
};

// Which movement keys are held this frame. Kept apart from the keyboard so a test can drive the player.
struct PlayerInput {
    bool forward = false, back = false, left = false, right = false;          // W, S, A, D
    bool turnLeft = false, turnRight = false, lookUp = false, lookDown = false; // the arrow keys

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
    glm::vec3 position{0.0f}; // the feet, on the floor
    float yaw = -90.0f;       // degrees; front = (cos yaw, 0, sin yaw), as in camera.h
    float pitch = 0.0f;       // degrees; positive looks up

    float walkSpeed = 1.6f;  // [NV3] metres per second
    float turnSpeed = 90.0f; // [NV3] degrees per second, for the yaw and the pitch
    float maxPitch = 89.0f;  // [NV2] never straight up or down, so the view never flips over
    float radius = 0.25f;    // [NV5] metres from the feet to the edge of the body, kept out of the furniture
    bool locked = false;     // set while the camera moves to an object (IN3): the keys do nothing

    // Puts the player at a room's spawn point, looking straight ahead (also for scene switching, NV4).
    void spawnAt(const Scene& scene)
    {
        position = scene.spawn;
        yaw = scene.spawnYaw;
        pitch = 0.0f;
    }

    // [NV1] Where the player faces and their right, flat on the floor. Walking uses only these, so
    // looking up or down never lifts the player off the floor.
    glm::vec3 front() const { return directionFromAngles(yaw, 0.0f); }
    glm::vec3 right() const { return glm::vec3(-std::sin(glm::radians(yaw)), 0.0f, std::cos(glm::radians(yaw))); }

    // [NV2] Where the player looks, with the pitch: for the first-person camera and the flashlight (LT4).
    glm::vec3 lookDirection() const { return directionFromAngles(yaw, pitch); }

    // Reads the keys and moves the player. Call it once per frame with that frame's dt (G9).
    void update(GLFWwindow* window, float dt, const Scene& scene) { step(PlayerInput::read(window), dt, scene); }

    void step(const PlayerInput& in, float dt, const Scene& scene)
    {
        if (!locked)
        {
            // [NV2] [NV3] The arrow keys turn at turnSpeed degrees per second. A larger yaw turns right.
            const float turn = turnSpeed * dt;
            if (in.turnLeft) yaw -= turn;
            if (in.turnRight) yaw += turn;
            if (in.lookUp) pitch += turn;
            if (in.lookDown) pitch -= turn;
            yaw = wrapDegrees(yaw);
            pitch = glm::clamp(pitch, -maxPitch, maxPitch);

            // [NV1] Add up the held keys' directions, then make the sum 1 m long, so walking diagonally
            // (W and D) isn't faster than straight. Only when the sum isn't zero: W and S together
            // cancel out, and normalizing a zero vector gives NaN.
            glm::vec3 move(0.0f);
            if (in.forward) move += front();
            if (in.back) move -= front();
            if (in.right) move += right();
            if (in.left) move -= right();
            if (glm::dot(move, move) > 1e-6f)
            {
                const glm::vec3 step = glm::normalize(move) * walkSpeed * dt; // [NV3] walkSpeed metres per second
                // [NV5] Along x, then along z, each one stopped by the furniture on its own: walking at a
                // piece of furniture at an angle still moves the player along its side (they slide along
                // it) instead of stopping them dead.
                walkAlong(0, step.x, scene);
                walkAlong(1, step.z, scene);
            }
        }

        // [SC4] The player can't pass the walkable area's left, right, front or back edge: clamp the
        // position to it every frame. Each room has its own area (Scene::walkMin and walkMax, as x, z).
        position.x = glm::clamp(position.x, scene.walkMin.x, scene.walkMax.x);
        position.z = glm::clamp(position.z, scene.walkMin.y, scene.walkMax.y);
    }

    // [NV5] Walks `distance` metres along the floor's x axis (axis 0) or z axis (axis 1), stopping at the
    // side of the first floor box in the way, grown by the player's radius. A box the player is already
    // inside doesn't stop them, so they can always walk out of it.
    void walkAlong(int axis, float distance, const Scene& scene)
    {
        const int across = 1 - axis;
        const glm::vec2 feet(position.x, position.z);
        float to = feet[axis] + distance;
        for (const FloorBox& box : scene.floorBoxes)
        {
            const glm::vec2 low = box.min - radius, high = box.max + radius;
            if (feet[across] <= low[across] || feet[across] >= high[across])
                continue; // the walk passes beside this box
            if (distance > 0.0f && feet[axis] <= low[axis])
                to = std::min(to, low[axis]);
            else if (distance < 0.0f && feet[axis] >= high[axis])
                to = std::max(to, high[axis]);
        }
        (axis == 0 ? position.x : position.z) = to;
    }
};
