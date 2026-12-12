#pragma once
// Horror mode (HR1-HR5), toggled with H.
// Objects move by themselves, the camera shakes, lights go red and flicker, the flashlight fails.
// Everything here only writes the horror layers, so turning it off restores the scene exactly.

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

struct HorrorMotion {
    std::string id;
    glm::vec3 swing{0.0f};  // degrees back and forth per axis, around the pivot
    glm::vec3 period{1.0f}; // seconds per swing, per axis
    bool flicker = false;   // TV static
    std::string light;      // name of a light hanging off this object (moves with it)
    float bob = 0.0f;       // hop height in m (jack-in-the-box)
    float bobPeriod = 1.0f;
    bool facePlayer = false; // slowly turns to look at the player (doll)
    glm::vec3 tip{0.0f};    // tips one way only then settles back, then rests (school chair)
    float tipPeriod = 1.0f;
    std::string standInFor; // only moves if this id isn't in the scene
};

// el 2 rooms fe list wa7da - ay id mesh mawgood fel scene el 7alya bey-et-skip.
// values come from the "Horror mode" column in the layout docs
inline std::vector<HorrorMotion> horrorMotions()
{
    std::vector<HorrorMotion> m(11);
    m[0].id = "S1-01"; m[0].flicker = true;                             // TV static
    m[1].id = "S1-02"; m[1].swing = {9.0f, 0.0f, 0.0f};                 // rocking chair, on its runners
                       m[1].period = {2.6f, 1.0f, 1.0f};
    m[2].id = "S1-03"; m[2].swing = {0.0f, 0.0f, 7.0f};                 // picture frame swings on the nail
                       m[2].period = {1.0f, 1.0f, 3.2f};
    m[3].id = "S1-10"; m[3].swing = {3.0f, 0.0f, 4.0f};                 // chandelier, 2 periods so it drifts in a loop
                       m[3].period = {4.1f, 1.0f, 3.3f};
                       m[3].light = "Chandelier";
    // bedroom (desk lamp flicker is done on its light instead)
    m[4].id = "S2-01"; m[4].swing = {0.0f, 60.0f, 0.0f};                // music box turns back and forth
                       m[4].period = {1.0f, 9.0f, 1.0f};                // (full spin can't ease back to rest)
    m[5].id = "S2-10"; m[5].swing = m[4].swing; m[5].period = m[4].period; // alarm clock if no music box
                       m[5].standInFor = "S2-01";
    m[6].id = "S2-03"; m[6].bob = 0.05f; m[6].bobPeriod = 0.8f;         // jack-in-the-box bobs
    m[7].id = "S2-12"; m[7].swing = {0.0f, 0.0f, 10.0f};                // rocking horse, z because the file faces +x
                       m[7].period = {2.2f, 1.0f, 1.0f};
    m[8].id = "S2-13"; m[8].facePlayer = true;                          // creepy doll
    // stand-ins if the toys are missing: duck watches the player, chair tips back on its rear legs
    m[9].id = "S2-11"; m[9].facePlayer = true; m[9].standInFor = "S2-13";
    m[10].id = "S2-09"; m[10].tip = {-12.0f, 0.0f, 0.0f};               // -12 on x lifts the front legs
                        m[10].tipPeriod = 4.0f; m[10].standInFor = "S2-12";
    return m;
}

class Horror {
public:
    bool on = false;

    void handleKey(GLFWwindow* window)
    {
        bool down = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;
        if (down && !hDown)
            toggle();
        hDown = down;
    }

    void toggle() { on = !on; }

    // Interactions btesta5demha: el horror layer beta3 el object bey5ef (~0.3s) w e7na bn-inspect
    // w byerga3 ba3daha. 3adi tetnadah w el horror off
    void pause(const std::string& id, bool paused)
    {
        if (paused) pausedIds.insert(id);
        else        pausedIds.erase(id);
    }

    float strength() const { return level; } // 0..1

