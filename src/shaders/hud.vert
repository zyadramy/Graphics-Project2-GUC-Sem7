#version 330 core
// [G10] The HUD's vertex shader: flat 2D corners in pixels, each with its own colour.
layout (location = 0) in vec2 aPos;   // pixels from the window's top-left corner
layout (location = 1) in vec4 aColor; // alpha < 1 lets the scene show through

uniform mat4 projection; // orthographic, in pixels (Hud::end)

out vec4 Color;

void main()
{
    Color = aColor;
    gl_Position = projection * vec4(aPos, 0.0, 1.0);
}
