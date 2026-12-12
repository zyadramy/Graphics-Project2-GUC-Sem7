#pragma once
// Player cameras (CM1-CM3): first person, third person over the right shoulder,
// and CameraMove for smooth blends between poses. Projection is set in main.cpp, not here.

#include <algorithm>
#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../engine/Scene.h"
#include "Player.h"

// position + yaw/pitch in degrees (same convention as Player)
struct CameraPose {
    glm::vec3 position{0.0f};
    float yaw = -90.0f;
    float pitch = 0.0f;

    glm::vec3 front() const { return directionFromAngles(yaw, pitch); }

    // el up vector men el yaw mesh (0,1,0) 3ashan law bossena ta7t 3ala tool (top view) lookAt maybozsh
    glm::mat4 view() const
    {
        const glm::vec3 f = front();
        const glm::vec3 right(-std::sin(glm::radians(yaw)), 0.0f, std::cos(glm::radians(yaw)));
        return glm::lookAt(position, position + f, glm::cross(right, f));
    }
};

// pose at eye looking at target. straight up/down has no yaw so we keep yawIfVertical
inline CameraPose lookAtPose(glm::vec3 eye, glm::vec3 target, float yawIfVertical = -90.0f)
{
    CameraPose pose;
    pose.position = eye;
    const glm::vec3 d = glm::normalize(target - eye);
    pose.yaw = (std::abs(d.x) + std::abs(d.z) > 1e-5f) ? glm::degrees(std::atan2(d.z, d.x)) : yawIfVertical;
    pose.pitch = glm::degrees(std::asin(glm::clamp(d.y, -1.0f, 1.0f)));
    return pose;
}

// lerp ben el poses, el yaw bylef el sekka el a2sar (170 -> -170 = 20 deg mesh 340)
inline CameraPose blendPoses(const CameraPose& a, const CameraPose& b, float t)
{
    CameraPose pose;
    pose.position = glm::mix(a.position, b.position, t);
    pose.yaw = wrapDegrees(a.yaw + wrapDegrees(b.yaw - a.yaw) * t);
    pose.pitch = glm::mix(a.pitch, b.pitch, t);
    return pose;
}

// Eases from the current pose to a target over `seconds`.
// el target byetba3at kol frame 3ashan momken yfdal yet7arak (el player mashy, el football bey-roll)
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

    CameraPose update(float dt, const CameraPose& to)
    {
        if (!running)
            return to;
        elapsed += dt;
        const float t = std::min(elapsed / seconds, 1.0f);
        if (t >= 1.0f)
            running = false;
        const float eased = t * t * (3.0f - 2.0f * t); // smoothstep
        return blendPoses(from, to, eased);
    }
};

// clips the segment from->to to the box lo..hi so the camera stops before a wall.
// from has to be inside the box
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
    Mode mode = ThirdPerson;

    float eyeHeight = 1.62f; // model is 1.8m tall

    // el third person bt-lef 7awalen no2ta 3al ketf el yemeen badal ma te-tilt bas, 3ashan el ras tefdal
    // fel frame lama nboss foo2/ta7t. 3and pitch 0 di nafs el fixed camera beta3et PL1
    // (0.85 wara, 0.45 yemeen, 1.95 foo2, bossa 3m odam).
    float shoulderHeight = 1.72f;
    float shoulderRight = 0.35f;
    float distance = 0.887f;
    float tilt = -15.16f;     // added to pitch
    float turnIn = -6.67f;    // added to yaw
    float wallMargin = 0.15f;

    float switchSeconds = 0.4f; // P blend time
    CameraMove move;
    CameraPose current;
    bool started = false;

    CameraPose firstPerson(const Player& player) const
    {
        CameraPose pose;
        pose.position = player.position + glm::vec3(0.0f, eyeHeight, 0.0f);
        pose.yaw = player.yaw;
        pose.pitch = player.pitch;
        return pose;
    }

    // men el ras -> el ketf -> wara lel camera, w bt2af abl el 7eta fel etnen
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

    CameraPose playerView(const Player& player, const Scene& scene) const
    {
        return mode == FirstPerson ? firstPerson(player) : thirdPerson(player, scene);
    }

    // hooked up to views.togglePerspective in main.cpp
    void togglePerspective()
    {
        mode = (mode == FirstPerson) ? ThirdPerson : FirstPerson;
        if (started)
            move.start(current, switchSeconds);
    }

    // no blend, used after a scene switch
    void snap(const Player& player, const Scene& scene)
    {
        move.running = false;
        current = playerView(player, scene);
        started = true;
    }

    // every frame after the player moves
    glm::mat4 update(float dt, const Player& player, const Scene& scene)
    {
        current = move.update(dt, playerView(player, scene));
        started = true;
        return current.view();
    }

    // mesh bayen fel first person. w e7na bn-blend b P bn5abbeeh bas lama el camera t2arrab men
    // el 3enein, 8eir keda hatshoof gowa el ras
    bool showPlayerModel(const Player& player) const
    {
        if (!move.running)
            return mode == ThirdPerson;
        return glm::distance(current.position, firstPerson(player).position) > 0.35f;
    }
};
