#pragma once
// [G5] One room: its models, its lights, the spawn point, the walkable area and the room's box.
// Both rooms are loaded at startup, so keys 1 and 2 switch between them at once (NV4).

#include <cfloat>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "SceneObject.h"
#include "../model/shader.h"

// [G5] What horror mode or an interaction changes on a light (LT5). The default values change nothing.
struct LightLayer {
    glm::vec3 color{1.0f};  // multiplies the light's colour (the red tint, HR3)
    float intensity = 1.0f; // multiplies its intensity (dimming, flicker)
    glm::vec3 offset{0.0f}; // moves it (a swaying chandelier)

    void clear() { *this = LightLayer{}; }
};

// [G5] One light in a room (LT1-LT5). The on/off keys 7, 8 and 9 are shared by both rooms (LT5), so
// on/off is kept outside the Scene and passed to finalColor().
struct Light {
    enum Type { Directional, Point, Spot };
    Type type = Point;
    std::string name;
    glm::vec3 position{0.0f};               // Point and Spot
    glm::vec3 direction{0.0f, -1.0f, 0.0f}; // Directional and Spot: the way the light travels
    glm::vec3 color{1.0f};                  // its base colour (the L key changes it, LT6)
    float intensity = 1.0f;
    float linear = 0.35f, quadratic = 0.44f;    // [LT3] Point and Spot: falloff = 1 / (1 + linear d + quadratic d^2), d in metres
    float innerCone = 12.5f, outerCone = 17.5f; // [LT4] Spot: full light up to innerCone degrees from the centre, none past outerCone
    LightLayer interaction, horror;
    std::string glowObject; // [LT5] the id of the object whose own glow shows this light (the lamp's flame, the
                            // window pane): it goes out and changes colour with the light (matchGlowsToLights)

    // Base colour x on/off x the effect layers (LT5).
    glm::vec3 finalColor(bool on) const
    {
        if (!on) return glm::vec3(0.0f);
        return color * intensity * interaction.color * interaction.intensity * horror.color * horror.intensity;
    }
    glm::vec3 finalPosition() const { return position + interaction.offset + horror.offset; }
};

// [NV5] The floor area a solid object covers, as (x, z) on the floor: the player can't walk into it.
// Player.h adds the player's radius to it, so their body stays out of the furniture, not only their feet.
struct FloorBox {
    std::string id; // the object's id
    glm::vec2 min{0.0f}, max{0.0f};
};

struct Scene {
    std::string name;
    std::vector<std::unique_ptr<Model>> models; // one per object, loaded once
    std::vector<SceneObject> objects;
    std::vector<Light> lights; // at most 1 directional and 2 point lights; the flashlight is the player's (LT4, Lighting.h)

    glm::vec3 spawn{0.0f};
    float spawnYaw = -90.0f; // degrees; front = (cos yaw, 0, sin yaw), as in camera.h
    glm::vec2 walkMin{-1.0f}, walkMax{1.0f};               // the walkable area on the floor, as (x, z) (SC4)
    glm::vec3 roomMin{-1.0f, 0.0f, -1.0f}, roomMax{1.0f}; // the room's box, to frame Top, Front and Side (VW2-VW4)
    std::vector<FloorBox> floorBoxes; // [NV5] one per solid object, from findFloorBoxes()

    // Loads a model and places it, with its origin at `position`, turned `ry` degrees about y.
    // Returns the new object so the caller can set more fields. The reference is only valid until the
    // next add(). A missing model prints a warning; its object stays in the list and draws nothing.
    SceneObject& add(const std::string& id, const std::string& path, glm::vec3 position,
                     float ry = 0.0f, glm::vec3 pivot = glm::vec3(0.0f))
    {
        models.push_back(std::make_unique<Model>(path));
        if (!models.back()->loaded())
            std::cerr << "WARNING: " << id << " has no model, skipped: " << path << std::endl;

        SceneObject object;
        object.id = id;
        object.model = models.back().get();
        object.position = position;
        object.rotation.y = ry;
        object.pivot = pivot;
        objects.push_back(object);
        return objects.back();
    }

    SceneObject* find(const std::string& id)
    {
        for (SceneObject& object : objects)
            if (object.id == id)
                return &object;
        return nullptr;
    }

    // [NV5] Gives every solid object its floor box: the smallest (x, z) box around its model's vertices,
    // placed where the object stands at rest (both effect layers cleared). Call it once, after the room's
    // objects are added (each loadScene does it). The boxes stay where they are while horror mode or an
    // interaction moves an object: of the solid ones only the rocking chair moves, rocking a few degrees
    // in place, and the movement keys are locked while an interaction plays.
    void findFloorBoxes()
    {
        floorBoxes.clear();
        for (const SceneObject& object : objects)
        {
            if (!object.solid || !object.model || !object.model->loaded())
                continue;
            SceneObject atRest = object;
            atRest.interaction.clear();
            atRest.horror.clear();
            const glm::mat4 placed = atRest.modelMatrix();

            FloorBox box{object.id, glm::vec2(FLT_MAX), glm::vec2(-FLT_MAX)};
            for (const Mesh& mesh : object.model->meshes)
                for (const Vertex& vertex : mesh.vertices)
                {
                    const glm::vec4 p = placed * glm::vec4(vertex.Position, 1.0f);
                    box.min = glm::min(box.min, glm::vec2(p.x, p.z));
                    box.max = glm::max(box.max, glm::vec2(p.x, p.z));
                }
            floorBoxes.push_back(box);
        }
    }

    // Draws every visible object: the opaque parts first, then the see-through ones (glass) with
    // blending, so what's behind the glass shows through it.
    void draw(Shader& shader) const
    {
        for (const SceneObject& object : objects)
            if (object.visible && object.model)
            {
                setObjectUniforms(shader, object);
                object.model->Draw(shader);
            }

        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glDepthMask(GL_FALSE); // glass doesn't hide glass drawn after it
        for (const SceneObject& object : objects)
            if (object.visible && object.model)
            {
                setObjectUniforms(shader, object);
                object.model->DrawTransparent(shader);
            }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        shader.setVec3("emissive", glm::vec3(0.0f)); // [LT1] so what's drawn next doesn't glow
        shader.setVec3("materialGlow", glm::vec3(1.0f)); // [LT5] and its model's own glow is as in the file
    }

private:
    static void setObjectUniforms(Shader& shader, const SceneObject& object)
    {
        shader.setMat4("model", object.modelMatrix());
        shader.setVec3("tint", object.color());
        shader.setVec3("emissive", object.emissive()); // [LT1]
        shader.setVec3("materialGlow", object.materialGlow); // [LT5]
    }
};
