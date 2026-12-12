#version 330 core
// model fragment shader
// Blinn-Phong based on LearnOpenGL "Multiple lights": 1 directional, 2 point, 1 spot (flashlight).
// Lighting.h uploads the lights; a light that's off or missing just has color 0.
// Horror mode adds distance fog + vignette (HR5).
struct Material {
    sampler2D texture_diffuse1; // set by Mesh::Draw
    vec4 color;
    vec3 emissive;              // glow from the model file (oil lamp flame)
    float alphaCutoff;          // 0.5 for cut-outs (doll hair), 0 otherwise
};

struct DirLight {
    vec3 direction; // direction the light travels
    vec3 color;     // already multiplied by intensity, on/off and layers
};

struct PointLight {
    vec3 position;
    vec3 color;
    float linear;    // 1 / (1 + linear*d + quadratic*d^2)
    float quadratic;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 color;
    float linear;
    float quadratic;
    float innerCos; // full brightness inside
    float outerCos; // zero outside, smooth between
};

#define MAX_POINT_LIGHTS 2

uniform Material material;
uniform vec3 tint;
uniform vec3 emissive;
uniform vec3 materialGlow; // lets the flame go out with its light

uniform vec3 viewPos;
uniform DirLight dirLight;
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform float ambientStrength;
uniform float specularStrength; // one value for everything, no spec maps
uniform float shininess;

// both 0 when horror mode is off
uniform float horrorFog;      // always 0 in the ortho views
uniform float horrorVignette;
uniform vec2 screenSize;

// fog starts 1m away and thickens as 1 - exp(-(density*d)^2), capped so the far wall stays visible
const vec3 FOG_COLOR = vec3(0.10, 0.015, 0.015);
const float FOG_START = 1.0;
const float FOG_DENSITY = 0.22;
const float FOG_MAX = 0.45;
const float VIGNETTE_START = 0.5;
const float VIGNETTE_MAX = 0.5;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;
out vec4 FragColor;

// ambient + diffuse + specular for one light (no attenuation). L = to light, V = to camera.
// el glass bytenawar men el na7yeteen 3ashan nour el oil lamp gowa el chimney
vec3 blinnPhong(vec3 color, vec3 L, vec3 N, vec3 V, vec3 albedo, bool glass)
{
    float facing = dot(N, L);
    float diffuse = glass ? abs(facing) : max(facing, 0.0);
    vec3 H = normalize(L + V);
    float specular = facing > 0.0 ? pow(max(dot(N, H), 0.0), shininess) : 0.0; // no highlight on the back
    return color * (albedo * (ambientStrength + diffuse) + specularStrength * specular);
}

float falloff(float linear, float quadratic, float d)
{
    return 1.0 / (1.0 + linear * d + quadratic * d * d);
}

void main()
{
    vec4 base = texture(material.texture_diffuse1, TexCoords) * material.color;
    if (base.a < material.alphaCutoff)
        discard;
    vec3 albedo = base.rgb * tint;
    vec3 N = normalize(Normal);
    vec3 V = normalize(viewPos - FragPos);
    bool glass = material.color.a < 1.0;

    // directional
    vec3 result = blinnPhong(dirLight.color, normalize(-dirLight.direction), N, V, albedo, glass);

    // point
    for (int i = 0; i < MAX_POINT_LIGHTS; i++)
    {
        vec3 toLight = pointLights[i].position - FragPos;
        float d = max(length(toLight), 0.0001); // avoid div by 0
        result += blinnPhong(pointLights[i].color, toLight / d, N, V, albedo, glass)
                * falloff(pointLights[i].linear, pointLights[i].quadratic, d);
    }

    // spot. el cone bey-multiply el ambient kaman fa mafeesh 7aga barra el beam btnawar
    vec3 toSpot = spotLight.position - FragPos;
    float ds = max(length(toSpot), 0.0001);
    float theta = dot(toSpot / ds, normalize(-spotLight.direction));
    float cone = clamp((theta - spotLight.outerCos) / (spotLight.innerCos - spotLight.outerCos), 0.0, 1.0);
    result += blinnPhong(spotLight.color, toSpot / ds, N, V, albedo, glass)
            * falloff(spotLight.linear, spotLight.quadratic, ds) * cone;

    // glow ignores the lights
    result += (material.emissive * materialGlow + emissive) * albedo;

    if (horrorFog > 0.0)
    {
        float d = max(distance(viewPos, FragPos) - FOG_START, 0.0);
        float fog = FOG_MAX * (1.0 - exp(-(FOG_DENSITY * d) * (FOG_DENSITY * d)));
        result = mix(result, FOG_COLOR, fog * horrorFog);
    }
    if (horrorVignette > 0.0)
    {
        // 0 at the centre, 1 in the corners
        float r = length(gl_FragCoord.xy / screenSize - 0.5) * 1.41421356;
        result *= 1.0 - VIGNETTE_MAX * horrorVignette * smoothstep(VIGNETTE_START, 1.0, r);
    }

    FragColor = vec4(result, base.a);
}
