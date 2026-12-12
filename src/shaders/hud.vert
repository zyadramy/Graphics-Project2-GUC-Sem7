#version 330 core
// HUD vertex shader, 2D pixels + color
layout (location = 0) in vec2 aPos;   // pixels, origin top-left
layout (location = 1) in vec4 aColor;

uniform mat4 projection; // ortho, set in Hud::end

out vec4 Color;

void main()
{
    Color = aColor;
    gl_Position = projection * vec4(aPos, 0.0, 1.0);
}
