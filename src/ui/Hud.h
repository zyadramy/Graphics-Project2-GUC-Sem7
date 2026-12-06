#pragma once
// [G10] The HUD layer: flat rectangles and text drawn over the 3D scene, after it. Positions are in
// pixels from the window's top-left corner, like Project 1's Font.h and Button.h. It has its own small
// shader (src/shaders/hud.vert and hud.frag), an orthographic projection in pixels and no depth test.
// Each frame: begin(), then rect() and text() as often as needed, then end(), which draws them all in
// one draw call. The view buttons use it (VW1); the "Press E" hint (IN5) and the objects counter (IN6)
// can use it too.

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
    // Call it once after gladLoadGL: it compiles the shader and makes the vertex buffer.
    void init()
    {
        shader = std::make_unique<Shader>("src/shaders/hud.vert", "src/shaders/hud.frag");
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        const GLsizei stride = 6 * sizeof(float); // x, y, r, g, b, a
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, stride, (void*)0);
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, stride, (void*)(2 * sizeof(float)));
        glBindVertexArray(0);
    }

    // Starts a frame, for a framebuffer `w` x `h` pixels.
    void begin(int w, int h)
    {
        width = w;
        height = h;
        vertices.clear();
    }

    // A filled rectangle: its top-left corner (x, y) and its size, in pixels.
    void rect(float x, float y, float w, float h, glm::vec4 color)
    {
        const float corners[6][2] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y}, {x + w, y + h}, {x, y + h}};
        for (const auto& c : corners)
            vertices.insert(vertices.end(), {c[0], c[1], color.r, color.g, color.b, color.a});
    }

    // An outline `thickness` pixels wide around the outside of a rectangle, as four strips, so whatever
    // is inside it stays see-through.
    void frame(float x, float y, float w, float h, float thickness, glm::vec4 color)
    {
        const float t = thickness;
        rect(x - t, y - t, w + 2 * t, t, color); // top
        rect(x - t, y + h, w + 2 * t, t, color); // bottom
        rect(x - t, y, t, h, color);             // left
        rect(x + w, y, t, h, color);             // right
    }

    // Text in Font.h's 5 x 7 dot letters, with its top-left corner at (x, y). `dot` is one dot's size in
    // pixels, so the text is 7 dots tall. Whole-pixel positions and sizes keep the letters sharp.
    void text(const std::string& s, float x, float y, float dot, glm::vec4 color)
    {
        Font::drawText([&](float rx, float ry, float rw, float rh, float, float, float) { rect(rx, ry, rw, rh, color); },
                       s, x, y, dot, 0.0f, 0.0f, 0.0f);
    }
    static float textWidth(const std::string& s, float dot) { return Font::textWidth(s, dot); }

    // Draws the frame over the scene, then puts back the state the 3D scene uses.
    void end()
    {
        if (vertices.empty() || width <= 0 || height <= 0)
            return;
        const GLboolean depth = glIsEnabled(GL_DEPTH_TEST), cull = glIsEnabled(GL_CULL_FACE), blend = glIsEnabled(GL_BLEND);
        glDisable(GL_DEPTH_TEST); // the HUD is always on top
        glDisable(GL_CULL_FACE);  // the y-down projection flips the corners' winding
        glEnable(GL_BLEND);       // see-through panels
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        shader->use();
        // x from 0 (left) to width, y from 0 (top) to height: bottom and top are swapped, so y points down.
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
    std::unique_ptr<Shader> shader; // Shader reads its files in its constructor, so it's made in init()
    unsigned int vao = 0, vbo = 0;
    std::vector<float> vertices; // 6 floats per corner, 6 corners per rectangle
    int width = 0, height = 0;
};
