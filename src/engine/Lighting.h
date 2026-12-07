#pragma once
// [LT1] Sends a room's lights and the player's flashlight to the model shader (src/shaders/model.frag).
// Call uploadLights() once per frame, before drawing. The shader takes at most 1 directional, 2 point and
// 1 spot light: a room's extra lights are skipped with a warning, and missing ones send colour 0.
// [LT5] Keys 7, 8 and 9 turn the directional, point and spot lights on and off, in both rooms.
// [HR5] uploadAtmosphere() sends horror mode's fog and vignette, once per frame too.

#include <cmath>
#include <iostream>
#include <string>

#include <glm/glm.hpp>

#include "Scene.h" // includes GLAD before GLFW, as GLFW needs

#include <GLFW/glfw3.h>

// [LT1] One value for every model (Poly Haven has no specular maps).
constexpr float AmbientStrength = 0.12f; // how much of each light reaches the sides facing away from it
constexpr float SpecularStrength = 0.3f;
constexpr float Shininess = 32.0f;
constexpr int MaxPointLights = 2;        // model.frag's MAX_POINT_LIGHTS

// [LT4] The phone's flashlight: a cold white spot with a soft edge that reaches across the room.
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

// [LT4] Starts the flashlight at the phone and points it where the player looks (Player::lookDirection(),
// from the yaw and the pitch). It never uses the camera, so it shines from the right place in first and
// third person, in Top, Front and Side, and during the camera moves.
inline void aimFlashlight(Light& torch, glm::vec3 phonePosition, glm::vec3 lookDirection)
{
    torch.position = phonePosition;
    torch.direction = lookDirection;
}

// [LT1] Where a camera is, from its view matrix: for the specular highlight in the Top, Front and Side
// views, whose cameras exist only as a matrix (Views::view()).
inline glm::vec3 cameraPosition(const glm::mat4& view)
{
    return glm::vec3(glm::inverse(view)[3]);
}

// [LT5] Flips lightsOn[0], [1] or [2] once per press of 7, 8 or 9 (the order of Light::Type).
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

// [LT5] Each light's glowing object (Light::glowObject: the oil lamp's flame, the window pane) follows the
// light: it goes out with keys 7, 8 and 9, and takes the horror (HR3) and interaction layers' colour and
// brightness. The L key's looks (LT6) don't change it: they recolour the room's lights, not the flame or the
// sky outside. Call it once per frame, after LightEffects, Horror and the interactions have set the lights.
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
        if (!lightsOn[light.type]) // [TS2] nor the glow its interaction adds (the desk lamp, OB2): only its tint plays
            object->interaction.glow = glm::vec3(0.0f);
    }
}

// [LT1] Sends the room's lights, the flashlight and the camera position. lightsOn[] is indexed by
// Light::Type; each light's colour is Light::finalColor(), so the L key (LT6), horror mode (HR3) and the
// interactions (OB2) change it through its layers.
inline void uploadLights(const Shader& shader, const Scene& scene, const Light& flashlight,
                         const bool lightsOn[3], glm::vec3 viewPos)
{
    static bool warned = false; // warn about extra lights once, not every frame

    shader.use();
    shader.setVec3("viewPos", viewPos);
    shader.setFloat("ambientStrength", AmbientStrength);
    shader.setFloat("specularStrength", SpecularStrength);
    shader.setFloat("shininess", Shininess);
    shader.setVec3("emissive", glm::vec3(0.0f)); // the player model is drawn before Scene::draw sets it
    shader.setVec3("materialGlow", glm::vec3(1.0f));

    // Colour 0 for every slot first: a light the room doesn't have adds nothing. (A direction of 0
    // would make the shader's normalize() return NaN, which even colour 0 can't hide.)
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

// [HR5] Horror mode's fog and vignette (model.frag), scaled by Horror::strength(): at 0 both are off and
// the picture is exactly as without them. Pass fog = false in Top, Front and Side: their cameras stand
// outside the room, so fog by distance from them would cover the whole layout. The vignette darkens the
// window's edges in every view; the HUD has its own shader and never gets it. Call it once per frame.
inline void uploadAtmosphere(const Shader& shader, float horrorStrength, bool fog, int width, int height)
{
    shader.use();
    shader.setFloat("horrorFog", fog ? horrorStrength : 0.0f);
    shader.setFloat("horrorVignette", horrorStrength);
    shader.setVec2("screenSize", glm::vec2((float)width, (float)height));
}
