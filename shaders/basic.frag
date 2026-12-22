#version 410 core

in vec3 fPosition;
in vec3 fNormal;
in vec2 fTexCoords;
in vec4 fragPosLightSpace;

out vec4 fColor;

uniform mat4 model;
uniform mat4 view;
uniform mat3 normalMatrix;

// 1. Directional Light (Soarele)
uniform vec3 lightDir;
uniform vec3 lightColor;
uniform int dirLightEnabled;

// 2. Point Light (Torte)
uniform vec3 pointLightPos;
uniform vec3 pointLightColor;
uniform int pointLightEnabled;

// 3. Spot Light (Lanterna)
uniform vec3 spotLightPos;
uniform vec3 spotLightDir;
uniform vec3 spotLightColor;
uniform int spotLightEnabled;

uniform int flatShading;
uniform int fogEnabled;
uniform vec3 fogColor;
uniform float time;

uniform int isEmissive;
uniform vec3 emissiveColor;
uniform int isTorch;

uniform sampler2D diffuseTexture;
uniform sampler2D specularTexture;
uniform sampler2D secondGroundTex;
uniform sampler2D shadowMap;
uniform int isGround;

float ambientStrength = 0.22f;
float specularStrength = 0.45f;

float computeShadow(vec3 normalEye)
{
    vec3 normalizedCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    normalizedCoords = normalizedCoords * 0.5f + 0.5f;

    if (normalizedCoords.z > 1.0f) {
        return 0.0f;
    }

    float currentDepth = normalizedCoords.z;
    vec3 lightDirN = normalize(vec3(view * vec4(lightDir, 0.0f)));
    float bias = max(0.004f * (1.0f - dot(normalEye, lightDirN)), 0.0008f);

    float shadow = 0.0f;
    vec2 texelSize = 1.0f / textureSize(shadowMap, 0);
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, normalizedCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (currentDepth - bias > pcfDepth) ? 1.0f : 0.0f;
        }
    }
    shadow /= 9.0f;

    return shadow;
}

vec3 computeDirLight(vec3 normalEye, vec3 viewDir, vec3 texDiff, vec3 texSpec, float shadow)
{
    vec3 lightDirN = vec3(normalize(view * vec4(lightDir, 0.0f)));

    vec3 ambient = ambientStrength * lightColor;
    float diff = max(dot(normalEye, lightDirN), 0.0f);
    vec3 diffuse = diff * lightColor;

    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0f), 32);
    vec3 specular = specularStrength * specCoeff * lightColor;

    return (ambient + (1.0f - shadow) * diffuse) * texDiff + (1.0f - shadow) * specular * texSpec;
}

vec3 computePointLight(vec3 fPosEye, vec3 normalEye, vec3 viewDir, vec3 texDiff, vec3 texSpec)
{
    vec3 lightPosEye = vec3(view * vec4(pointLightPos, 1.0f));
    vec3 lightDirN = normalize(lightPosEye - fPosEye);
    float dist = length(lightPosEye - fPosEye);

    float attenuation = 1.0f / (1.0f + 0.016f * dist + 0.0012f * (dist * dist));

    vec3 ambient = 0.25f * pointLightColor;
    float diff = max(dot(normalEye, lightDirN), 0.0f);
    vec3 diffuse = diff * pointLightColor * 2.4f;

    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0f), 32);
    vec3 specular = specularStrength * specCoeff * pointLightColor * 1.5f;

    return (ambient + diffuse) * texDiff * attenuation + specular * texSpec * attenuation;
}

vec3 computeSpotLight(vec3 fPosEye, vec3 normalEye, vec3 viewDir, vec3 texDiff, vec3 texSpec)
{
    vec3 lightPosEye = vec3(view * vec4(spotLightPos, 1.0f));
    vec3 spotDirEye = normalize(vec3(view * vec4(spotLightDir, 0.0f)));
    vec3 lightDirN = normalize(lightPosEye - fPosEye);

    float theta = dot(lightDirN, normalize(-spotDirEye));
    float cutOff = cos(radians(18.0f));
    float outerCutOff = cos(radians(28.0f));
    float epsilon = cutOff - outerCutOff;
    float intensity = clamp((theta - outerCutOff) / epsilon, 0.0f, 1.0f);

    float dist = length(lightPosEye - fPosEye);
    float attenuation = 1.0f / (1.0f + 0.012f * dist + 0.0008f * (dist * dist));

    float diff = max(dot(normalEye, lightDirN), 0.0f);
    vec3 diffuse = diff * spotLightColor * 2.5f;

    vec3 reflectDir = reflect(-lightDirN, normalEye);
    float specCoeff = pow(max(dot(viewDir, reflectDir), 0.0f), 32);
    vec3 specular = specularStrength * specCoeff * spotLightColor * 1.5f;

    return (diffuse * texDiff + specular * texSpec) * attenuation * intensity;
}

