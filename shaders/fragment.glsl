#version 330 core
out vec4 FragColor;

in vec2 TexCoord;
in vec3 FragPos;
in vec3 Normal;
in vec3 Tangent;

uniform sampler2D texture_diffuse;
uniform sampler2D texture_normal;
uniform sampler2D texture_specular;
uniform sampler2D texture_emission;
uniform vec3 viewPos;
uniform float shininess;
uniform bool isAnimated;
uniform bool rockSurface;
uniform bool mappedSurface;
uniform bool roughnessMapped;
uniform sampler2D texture_occlusion;
uniform sampler2D texture_roughness;
uniform sampler2D texture_metalness;
uniform int firstFixtureLight;
uniform float time;
uniform sampler2D shadowMap;
uniform mat4 lightSpaceMatrix;

#define MAX_SPOT_LIGHTS 8
#define MAX_POINT_LIGHTS 8

struct SpotLight {
    vec3 position;
    vec3 direction;
    vec3 color;
    float cutoff;
    float outerCutoff;
    float constant;
    float linear;
    float quadratic;
};

struct PointLight {
    vec3 position;
    vec3 color;
    float constant;
    float linear;
    float quadratic;
};

struct DirLight {
    vec3 direction; 
    vec3 color;
};

uniform SpotLight spotLights[MAX_SPOT_LIGHTS];
uniform PointLight pointLights[MAX_POINT_LIGHTS];
uniform DirLight dirLight;
uniform int numSpotLights;
uniform int numPointLights;
uniform bool useDirLight;

const vec3 globalAmbient = vec3(0.03, 0.03, 0.05); 

vec3 getNormalFromMap(vec2 uv, float strength) {
    vec3 N = normalize(Normal);
    vec3 dx = dFdx(FragPos), dy = dFdy(FragPos);
    vec2 tx = dFdx(TexCoord), ty = dFdy(TexCoord);
    float handedness = tx.x * ty.y - tx.y * ty.x;
    vec3 T = (dx * ty.y - dy * tx.y) * sign(handedness);
    T -= N * dot(N, T);
    if (dot(T, T) < 1e-12) return N;
    T = normalize(T);
    vec3 B = cross(N, T);
    if (dot(B, (dy * tx.x - dx * ty.x) * sign(handedness)) < 0.0) B = -B;
    vec3 detail = texture(texture_normal, uv).xyz * 2.0 - 1.0;
    return normalize(mat3(T, B, N) * vec3(detail.xy * strength, max(detail.z, 0.01)));
}

vec3 materialLight(vec3 albedo, vec3 reflectance, float metalness, float roughness,
                   vec3 normal, vec3 viewDir, vec3 lightDir) {
    float diffuse = max(dot(normal, lightDir), 0.0);
    vec3 halfway = normalize(viewDir + lightDir);
    float spread = mix(96.0, 5.0, roughness);
    float highlight = pow(max(dot(normal, halfway), 0.0), spread);
    return diffuse * (albedo * (1.0 - metalness) + reflectance * highlight * (1.8 - roughness));
}

float ShadowCalculation(vec4 fragPosLightSpace) {
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;
    if (any(lessThan(projCoords, vec3(0.0))) || any(greaterThan(projCoords, vec3(1.0)))) return 0.0;
    float closestDepth = texture(shadowMap, projCoords.xy).r;
    return projCoords.z - 0.005 > closestDepth ? 1.0 : 0.0;
}

// Integrate a small amount of haze along the visible camera ray inside a fixture cone.
float fixtureHaze(SpotLight light, vec3 ray, float surfaceDistance) {
    const float beamLength = 14.0;
    vec3 center = light.position + light.direction * (beamLength * 0.5);
    vec3 toCenter = center - viewPos;
    float projected = dot(toCenter, ray);
    float rimRadius = beamLength * sqrt(1.0 - light.outerCutoff * light.outerCutoff) / light.outerCutoff;
    float radiusSquared = beamLength * beamLength * 0.25 + rimRadius * rimRadius;
    float spanSquared = radiusSquared - dot(toCenter, toCenter) + projected * projected;
    if (spanSquared <= 0.0) return 0.0;
    float span = sqrt(spanSquared);
    float begin = max(0.0, projected - span);
    float end = min(surfaceDistance, projected + span);
    if (end <= begin) return 0.0;

    const int samples = 12;
    float stepLength = (end - begin) / float(samples);
    float haze = 0.0;
    for (int i = 0; i < samples; ++i) {
        vec3 offset = viewPos + ray * (begin + (float(i) + 0.5) * stepLength) - light.position;
        float axial = dot(offset, light.direction);
        if (axial <= 0.0 || axial >= beamLength) continue;
        float angle = axial / max(length(offset), 0.001);
        float rim = smoothstep(light.outerCutoff, light.cutoff, angle);
        haze += rim * (1.0 - smoothstep(beamLength * 0.55, beamLength, axial));
    }
    return haze * stepLength * 0.024;
}

