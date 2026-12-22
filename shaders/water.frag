#version 410 core

in vec3 fPosWorld;
in vec3 fNormal;
in vec2 fTexCoords;
in vec4 fragPosLightSpace;

out vec4 fColor;

uniform vec3 cameraPos;
uniform float time;

uniform vec3 lightDir;
uniform vec3 lightColor;
uniform int dirLightEnabled;

uniform vec3 pointLightPos;
uniform vec3 pointLightColor;
uniform int pointLightEnabled;

uniform vec3 spotLightPos;
uniform vec3 spotLightDir;
uniform vec3 spotLightColor;
uniform int spotLightEnabled;

uniform int fogEnabled;
uniform vec3 fogColor;

uniform sampler2D shadowMap;

float computeShadow() {
    vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    normalizedCoords = normalizedCoords * 0.5 + 0.5;

    if (normalizedCoords.z > 1.0)
        return 0.0;

    float currentDepth = normalizedCoords.z;
    float bias = 0.002;

    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, normalizedCoords.xy + vec2(x, y) * texelSize).r;
            shadow += currentDepth - bias > pcfDepth ? 1.0 : 0.0;
        }
    }
    return shadow / 9.0;
}

void main() {
    vec3 N = normalize(fNormal);
    vec3 V = normalize(cameraPos - fPosWorld);

    float edgeDist = abs(fTexCoords.x - 0.5) * 2.0;
    float shoreFactor = smoothstep(0.75, 1.0, edgeDist);

    vec3 deepWater = vec3(0.05, 0.27, 0.34);
    vec3 shallowWater = vec3(0.14, 0.44, 0.47);
    vec3 baseWater = mix(deepWater, shallowWater, shoreFactor);

    float foam = smoothstep(0.85, 0.97, edgeDist + sin(fTexCoords.y * 85.0 + time * 3.0) * 0.04);
    baseWater = mix(baseWater, vec3(0.75, 0.88, 0.90), foam * 0.50);

    vec3 totalLight = vec3(0.0);

    if (dirLightEnabled == 1) {
        float shadow = computeShadow();
        vec3 L = normalize(lightDir);
        float diff = max(dot(N, L), 0.0);
        vec3 H = normalize(L + V);
        float spec = pow(max(dot(N, H), 0.0), 96.0);

        vec3 ambient = 0.35 * lightColor;
        vec3 diffuseAndSpec = (1.0 - shadow * 0.72) * (diff * 0.65 * lightColor + spec * 0.85 * lightColor);
        totalLight += ambient + diffuseAndSpec;
    } else {
        totalLight += vec3(0.04, 0.06, 0.11);
    }

    if (pointLightEnabled == 1) {
        vec3 L = normalize(pointLightPos - fPosWorld);
        float dist = length(pointLightPos - fPosWorld);
        float att = 1.0 / (1.0 + 0.07 * dist + 0.017 * dist * dist);
        float diff = max(dot(N, L), 0.0);
        vec3 H = normalize(L + V);
        float spec = pow(max(dot(N, H), 0.0), 64.0);
        totalLight += (diff * 0.7 + spec * 0.9) * pointLightColor * att;
    }

    if (spotLightEnabled == 1) {
        vec3 L = normalize(spotLightPos - fPosWorld);
        float theta = dot(L, normalize(-spotLightDir));
        float epsilon = cos(radians(12.5)) - cos(radians(20.0));
        float intensity = clamp((theta - cos(radians(20.0))) / epsilon, 0.0, 1.0);
        float dist = length(spotLightPos - fPosWorld);
        float att = 1.0 / (1.0 + 0.045 * dist + 0.0075 * dist * dist);
        float diff = max(dot(N, L), 0.0);
        totalLight += diff * spotLightColor * att * intensity;
    }

    float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.0);
    vec3 skyReflect = (dirLightEnabled == 1) ? vec3(0.55, 0.78, 0.88) : vec3(0.05, 0.08, 0.15);

    vec3 color = mix(baseWater * totalLight, skyReflect, fresnel * 0.45);
    // Opacitate ridicata (0.98 pe centru, 0.70 la mal) ca sa nu se mai vada frunzele de pe textura solului dedesubt
    float alpha = mix(0.98, 0.70, shoreFactor);

    if (fogEnabled == 1) {
        float dist = length(cameraPos - fPosWorld);
        float fogFactor = clamp(exp(-pow(dist * 0.022, 2.0)), 0.0, 1.0);
        color = mix(fogColor, color, fogFactor);
    }

    fColor = vec4(color, alpha);
}