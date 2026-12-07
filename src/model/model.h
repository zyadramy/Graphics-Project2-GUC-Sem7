#ifndef MODEL_H
#define MODEL_H

// Course GLAD (glad/gl.h). Its implementation is outside its include guard, so include it
// only if main.cpp hasn't already (same as Project 1's Shapes.h).
#ifndef GLAD_GL_H_
#include <glad/gl.h>
#endif
#include <glm/glm.hpp>

#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>

// stb_image.h is a single-header image loader. Its implementation is compiled once, in
// stb_image.cpp (G7), so this file can be included from any .cpp file.
#include "stb_image.h"

#include "mesh.h"
#include "shader.h"

#include <cfloat>
#include <string>
#include <vector>
#include <iostream>
#include <cctype>
#include <cstring>

unsigned int TextureFromFile(const char* path, const std::string& directory);

// [G7] Glass whose file has no transparency (alphaMode BLEND, but an opaque colour and a JPG
// texture: the grandfather clock and the oil lamp) gets this opacity.
constexpr float DefaultGlassOpacity = 0.35f;
// [SC5] Poly Haven's glass (a material named "..._glass") has a black colour picture, because Blender makes
// it see-through with transmission, which our shader doesn't have. At DefaultGlassOpacity its front and back
// faces together drew the oil lamp's chimney as a black tube, so glass named so gets this lighter opacity
// (the oil lamp, both clocks); the light still adds its highlights. The lamp's flame keeps the default.
constexpr float ClearGlassOpacity = 0.12f;

// [AS2] Does this picture file have an alpha channel? (stbi_info only reads its header.)
inline bool hasAlphaChannel(const std::string& file)
{
    int width, height, channels;
    return stbi_info(file.c_str(), &width, &height, &channels) && (channels == 2 || channels == 4);
}

inline bool isNamedGlass(const aiMaterial* material)
{
    std::string name = material->GetName().C_Str();
    for (char& c : name)
        c = (char)std::tolower((unsigned char)c);
    return name.find("glass") != std::string::npos;
}

// [G5] A box around the model, in its own coordinates (metres), found from its vertices at load time.
struct Box {
    glm::vec3 min{0.0f}, max{0.0f};
    glm::vec3 centre() const { return (min + max) * 0.5f; }
    glm::vec3 size() const { return max - min; }
};

// Model: runs Assimp on a file (.obj, .fbx, .gltf, .dae, ...), walks the scene's node tree, and turns every piece of geometry it finds into a Mesh.
class Model {
public:
    std::vector<Texture> textures_loaded; // cache: don't load the same file twice
    std::vector<Mesh>    meshes;
    std::string directory;
    std::string path;
    Box box; // [G5] in the model's own coordinates

    Model(const std::string& path) : path(path)
    {
        loadModel(path);
    }

    // [G7] False if the file was missing or couldn't be read. The model then draws nothing.
    bool loaded() const { return !meshes.empty(); }

    // [G7] Draws the opaque meshes. Draw the see-through ones (glass) with DrawTransparent, after
    // every opaque mesh in the scene, with blending on (Scene::draw does both).
    void Draw(Shader& shader)
    {
        for (Mesh& mesh : meshes)
            if (!mesh.blend)
                mesh.Draw(shader);
    }

    void DrawTransparent(Shader& shader)
    {
        for (Mesh& mesh : meshes)
            if (mesh.blend)
                mesh.Draw(shader);
    }

private:
    glm::vec3 boxMin{FLT_MAX}, boxMax{-FLT_MAX}; // grown by every vertex while loading

    void loadModel(const std::string& path)
    {
        Assimp::Importer importer;
        // Triangulate: convert any quads/n-gons to triangles, since that's all
        // our pipeline draws. FlipUVs: most image formats have (0,0) at the
        // top-left, OpenGL expects (0,0) at the bottom-left. GenNormals: makes
        // up normals for models that don't ship any, so lighting doesn't crash.
        const aiScene* scene = importer.ReadFile(path,
            aiProcess_Triangulate | aiProcess_FlipUVs | aiProcess_GenNormals);

        if (!scene || scene->mFlags & AI_SCENE_FLAGS_INCOMPLETE || !scene->mRootNode)
        {
            // [G7] A missing model is skipped, not a crash: the game still runs.
            std::cerr << "WARNING: model not loaded: " << path << " (" << importer.GetErrorString() << ")" << std::endl;
            return;
        }
        // [G7] The textures are found next to the model file. Both / and \ work.
        size_t slash = path.find_last_of("/\\");
        directory = (slash == std::string::npos) ? "." : path.substr(0, slash);

        processNode(scene->mRootNode, scene, aiMatrix4x4()); // start from the identity
        if (!meshes.empty())
            box = {boxMin, boxMax};
    }

