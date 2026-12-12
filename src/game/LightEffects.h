#pragma once
// L key light looks (LT6): Normal, Moonlit, Ember, Pulse, Colour cycle.
// Only touches each light's base color/intensity, so 7/8/9, horror and the interactions still stack on top.
// Base values are saved per room the first time it's seen so Normal is exact.
// The look is shared by both rooms. Flashlight isn't affected (a phone torch is just white)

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

    void handleKey(GLFWwindow* window, double now)
    {
        const bool down = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;
        if (down && !lDown)
            next(now);
        lDown = down;
    }

    void next(double now)
    {
        fromColor = colorFactor(look, now); // n-blend men el values el 7alya 3ashan mayen2ezsh
        fromIntensity = intensityFactor(look, now);
        look = Look((look + 1) % LookCount);
        changedAt = now;
    }

    // every frame, before uploadLights()
    void update(Scene& scene, double now)
    {
        std::vector<Base>& bases = saved[&scene];
        if (bases.size() != scene.lights.size()) // first time we see this room
        {
            bases.clear();
            for (const Light& light : scene.lights)
                bases.push_back({light.color, light.intensity});
        }

        const float blend = std::clamp(float((now - changedAt) / BlendTime), 0.0f, 1.0f);
        const glm::vec3 color = glm::mix(fromColor, colorFactor(look, now), blend);
        const float intensity = glm::mix(fromIntensity, intensityFactor(look, now), blend);

        for (size_t i = 0; i < scene.lights.size(); ++i)
        {
            scene.lights[i].color = bases[i].color * color;
            scene.lights[i].intensity = bases[i].intensity * intensity;
        }
    }

    // shows the look name for 2s after L.
    // 3al line el tany 3ashan el awel beta3 el counter w "PRESS E TO GO BACK" w kanu rakbeen 3ala ba3d
    void drawHud(Hud& hud, double now) const
    {
        if (changedAt < 0.0 || now - changedAt > 2.0)
            return;
        static const char* names[LookCount] = {"NORMAL", "MOONLIT", "EMBER", "PULSE", "COLOUR CYCLE"};
        const std::string label = std::string("LIGHTS: ") + names[look] + " - PRESS L FOR THE NEXT";
        const float dot = 3.0f, x = 16.0f, y = 16.0f + 13.0f * dot;
        hud.rect(x - 3 * dot, y - 2 * dot, Hud::textWidth(label, dot) + 6 * dot, 11 * dot, glm::vec4(0.0f, 0.0f, 0.0f, 0.6f));
        hud.text(label, x, y, dot, glm::vec4(1.0f, 0.9f, 0.7f, 0.9f));
    }

private:
    struct Base {
        glm::vec3 color;
        float intensity;
    };
    static constexpr double BlendTime = 0.4;
    static constexpr float TwoPi = 6.2831853f;

    std::map<const Scene*, std::vector<Base>> saved; // per room
    bool lDown = false;
    double changedAt = -1.0;
    glm::vec3 fromColor{1.0f};
    float fromIntensity = 1.0f;

    static glm::vec3 colorFactor(Look look, double now)
    {
        switch (look)
        {
        case Moonlit: return glm::vec3(0.6f, 0.75f, 1.3f);
        case Ember:   return glm::vec3(1.3f, 0.6f, 0.3f);
        case ColourCycle:
        {
            // r, g, b each a third of a cycle apart, 6s per cycle
            const float t = float(std::fmod(now, 6.0) / 6.0);
            glm::vec3 c;
            for (int k = 0; k < 3; ++k)
                c[k] = 0.3f + 0.9f * (0.5f + 0.5f * std::cos(TwoPi * (t - k / 3.0f)));
            return c;
        }
        default: return glm::vec3(1.0f);
        }
    }

    static float intensityFactor(Look look, double now)
    {
        switch (look)
        {
        case Moonlit: return 0.8f;
        case Ember:   return 0.6f;
        case Pulse:   return 0.6f + 0.45f * std::sin(TwoPi * float(std::fmod(now, 2.5) / 2.5)); // 2.5s period
        default:      return 1.0f;
        }
    }
};
