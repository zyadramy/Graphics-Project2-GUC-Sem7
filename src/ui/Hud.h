#pragma once
// HUD (G10): 2D rects + text on top of the scene, in pixels from the top-left like Project 1.
// Own shader (hud.vert/hud.frag), ortho projection, no depth test.
// begin() -> rect()/text() -> end(), everything goes out in one draw call

#include <memory>
#include <string>
#include <vector>

#ifndef GLAD_GL_H_
#include <glad/gl.h>
#endif
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "../engine/Font.h"
#include "../model/shader.h"

struct Hud {
    // after gladLoadGL
    void init()
    {
        shader = std::make_unique<Shader>("src/shaders/hud.vert", "src/shaders/hud.frag");
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        const GLsizei stride = 6 * sizeof(float); // x y r g b a
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
        glBindVertexArray(0);
    }

    void begin(int w, int h)
    {
        width = w;
        height = h;
        vertices.clear();
    }

    // x, y = top-left corner
    void rect(float x, float y, float w, float h, glm::vec4 color)
    {
        const float corners[6][2] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y}, {x + w, y + h}, {x, y + h}};
        for (const auto& c : corners)
            vertices.insert(vertices.end(), {c[0], c[1], color.r, color.g, color.b, color.a});
    }

    // el border barra el rect 4 strips, w gowa yefdal transparent
    void frame(float x, float y, float w, float h, float thickness, glm::vec4 color)
    {
        const float t = thickness;
        rect(x - t, y - t, w + 2 * t, t, color); // top
        rect(x - t, y + h, w + 2 * t, t, color); // bottom
        rect(x - t, y, t, h, color);             // left
        rect(x + w, y, t, h, color);             // right
    }

    // 5x7 font from Font.h. dot = pixel size of one dot (keep it a whole number or it gets blurry)
    void text(const std::string& s, float x, float y, float dot, glm::vec4 color)
    {
        Font::drawText([&](float rx, float ry, float rw, float rh, float, float, float) { rect(rx, ry, rw, rh, color); },
                       s, x, y, dot, 0.0f, 0.0f, 0.0f);
    }
    static float textWidth(const std::string& s, float dot) { return Font::textWidth(s, dot); }

    // draws everything and restores the GL state for the 3D pass
    void end()
    {
        if (vertices.empty() || width <= 0 || height <= 0)
            return;
        const GLboolean depth = glIsEnabled(GL_DEPTH_TEST), cull = glIsEnabled(GL_CULL_FACE), blend = glIsEnabled(GL_BLEND);
        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);  // y-down projection flips the winding
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        shader->use();
        // top/bottom swapped so y goes down
        shader->setMat4("projection", glm::ortho(0.0f, (float)width, (float)height, 0.0f));
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, (GLsizei)(vertices.size() / 6));
        glBindVertexArray(0);

        if (depth) glEnable(GL_DEPTH_TEST);
        if (cull) glEnable(GL_CULL_FACE);
        if (!blend) glDisable(GL_BLEND);
    }

private:
    std::unique_ptr<Shader> shader; // pointer 3ashan el Shader bey-load el files fel constructor (lazem GL yeb2a gahez)
    unsigned int vao = 0, vbo = 0;
    std::vector<float> vertices;
    int width = 0, height = 0;
};
