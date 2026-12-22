#version 410 core

layout(location = 0) in vec3 vPosition;
layout(location = 1) in vec3 vNormal;
layout(location = 2) in vec2 vTexCoords;

out vec3 fPosition;
out vec3 fNormal;
out vec2 fTexCoords;
out vec4 fragPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceTrMatrix;

uniform float time;
uniform int isTree;

void main()
{
    vec3 pos = vPosition;

    if (isTree == 1) {
        // Baza trunchiului ramane fixa pe sol; doar coroana si frunzele de sus se leagana in vant
        float heightFactor = max(0.0f, pos.y - 1.2f);
        float sway = heightFactor * 0.045f;
        vec4 worldBase = model * vec4(0.0f, 0.0f, 0.0f, 1.0f);
        float phase = worldBase.x * 0.5f + worldBase.z * 0.5f;

        pos.x += sin(time * 2.0f + phase + pos.y * 0.3f) * sway;
        pos.z += cos(time * 1.6f + phase + pos.x * 0.3f) * sway * 0.7f;
    }

    fPosition = pos;
    fNormal = vNormal;
    fTexCoords = vTexCoords;
    fragPosLightSpace = lightSpaceTrMatrix * model * vec4(pos, 1.0f);

    gl_Position = projection * view * model * vec4(pos, 1.0f);
}