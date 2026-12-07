#pragma once
// [HR1] Horror mode: H turns it on and off, in either scene, at any time. It only ever writes the
// objects' horror layers (G5), so turning it off and clearing them brings back the exact normal state.
// [HR4] Objects that move on their own in horror mode, without any interaction (the table in
// horrorMotions() below).
// [HR2] The camera shakes (shake()). [HR3] The lights turn red, the lamps flicker, the chandelier's light
// sways with it and the flashlight fails now and then (updateLights()). Like the objects, the lights only
// get their horror layer written, and cleared when horror mode is off.

#include <algorithm>
#include <cmath>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../engine/Scene.h"

// [HR4] One object's motion in horror mode, found in the active scene by its id.
struct HorrorMotion {
    std::string id;
    glm::vec3 swing{0.0f};  // degrees, back and forth about the model's own x, y and z axes, around its pivot
    glm::vec3 period{1.0f}; // seconds for one full back-and-forth, per axis
    bool flicker = false;   // the colour flickers (the TV's static)
    std::string light;      // [HR3] the name of a light hanging from this object, which moves with it
    float bob = 0.0f;       // metres: it hops this high off its place and back down (the jack-in-the-box),
    float bobPeriod = 1.0f; //   once every bobPeriod seconds
    bool facePlayer = false; // it slowly turns about its own y axis to face the player (the creepy doll)
    glm::vec3 tip{0.0f};    // degrees about the model's own x, y and z axes, around its pivot, one way only: it tips
    float tipPeriod = 1.0f; //   over this far and settles back, then rests, once every tipPeriod seconds (the chair)
    std::string standInFor; // [ART2] it moves only while the scene has no object with this id (the alarm clock
                            // stands in for the music box)
};

