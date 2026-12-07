#pragma once
// [LT6] Light animation: L cycles the room lights through five looks, two of them animated on their own:
//   Normal       the lights as the room sets them
//   Moonlit      colder and a little dimmer
//   Ember        warm orange and dim
//   Pulse        the brightness breathes slowly up and down (automatic)
//   Colour cycle the colours drift through red, green and blue (automatic)
// It changes each light's base colour and intensity (Light::color, Light::intensity), the "current L
// colour" of LT5's rule, and never the horror (HR3) or interaction (OB2) layers, so keys 7, 8 and 9,
// horror mode and the interactions all still work on top of it. The base values are saved the first
// time a room is seen, so Normal brings them back exactly.
// The chosen look is kept here, outside the rooms, so it applies to both rooms and stays the same
// after a scene switch (LT5, NV4). The phone flashlight keeps its own white light: a phone torch
// doesn't change colour.
// Every effect is worked out from the time (sine waves), not from a new random number each frame, so it
// looks the same at any frame rate.

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>

#include "../engine/Scene.h"
#include "../ui/Hud.h"

class LightEffects {
public:
    enum Look { Normal, Moonlit, Ember, Pulse, ColourCycle, LookCount };

    Look look = Normal;

    // [LT6] L moves to the next look once per press (holding it down doesn't keep cycling).
    void handleKey(GLFWwindow* window, double now)
    {
        const bool down = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;
        if (down && !lDown)
            next(now);
        lDown = down;
    }

    void next(double now)
    {
        fromColor = colorFactor(look, now); // blend from where the lights are now, so nothing jumps
        fromIntensity = intensityFactor(look, now);
        look = Look((look + 1) % LookCount);
        changedAt = now;
    }

    // [LT6] Call once per frame with the active room and glfwGetTime(), before uploadLights().
    void update(Scene& scene, double now)
    {
        std::vector<Base>& bases = saved[&scene];
        if (bases.size() != scene.lights.size()) // first time this room is seen (or its lights changed)
        {
            bases.clear();
            for (const Light& light : scene.lights)
                bases.push_back({light.color, light.intensity});
        }

        // Over the first 0.4 s after L, blend from the old look to the new one.
        const float blend = std::clamp(float((now - changedAt) / BlendTime), 0.0f, 1.0f);
        const glm::vec3 color = glm::mix(fromColor, colorFactor(look, now), blend);
        const float intensity = glm::mix(fromIntensity, intensityFactor(look, now), blend);

        for (size_t i = 0; i < scene.lights.size(); ++i)
        {
            scene.lights[i].color = bases[i].color * color;
            scene.lights[i].intensity = bases[i].intensity * intensity;
        }
    }

    // [LT6] The look's name in the top-left corner for 2 s after L, between Hud::begin() and end(). It sits
    // on a dark box, like the view captions (ViewButtons::caption), so it can be read over a bright room.
    // [TS2] It's on the second line: the top line is for the counter and a close-up's "PRESS E TO GO BACK"
    // (Interactions::drawHud), which it covered when L was pressed during a close-up or in a narrow window.
    void drawHud(Hud& hud, double now) const
    {
        if (changedAt < 0.0 || now - changedAt > 2.0)
            return;
        static const char* names[LookCount] = {"NORMAL", "MOONLIT", "EMBER", "PULSE", "COLOUR CYCLE"};
        const std::string label = std::string("LIGHTS: ") + names[look] + " - PRESS L FOR THE NEXT";
        const float dot = 3.0f, x = 16.0f, y = 16.0f + 13.0f * dot; // pixels from the window's top-left corner
        hud.rect(x - 3 * dot, y - 2 * dot, Hud::textWidth(label, dot) + 6 * dot, 11 * dot, glm::vec4(0.0f, 0.0f, 0.0f, 0.6f));
        hud.text(label, x, y, dot, glm::vec4(1.0f, 0.9f, 0.7f, 0.9f));
    }

private:
    struct Base {
        glm::vec3 color;
        float intensity;
    };
    static constexpr double BlendTime = 0.4; // seconds
    static constexpr float TwoPi = 6.2831853f;

    std::map<const Scene*, std::vector<Base>> saved; // each room's own light values
    bool lDown = false;
    double changedAt = -1.0;
    glm::vec3 fromColor{1.0f};
    float fromIntensity = 1.0f;

    // What the look multiplies each light's base colour by.
    static glm::vec3 colorFactor(Look look, double now)
    {
        switch (look)
        {
        case Moonlit: return glm::vec3(0.6f, 0.75f, 1.3f);
        case Ember:   return glm::vec3(1.3f, 0.6f, 0.3f);
        case ColourCycle:
        {
            // Red, green and blue each rise and fall a third of a cycle apart: one full cycle in 6 s.
            const float t = float(std::fmod(now, 6.0) / 6.0);
            glm::vec3 c;
            for (int k = 0; k < 3; ++k)
                c[k] = 0.3f + 0.9f * (0.5f + 0.5f * std::cos(TwoPi * (t - k / 3.0f)));
            return c;
        }
        default: return glm::vec3(1.0f);
        }
    }

    // What the look multiplies each light's base intensity by.
    static float intensityFactor(Look look, double now)
    {
        switch (look)
        {
        case Moonlit: return 0.8f;
        case Ember:   return 0.6f;
        case Pulse:   return 0.6f + 0.45f * std::sin(TwoPi * float(std::fmod(now, 2.5) / 2.5)); // a 2.5 s breath
        default:      return 1.0f;
        }
    }
};
