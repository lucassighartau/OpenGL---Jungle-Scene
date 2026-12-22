#version 410 core

in vec3 fWorldPos;
out vec4 fColor;

uniform int dirLightEnabled;

uniform vec3 pointLightPos;
uniform int pointLightEnabled;

uniform vec3 spotLightPos;
uniform vec3 spotLightDir;
uniform int spotLightEnabled;

void main()
{
    vec3 color;
    float alpha;

    if (dirLightEnabled == 1) {
        // Ziua: picaturi argintii-gri vizibile peste cer si jungla
        color = vec3(0.82f, 0.86f, 0.90f);
        alpha = 0.38f;
    } else {
        // Noaptea: abia vizibile in intuneric
        color = vec3(0.14f, 0.17f, 0.24f);
        alpha = 0.16f;
    }

    // Daca picatura trece prin conul lanternei (spotLight), straluceste alb-rece!
    if (spotLightEnabled == 1) {
        vec3 toDrop = fWorldPos - spotLightPos;
        float dist = length(toDrop);
        vec3 dirToDrop = normalize(toDrop);
        float theta = dot(dirToDrop, normalize(spotLightDir));
        float cone = smoothstep(cos(radians(28.0f)), cos(radians(14.0f)), theta);
        float att = 1.0f / (1.0f + 0.04f * dist + 0.005f * dist * dist);
        float spotGlow = cone * att * 1.8f;

        color += vec3(0.75f, 0.85f, 1.0f) * spotGlow;
        alpha += spotGlow * 0.55f;
    }

    // Daca picatura trece pe langa torta templului (pointLight), reflecta lumina portocalie!
    if (pointLightEnabled == 1) {
        float distTorch = length(fWorldPos - pointLightPos);
        float torchAtt = 1.0f / (1.0f + 0.08f * distTorch + 0.02f * distTorch * distTorch);
        color += vec3(1.0f, 0.55f, 0.2f) * torchAtt * 1.4f;
        alpha += torchAtt * 0.45f;
    }

    fColor = vec4(min(color, 1.0f), clamp(alpha, 0.0f, 0.85f));
}