// [HR4] Each room's motions, from its layout's Horror mode column (docs/layouts/). An id the active scene
// doesn't have is skipped, so one list serves both rooms.
inline std::vector<HorrorMotion> horrorMotions()
{
    std::vector<HorrorMotion> m(11);
    m[0].id = "S1-01"; m[0].flicker = true;                             // TV: shows static by itself
    m[1].id = "S1-02"; m[1].swing = {9.0f, 0.0f, 0.0f};                 // rocking chair: rocks about its runners' curve,
                       m[1].period = {2.6f, 1.0f, 1.0f};                //   so the runners stay on the floor
    m[2].id = "S1-03"; m[2].swing = {0.0f, 0.0f, 7.0f};                 // picture frame: swings on its nail,
                       m[2].period = {1.0f, 1.0f, 3.2f};                //   flat against the wall
    m[3].id = "S1-10"; m[3].swing = {3.0f, 0.0f, 4.0f};                 // chandelier: sways from its ceiling mount,
                       m[3].period = {4.1f, 1.0f, 3.3f};                //   two periods so it drifts in a loop
                       m[3].light = "Chandelier";                       //   and its light sways with it (HR3)
    // Scene 2 (docs/layouts/scene2_bedroom_layout.md, ART2). The desk lamp's flicker is its light's (HR3).
    m[4].id = "S2-01"; m[4].swing = {0.0f, 60.0f, 0.0f};                // music box: turns slowly to and fro about its
                       m[4].period = {1.0f, 9.0f, 1.0f};                //   base (a full spin couldn't ease back to rest)
    m[5].id = "S2-10"; m[5].swing = m[4].swing; m[5].period = m[4].period; // the alarm clock does it instead,
                       m[5].standInFor = "S2-01";                       //   if the music box isn't in
    m[6].id = "S2-03"; m[6].bob = 0.05f; m[6].bobPeriod = 0.8f;         // jack-in-the-box: bobs up and down
    m[7].id = "S2-12"; m[7].swing = {0.0f, 0.0f, 10.0f};                // rocking horse: rocks on its runners, about its own
                                                                        //   z (it faces +x in its file; its pivot, Scene2.h)
                       m[7].period = {2.2f, 1.0f, 1.0f};
    m[8].id = "S2-13"; m[8].facePlayer = true;                          // creepy doll: slowly turns to face the player
    // The Poly Haven stand-ins, while those Sketchfab toys aren't in (AS2): the rubber duck turns to watch the
    // player instead of the doll, and the school chair tips back on its rear legs and drops back down instead of
    // the rocking horse rocking (its pivot is under the rear legs, in Scene2.h).
    m[9].id = "S2-11"; m[9].facePlayer = true; m[9].standInFor = "S2-13";
    m[10].id = "S2-09"; m[10].tip = {-12.0f, 0.0f, 0.0f};               // -12 about x lifts its front legs
                        m[10].tipPeriod = 4.0f; m[10].standInFor = "S2-12";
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

    // Call once per frame with the active scene, glfwGetTime() and where the player stands (for the doll, or the duck).
    // It eases in over 1.5 s when turned on and out over 0.5 s when turned off; once it's back to 0, every
    // motion's horror layer is cleared, so the scene is exactly as it was. Before a scene switch, call
    // leave() with the room being left (NV4).
    void update(Scene& scene, double now, glm::vec3 player = glm::vec3(0.0f))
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
            if (!object || (!motion.standInFor.empty() && scene.find(motion.standInFor)))
                continue;
            // Per object, so a paused one eases out on its own. A new entry starts at 1 (moving).
            float& weight = weights.try_emplace(motion.id, 1.0f).first->second;
            weight = pausedIds.count(motion.id) ? std::max(0.0f, weight - dt / PauseFade)
                                                : std::min(1.0f, weight + dt / PauseFade);

            float amount = level * weight;
            if (amount <= 0.0f)
            {
                object->horror.clear();
                turns.erase(motion.id); // the doll starts from rest next time
                continue;
            }
            object->horror.rotation = amount * glm::vec3(wave(motion.swing.x, motion.period.x),
                                                         wave(motion.swing.y, motion.period.y),
                                                         wave(motion.swing.z, motion.period.z));
            // A tip one way and back: the upper half of a sine, squared so it lifts off and lands softly, then
            // a rest as long as the tip, so it looks pushed rather than swinging.
            const float up = std::sin(2.0f * 3.14159265f * time / motion.tipPeriod);
            object->horror.rotation += amount * motion.tip * (up > 0.0f ? up * up : 0.0f);
            object->horror.tint = motion.flicker ? glm::mix(glm::vec3(1.0f), staticTint(), amount) : glm::vec3(1.0f);
            // A hop off its place and back down, never below it (so nothing sinks into the floor).
            const float hop = 0.5f - 0.5f * std::cos(2.0f * 3.14159265f * time / motion.bobPeriod);
            object->horror.offset = glm::vec3(0.0f, amount * motion.bob * hop, 0.0f);
            if (motion.facePlayer)
            {
                // The turn about its own y axis that would face the player (it faces +z at ry 0, so its
                // facing is (sin ry, cos ry)), approached at FaceSpeed degrees per second, the short way round.
                const glm::vec3 toPlayer = player - object->position;
                const float wanted = std::remainder(glm::degrees(std::atan2(toPlayer.x, toPlayer.z)) - object->rotation.y, 360.0f);
                float& turn = turns[motion.id];
                turn += glm::clamp(std::remainder(wanted - turn, 360.0f), -FaceSpeed * dt, FaceSpeed * dt);
                object->horror.rotation.y += amount * turn;
            }
        }
    }

    // [NV4] Before a switch to the other room, with the room being left: clears every object's and light's
    // horror layer there, so it stays exactly as loaded while it isn't shown, and its motions start afresh
    // when it's opened again. Horror mode itself stays on or off in the new room (T7).
    void leave(Scene& scene)
    {
        for (SceneObject& object : scene.objects)
        {
            object.horror.clear();
            weights.erase(object.id);
            turns.erase(object.id);
        }
        for (Light& light : scene.lights)
            light.horror.clear();
    }

    // [HR2] The camera shake, for every camera (first and third person, Top, Front and Side): a small
    // slide and turn in the camera's own space, from a few sine waves of the elapsed time (not a new
    // random number each frame), so it's smooth at any frame rate. At most about 2 cm and 1 degree, scaled
    // by strength(). Use it as view = horror.shake() * view; it's the identity while horror mode is off.
    glm::mat4 shake() const
    {
        if (level <= 0.0f)
            return glm::mat4(1.0f);
        const float t = time;
        const glm::vec3 slide(waves(t, 0.008f, 1.3f, 0.004f, 3.7f, 0.1f),
                              waves(t, 0.007f, 0.9f, 0.003f, 4.3f, 1.7f), 0.0f);               // metres
        const glm::vec3 turn(waves(t, 0.35f, 0.6f, 0.15f, 2.9f, 2.3f),                          // degrees: pitch
                             waves(t, 0.30f, 0.5f, 0.12f, 3.3f, 0.9f),                          //          yaw
                             waves(t, 0.45f, 0.4f, 0.20f, 2.1f, 3.1f));                         //          roll
        glm::mat4 m = glm::translate(glm::mat4(1.0f), level * slide);
        m = glm::rotate(m, glm::radians(level * turn.z), glm::vec3(0.0f, 0.0f, 1.0f));
        m = glm::rotate(m, glm::radians(level * turn.x), glm::vec3(1.0f, 0.0f, 0.0f));
        return glm::rotate(m, glm::radians(level * turn.y), glm::vec3(0.0f, 1.0f, 0.0f));
    }

    // [HR3] Horror mode's light effects, written to each light's horror layer (LightLayer, G5), so the
    // on/off keys 7, 8 and 9 (LT5) and the interaction layer still work, and turning horror mode off
    // brings every light back exactly. Call it after update(), with the active scene and the flashlight.
    void updateLights(Scene& scene, Light& flashlight) const
    {
        for (Light& light : scene.lights)
        {
            light.horror.clear();
            if (level <= 0.0f)
                continue;
            if (light.type == Light::Directional) // the moonlight turns blood red and dims
            {
                light.horror.color = glm::mix(glm::vec3(1.0f), glm::vec3(1.0f, 0.35f, 0.3f), level);
                light.horror.intensity = 1.0f - 0.35f * level;
            }
            else // the lamps turn red and flicker, each in its own rhythm
            {
                light.horror.color = glm::mix(glm::vec3(1.0f), glm::vec3(1.0f, 0.3f, 0.2f), level);
                light.horror.intensity = glm::mix(1.0f, lampFlicker((float)light.name.size()), level);
            }
        }
        // A light hanging from a moving object (the chandelier) moves with it: the object's horror motion,
        // applied to the light's position.
        for (const HorrorMotion& motion : motions)
        {
            if (motion.light.empty() || level <= 0.0f)
                continue;
            SceneObject* object = scene.find(motion.id);
            Light* light = findLight(scene, motion.light);
            if (!object || !light)
                continue;
            SceneObject atRest = *object;
            atRest.horror.clear();
            const glm::mat4 move = object->modelMatrix() * glm::inverse(atRest.modelMatrix());
            light->horror.offset = glm::vec3(move * glm::vec4(light->position, 1.0f)) - light->position;
        }
        flashlight.horror.clear();
        if (level > 0.0f)
            flashlight.horror.intensity = glm::mix(1.0f, failingFlashlight(), level);
    }

