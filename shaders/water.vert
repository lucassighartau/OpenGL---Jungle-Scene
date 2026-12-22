#version 410 core

layout(location = 0) in vec3 vPosition;

out vec3 fPosWorld;
out vec3 fNormal;
out vec2 fTexCoords;
out vec4 fragPosLightSpace;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat4 lightSpaceTrMatrix;
uniform float time;

void main() {
    vec3 pos = vPosition;

    // Serpuire organica a raului
    pos.x += sin(pos.z * 7.5) * 0.14;

    // Valuri usoare pe suprafata apei
    float wave1 = sin(pos.z * 28.0 + time * 2.6) * 0.015;
    float wave2 = cos(pos.x * 16.0 + pos.z * 18.0 - time * 2.1) * 0.010;
    pos.y += wave1 + wave2;

    float dWaveX = -16.0 * sin(pos.x * 16.0 + pos.z * 18.0 - time * 2.1) * 0.010;
    float dWaveZ = 28.0 * cos(pos.z * 28.0 + time * 2.6) * 0.015 - 18.0 * sin(pos.x * 16.0 + pos.z * 18.0 - time * 2.1) * 0.010;
    vec3 localNormal = normalize(vec3(-dWaveX, 1.0, -dWaveZ));

    vec4 worldPos = model * vec4(pos, 1.0);
    fPosWorld = worldPos.xyz;
    fNormal = normalize(mat3(transpose(inverse(model))) * localNormal);
    fTexCoords = vec2(vPosition.x + 0.5, vPosition.z + 0.5);
    fragPosLightSpace = lightSpaceTrMatrix * worldPos;

    gl_Position = projection * view * worldPos;
}