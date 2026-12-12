#version 330 core
// layout matches Vertex in mesh.h
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTexCoords;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

out vec3 FragPos; // world space
out vec3 Normal;
out vec2 TexCoords;

void main()
{
    vec4 world = model * vec4(aPos, 1.0);
    FragPos = vec3(world);
    Normal = mat3(transpose(inverse(model))) * aNormal; // normal matrix
    TexCoords = aTexCoords;
    gl_Position = projection * view * world;
}