private:
    static constexpr float FadeIn = 1.5f;    // seconds
    static constexpr float FadeOut = 0.5f;   // seconds
    static constexpr float PauseFade = 0.3f; // seconds (T10)
    static constexpr float FaceSpeed = 20.0f; // degrees per second: how fast the doll turns to the player

    std::vector<HorrorMotion> motions = horrorMotions();
    std::map<std::string, float> weights; // per object: 1 = moving, eases to 0 while paused
    std::map<std::string, float> turns;   // per facePlayer object: its turn toward the player so far, in degrees
    std::set<std::string> pausedIds;
    bool hDown = false;
    double lastTime = -1.0;
    float level = 0.0f;
    float time = 0.0f;

    static float hash(float x)
    {
        float n = std::fmod(std::sin(x * 12.9898f) * 43758.5453f, 1.0f);
        return n < 0.0f ? n + 1.0f : n;
    }

    // Two sine waves (amplitudes a1, a2; frequencies f1, f2 in Hz) with a phase, for the shake.
    static float waves(float t, float a1, float f1, float a2, float f2, float phase)
    {
        const float tau = 6.2831853f;
        return a1 * std::sin(tau * f1 * t + phase) + a2 * std::sin(tau * f2 * t + 2.0f * phase);
    }

    // [HR3] A lamp's brightness, 0.15 to 1: a restless flicker, with a deep dip now and then. `seed`
    // gives each lamp its own rhythm. Picked from the time, so it's the same at any frame rate.
    float lampFlicker(float seed) const
    {
        float b = 0.78f + waves(time + seed, 0.12f, 7.3f, 0.08f, 13.1f, seed);
        if (hash(std::floor(time * 4.0f) + seed * 7.0f) < 0.15f) // about one quarter-second in seven
            b *= 0.3f;
        return glm::clamp(b, 0.15f, 1.0f);
    }

    // [HR3] The failing flashlight: mostly steady, but in some 0.3 s moments it goes out or stutters.
    float failingFlashlight() const
    {
        const float n = hash(std::floor(time / 0.3f) + 101.0f);
        if (n < 0.10f)
            return 0.0f;                                               // out
        if (n < 0.25f)
            return 0.5f + 0.5f * std::sin(6.2831853f * 18.0f * time); // stutters
        return 1.0f;
    }

    static Light* findLight(Scene& scene, const std::string& name)
    {
        for (Light& light : scene.lights)
            if (light.name == name)
                return &light;
        return nullptr;
    }

    float wave(float degrees, float period) const
    {
        return degrees == 0.0f ? 0.0f : degrees * std::sin(2.0f * 3.14159265f * time / period);
    }

    // The TV's static: a new grey level 15 times a second, picked from the time (not a new random
    // number every frame, so it looks the same at any frame rate). Above 1 it glows brighter.
    glm::vec3 staticTint() const
    {
        return glm::vec3(0.6f + 0.9f * hash(std::floor(time * 15.0f)));
    }
};