    // Assimp stores geometry in a tree of nodes. Each node can move, turn and scale
    // its meshes (mTransformation), on top of its parent's. This flattens the tree
    // into one list of meshes and bakes each node's transform into the vertices;
    // without that, parts of some models land in the wrong place or at the wrong
    // size (the chandelier comes out 100 times too big).
    void processNode(aiNode* node, const aiScene* scene, const aiMatrix4x4& parentTransform)
    {
        aiMatrix4x4 transform = parentTransform * node->mTransformation;
        for (unsigned int i = 0; i < node->mNumMeshes; i++)
        {
            aiMesh* mesh = scene->mMeshes[node->mMeshes[i]];
            meshes.push_back(processMesh(mesh, scene, transform));
        }
        for (unsigned int i = 0; i < node->mNumChildren; i++)
            processNode(node->mChildren[i], scene, transform);
    }

    // Converts one aiMesh (Assimp's format) into our own Vertex/index/Texture
    // vectors, which is what our Mesh class (and our VAO layout) expects.
    Mesh processMesh(aiMesh* mesh, const aiScene* scene, const aiMatrix4x4& transform)
    {
        // Normals need the inverse-transpose, so they stay at right angles to a scaled surface.
        aiMatrix3x3 normalTransform = aiMatrix3x3(transform);
        normalTransform.Inverse().Transpose();

        std::vector<Vertex> vertices;
        std::vector<unsigned int> indices;
        std::vector<Texture> textures;

        for (unsigned int i = 0; i < mesh->mNumVertices; i++)
        {
            Vertex vertex;
            aiVector3D p = transform * mesh->mVertices[i];
            vertex.Position = glm::vec3(p.x, p.y, p.z);
            boxMin = glm::min(boxMin, vertex.Position);
            boxMax = glm::max(boxMax, vertex.Position);

            if (mesh->HasNormals())
            {
                aiVector3D n = (normalTransform * mesh->mNormals[i]).Normalize();
                vertex.Normal = glm::vec3(n.x, n.y, n.z);
            }
            else
                vertex.Normal = glm::vec3(0.0f, 1.0f, 0.0f);

            // Assimp supports up to 8 sets of texture coordinates per vertex;
            // we only ever use the first set (mTextureCoords[0]).
            if (mesh->mTextureCoords[0])
                vertex.TexCoords = glm::vec2(mesh->mTextureCoords[0][i].x, mesh->mTextureCoords[0][i].y);
            else
                vertex.TexCoords = glm::vec2(0.0f, 0.0f);

            vertices.push_back(vertex);
        }

        // Assimp groups indices into "faces" (each a triangle, after
        // aiProcess_Triangulate); flatten them into one plain index list.
        for (unsigned int i = 0; i < mesh->mNumFaces; i++)
        {
            aiFace face = mesh->mFaces[i];
            for (unsigned int j = 0; j < face.mNumIndices; j++)
                indices.push_back(face.mIndices[j]);
        }

        glm::vec4 color(1.0f);
        bool blend = false;
        bool cutout = false;
        glm::vec3 emissive(0.0f);
        if (mesh->mMaterialIndex < scene->mNumMaterials)
        {
            aiMaterial* material = scene->mMaterials[mesh->mMaterialIndex];
            auto diffuseMaps = loadMaterialTextures(material, aiTextureType_DIFFUSE, "texture_diffuse");
            textures.insert(textures.end(), diffuseMaps.begin(), diffuseMaps.end());
            auto specularMaps = loadMaterialTextures(material, aiTextureType_SPECULAR, "texture_specular");
            textures.insert(textures.end(), specularMaps.begin(), specularMaps.end());

            // [G7] The material's colour and opacity. glTF keeps them in its base colour (with
            // alphaMode BLEND for glass); an OBJ's .mtl keeps them in Kd and d.
            aiColor4D factor(1.0f, 1.0f, 1.0f, 1.0f);
            if (material->Get(AI_MATKEY_BASE_COLOR, factor) != AI_SUCCESS)
                material->Get(AI_MATKEY_COLOR_DIFFUSE, factor);
            float opacity = factor.a;
            float d = 1.0f;
            if (material->Get(AI_MATKEY_OPACITY, d) == AI_SUCCESS && d < opacity)
                opacity = d;
            aiString alphaMode;
            material->Get("$mat.gltf.alphaMode", 0, 0, alphaMode);
            blend = std::strcmp(alphaMode.C_Str(), "BLEND") == 0 || opacity < 1.0f;
            // [AS2] A see-through material whose colour picture has its own alpha (the creepy doll's PNG) is no
            // glass: it's drawn with the opaque meshes as a cut-out, so its faces still hide each other.
            if (blend && opacity >= 1.0f && !diffuseMaps.empty() && hasAlphaChannel(directory + '/' + diffuseMaps[0].path))
            {
                blend = false;
                cutout = true;
            }
            else if (blend && opacity >= 1.0f)
                opacity = isNamedGlass(material) ? ClearGlassOpacity : DefaultGlassOpacity;
            // With a colour texture, the texture gives the colour (an OBJ's Kd is often 0.8 and would
            // darken it). Without one, the material's own colour is used (the chandelier's lamps).
            if (diffuseMaps.empty())
                color = glm::vec4(factor.r, factor.g, factor.b, opacity);
            else
                color = glm::vec4(1.0f, 1.0f, 1.0f, opacity);

            // [LT1] The glow colour (glTF emissiveFactor, an OBJ's Ke). The shader multiplies it by the
            // colour texture: the oil lamp's flame uses the same picture for both.
            aiColor3D glow(0.0f, 0.0f, 0.0f);
            if (material->Get(AI_MATKEY_COLOR_EMISSIVE, glow) == AI_SUCCESS)
                emissive = glm::vec3(glow.r, glow.g, glow.b);
        }

        return Mesh(vertices, indices, textures, color, blend, emissive, cutout);
    }