void main() {
    vec2 uv = TexCoord;
    if (isAnimated) {
        uv += vec2(
            sin(uv.y * 10.0 + time) * 0.01,
            sin(uv.x * 10.0 + time) * 0.01
        );
    }

    vec3 albedo = texture(texture_diffuse, uv).rgb;
    float specAmount = texture(texture_specular, uv).r;
    vec3 emission = texture(texture_emission, uv).rgb;

    vec3 norm = mappedSurface ? getNormalFromMap(uv, rockSurface ? 0.55 : 1.0) : normalize(Normal);
    if (!mappedSurface) specAmount = albedo.r;
    vec3 viewDir = normalize(viewPos - FragPos);
    // Preserve the original fill on un-mapped assets while keeping all texture units separate.
    vec3 lighting = globalAmbient * albedo + max(emission, albedo) * 0.3;
    vec3 haze = vec3(0.0);
    float metalness = 0.0;
    float roughness = 0.55;
    vec3 reflectance = vec3(0.0);
    if (mappedSurface) {
        albedo = pow(albedo, vec3(2.2));
        metalness = texture(texture_metalness, uv).r;
        roughness = roughnessMapped ? clamp(texture(texture_roughness, uv).r, 0.08, 1.0) : 0.55;
        reflectance = mix(vec3(0.04 * specAmount), albedo, metalness);
        float ao = texture(texture_occlusion, uv).r;
        // Broad reflected fill gives raised metal faces contrast between individual lights.
        vec3 reflection = reflect(-viewDir, norm);
        float upperFill = smoothstep(-0.15, 0.82, reflection.y);
        float broadHighlight = pow(max(dot(reflection, normalize(vec3(-0.5, 1.0, 0.4))), 0.0),
                                   mix(15.0, 3.0, roughness));
        vec3 reflectedFill = vec3(0.065 + 0.28 * upperFill + 0.42 * broadHighlight);
        lighting = (albedo * (1.0 - metalness) * 0.12
                    + reflectedFill * reflectance) * mix(0.25, 1.0, ao) + emission * 0.3;
    }

    if (useDirLight) {
   
        vec3 lightDir = normalize(dirLight.direction);
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 diffuse = diff * dirLight.color;
        vec3 reflectDir = reflect(-lightDir, norm); 
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
        vec3 specular = spec * specAmount * dirLight.color;

        vec4 fragPosLightSpace = lightSpaceMatrix * vec4(FragPos, 1.0);
        float shadow = ShadowCalculation(fragPosLightSpace);
        if (mappedSurface) {
            lighting += (1.0 - shadow) * dirLight.color * 0.7
                      * materialLight(albedo, reflectance, metalness, roughness, norm, viewDir, lightDir);
        } else {
            lighting += (1.0 - shadow) * (diffuse + specular) * albedo * 0.7;
        }
    }

    for (int i = 0; i < numSpotLights && i < MAX_SPOT_LIGHTS; ++i) {
        SpotLight light = spotLights[i];
        vec3 lightDir = normalize(light.position - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        vec3 reflectDir = reflect(-lightDir, norm);
        float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
        float dist = length(light.position - FragPos);
        float att = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);
        float theta = dot(lightDir, normalize(-light.direction));
        bool fixture = i >= firstFixtureLight;
        float intensity = fixture ? smoothstep(light.outerCutoff, light.cutoff, theta)
            : clamp((theta - light.outerCutoff) / (light.cutoff - light.outerCutoff), 0.0, 1.0);
        vec3 response = mappedSurface
            ? materialLight(albedo, reflectance, metalness, roughness, norm, viewDir, lightDir)
            : (diff + spec * specAmount) * albedo;
        lighting += response * light.color * att * intensity * (fixture ? 0.55 : 0.4);
        if (fixture) {
            haze += light.color * fixtureHaze(light, -viewDir, length(FragPos - viewPos));
        } 
    }

    for (int i = 0; i < numPointLights && i < MAX_POINT_LIGHTS; ++i) {
        PointLight light = pointLights[i];
        vec3 lightDir = normalize(light.position - FragPos);
        float diff = max(dot(norm, lightDir), 0.0);
        float dist = length(light.position - FragPos);
        float att = 1.0 / (light.constant + light.linear * dist + light.quadratic * dist * dist);
        lighting += diff * light.color * att * 0.1 * albedo * (1.0 - metalness);
    }

    if (mappedSurface) lighting = pow(max(lighting, vec3(0.0)), vec3(1.0 / 2.2));
    lighting = clamp(lighting + haze, vec3(0.0), vec3(1.0));

    FragColor = vec4(lighting, 1.0);
}