    // every frame. player pos is for the doll/duck.
    // fades in 1.5s, out 0.5s; once it hits 0 all layers get cleared
    void update(Scene& scene, double now, glm::vec3 player = glm::vec3(0.0f))
    {
        float dt = lastTime < 0.0 ? 0.0f : (float)std::min(now - lastTime, 0.1);
        lastTime = now;

        if (on) level = std::min(1.0f, level + dt / FadeIn);
        else    level = std::max(0.0f, level - dt / FadeOut);
        if (level > 0.0f)
            time += dt;
        else
            time = 0.0f; // yebda2 men el awel el mara el gaya

        for (const HorrorMotion& motion : motions)
        {
            SceneObject* obj = scene.find(motion.id);
            if (!obj || (!motion.standInFor.empty() && scene.find(motion.standInFor)))
                continue;
            // weight le kol object 3ashan elly paused yefade lewa7do. el gedeed yebda2 b 1
            float& w = weights.try_emplace(motion.id, 1.0f).first->second;
            w = pausedIds.count(motion.id) ? std::max(0.0f, w - dt / PauseFade)
                                           : std::min(1.0f, w + dt / PauseFade);

            float amount = level * w;
            if (amount <= 0.0f)
            {
                obj->horror.clear();
                turns.erase(motion.id);
                continue;
            }
            obj->horror.rotation = amount * glm::vec3(wave(motion.swing.x, motion.period.x),
                                                      wave(motion.swing.y, motion.period.y),
                                                      wave(motion.swing.z, motion.period.z));
            // tip: positive half of a sine, squared so it lifts and lands softly. the negative half is the rest
            const float up = std::sin(2.0f * 3.14159265f * time / motion.tipPeriod);
            obj->horror.rotation += amount * motion.tip * (up > 0.0f ? up * up : 0.0f);
            obj->horror.tint = motion.flicker ? glm::mix(glm::vec3(1.0f), staticTint(), amount) : glm::vec3(1.0f);
            // 3omro ma yenzel ta7t 0 3ashan mafeesh 7aga tenzel fel ard
            const float hop = 0.5f - 0.5f * std::cos(2.0f * 3.14159265f * time / motion.bobPeriod);
            obj->horror.offset = glm::vec3(0.0f, amount * motion.bob * hop, 0.0f);
            if (motion.facePlayer)
            {
                // 3and ry=0 bey-face +z, fa el angle lel player = atan2(x, z). bylef el sekka el a2sar b FaceSpeed
                const glm::vec3 toPlayer = player - obj->position;
                const float wanted = std::remainder(glm::degrees(std::atan2(toPlayer.x, toPlayer.z)) - obj->rotation.y, 360.0f);
                float& turn = turns[motion.id];
                turn += glm::clamp(std::remainder(wanted - turn, 360.0f), -FaceSpeed * dt, FaceSpeed * dt);
                obj->horror.rotation.y += amount * turn;
            }
        }
    }

    // nendahlha 3al room elly 5argeen menha abl el switch 3ashan tkoon nedeefa lama nerga3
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

    // Camera shake: view = horror.shake() * view.
    // ma3mool men sine waves 3al wa2t mesh random 3ashan yeb2a smooth 3ala ay fps.
    // max ~2cm / ~1 deg, identity when horror is off
    glm::mat4 shake() const
    {
        if (level <= 0.0f)
            return glm::mat4(1.0f);
        const float t = time;
        const glm::vec3 slide(waves(t, 0.008f, 1.3f, 0.004f, 3.7f, 0.1f),
                              waves(t, 0.007f, 0.9f, 0.003f, 4.3f, 1.7f), 0.0f);
        const glm::vec3 turn(waves(t, 0.35f, 0.6f, 0.15f, 2.9f, 2.3f),   // pitch
                             waves(t, 0.30f, 0.5f, 0.12f, 3.3f, 0.9f),   // yaw
                             waves(t, 0.45f, 0.4f, 0.20f, 2.1f, 3.1f));  // roll
        glm::mat4 m = glm::translate(glm::mat4(1.0f), level * slide);
        m = glm::rotate(m, glm::radians(level * turn.z), glm::vec3(0.0f, 0.0f, 1.0f));
        m = glm::rotate(m, glm::radians(level * turn.x), glm::vec3(1.0f, 0.0f, 0.0f));
        return glm::rotate(m, glm::radians(level * turn.y), glm::vec3(0.0f, 1.0f, 0.0f));
    }

