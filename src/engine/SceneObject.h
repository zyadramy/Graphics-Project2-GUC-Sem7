#pragma once
// [G5] One placed model in a room. Its starting values (from the layout) are kept apart from two effect
// layers, interaction and horror, so each layer can be cleared on its own and the object comes back
// exactly as it was (IN4, HR1, decision T10).

#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../model/model.h"

// [G5] What an interaction or horror mode changes on an object. The default values change nothing.
struct Layer {
    glm::vec3 offset{0.0f};   // movement in metres, added to the position (world axes)
    glm::vec3 rotation{0.0f}; // degrees about the pivot, on the model's own axes (rocking, swinging)
    glm::vec3 scale{1.0f};    // about the pivot
    glm::vec3 tint{1.0f};     // multiplies the texture colour (1 = unchanged)

    void clear() { *this = Layer{}; }
};

struct SceneObject {
    std::string id;         // the Assets sheet's ID, e.g. "S1-02"
    Model* model = nullptr; // owned by the Scene

    // Starting values, from the layout. Animations change the layers, never these.
    glm::vec3 position{0.0f}; // where the model's origin goes (world, metres)
    glm::vec3 rotation{0.0f}; // degrees about x, y and z; the layout's ry is rotation.y
    glm::vec3 scale{1.0f};
    glm::vec3 tint{1.0f};
    glm::vec3 pivot{0.0f};    // in the model's own coordinates (the Assets sheet's Pivot column)

    Layer interaction; // set while E plays the object's animation (IN1-IN4), cleared after it
    Layer horror;      // set by horror mode (HR4), and off while an interaction runs (T10)
    bool visible = true; // e.g. the ceiling is hidden in Top view (VW2)

    // Placement: T(position) * R * S.
    // [G8] still to add: the layers' movement on the position, and their rotation and scale about the
    // pivot: T(pivot) * Ra * Sa * T(-pivot) after S.
    glm::mat4 modelMatrix() const
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
        m = glm::rotate(m, glm::radians(rotation.y), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rotation.x), glm::vec3(1.0f, 0.0f, 0.0f));
        m = glm::rotate(m, glm::radians(rotation.z), glm::vec3(0.0f, 0.0f, 1.0f));
        return glm::scale(m, scale);
    }

    // The colour the shader multiplies the texture by: the starting tint times both layers.
    glm::vec3 color() const { return tint * interaction.tint * horror.tint; }

    // The centre of the model's box in the world: for the E range test (IN2) and the close-up camera (OB3).
    glm::vec3 centre() const
    {
        if (!model) return position;
        return glm::vec3(modelMatrix() * glm::vec4(model->box.centre(), 1.0f));
    }
};
