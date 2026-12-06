#pragma once
// [PL1] The player model: "Middle aged man looking at a phone" by Karthik PK (CC BY 4.0), in
// assets/models/middle_aged_man_looking_at_a_phone/. One model for both rooms, drawn with its own model
// matrix: feet on the floor at the player's position, 1.8 m tall, facing the player's yaw.

#include <memory>
#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../model/model.h"
#include "../model/shader.h"

struct PlayerModel {
    std::unique_ptr<Model> model;
    float scale = 1.0f;    // makes the model `height` metres tall
    glm::vec3 feet{0.0f};  // the bottom centre of the model's box, in its own coordinates
    bool visible = true;   // PL2: false while the first-person camera is active

    // The phone he holds in front of his chest, in metres from his feet, for a player facing +z
    // (yaw 90): measured on the 1.8 m model. The flashlight starts here (LT4); phonePosition() turns it
    // with the player.
    glm::vec3 phone{0.02f, 1.30f, 0.29f};

    // Create it after gladLoadGL, like every Model. A missing file prints a warning and draws nothing.
    void load(const std::string& path, float height = 1.8f)
    {
        model = std::make_unique<Model>(path);
        if (!model->loaded())
            return;
        const Box& box = model->box;
        scale = height / box.size().y;
        feet = glm::vec3(box.centre().x, box.min.y, box.centre().z);
    }

    // Model = T(position) * Ry(90 - yaw) * S(scale) * T(-feet).
    // The model faces +z. The player's front is (cos yaw, 0, sin yaw), as in camera.h, so +z is yaw 90,
    // and turning the model by (90 - yaw) degrees about y makes it face the player's front.
    glm::mat4 modelMatrix(glm::vec3 position, float yawDegrees) const
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        m = glm::rotate(m, glm::radians(90.0f - yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::scale(m, glm::vec3(scale));
        return glm::translate(m, -feet);
    }

    // Where the phone is in the room, for a player at `position` looking along `yawDegrees` (LT4).
    // It uses only the position and yaw, so it also works in first person, where the model is hidden.
    glm::vec3 phonePosition(glm::vec3 position, float yawDegrees) const
    {
        glm::mat4 turn = glm::rotate(glm::mat4(1.0f), glm::radians(90.0f - yawDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
        return position + glm::vec3(turn * glm::vec4(phone, 0.0f));
    }

    // It has no glass, so draw it before Scene::draw, which draws the rooms' glass last.
    void draw(Shader& shader, glm::vec3 position, float yawDegrees) const
    {
        if (!visible || !model)
            return;
        shader.setMat4("model", modelMatrix(position, yawDegrees));
        shader.setVec3("tint", glm::vec3(1.0f));
        model->Draw(shader);
    }
};
