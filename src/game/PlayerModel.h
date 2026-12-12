#pragma once
// Player model (PL1) - "Middle aged man looking at a phone" by Karthik PK, CC BY 4.0.
// Scaled to 1.8m, feet on the floor, rotated to the player's yaw.

#include <memory>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../model/model.h"
#include "../model/shader.h"

struct PlayerModel {
    std::unique_ptr<Model> model;
    float scale = 1.0f;
    glm::vec3 feet{0.0f};  // bottom centre of the bbox (model space)
    bool visible = true;   // off in first person

    // makan el phone men el regl w howa bey-face +z, 2esnah bel eid 3al model el 1.8m.
    // el flashlight btetla3 men hena
    glm::vec3 phone{0.02f, 1.30f, 0.29f};

    // needs a GL context (call after gladLoadGL)
    void load(const std::string& path, float height = 1.8f)
    {
        model = std::make_unique<Model>(path);
        if (!model->loaded())
            return;
        const Box& box = model->box;
        scale = height / box.size().y;
        feet = glm::vec3(box.centre().x, box.min.y, box.centre().z);
    }

    // T(pos) * Ry(90 - yaw) * S * T(-feet)
    // el model bey-face +z w da yaw 90 3andena, 3ashan keda 90 - yaw
    glm::mat4 modelMatrix(glm::vec3 position, float yawDegrees) const
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        m = glm::rotate(m, glm::radians(90.0f - yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::scale(m, glm::vec3(scale));
        return glm::translate(m, -feet);
    }

    // world position of the phone. doesn't depend on the model being drawn so it works in first person too
    glm::vec3 phonePosition(glm::vec3 position, float yawDegrees) const
    {
        glm::mat4 turn = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f - yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
        return position + glm::vec3(turn * glm::vec4(phone, 0.0f));
    }

    // draw before the scene (no glass on this model)
    void draw(Shader& shader, glm::vec3 position, float yawDegrees) const
    {
        if (!visible || !model)
            return;
        shader.setMat4("model", modelMatrix(position, yawDegrees));
        shader.setVec3("tint", glm::vec3(1.0f));
        model->Draw(shader);
    }
};