    // lights: writes the horror layer only, so 7/8/9 and interactions still work on top.
    // call after update()
    void updateLights(Scene& scene, Light& flashlight) const
    {
        for (Light& light : scene.lights)
        {
            light.horror.clear();
            if (level <= 0.0f)
                continue;
            if (light.type == Light::Directional) // moon -> red and dimmer
            {
                light.horror.color = glm::mix(glm::vec3(1.0f), glm::vec3(1.0f, 0.35f, 0.3f), level);
                light.horror.intensity = 1.0f - 0.35f * level;
            }
            else // lamps: red + flicker
            {
                light.horror.color = glm::mix(glm::vec3(1.0f), glm::vec3(1.0f, 0.3f, 0.2f), level);
                light.horror.intensity = glm::mix(1.0f, lampFlicker((float)light.name.size()), level);
            }
        }
        // nour el chandelier bey-swing ma3aha
        for (const HorrorMotion& motion : motions)
        {
            if (motion.light.empty() || level <= 0.0f)
                continue;
            SceneObject* obj = scene.find(motion.id);
            Light* light = findLight(scene, motion.light);
            if (!obj || !light)
                continue;
            SceneObject atRest = *obj;
            atRest.horror.clear();
            const glm::mat4 move = obj->modelMatrix() * glm::inverse(atRest.modelMatrix());
            light->horror.offset = glm::vec3(move * glm::vec4(light->position, 1.0f)) - light->position;
        }
        flashlight.horror.clear();
        if (level > 0.0f)
            flashlight.horror.intensity = glm::mix(1.0f, failingFlashlight(), level);
    }

private:
    static constexpr float FadeIn = 1.5f;
    static constexpr float FadeOut = 0.5f;
    static constexpr float PauseFade = 0.3f;
    static constexpr float FaceSpeed = 20.0f; // deg/s

    std::vector<HorrorMotion> motions = horrorMotions();
    std::map<std::string, float> weights; // 1 = moving, 0 = paused
    std::map<std::string, float> turns;   // how far each facePlayer object has turned so far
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

    // sum of 2 sines (amplitude, freq in Hz)
    static float waves(float t, float a1, float f1, float a2, float f2, float phase)
    {
        const float tau = 6.2831853f;
        return a1 * std::sin(tau * f1 * t + phase) + a2 * std::sin(tau * f2 * t + 2.0f * phase);
    }

    // 0.15..1, seed gives each lamp a different rhythm
    float lampFlicker(float seed) const
    {
        float b = 0.78f + waves(time + seed, 0.12f, 7.3f, 0.08f, 13.1f, seed);
        if (hash(std::floor(time * 4.0f) + seed * 7.0f) < 0.15f) // deep dip, roughly 1 in 7
            b *= 0.3f;
        return glm::clamp(b, 0.15f, 1.0f);
    }

    // mostly on, sometimes cuts out or stutters for 0.3s
    float failingFlashlight() const
    {
        const float n = hash(std::floor(time / 0.3f) + 101.0f);
        if (n < 0.10f)
            return 0.0f;
        if (n < 0.25f)
            return 0.5f + 0.5f * std::sin(6.2831853f * 18.0f * time);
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

    // new grey level 15x per second (>1 = glows)
    glm::vec3 staticTint() const
    {
        return glm::vec3(0.6f + 0.9f * hash(std::floor(time * 15.0f)));
    }
};
