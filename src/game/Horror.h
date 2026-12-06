#pragma once
// [HR1] Horror mode: H turns it on and off, in either scene, at any time. It only ever writes the
// objects' horror layers (G5), so turning it off and clearing them brings back the exact normal state.
// [HR4] Objects that move on their own in horror mode, without any interaction (the table in
// horrorMotions() below). HR2 (camera shake) and HR3 (light effects) are the other two parts.

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "../engine/Scene.h"

// [HR4] One object's motion in horror mode, found in the active scene by its id.
struct HorrorMotion {
    std::string id;
    glm::vec3 swing{0.0f};  // degrees, back and forth about the model's own x, y and z axes, around its pivot
    glm::vec3 period{1.0f}; // seconds for one full back-and-forth, per axis
    bool flicker = false;   // the colour flickers (the TV's static)
};

// [HR4] Scene 1's motions, from the layout's Horror mode column (docs/layouts/scene1_living_room_layout.md).
// Scene 2's go in the same list, with their S2- ids (D).
inline std::vector<HorrorMotion> horrorMotions()
{
    std::vector<HorrorMotion> m(4);
    m[0].id = "S1-01"; m[0].flicker = true;                             // TV: shows static by itself
    m[1].id = "S1-02"; m[1].swing = {9.0f, 0.0f, 0.0f};                 // rocking chair: rocks about its runners' curve,
                       m[1].period = {2.6f, 1.0f, 1.0f};                //   so the runners stay on the floor
    m[2].id = "S1-03"; m[2].swing = {0.0f, 0.0f, 7.0f};                 // picture frame: swings on its nail,
                       m[2].period = {1.0f, 1.0f, 3.2f};                //   flat against the wall
    m[3].id = "S1-10"; m[3].swing = {3.0f, 0.0f, 4.0f};                 // chandelier: sways from its ceiling mount,
                       m[3].period = {4.1f, 1.0f, 3.3f};                //   two periods so it drifts in a loop
    return m;
}

class Horror {
public:
    bool on = false;

    // [HR1] H toggles horror mode once per press (holding it down doesn't keep toggling).
    void handleKey(GLFWwindow* window)
    {
        bool down = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;
        if (down && !hDown)
            toggle();
        hDown = down;
    }

    void toggle() { on = !on; }

    // [T10] While an object's interaction runs, its whole horror layer (movement and colour) is off:
    // pause(id, true) eases it back to rest in about 0.3 s, and pause(id, false), after the reset, eases
    // it back in. It works while horror mode is off too, so pressing H during an interaction is safe.
    void pause(const std::string& id, bool paused)
    {
        if (paused) pausedIds.insert(id);
        else        pausedIds.erase(id);
    }

    // How strongly the horror motions play right now, 0 to 1 (eases in when turned on, out when turned off).
    float strength() const { return level; }

    // Call once per frame with the active scene and glfwGetTime(). It eases in over 1.5 s when turned
    // on and out over 0.5 s when turned off; once it's back to 0, every motion's horror layer is cleared,
    // so the scene is exactly as it was. A scene switched away from is set right the next time it's passed in.
    void update(Scene& scene, double now)
    {
        float dt = lastTime < 0.0 ? 0.0f : (float)std::min(now - lastTime, 0.1); // a long stall doesn't jump
        lastTime = now;

        if (on) level = std::min(1.0f, level + dt / FadeIn);
        else    level = std::max(0.0f, level - dt / FadeOut);
        if (level > 0.0f)
            time += dt; // the motions start from rest each time horror mode starts
        else
            time = 0.0f;

        for (const HorrorMotion& motion : motions)
        {
            SceneObject* object = scene.find(motion.id);
            if (!object)
                continue;
            // Per object, so a paused one eases out on its own. A new entry starts at 1 (moving).
            float& weight = weights.try_emplace(motion.id, 1.0f).first->second;
            weight = pausedIds.count(motion.id) ? std::max(0.0f, weight - dt / PauseFade)
                                                : std::min(1.0f, weight + dt / PauseFade);

            float amount = level * weight;
            if (amount <= 0.0f)
            {
                object->horror.clear();
                continue;
            }
            object->horror.rotation = amount * glm::vec3(wave(motion.swing.x, motion.period.x),
                                                         wave(motion.swing.y, motion.period.y),
                                                         wave(motion.swing.z, motion.period.z));
            object->horror.tint = motion.flicker ? glm::mix(glm::vec3(1.0f), staticTint(), amount) : glm::vec3(1.0f);
        }
    }

private:
    static constexpr float FadeIn = 1.5f;    // seconds
    static constexpr float FadeOut = 0.5f;   // seconds
    static constexpr float PauseFade = 0.3f; // seconds (T10)

    std::vector<HorrorMotion> motions = horrorMotions();
    std::map<std::string, float> weights; // per object: 1 = moving, eases to 0 while paused
    std::set<std::string> pausedIds;
    bool hDown = false;
    double lastTime = -1.0;
    float level = 0.0f;
    float time = 0.0f;

    float wave(float degrees, float period) const
    {
        return degrees == 0.0f ? 0.0f : degrees * std::sin(2.0f * 3.14159265f * time / period);
    }

    // The TV's static: a new grey level 15 times a second, picked from the time (not a new random
    // number every frame, so it looks the same at any frame rate). Above 1 it glows brighter.
    glm::vec3 staticTint() const
    {
        float step = std::floor(time * 15.0f);
        float n = std::fmod(std::sin(step * 12.9898f) * 43758.5453f, 1.0f);
        n = n < 0.0f ? n + 1.0f : n;
        return glm::vec3(0.6f + 0.9f * n);
    }
};
