#pragma once
// A room: models, lights, spawn point, walkable area and bounding box (G5)

#include <cfloat>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>

#include "SceneObject.h"
#include "../model/shader.h"

// what horror / an interaction does to a light. defaults = no change
struct LightLayer {
    glm::vec3 color{1.0f};
    float intensity = 1.0f;
    glm::vec3 offset{0.0f}; // chandelier swing

    void clear() { *this = LightLayer{}; }
};

// on/off isn't stored here because 7/8/9 are shared by both rooms, it's passed into finalColor()
struct Light {
    enum Type { Directional, Point, Spot };
    Type type = Point;
    std::string name;
    glm::vec3 position{0.0f};               // point/spot
    glm::vec3 direction{0.0f, -1.0f, 0.0f}; // directional/spot, direction the light travels
    glm::vec3 color{1.0f};                  // base color (LightEffects changes this)
    float intensity = 1.0f;
    float linear = 0.35f, quadratic = 0.44f;    // attenuation 1 / (1 + l*d + q*d^2)
    float innerCone = 12.5f, outerCone = 17.5f; // spot cone in degrees
    LightLayer interaction, horror;
    std::string glowObject; // object that glows with this light (flame, window pane), see matchGlowsToLights

    glm::vec3 finalColor(bool on) const
    {
        if (!on) return glm::vec3(0.0f);
        return color * intensity * interaction.color * interaction.intensity * horror.color * horror.intensity;
    }
    glm::vec3 finalPosition() const { return position + interaction.offset + horror.offset; }
};

// x/z footprint of a solid object. Player.h grows it by the player radius
struct FloorBox {
    std::string id;
    glm::vec2 min{0.0f}, max{0.0f};
};

struct Scene {
    std::string name;
    std::vector<std::unique_ptr<Model>> models;
    std::vector<SceneObject> objects;
    std::vector<Light> lights; // max 1 dir + 2 point, flashlight lives outside

    glm::vec3 spawn{0.0f};
    float spawnYaw = -90.0f;
    glm::vec2 walkMin{-1.0f}, walkMax{1.0f};               // x, z
    glm::vec3 roomMin{-1.0f, 0.0f, -1.0f}, roomMax{1.0f}; // used to frame the ortho views
    std::vector<FloorBox> floorBoxes;

    // Loads + places a model and returns it so the caller can tweak it.
    // 5ally balak: el reference byboz ma3 el add() elly ba3daha (vector realloc).
    // a missing file just warns and the object draws nothing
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

    // el footprint beta3 kol solid object w howa fe makano, men el vertices ba3d el transform.
    // run once after loading. the boxes don't move with horror (only the rocking chair moves and
    // that's just a few degrees in place)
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
                for (const Vertex& v : mesh.vertices)
                {
                    const glm::vec4 p = placed * glm::vec4(v.Position, 1.0f);
                    box.min = glm::min(box.min, glm::vec2(p.x, p.z));
                    box.max = glm::max(box.max, glm::vec2(p.x, p.z));
                }
            floorBoxes.push_back(box);
        }
    }

    // opaque first, then glass with blending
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
        glDepthMask(GL_FALSE);
        for (const SceneObject& object : objects)
            if (object.visible && object.model)
            {
                setObjectUniforms(shader, object);
                object.model->DrawTransparent(shader);
            }
        glDepthMask(GL_TRUE);
        glDisable(GL_BLEND);
        shader.setVec3("emissive", glm::vec3(0.0f)); // reset so the next thing drawn doesn't glow
        shader.setVec3("materialGlow", glm::vec3(1.0f));
    }

private:
    static void setObjectUniforms(Shader& shader, const SceneObject& object)
    {
        shader.setMat4("model", object.modelMatrix());
        shader.setVec3("tint", object.color());
        shader.setVec3("emissive", object.emissive());
        shader.setVec3("materialGlow", object.materialGlow);
    }
};
