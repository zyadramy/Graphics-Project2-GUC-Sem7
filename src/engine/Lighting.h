#pragma once
// Lights -> model.frag (LT1-LT5), plus the horror fog/vignette uniforms (HR5).
// Shader supports 1 directional, 2 point and 1 spot (the flashlight). Extra lights get skipped with a warning.
// 7 / 8 / 9 toggle directional / point / spot in both rooms.

#include <cmath>
#include <iostream>
#include <string>

#include <glm/glm.hpp>

#include "Scene.h" // pulls in glad, which has to come before GLFW

#include <GLFW/glfw3.h>

// same for every model since the Poly Haven assets don't have specular maps
constexpr float AmbientStrength = 0.12f;
constexpr float SpecularStrength = 0.3f;
constexpr float Shininess = 32.0f;
constexpr int MaxPointLights = 2;        // keep in sync with MAX_POINT_LIGHTS in model.frag

inline Light makeFlashlight()
{
    Light torch;
    torch.type = Light::Spot;
    torch.name = "Flashlight";
    torch.color = glm::vec3(0.9f, 0.95f, 1.0f);
    torch.intensity = 2.2f;
    torch.linear = 0.14f;
    torch.quadratic = 0.07f;
    torch.innerCone = 11.0f;
    torch.outerCone = 19.0f;
    return torch;
}

// men el phone fe ettegah ma el player bey-boss - mesh el camera, 3ashan tetla3 sa7 fe kol view
inline void aimFlashlight(Light& torch, glm::vec3 phonePosition, glm::vec3 lookDirection)
{
    torch.position = phonePosition;
    torch.direction = lookDirection;
}

// camera position from a view matrix (the ortho views only have a matrix)
inline glm::vec3 cameraPosition(const glm::mat4& view)
{
    return glm::vec3(glm::inverse(view)[3]);
}

// 7, 8, 9 -> lightsOn[0..2] (same order as Light::Type)
inline void handleLightKeys(GLFWwindow* window, bool lightsOn[3])
{
    static bool held[3] = {false, false, false};
    for (int i = 0; i < 3; i++)
    {
        const bool down = glfwGetKey(window, GLFW_KEY_7 + i) == GLFW_PRESS;
        if (down && !held[i])
            lightsOn[i] = !lightsOn[i];
        held[i] = down;
    }
}

// bt5alli el flame beta3et el oil lamp w el window pane yemsho m3 el light beta3hom (on/off, horror, interaction).
// el L looks mesh bt2asar 3aleihom 3amdan, homa bey-lawenoo el room mesh el flame wala el sama.
// call after LightEffects, Horror and Interactions have updated the lights
inline void matchGlowsToLights(Scene& scene, const bool lightsOn[3])
{
    for (const Light& light : scene.lights)
    {
        SceneObject* object = light.glowObject.empty() ? nullptr : scene.find(light.glowObject);
        if (!object)
            continue;
        object->materialGlow = lightsOn[light.type] ? light.interaction.color * light.interaction.intensity *
                                                          light.horror.color * light.horror.intensity
                                                    : glm::vec3(0.0f);
        if (!lightsOn[light.type]) // bug from testing: desk lamp still glowed during its animation with 8 off
            object->interaction.glow = glm::vec3(0.0f);
    }
}

inline void uploadLights(const Shader& shader, const Scene& scene, const Light& flashlight,
                         const bool lightsOn[3], glm::vec3 viewPos)
{
    static bool warned = false;

    shader.use();
    shader.setVec3("viewPos", viewPos);
    shader.setFloat("ambientStrength", AmbientStrength);
    shader.setFloat("specularStrength", SpecularStrength);
    shader.setFloat("shininess", Shininess);
    shader.setVec3("emissive", glm::vec3(0.0f)); // player model is drawn before Scene::draw sets this
    shader.setVec3("materialGlow", glm::vec3(1.0f));

    // bn-sfar kol 7aga el awel 3ashan el lights el mesh mawgooda matzawedsh 7aga.
    // bas el direction mayenfa3sh yeb2a 0, normalize() hatdy NaN fel shader
    shader.setVec3("dirLight.direction", glm::vec3(0.0f, -1.0f, 0.0f));
    shader.setVec3("dirLight.color", glm::vec3(0.0f));
    for (int i = 0; i < MaxPointLights; i++)
        shader.setVec3("pointLights[" + std::to_string(i) + "].color", glm::vec3(0.0f));

    int directional = 0, points = 0;
    for (const Light& light : scene.lights)
    {
        const glm::vec3 color = light.finalColor(lightsOn[light.type]);
        if (light.type == Light::Directional && directional++ == 0)
        {
            shader.setVec3("dirLight.direction", glm::normalize(light.direction));
            shader.setVec3("dirLight.color", color);
        }
        else if (light.type == Light::Point && points < MaxPointLights)
        {
            const std::string p = "pointLights[" + std::to_string(points++) + "].";
            shader.setVec3(p + "position", light.finalPosition());
            shader.setVec3(p + "color", color);
            shader.setFloat(p + "linear", light.linear);
            shader.setFloat(p + "quadratic", light.quadratic);
        }
        else if (!warned)
        {
            std::cerr << "WARNING: " << scene.name << " has too many lights, skipped: " << light.name
                      << " (the flashlight is the only spot light)" << std::endl;
            warned = true;
        }
    }

    shader.setVec3("spotLight.position", flashlight.finalPosition());
    shader.setVec3("spotLight.direction", glm::normalize(flashlight.direction));
    shader.setVec3("spotLight.color", flashlight.finalColor(lightsOn[Light::Spot]));
    shader.setFloat("spotLight.linear", flashlight.linear);
    shader.setFloat("spotLight.quadratic", flashlight.quadratic);
    shader.setFloat("spotLight.innerCos", std::cos(glm::radians(flashlight.innerCone)));
    shader.setFloat("spotLight.outerCos", std::cos(glm::radians(flashlight.outerCone)));
}

// fog + vignette, both 0 when horror is off.
// mafeesh fog fel ortho views - el camera barra el room fa kol 7aga hatetla3 fog
inline void uploadAtmosphere(const Shader& shader, float horrorStrength, bool fog, int width, int height)
{
    shader.use();
    shader.setFloat("horrorFog", fog ? horrorStrength : 0.0f);
    shader.setFloat("horrorVignette", horrorStrength);
    shader.setVec2("screenSize", glm::vec2((float)width, (float)height));
}
