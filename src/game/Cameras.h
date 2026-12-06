#pragma once
// [CM1] [CM2] [CM3] The player's cameras: first person at the eyes, third person over the right
// shoulder, and a camera move that blends from one camera pose to another over time. P switches
// between first and third person with a short blend. None of this changes the projection: that stays
// in main.cpp (and with the Top, Front and Side views, VW2-VW4).

#include <algorithm>
#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../engine/Scene.h"
#include "Player.h"

// Where a camera is and where it looks, as a yaw and a pitch in degrees (the same angles as Player).
struct CameraPose {
    glm::vec3 position{0.0f};
    float yaw = -90.0f;
    float pitch = 0.0f;

    glm::vec3 front() const { return directionFromAngles(yaw, pitch); }

    // The view matrix. Its up vector comes from the yaw, so it also works looking straight down
    // (pitch -90, the Top view), where (0, 1, 0) would make lookAt fail.
    glm::mat4 view() const
    {
        const glm::vec3 f = front();
        const glm::vec3 right(-std::sin(glm::radians(yaw)), 0.0f, std::cos(glm::radians(yaw)));
        return glm::lookAt(position, position + f, glm::cross(right, f));
    }
};

// A pose at `eye` that looks at `target`: for the interaction close-ups (IN3) and the view buttons.
// Looking straight up or down there is no yaw, so it keeps `yawIfVertical`.
inline CameraPose lookAtPose(glm::vec3 eye, glm::vec3 target, float yawIfVertical = -90.0f)
{
    CameraPose pose;
    pose.position = eye;
    const glm::vec3 d = glm::normalize(target - eye);
    pose.yaw = (std::abs(d.x) + std::abs(d.z) > 1e-5f) ? glm::degrees(std::atan2(d.z, d.x)) : yawIfVertical;
    pose.pitch = glm::degrees(std::asin(glm::clamp(d.y, -1.0f, 1.0f)));
    return pose;
}

// [CM3] The pose part of the way (t = 0..1) from a to b. The yaw turns the short way round: from 170
// to -170 it turns 20 degrees through 180, not 340 degrees back through 0.
inline CameraPose blendPoses(const CameraPose& a, const CameraPose& b, float t)
{
    CameraPose pose;
    pose.position = glm::mix(a.position, b.position, t);
    pose.yaw = wrapDegrees(a.yaw + wrapDegrees(b.yaw - a.yaw) * t);
    pose.pitch = glm::mix(a.pitch, b.pitch, t);
    return pose;
}

// [CM3] Moves the camera from where it is to a target pose over `seconds`, easing in and out. The
// target can move while it runs (the player walks on, or an object slides away), so update() takes the
// target's pose again every frame. It blends only the pose, never the projection: from Top, Front or
// Side, switch to the player's perspective view first, then blend (IN3, IN4).
struct CameraMove {
    CameraPose from;
    float seconds = 0.5f;
    float elapsed = 0.0f;
    bool running = false;

    void start(const CameraPose& current, float duration)
    {
        from = current;
        seconds = duration;
        elapsed = 0.0f;
        running = duration > 0.0f;
    }

    // This frame's pose on the way to `to`; `to` itself once the move is over.
    CameraPose update(float dt, const CameraPose& to)
    {
        if (!running)
            return to;
        elapsed += dt;
        const float t = std::min(elapsed / seconds, 1.0f);
        if (t >= 1.0f)
            running = false;
        const float eased = t * t * (3.0f - 2.0f * t); // smoothstep: starts and stops gently
        return blendPoses(from, to, eased);
    }
};

// [CM2] The point on the line from `from` to `to` closest to `to` that stays inside the box lo..hi:
// the camera stops before a wall instead of going through it. `from` must be inside the box.
inline glm::vec3 stopBeforeWalls(glm::vec3 from, glm::vec3 to, glm::vec3 lo, glm::vec3 hi)
{
    float t = 1.0f;
    for (int i = 0; i < 3; ++i)
    {
        const float d = to[i] - from[i];
        if (to[i] > hi[i] && d > 0.0f) t = std::min(t, (hi[i] - from[i]) / d);
        if (to[i] < lo[i] && d < 0.0f) t = std::min(t, (lo[i] - from[i]) / d);
    }
    return from + (to - from) * std::max(t, 0.0f);
}