    std::vector<Texture> loadMaterialTextures(aiMaterial* mat, aiTextureType type, const std::string& typeName)
    {
        std::vector<Texture> textures;
        for (unsigned int i = 0; i < mat->GetTextureCount(type); i++)
        {
            aiString str;
            mat->GetTexture(type, i, &str);

            bool alreadyLoaded = false;
            for (unsigned int j = 0; j < textures_loaded.size(); j++)
            {
                if (std::strcmp(textures_loaded[j].path.c_str(), str.C_Str()) == 0)
                {
                    textures.push_back(textures_loaded[j]);
                    alreadyLoaded = true;
                    break;
                }
            }
            if (!alreadyLoaded)
            {
                Texture texture;
                texture.id = TextureFromFile(str.C_Str(), directory);
                texture.type = typeName;
                texture.path = str.C_Str();
                textures.push_back(texture);
                textures_loaded.push_back(texture); // remember it for next time
            }
        }
        return textures;
    }
};

// Loads an image file from disk into a new OpenGL texture and returns its ID.
// [G7] If the file is missing, it prints a warning and returns the white texture.
inline unsigned int TextureFromFile(const char* path, const std::string& directory)
{
    std::string filename = directory + '/' + std::string(path);

    int width, height, nrComponents;
    unsigned char* data = stbi_load(filename.c_str(), &width, &height, &nrComponents, 0);
    if (!data)
    {
        std::cerr << "WARNING: texture not loaded, drawn white: " << filename << std::endl;
        return whiteTexture();
    }

    GLenum format = GL_RGB;
    if (nrComponents == 1)      format = GL_RED;
    else if (nrComponents == 3) format = GL_RGB;
    else if (nrComponents == 4) format = GL_RGBA;

    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1); // [G7] rows of any width (RGB rows aren't always a multiple of 4 bytes)
    glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
    glGenerateMipmap(GL_TEXTURE_2D);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    stbi_image_free(data);
    return textureID;
}
#endif
