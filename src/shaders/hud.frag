#version 330 core
// [G10] The HUD's fragment shader: a flat colour, no lighting and no texture.
in vec4 Color;
out vec4 FragColor;

void main()
{
    FragColor = Color;
}