void main()
{
    vec4 fPosEye = view * model * vec4(fPosition, 1.0f);

    if (isEmissive == 1) {
        vec3 glow = emissiveColor;
        if (fogEnabled == 1) {
            float fogFactor = clamp(exp(-pow(length(fPosEye.xyz) * 0.024f, 2.0f)), 0.0f, 1.0f);
            glow = mix(fogColor, glow, fogFactor);
        }
        fColor = vec4(glow, 1.0f);
        return;
    }

    vec4 texSample = texture(diffuseTexture, fTexCoords);

    if (isTorch == 1) {
        // 1. Flacara propriu-zisa (portocaliu/galben aprins) - randata stralucitor
        bool isFire = (texSample.a > 0.25f) &&
                      (texSample.r > 0.22f) &&
                      (texSample.r > texSample.b * 1.85f) &&
                      (texSample.r >= texSample.g * 1.02f);

        if (isFire) {
            float flicker = 1.45f + (time > 0.0f ? 0.30f * sin(time * 15.0f + fPosition.x * 10.0f) : 0.0f);
            vec3 fireCol = min(texSample.rgb * flicker, 1.0f);
            if (fogEnabled == 1) {
                float fogFactor = clamp(exp(-pow(length(fPosEye.xyz) * 0.024f, 2.0f)), 0.0f, 1.0f);
                fireCol = mix(fogColor, fireCol, fogFactor);
            }
            fColor = vec4(fireCol, 1.0f);
            return;
        }

        // 2. Stergem chenarul verde-gri oriunde pe torta (metalul este gri neutru, nu are g > r + 0.01)
        bool isGreenishBg = (texSample.g > texSample.r + 0.01f);
        if (texSample.a < 0.95f || isGreenishBg) {
            discard;
        }

        // 3. Stergem negrul din jurul flacarii incepand de la baza cupei (fPosition.y > 22.0)
       if (fPosition.y > 38.0f && texSample.r < 0.025f && texSample.g < 0.025f && texSample.b < 0.025f) {
                   discard;
               }
    }

    vec3 normalEye;
    if (flatShading == 1) {
        normalEye = normalize(cross(dFdx(fPosEye.xyz), dFdy(fPosEye.xyz)));
    } else {
        normalEye = normalize(normalMatrix * fNormal);
    }

    vec3 viewDir = normalize(-fPosEye.xyz);

    vec3 texDiff = texSample.rgb;
    if (length(texDiff) < 0.001f) {
        texDiff = vec3(0.35f, 0.52f, 0.28f);
    }

    if (isGround == 1) {
        vec3 worldPos = vec3(model * vec4(fPosition, 1.0f));
        float distFromCenter = length(worldPos.xz - vec2(0.0f, -12.0f));
        float blendFactor = smoothstep(10.0f, 22.0f, distFromCenter);
        vec3 centerDirt = texture(secondGroundTex, fTexCoords * 2.0f).rgb;
        texDiff = mix(centerDirt, texDiff, blendFactor);
    }

    vec3 texSpec = texture(specularTexture, fTexCoords).rgb;

    vec3 result = 0.015f * texDiff;

    if (dirLightEnabled == 1) {
        float shadow = computeShadow(normalEye);
        result += computeDirLight(normalEye, viewDir, texDiff, texSpec, shadow);
    }
    if (pointLightEnabled == 1) {
        result += computePointLight(fPosEye.xyz, normalEye, viewDir, texDiff, texSpec);
    }
    if (spotLightEnabled == 1) {
        result += computeSpotLight(fPosEye.xyz, normalEye, viewDir, texDiff, texSpec);
    }

    vec3 finalColor = min(result, 1.0f);

    if (fogEnabled == 1) {
        float fogDensity = 0.024f;
        float fragmentDistance = length(fPosEye.xyz);
        float fogFactor = exp(-pow(fragmentDistance * fogDensity, 2.0f));
        fogFactor = clamp(fogFactor, 0.0f, 1.0f);
        finalColor = mix(fogColor, finalColor, fogFactor);
    }

    fColor = vec4(finalColor, 1.0f);
}