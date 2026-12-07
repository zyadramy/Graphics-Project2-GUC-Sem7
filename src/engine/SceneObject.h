#pragma once
// [G5] One placed model in a room. Its starting values (from the layout) are kept apart from two effect
// layers, interaction and horror, so each layer can be cleared on its own and the object comes back
// exactly as it was (IN4, HR1, decision T10).

#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../model/model.h"

// [G8] Turns m by the given angles in degrees: about y (turn), then x (tip forward or back), then z
// (tip sideways), on the model's own axes: m * Ry * Rx * Rz.
inline glm::mat4 rotateDegrees(glm::mat4 m, const glm::vec3& degrees)
{
    m = glm::rotate(m, glm::radians(degrees.y), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(degrees.x), glm::vec3(1.0f, 0.0f, 0.0f));
    return glm::rotate(m, glm::radians(degrees.z), glm::vec3(0.0f, 0.0f, 1.0f));
}

// [G5] What an interaction or horror mode changes on an object. The default values change nothing.
struct Layer {
    glm::vec3 offset{0.0f};   // movement in metres, added to the position (world axes)
    glm::vec3 rotation{0.0f}; // degrees about the pivot, on the model's own axes (rocking, swinging)
    glm::vec3 scale{1.0f};    // about the pivot
    glm::vec3 tint{1.0f};     // multiplies the texture colour (1 = unchanged)
    glm::vec3 glow{0.0f};     // [LT1] added glow, unaffected by the lights (a TV screen turning on); 0 = none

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
    glm::vec3 glow{0.0f};     // [LT1] its own glow colour, on its texture colours whatever the lights; 0 = none
    glm::vec3 materialGlow{1.0f}; // [LT5] multiplies the glow its model file gives it (the window pane, the lamp's
                                  // flame), so it can follow its light (matchGlowsToLights); 1 = as in the file
    glm::vec3 pivot{0.0f};    // in the model's own coordinates (the Assets sheet's Pivot column)

    Layer interaction; // set while E plays the object's animation (IN1-IN4), cleared after it
    Layer horror;      // set by horror mode (HR4), and off while an interaction runs (T10)
    bool visible = true; // e.g. the ceiling is hidden in Top view (VW2)
    bool solid = false;  // [NV5] large furniture the player can't walk through: it gets a box on the floor
                         // (Scene::findFloorBoxes)

    // [G8] Model = T(position + movement) * R * S * T(pivot) * Ra * Sa * T(-pivot).
    // T, R and S place the model from its starting values, so its origin lands on `position` whatever
    // its scale. Ra and Sa are the layers' rotation and scale, applied about the pivot in the model's own
    // coordinates: the rocking chair rocks on its runners, the picture frame swings from its nail, the
    // mantel clock grows from its base. The layers' movement is added to the position (world axes).
    // With both layers cleared, this is T(position) * R * S again, so a reset is exact (IN4, HR1).
    glm::mat4 modelMatrix() const
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), position + interaction.offset + horror.offset);
        m = rotateDegrees(m, rotation);
        m = glm::scale(m, scale);

        m = glm::translate(m, pivot);
        m = rotateDegrees(m, interaction.rotation + horror.rotation);
        m = glm::scale(m, interaction.scale * horror.scale);
        return glm::translate(m, -pivot);
    }

    // The colour the shader multiplies the texture by: the starting tint times both layers.
    glm::vec3 color() const { return tint * interaction.tint * horror.tint; }

    // [LT1] The glow the shader adds (its `emissive` uniform): the starting glow plus both layers'.
    glm::vec3 emissive() const { return glow + interaction.glow + horror.glow; }

    // The centre of the model's box in the world: for the E range test (IN2) and the close-up camera (OB3).
    glm::vec3 centre() const
    {
        if (!model) return position;
        return glm::vec3(modelMatrix() * glm::vec4(model->box.centre(), 1.0f));
    }
};
