#version 330 core
// [G1] Our fragment shader for the models.
// [G7] The base colour is the mesh's colour texture (white if it has none) times the material colour.
// Its alpha makes glass see-through.
// [LT1] Blinn-Phong lighting, after LearnOpenGL's "Multiple lights": every light adds an ambient, a
// diffuse and a specular part. src/engine/Lighting.h sends the lights once per frame. A light that is
// switched off, or that the room doesn't have, has colour 0 and adds nothing.
// At most 1 directional, 2 point and 1 spot light.
// [HR5] In horror mode, fog closes in with distance and the window's edges darken (a vignette).
struct Material {
    sampler2D texture_diffuse1; // set by Mesh::Draw
    vec4 color;                 // set by Mesh::Draw
    vec3 emissive;              // [LT1] the glow its model file gives it (the oil lamp's flame), set by Mesh::Draw
    float alphaCutoff;          // [AS2] pixels with less alpha are dropped (0.5 for a cut-out, else 0), set by Mesh::Draw
};

// [LT2] The moonlight: the same direction everywhere, no falloff.
struct DirLight {
    vec3 direction; // the way the light travels
    vec3 color;     // Light::finalColor(): colour x intensity x on/off x layers
};

// [LT3] A lamp: light from one point, weaker with distance.
struct PointLight {
    vec3 position;
    vec3 color;
    float linear;    // falloff = 1 / (1 + linear d + quadratic d^2), d in metres
    float quadratic;
};

// [LT4] The phone flashlight: a point light that only shines inside a cone.
struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 color;
    float linear;
    float quadratic;
    float innerCos; // cos of the inner cone's half-angle: full brightness inside it
    float outerCos; // cos of the outer one: none outside it, a soft edge between the two
};

#define MAX_POINT_LIGHTS 2

uniform Material material;
uniform vec3 tint;     // the object's colour with its layers (SceneObject::color())
uniform vec3 emissive; // [LT1] the object's own glow (SceneObject::emissive()); black = none
uniform vec3 materialGlow; // [LT5] multiplies material.emissive, so a glow follows its light (SceneObject::materialGlow)

uniform vec3 viewPos; // [LT1] the active camera's position, for the specular highlight
uniform DirLight dirLight;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform float ambientStrength;  // [LT1] how much of each light reaches the sides that face away from it
uniform float specularStrength; // [LT1] one value for every model: Poly Haven has no specular maps
uniform float shininess;        // [LT1] bigger = a smaller, sharper highlight

// [HR5] Horror mode's fog and vignette, sent by uploadAtmosphere() (src/engine/Lighting.h). Both are 0
// while horror mode is off, and ease in and out with it (Horror::strength()).
uniform float horrorFog;      // 0 to 1, and always 0 in Top, Front and Side
uniform float horrorVignette; // 0 to 1, in every view
uniform vec2 screenSize;      // the window in pixels, for the vignette

// [HR5] The fog: a dark red-black that starts FOG_START metres from the camera and thickens as
// 1 - exp(-(FOG_DENSITY x metres past FOG_START)^2), up to FOG_MAX, so the far wall and what's on it
// stay visible.
const vec3 FOG_COLOR = vec3(0.10, 0.015, 0.015);
const float FOG_START = 1.0;    // metres: nothing nearer is fogged
const float FOG_DENSITY = 0.22; // per metre
const float FOG_MAX = 0.45;
// [HR5] The vignette: the picture darkens from VIGNETTE_START of the way out to a corner, by up to
// VIGNETTE_MAX in the corners.
const float VIGNETTE_START = 0.5;
const float VIGNETTE_MAX = 0.5;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
out vec4 FragColor;

// [LT1] One light's ambient + diffuse + specular, before falloff. L points from the surface to the
// light, V from the surface to the camera. Specular uses Blinn's halfway vector H.
// Glass is thin and lets light through, so it's lit from both sides: the oil lamp's light is inside its
// glass chimney.
vec3 blinnPhong(vec3 color, vec3 L, vec3 N, vec3 V, vec3 albedo, bool glass)
{
    float facing = dot(N, L);
    float diffuse = glass ? abs(facing) : max(facing, 0.0);
    vec3 H = normalize(L + V);
    float specular = facing > 0.0 ? pow(max(dot(N, H), 0.0), shininess) : 0.0; // no highlight on the dark side
    return color * (albedo * (ambientStrength + diffuse) + specularStrength * specular);
}

float falloff(float linear, float quadratic, float d)
{
    return 1.0 / (1.0 + linear * d + quadratic * d * d);
}

void main()
{
    vec4 base = texture(material.texture_diffuse1, TexCoords) * material.color;
    if (base.a < material.alphaCutoff) // [AS2] a cut-out's transparent pixels (the doll's)
        discard;
    vec3 albedo = base.rgb * tint;
    vec3 N = normalize(Normal);
    vec3 V = normalize(viewPos - FragPos);
    bool glass = material.color.a < 1.0; // the meshes Model::DrawTransparent draws

    // [LT2] Directional
    vec3 result = blinnPhong(dirLight.color, normalize(-dirLight.direction), N, V, albedo, glass);

    // [LT3] Point lights
    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
    {
        vec3 toLight = pointLights[i].position - FragPos;
        float d = max(length(toLight), 0.0001); // never 0: toLight / d must not be NaN
        result += blinnPhong(pointLights[i].color, toLight / d, N, V, albedo, glass)
                * falloff(pointLights[i].linear, pointLights[i].quadratic, d);
    }

    // [LT4] Spot: theta is the cos of the angle between the cone's centre and this point. The cone
    // also cuts the ambient part, so the flashlight lights nothing outside its beam.
    vec3 toSpot = spotLight.position - FragPos;
    float ds = max(length(toSpot), 0.0001);
    float theta = dot(toSpot / ds, normalize(-spotLight.direction));
    float cone = clamp((theta - spotLight.outerCos) / (spotLight.innerCos - spotLight.outerCos), 0.0, 1.0);
    result += blinnPhong(spotLight.color, toSpot / ds, N, V, albedo, glass)
            * falloff(spotLight.linear, spotLight.quadratic, ds) * cone;

    // [LT1] Glowing parts shine whatever the lights: the file's glow and the object's, on its colours.
    result += (material.emissive * materialGlow + emissive) * albedo;

    // [HR5] Horror mode: fog by the real distance from the camera, then the vignette. Each is skipped
    // at 0, so with horror mode off the picture is exactly as it was without them.
    if (horrorFog > 0.0)
    {
        float d = max(distance(viewPos, FragPos) - FOG_START, 0.0);
        float fog = FOG_MAX * (1.0 - exp(-(FOG_DENSITY * d) * (FOG_DENSITY * d)));
        result = mix(result, FOG_COLOR, fog * horrorFog);
    }
    if (horrorVignette > 0.0)
    {
        // r: 0 at the window's centre, 1 in its corners (an oval with the window's shape).
        float r = length(gl_FragCoord.xy / screenSize - 0.5) * 1.41421356;
        result *= 1.0 - VIGNETTE_MAX * horrorVignette * smoothstep(VIGNETTE_START, 1.0, r);
    }

    FragColor = vec4(result, base.a);
}
