#version 410 core

in vec3 TexCoords;
out vec4 fColor;

uniform samplerCube skybox;
uniform int dirLightEnabled;
uniform int fogEnabled;
uniform vec3 fogColor;
uniform float time;

float hash(vec3 p) {
    p = fract(p * 0.3183099f + 0.1f);
    p *= 17.0f;
    return fract(p.x * p.y * p.z * (p.x + p.y + p.z));
}

float noise(vec3 x) {
    vec3 i = floor(x);
    vec3 f = fract(x);
    f = f * f * (3.0f - 2.0f * f);
    return mix(mix(mix(hash(i + vec3(0,0,0)), hash(i + vec3(1,0,0)), f.x),
                   mix(hash(i + vec3(0,1,0)), hash(i + vec3(1,1,0)), f.x), f.y),
               mix(mix(hash(i + vec3(0,0,1)), hash(i + vec3(1,0,1)), f.x),
                   mix(hash(i + vec3(0,1,1)), hash(i + vec3(1,1,1)), f.x), f.y), f.z);
}

void main()
{
    vec3 dir = normalize(TexCoords);
    vec3 baseCube = texture(skybox, dir).rgb;
    float h = clamp(dir.y, 0.0f, 1.0f);

    vec3 skyColor;
    if (dirLightEnabled == 1) {
        // Cer tropical cu nori pufosi in miscare
        vec3 zenith = vec3(0.18f, 0.52f, 0.88f);
        vec3 horizon = vec3(0.65f, 0.84f, 0.94f);
        skyColor = mix(horizon, zenith, pow(h, 0.65f)) * 0.85f + baseCube * 0.15f;

        if (dir.y > 0.02f) {
            vec3 cloudCoord = dir / (dir.y + 0.18f) * 2.2f + vec3(time * 0.025f, 0.0f, time * 0.015f);
            float n = noise(cloudCoord) * 0.6f + noise(cloudCoord * 2.3f) * 0.3f + noise(cloudCoord * 5.0f) * 0.1f;
            float cloudMask = smoothstep(0.56f, 0.78f, n) * smoothstep(0.02f, 0.25f, dir.y);
            skyColor = mix(skyColor, vec3(0.98f, 0.97f, 0.95f), cloudMask * 0.85f);
        }
    } else {
        // Cer instelat de noapte
        vec3 nightZenith = vec3(0.01f, 0.015f, 0.045f);
        vec3 nightHorizon = vec3(0.04f, 0.06f, 0.12f);
        skyColor = mix(nightHorizon, nightZenith, pow(h, 0.6f));

        if (dir.y > 0.05f) {
            float starVal = hash(floor(dir * 260.0f));
            if (starVal > 0.994f) {
                float twinkle = 0.65f + 0.35f * sin(time * 4.0f + starVal * 100.0f);
                skyColor += vec3(0.85f, 0.90f, 1.0f) * twinkle;
            }
        }
    }

    // Topire lina a orizontului in ceata atunci cand ceata este activa
    if (fogEnabled == 1) {
        float horizonFog = 1.0f - smoothstep(-0.02f, 0.24f, dir.y);
        skyColor = mix(skyColor, fogColor, horizonFog);
    }

    fColor = vec4(skyColor, 1.0f);
}