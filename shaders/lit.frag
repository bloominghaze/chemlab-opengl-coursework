#version 330 core
#define NR_POINT_LIGHTS 3

struct Material {
    sampler2D diffuse;
    sampler2D specular;
    float shininess;
};

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    bool enabled;
};

struct PointLight {
    vec3 position;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    bool enabled;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    bool enabled;
};

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

out vec4 FragColor;

uniform vec3 viewPos;
uniform Material material;
uniform DirLight dirLight;
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform vec3 tint;
uniform float opacity;

const vec3 kGlobalAmbient = vec3(0.03);

// Модель освітлення Блінна-Фонга з урахуванням дифузної та дзеркальної карт.
vec3 blinnPhong(vec3 L, vec3 N, vec3 V, vec3 ambient, vec3 diffuse, vec3 specular, vec3 albedo, vec3 specMap) {
    float diff = max(dot(N, L), 0.0);
    vec3 H = normalize(L + V);
    float spec = diff > 0.0 ? pow(max(dot(N, H), 0.0), material.shininess) : 0.0;
    return ambient * albedo + diffuse * diff * albedo + specular * spec * specMap;
}

float calcAttenuation(float constant, float linear, float quadratic, float dist) {
    return 1.0 / (constant + linear * dist + quadratic * dist * dist);
}

vec3 calcDirLight(DirLight light, vec3 N, vec3 V, vec3 albedo, vec3 specMap) {
    if (!light.enabled) return vec3(0.0);
    return blinnPhong(normalize(-light.direction), N, V, light.ambient, light.diffuse, light.specular, albedo, specMap);
}

vec3 calcPointLight(PointLight light, vec3 N, vec3 V, vec3 albedo, vec3 specMap) {
    if (!light.enabled) return vec3(0.0);
    vec3 toLight = light.position - FragPos;
    float att = calcAttenuation(light.constant, light.linear, light.quadratic, length(toLight));
    return att * blinnPhong(normalize(toLight), N, V, light.ambient, light.diffuse, light.specular, albedo, specMap);
}

vec3 calcSpotLight(SpotLight light, vec3 N, vec3 V, vec3 albedo, vec3 specMap) {
    if (!light.enabled) return vec3(0.0);
    vec3 toLight = light.position - FragPos;
    vec3 L = normalize(toLight);
    float att = calcAttenuation(light.constant, light.linear, light.quadratic, length(toLight));
    float theta = dot(L, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
    return att * blinnPhong(L, N, V, light.ambient, light.diffuse * intensity, light.specular * intensity, albedo, specMap);
}

void main() {
    vec3 N = normalize(Normal);
    if (!gl_FrontFacing) N = -N;
    vec3 V = normalize(viewPos - FragPos);

    vec3 albedo = texture(material.diffuse, TexCoords).rgb * tint;
    vec3 specMap = texture(material.specular, TexCoords).rgb;

    vec3 result = kGlobalAmbient * albedo;
    result += calcDirLight(dirLight, N, V, albedo, specMap);
    for (int i = 0; i < NR_POINT_LIGHTS; ++i) {
        result += calcPointLight(pointLights[i], N, V, albedo, specMap);
    }
    result += calcSpotLight(spotLight, N, V, albedo, specMap);

    FragColor = vec4(result, opacity);
}
