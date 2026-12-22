#version 410 core

layout(location = 0) in vec3 vPosition;

out vec3 fWorldPos;

uniform mat4 view;
uniform mat4 projection;

void main()
{
    fWorldPos = vPosition;
    gl_Position = projection * view * vec4(vPosition, 1.0f);
}