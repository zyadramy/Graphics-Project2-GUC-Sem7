#version 330 core
// [G1] Our fragment shader for the models.
// [G7] The colour is the mesh's colour texture (white if it has none) times the material colour.
// The alpha makes glass see-through.
// The lighting is a placeholder (one fixed light) until LT1 adds the scene's lights.
struct Material {
    sampler2D texture_diffuse1; // set by Mesh::Draw
    vec4 color;                 // set by Mesh::Draw
};
uniform Material material;
uniform vec3 tint; // the object's colour with its layers (SceneObject::color())

in vec3 Normal;
in vec2 TexCoords;
out vec4 FragColor;

void main()
{
    vec4 base = texture(material.texture_diffuse1, TexCoords) * material.color;
    float light = 0.35 + 0.65 * max(dot(normalize(Normal), normalize(vec3(0.4, 1.0, 0.8))), 0.0);
    FragColor = vec4(base.rgb * tint * light, base.a);
}