struct PlayerCameras {
    enum Mode { FirstPerson, ThirdPerson };
    Mode mode = ThirdPerson; // start in third person, so the player model shows

    float eyeHeight = 1.62f; // [CM1] metres above the feet, on the 1.8 m player model

    // [CM2] Over the right shoulder. The camera circles a point on the right shoulder, 0.887 m away,
    // tilted 15.2 degrees down and turned 6.7 degrees in, so the middle of the picture is on the
    // player's line. At pitch 0 that is the fixed camera PL1 used: 0.85 m back, 0.45 m right, 1.95 m
    // high, looking at a point 3 m ahead at 0.9 m. Circling the shoulder, rather than only tilting,
    // keeps the head and shoulders in view when the player looks up or down.
    float shoulderHeight = 1.72f; // the point it circles: above the feet,
    float shoulderRight = 0.35f;  // and right of the player's middle
    float distance = 0.887f;
    float tilt = -15.16f;     // degrees down, added to the player's pitch
    float turnIn = -6.67f;    // degrees, added to the player's yaw (negative turns left)
    float wallMargin = 0.15f; // [CM2] the closest the camera gets to a wall, the floor or the ceiling

    float switchSeconds = 0.4f; // how long P's blend between first and third person takes
    CameraMove move;            // [CM3]
    CameraPose current;         // the pose drawn this frame
    bool started = false;

    // [CM1] At the player's eyes, looking where they look.
    CameraPose firstPerson(const Player& player) const
    {
        CameraPose pose;
        pose.position = player.position + glm::vec3(0.0f, eyeHeight, 0.0f);
        pose.yaw = player.yaw;
        pose.pitch = player.pitch;
        return pose;
    }

    // [CM2] Behind and over the right shoulder, kept inside the room's box: it goes from the head out
    // to the shoulder point, then back to the camera, and stops before any wall on the way.
    CameraPose thirdPerson(const Player& player, const Scene& scene) const
    {
        CameraPose pose;
        pose.yaw = wrapDegrees(player.yaw + turnIn);
        pose.pitch = glm::clamp(player.pitch + tilt, -89.0f, 89.0f);

        const glm::vec3 lo = scene.roomMin + glm::vec3(wallMargin);
        const glm::vec3 hi = scene.roomMax - glm::vec3(wallMargin);
        const glm::vec3 head = player.position + glm::vec3(0.0f, shoulderHeight, 0.0f);
        const glm::vec3 shoulder = stopBeforeWalls(head, head + player.right() * shoulderRight, lo, hi);
        pose.position = stopBeforeWalls(shoulder, shoulder - pose.front() * distance, lo, hi);
        return pose;
    }

    // The camera of the current mode.
    CameraPose playerView(const Player& player, const Scene& scene) const
    {
        return mode == FirstPerson ? firstPerson(player) : thirdPerson(player, scene);
    }

    // [VW5] Switches first and third person with a short blend. Views calls it for P and the on-screen
    // Perspective button in normal navigation (main.cpp sets views.togglePerspective).
    void togglePerspective()
    {
        mode = (mode == FirstPerson) ? ThirdPerson : FirstPerson;
        if (started)
            move.start(current, switchSeconds);
    }

    // Jumps to the current mode's camera without a blend, e.g. after a scene switch (NV4).
    void snap(const Player& player, const Scene& scene)
    {
        move.running = false;
        current = playerView(player, scene);
        started = true;
    }

    // Call once per frame, after the player moved. Returns the view matrix.
    glm::mat4 update(float dt, const Player& player, const Scene& scene)
    {
        current = move.update(dt, playerView(player, scene));
        started = true;
        return current.view();
    }

    // [PL2] The player model is hidden only in first person. While P's blend runs, it is hidden only
    // while the camera is near the eyes, so the camera never shows the inside of the head.
    bool showPlayerModel(const Player& player) const
    {
        if (!move.running)
            return mode == ThirdPerson;
        return glm::distance(current.position, firstPerson(player).position) > 0.35f;
    }
};
