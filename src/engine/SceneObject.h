#pragma once
// model wa7ed ma7toot fel room (G5). el animations 3omraha ma bt8ayar el layout values - el interactions
// w el horror kol wa7ed beyekteb fel layer beta3o, fa lama n-clear el layer el object byerga3 makano bezabt.

#include <string>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../model/model.h"

// m * Ry * Rx * Rz, angles in degrees, on the model's own axes
inline glm::mat4 rotateDegrees(glm::mat4 m, const glm::vec3& degrees)
{
    m = glm::rotate(m, glm::radians(degrees.y), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::rotate(m, glm::radians(degrees.x), glm::vec3(1.0f, 0.0f, 0.0f));
    return glm::rotate(m, glm::radians(degrees.z), glm::vec3(0.0f, 0.0f, 1.0f));
}

// defaults = no change
struct Layer {
    glm::vec3 offset{0.0f};   // world space, metres
    glm::vec3 rotation{0.0f}; // degrees around the pivot
    glm::vec3 scale{1.0f};    // around the pivot
    glm::vec3 tint{1.0f};
    glm::vec3 glow{0.0f};     // added after lighting (TV screen)

    void clear() { *this = Layer{}; }
};

struct SceneObject {
    std::string id;         // e.g. "S1-02", same as the Assets sheet
    Model* model = nullptr; // Scene owns it

    // from the layout, animations don't touch these
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f}; // degrees
    glm::vec3 scale{1.0f};
    glm::vec3 tint{1.0f};
    glm::vec3 glow{0.0f};
    glm::vec3 materialGlow{1.0f}; // multiplier on the glow from the model file, so the flame can go out with its light
    glm::vec3 pivot{0.0f};    // model space

    Layer interaction;
    Layer horror;
    bool visible = true;
    bool solid = false;  // big furniture, gets a floor box for collision

    // T(pos + offsets) * R * S * T(pivot) * Ra * Sa * T(-pivot)
    // el rotation/scale beta3 el layers 7awalen el pivot, fa el korsy bey-rock 3al runners, el frame
    // bey-swing men el mosmar, el sa3a tekbar men ta7t. law el layers fadya di T*R*S 3adi.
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

    glm::vec3 color() const { return tint * interaction.tint * horror.tint; }

    glm::vec3 emissive() const { return glow + interaction.glow + horror.glow; }

    // world-space bbox centre (used for the E range check and the close-ups)
    glm::vec3 centre() const
    {
        if (!model) return position;
        return glm::vec3(modelMatrix() * glm::vec4(model->box.centre(), 1.0f));
    }
};
