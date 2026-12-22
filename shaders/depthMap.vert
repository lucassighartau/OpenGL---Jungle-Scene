#version 410 core

layout(location = 0) in vec3 vPosition;

uniform mat4 lightSpaceTrMatrix;
uniform mat4 model;
uniform float time;
uniform int isTree;

void main()
{
    vec3 pos = vPosition;

    if (isTree == 1) {
        float heightFactor = max(0.0f, pos.y - 1.2f);
        float sway = heightFactor * 0.045f;
        vec4 worldBase = model * vec4(0.0f, 0.0f, 0.0f, 1.0f);
        float phase = worldBase.x * 0.5f + worldBase.z * 0.5f;

        pos.x += sin(time * 2.0f + phase + pos.y * 0.3f) * sway;
        pos.z += cos(time * 1.6f + phase + pos.x * 0.3f) * sway * 0.7f;
    }

    gl_Position = lightSpaceTrMatrix * model * vec4(pos, 1.0f);
}