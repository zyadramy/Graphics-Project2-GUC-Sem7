#ifndef MESH_H
#define MESH_H

// Course GLAD (glad/gl.h). Its implementation is outside its include guard, so include it
// only if main.cpp hasn't already (same as Project 1's Shapes.h).
#ifndef GLAD_GL_H_
#include <glad/gl.h>
#endif
#include <glm/glm.hpp>

#include <string>
#include <vector>

#include "shader.h"

// One vertex: position + normal (for lighting later) + texture coordinates.
// This struct's layout IS the vertex layout the GPU reads, so its field
// order must match the glVertexAttribPointer calls in setupMesh() below.
struct Vertex {
    glm::vec3 Position;
    glm::vec3 Normal;
    glm::vec2 TexCoords;
};

// One loaded texture. `path` is kept so Model can recognize "we already
// loaded this exact file" and reuse it instead of loading it twice.
struct Texture {
    unsigned int id;
    std::string type; // "texture_diffuse" or "texture_specular"
    std::string path;
};

// [G7] A 1x1 white texture, made the first time it's needed. It's bound when a mesh has no colour
// texture, or when its texture file is missing.
inline unsigned int whiteTexture()
{
    static unsigned int id = 0;
    if (id == 0)
    {
        const unsigned char white[4] = {255, 255, 255, 255};
        glGenTextures(1, &id);
        glBindTexture(GL_TEXTURE_2D, id);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, white);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    }
    return id;
}

// A Mesh is one drawable piece of a model: its own vertices, indices, and
// the textures that go with it. A Model is just a collection of these.
class Mesh {
public:
    std::vector<Vertex>       vertices;
    std::vector<unsigned int> indices;
    std::vector<Texture>      textures;
    unsigned int VAO;

    // [G7] The material's colour, multiplied with the colour texture; its alpha is the opacity.
    // With a texture it's white (plus the opacity); without one it's the material's own colour.
    glm::vec4 color;
    // [G7] See-through (glass): drawn after every opaque mesh, with blending (Model::DrawTransparent).
    bool blend;
    // [LT1] The material's glow colour from the file (glTF emissiveFactor): the oil lamp's flame.
    // Black for everything else.
    glm::vec3 emissive;
    // [AS2] A cut-out: drawn with the opaque meshes, but the shader drops its pixels whose alpha is under 0.5
    // (the creepy doll, whose see-through material has its alpha in its colour picture).
    bool cutout;

    Mesh(std::vector<Vertex> vertices, std::vector<unsigned int> indices, std::vector<Texture> textures,
         glm::vec4 color = glm::vec4(1.0f), bool blend = false, glm::vec3 emissive = glm::vec3(0.0f),
         bool cutout = false)
        : vertices(std::move(vertices)), indices(std::move(indices)), textures(std::move(textures)),
          color(color), blend(blend), emissive(emissive), cutout(cutout)
    {
        setupMesh();
    }

    // Binds this mesh's textures to texture units, then draws it.
    // Shader uniforms are named "material.texture_diffuse1", "material.texture_diffuse2",
    // "material.texture_specular1", etc. Your fragment shader must declare matching
    // sampler2D uniforms (see src/shaders/model.frag).
    void Draw(Shader& shader)
    {
        unsigned int diffuseNr = 1;
        unsigned int specularNr = 1;

        for (unsigned int i = 0; i < textures.size(); i++)
        {
            glActiveTexture(GL_TEXTURE0 + i); // activate texture unit i before binding

            std::string number;
            std::string name = textures[i].type;
            if (name == "texture_diffuse")
                number = std::to_string(diffuseNr++);
            else if (name == "texture_specular")
                number = std::to_string(specularNr++);

            shader.setInt(("material." + name + number), i);
            glBindTexture(GL_TEXTURE_2D, textures[i].id);
        }
        // [G7] No colour texture: bind the white one, so the mesh shows its own colour instead of
        // the texture the previous mesh left bound (the chandelier's lamps have none).
        if (diffuseNr == 1)
        {
            glActiveTexture(GL_TEXTURE0 + (unsigned int)textures.size());
            glBindTexture(GL_TEXTURE_2D, whiteTexture());
            shader.setInt("material.texture_diffuse1", (int)textures.size());
        }
        shader.setVec4("material.color", color);
        shader.setVec3("material.emissive", emissive); // [LT1]
        shader.setFloat("material.alphaCutoff", cutout ? 0.5f : 0.0f); // [AS2]
        glActiveTexture(GL_TEXTURE0); // reset to a sane default for whatever draws next

        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, (unsigned int)indices.size(), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

private:
    unsigned int VBO, EBO;

    void setupMesh()
    {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);
        glGenBuffers(1, &EBO);

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

        // Because Vertex is a plain struct of 3 fields in order, we can use
        // offsetof() to find where each field starts, instead of hand-counting
        // byte offsets the way your earlier triangle/robotic-arm code did.
        glEnableVertexAttribArray(0); // position
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Position));

        glEnableVertexAttribArray(1); // normal
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, Normal));

        glEnableVertexAttribArray(2); // texture coordinates
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, TexCoords));

        glBindVertexArray(0);
    }
};
#endif
