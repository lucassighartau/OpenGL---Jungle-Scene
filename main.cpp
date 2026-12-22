#if defined (__APPLE__)
    #define GLFW_INCLUDE_GLCOREARB
    #define GL_SILENCE_DEPRECATION
#else
    #include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"
#include "stb_image.h"

#include <iostream>
#include <vector>
#include <cmath>
#include <cstdlib>

gps::Window myWindow;

glm::mat4 model;
glm::mat4 view;
glm::mat4 projection;
glm::mat3 normalMatrix;

glm::vec3 lightDir;
glm::vec3 lightColor;
float lightAngle = 25.0f;
bool dirLightEnabled = true;

glm::vec3 pointLightPos = glm::vec3(0.0f, 4.2f, -4.5f);
glm::vec3 pointLightColor = glm::vec3(1.0f, 0.55f, 0.15f);
bool pointLightEnabled = false;

glm::vec3 spotLightColor = glm::vec3(0.95f, 0.98f, 1.0f);
bool spotLightEnabled = false;

bool flatShading = false;

bool fogEnabled = false;
bool rainEnabled = false;

const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;
GLuint shadowMapFBO;
GLuint depthMapTexture;

GLuint skyboxVAO = 0, skyboxVBO = 0;
GLuint cubemapTexture = 0;

GLuint waterVAO = 0, waterVBO = 0;
int waterVertexCount = 0;

const int RAIN_COUNT = 1500;
struct RainDrop {
    float x, y, z;
    float speed;
};
std::vector<RainDrop> rainDrops;
std::vector<float> rainVertices;
GLuint rainVAO = 0, rainVBO = 0;

struct Collider {
    float x;
    float z;
    float radius;
};
std::vector<Collider> sceneColliders;

const float STATUE_Z[3] = { 8.5f, 3.8f, -7.8f };

float getRiverCenterX(float z) {
    float rad = glm::radians(6.0f);
    float zLocal = z / (96.0f * cos(rad));
    float xLocal = sin(zLocal * 7.5f) * 0.14f;
    return -13.5f + (xLocal * 4.2f) * cos(rad) + (zLocal * 96.0f) * sin(rad);
}

void pushOutOfRiver(float& x, float& z, float margin) {
    float centerX = getRiverCenterX(z);
    float minClearance = 2.1f + margin;
    float dist = x - centerX;
    if (fabs(dist) < minClearance) {
        float dir = (dist >= 0.0f) ? 1.0f : -1.0f;
        x = centerX + dir * minClearance;
    }
}

bool isBlockingEntrance(float x, float z) {
    return (z > 2.0f && fabs(x) < 10.5f);
}

GLint modelLoc;
GLint viewLoc;
GLint projectionLoc;
GLint normalMatrixLoc;
GLint lightDirLoc;
GLint lightColorLoc;
GLint dirLightEnabledLoc;
GLint pointLightPosLoc;
GLint pointLightColorLoc;
GLint pointLightEnabledLoc;
GLint spotLightPosLoc;
GLint spotLightDirLoc;
GLint spotLightColorLoc;
GLint spotLightEnabledLoc;
GLint flatShadingLoc;
GLint fogEnabledLoc;
GLint fogColorLoc;
GLint isEmissiveLoc;
GLint emissiveColorLoc;
GLint isTorchLoc;
GLint secondGroundTexLoc;
GLint isGroundLoc;
GLint shadowMapLoc;
GLint lightSpaceTrMatrixLoc;

GLuint dirtTexture;

gps::Camera myCamera(
    glm::vec3(0.0f, 3.8f, 23.5f),
    glm::vec3(0.0f, 2.2f, -10.0f),
    glm::vec3(0.0f, 1.0f, 0.0f));

GLfloat cameraSpeed = 0.5f;

GLboolean pressedKeys[1024];

bool firstMouse = true;
float lastX = 512.0f;
float lastY = 384.0f;
float yaw = -90.0f;
float pitch = -3.0f;
float fov = 58.0f;

glm::vec3 sceneTranslation = glm::vec3(0.0f);
float sceneRotationY = 0.0f;
float sceneScale = 1.0f;

bool presentationTour = false;
float tourAngle = 0.0f;

bool objectAnimationEnabled = false;

gps::Model3D ground;
gps::Model3D temple;
gps::Model3D faceStatue;
gps::Model3D tree;
gps::Model3D noLeafTree;
gps::Model3D jungleVine;
gps::Model3D torchModel;

gps::Shader myBasicShader;
gps::Shader depthMapShader;
gps::Shader rainShader;
gps::Shader skyboxShader;
gps::Shader waterShader;

GLenum glCheckError_(const char *file, int line)
{
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR) {
		std::string error;
		switch (errorCode) {
            case GL_INVALID_ENUM: error = "INVALID_ENUM"; break;
            case GL_INVALID_VALUE: error = "INVALID_VALUE"; break;
            case GL_INVALID_OPERATION: error = "INVALID_OPERATION"; break;
            case GL_OUT_OF_MEMORY: error = "OUT_OF_MEMORY"; break;
            case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
        }
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

GLuint loadTexture(const char* path) {
    GLuint textureID;
    glGenTextures(1, &textureID);

    int width, height, nrChannels;
    unsigned char* data = stbi_load(path, &width, &height, &nrChannels, STBI_rgb_alpha);
    if (data) {
        glBindTexture(GL_TEXTURE_2D, textureID);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB_ALPHA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        stbi_image_free(data);
    } else {
        std::cout << "Eroare la incarcarea texturii: " << path << std::endl;
    }
    return textureID;
}


void initSkybox() {
    float skyboxVertices[] = {
        -1.0f,  1.0f, -1.0f,  -1.0f, -1.0f, -1.0f,   1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,   1.0f,  1.0f, -1.0f,  -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,  -1.0f, -1.0f, -1.0f,  -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,  -1.0f,  1.0f,  1.0f,  -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,   1.0f, -1.0f,  1.0f,   1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,   1.0f,  1.0f, -1.0f,   1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,  -1.0f,  1.0f,  1.0f,   1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,   1.0f, -1.0f,  1.0f,  -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,   1.0f,  1.0f, -1.0f,   1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,  -1.0f,  1.0f,  1.0f,  -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,  -1.0f, -1.0f,  1.0f,   1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,  -1.0f, -1.0f,  1.0f,   1.0f, -1.0f,  1.0f
    };

    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);

    glGenTextures(1, &cubemapTexture);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
    unsigned char facePixel[4] = { 135, 206, 235, 255 };
    for (unsigned int i = 0; i < 6; i++) {
        glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, GL_RGBA, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, facePixel);
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);
}

void initWater() {
    std::vector<float> riverVerts;
    int segments = 150;
    for (int i = 0; i < segments; i++) {
        float z0 = -0.5f + (float)i / segments;
        float z1 = -0.5f + (float)(i + 1) / segments;

        riverVerts.insert(riverVerts.end(), { -0.5f, 0.0f, z0,  -0.5f, 0.0f, z1,   0.5f, 0.0f, z1 });
        riverVerts.insert(riverVerts.end(), {  0.5f, 0.0f, z1,   0.5f, 0.0f, z0,  -0.5f, 0.0f, z0 });
    }
    waterVertexCount = (int)(riverVerts.size() / 3);

    glGenVertexArrays(1, &waterVAO);
    glGenBuffers(1, &waterVBO);
    glBindVertexArray(waterVAO);
    glBindBuffer(GL_ARRAY_BUFFER, waterVBO);
    glBufferData(GL_ARRAY_BUFFER, riverVerts.size() * sizeof(float), riverVerts.data(), GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);
}

void initColliders() {
    sceneColliders.clear();

    sceneColliders.push_back({ -4.5f, -15.5f, 3.8f });
    sceneColliders.push_back({  4.5f, -15.5f, 3.8f });
    sceneColliders.push_back({  0.0f, -18.5f, 4.2f });

    for (int i = 0; i < 3; i++) {
        sceneColliders.push_back({ -7.5f, STATUE_Z[i], 1.7f });
        sceneColliders.push_back({  7.5f, STATUE_Z[i], 1.7f });
        sceneColliders.push_back({ -5.6f, STATUE_Z[i] + 1.1f, 0.45f });
        sceneColliders.push_back({  5.6f, STATUE_Z[i] + 1.1f, 0.45f });
    }

    int innerTrees = 12;
    for (int i = 0; i < innerTrees; i++) {
        float angle = glm::radians((360.0f / innerTrees) * i);
        float x = cos(angle) * 25.0f + sin(i * 3.1f) * 2.5f;
        float z = sin(angle) * 25.0f - 8.0f + cos(i * 2.7f) * 2.5f;
        if (isBlockingEntrance(x, z)) continue;
        pushOutOfRiver(x, z, 6.5f);
        sceneColliders.push_back({ x, z, 1.3f });
    }

    int outerTrees = 18;
    for (int i = 0; i < outerTrees; i++) {
        float angle = glm::radians((360.0f / outerTrees) * i + 12.0f);
        float x = cos(angle) * 35.0f + cos(i * 1.9f) * 2.0f;
        float z = sin(angle) * 35.0f - 8.0f + sin(i * 2.3f) * 2.0f;
        if (isBlockingEntrance(x, z)) continue;
        pushOutOfRiver(x, z, 6.5f);
        sceneColliders.push_back({ x, z, 1.4f });
    }

    int dryInner = 8;
    for (int i = 0; i < dryInner; i++) {
        float angle = glm::radians((360.0f / dryInner) * i + 22.0f);
        float x = cos(angle) * 21.0f;
        float z = sin(angle) * 21.0f - 8.0f;
        if (isBlockingEntrance(x, z)) continue;
        pushOutOfRiver(x, z, 11.5f);
        sceneColliders.push_back({ x, z, 1.1f });
    }

    int dryOuter = 10;
    for (int i = 0; i < dryOuter; i++) {
        float angle = glm::radians((360.0f / dryOuter) * i + 8.0f);
        float x = cos(angle) * 30.0f;
        float z = sin(angle) * 30.0f - 8.0f;
        if (isBlockingEntrance(x, z)) continue;
        pushOutOfRiver(x, z, 11.5f);
        sceneColliders.push_back({ x, z, 1.2f });
    }
}

void resolveCollisions(glm::vec3& pos) {
    float playerRadius = 0.85f;

    for (const auto& c : sceneColliders) {
        float dx = pos.x - c.x;
        float dz = pos.z - c.z;
        float distSq = dx * dx + dz * dz;
        float minDist = playerRadius + c.radius;
        if (distSq < minDist * minDist && distSq > 0.0001f) {
            float dist = sqrt(distSq);
            float pushOut = (minDist - dist);
            pos.x += (dx / dist) * pushOut;
            pos.z += (dz / dist) * pushOut;
        }
    }

    float centerX = getRiverCenterX(pos.z);
    float halfRiverWidth = 2.1f + playerRadius;
    float distFromRiverCenter = pos.x - centerX;
    if (fabs(distFromRiverCenter) < halfRiverWidth) {
        float pushDir = (distFromRiverCenter >= 0.0f) ? 1.0f : -1.0f;
        pos.x = centerX + pushDir * halfRiverWidth;
    }
}

void initRain() {
    rainDrops.resize(RAIN_COUNT);
    rainVertices.resize(RAIN_COUNT * 6);

    for (int i = 0; i < RAIN_COUNT; i++) {
        rainDrops[i].x = ((rand() % 8000) / 100.0f) - 40.0f;
        rainDrops[i].y = ((rand() % 2500) / 100.0f);
        rainDrops[i].z = ((rand() % 8000) / 100.0f) - 40.0f;
        rainDrops[i].speed = 0.35f + (rand() % 20) / 100.0f;
    }

    glGenVertexArrays(1, &rainVAO);
    glGenBuffers(1, &rainVBO);

    glBindVertexArray(rainVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rainVBO);
    glBufferData(GL_ARRAY_BUFFER, rainVertices.size() * sizeof(float), NULL, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);
}

void updateAndDrawRain() {
    if (!rainEnabled) return;

    for (int i = 0; i < RAIN_COUNT; i++) {
        rainDrops[i].y -= rainDrops[i].speed;
        rainDrops[i].x -= 0.04f;

        if (rainDrops[i].y < 0.0f) {
            rainDrops[i].y = 22.0f + (rand() % 500) / 100.0f;
            rainDrops[i].x = myCamera.cameraPosition.x + (((rand() % 6000) / 100.0f) - 30.0f);
            rainDrops[i].z = myCamera.cameraPosition.z + (((rand() % 6000) / 100.0f) - 30.0f);
        }

        int idx = i * 6;
        rainVertices[idx + 0] = rainDrops[i].x;
        rainVertices[idx + 1] = rainDrops[i].y;
        rainVertices[idx + 2] = rainDrops[i].z;

        rainVertices[idx + 3] = rainDrops[i].x - 0.07f;
        rainVertices[idx + 4] = rainDrops[i].y - 0.45f;
        rainVertices[idx + 5] = rainDrops[i].z;
    }

    rainShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    glUniform1i(glGetUniformLocation(rainShader.shaderProgram, "dirLightEnabled"), dirLightEnabled ? 1 : 0);

    glm::mat4 sceneTransform = glm::translate(glm::mat4(1.0f), sceneTranslation);
    sceneTransform = glm::rotate(sceneTransform, glm::radians(sceneRotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    sceneTransform = glm::scale(sceneTransform, glm::vec3(sceneScale));
    glm::vec3 transformedTorchPos = glm::vec3(sceneTransform * glm::vec4(pointLightPos, 1.0f));

    glUniform3fv(glGetUniformLocation(rainShader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(transformedTorchPos));
    glUniform1i(glGetUniformLocation(rainShader.shaderProgram, "pointLightEnabled"), pointLightEnabled ? 1 : 0);

    glm::vec3 camForward = -glm::vec3(view[0][2], view[1][2], view[2][2]);
    glUniform3fv(glGetUniformLocation(rainShader.shaderProgram, "spotLightPos"), 1, glm::value_ptr(myCamera.cameraPosition));
    glUniform3fv(glGetUniformLocation(rainShader.shaderProgram, "spotLightDir"), 1, glm::value_ptr(camForward));
    glUniform1i(glGetUniformLocation(rainShader.shaderProgram, "spotLightEnabled"), spotLightEnabled ? 1 : 0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindVertexArray(rainVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rainVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, rainVertices.size() * sizeof(float), rainVertices.data());
    glDrawArrays(GL_LINES, 0, RAIN_COUNT * 2);
    glBindVertexArray(0);

    glDisable(GL_BLEND);
}

void updateProjection() {
    int width, height;
    glfwGetFramebufferSize(myWindow.getWindow(), &width, &height);
    if (height == 0) height = 1;

    projection = glm::perspective(glm::radians(fov),
                               (float)width / (float)height,
                               0.1f, 500.0f);
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));
}

void resetSceneAndCamera() {
    sceneTranslation = glm::vec3(0.0f);
    sceneRotationY = 0.0f;
    sceneScale = 1.0f;
    presentationTour = false;
    objectAnimationEnabled = false;
    fogEnabled = false;
    rainEnabled = false;
    fov = 58.0f;
    yaw = -90.0f;
    pitch = -3.0f;
    lightAngle = 25.0f;
    firstMouse = true;
    dirLightEnabled = true;
    pointLightEnabled = false;
    spotLightEnabled = false;
    flatShading = false;
    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

    myCamera.cameraPosition = glm::vec3(0.0f, 3.8f, 23.5f);
    myCamera.rotate(pitch, yaw);

    view = myCamera.getViewMatrix();
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    updateProjection();
}

void windowResizeCallback(GLFWwindow* window, int width, int height) {
	if (height == 0) height = 1;
	glfwGetFramebufferSize(window, &width, &height);
	glViewport(0, 0, width, height);
    updateProjection();
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, GL_TRUE);
    }

    if (key == GLFW_KEY_P && action == GLFW_PRESS) {
        presentationTour = !presentationTour;
        if (presentationTour) {
            tourAngle = atan2(myCamera.cameraPosition.z + 10.0f, myCamera.cameraPosition.x);
        }
    }

    if (key == GLFW_KEY_T && action == GLFW_PRESS) {
        objectAnimationEnabled = !objectAnimationEnabled;
    }

    if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        fogEnabled = !fogEnabled;
    }
    if (key == GLFW_KEY_B && action == GLFW_PRESS) {
        rainEnabled = !rainEnabled;
    }

    if (key == GLFW_KEY_R && action == GLFW_PRESS) {
        resetSceneAndCamera();
    }

    if (key == GLFW_KEY_1 && action == GLFW_PRESS) {
        dirLightEnabled = !dirLightEnabled;
    }
    if (key == GLFW_KEY_2 && action == GLFW_PRESS) {
        pointLightEnabled = !pointLightEnabled;
    }
    if (key == GLFW_KEY_3 && action == GLFW_PRESS) {
        spotLightEnabled = !spotLightEnabled;
    }

    if (key == GLFW_KEY_Z && action == GLFW_PRESS) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        flatShading = false;
    }
    if (key == GLFW_KEY_X && action == GLFW_PRESS) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    }
    if (key == GLFW_KEY_C && action == GLFW_PRESS) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
        glPointSize(3.0f);
    }
    if (key == GLFW_KEY_V && action == GLFW_PRESS) {
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        flatShading = !flatShading;
    }

	if (key >= 0 && key < 1024) {
        if (action == GLFW_PRESS) {
            pressedKeys[key] = true;
        } else if (action == GLFW_RELEASE) {
            pressedKeys[key] = false;
        }
    }
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
    if (presentationTour) return;

    if (firstMouse) {
        lastX = (float)xpos;
        lastY = (float)ypos;
        firstMouse = false;
    }

    float xoffset = (float)xpos - lastX;
    float yoffset = lastY - (float)ypos;
    lastX = (float)xpos;
    lastY = (float)ypos;

    float sensitivity = 0.1f;
    xoffset *= sensitivity;
    yoffset *= sensitivity;

    yaw += xoffset;
    pitch += yoffset;

    if (pitch > 89.0f) pitch = 89.0f;
    if (pitch < -89.0f) pitch = -89.0f;

    myCamera.rotate(pitch, yaw);
    view = myCamera.getViewMatrix();
    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
}

void scrollCallback(GLFWwindow* window, double xoffset, double yoffset) {
    fov -= (float)yoffset * 3.0f;
    if (fov < 15.0f) fov = 15.0f;
    if (fov > 75.0f) fov = 75.0f;
    updateProjection();
}

void processMovement() {
	bool updated = false;
    bool rotated = false;

    if (pressedKeys[GLFW_KEY_W] || pressedKeys[GLFW_KEY_S] ||
        pressedKeys[GLFW_KEY_A] || pressedKeys[GLFW_KEY_D]) {
        presentationTour = false;
    }

    if (presentationTour) {
        tourAngle += 0.016f;
        float radius = 21.0f;
        glm::vec3 center = glm::vec3(0.0f, 3.0f, -12.0f);
        glm::vec3 camPos = glm::vec3(
            center.x + cos(tourAngle) * radius,
            6.0f + sin(tourAngle * 2.0f) * 1.2f,
            center.z + sin(tourAngle) * radius
        );

        myCamera.cameraPosition = camPos;
        view = glm::lookAt(camPos, center, glm::vec3(0.0f, 1.0f, 0.0f));
        myBasicShader.useShaderProgram();
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
    }

	if (pressedKeys[GLFW_KEY_W]) {
		myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
		updated = true;
	}
	if (pressedKeys[GLFW_KEY_S]) {
		myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
		updated = true;
	}
	if (pressedKeys[GLFW_KEY_A]) {
		myCamera.move(gps::MOVE_LEFT, cameraSpeed);
		updated = true;
	}
	if (pressedKeys[GLFW_KEY_D]) {
		myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
		updated = true;
	}

    if (pressedKeys[GLFW_KEY_LEFT]) {
        yaw -= 1.5f;
        rotated = true;
    }
    if (pressedKeys[GLFW_KEY_RIGHT]) {
        yaw += 1.5f;
        rotated = true;
    }
    if (pressedKeys[GLFW_KEY_UP]) {
        pitch += 1.2f;
        if (pitch > 89.0f) pitch = 89.0f;
        rotated = true;
    }
    if (pressedKeys[GLFW_KEY_DOWN]) {
        pitch -= 1.2f;
        if (pitch < -89.0f) pitch = -89.0f;
        rotated = true;
    }

    if (pressedKeys[GLFW_KEY_Q] || pressedKeys[GLFW_KEY_EQUAL] || pressedKeys[GLFW_KEY_KP_ADD]) {
        fov -= 0.6f;
        if (fov < 15.0f) fov = 15.0f;
        updateProjection();
    }
    if (pressedKeys[GLFW_KEY_E] || pressedKeys[GLFW_KEY_MINUS] || pressedKeys[GLFW_KEY_KP_SUBTRACT]) {
        fov += 0.6f;
        if (fov > 75.0f) fov = 75.0f;
        updateProjection();
    }

    if (pressedKeys[GLFW_KEY_J]) {
        sceneRotationY -= 0.8f;
    }
    if (pressedKeys[GLFW_KEY_L]) {
        sceneRotationY += 0.8f;
    }

    if (pressedKeys[GLFW_KEY_I]) {
        sceneTranslation.z += 0.25f;
    }
    if (pressedKeys[GLFW_KEY_K]) {
        sceneTranslation.z -= 0.25f;
    }
    if (pressedKeys[GLFW_KEY_U]) {
        sceneTranslation.x -= 0.25f;
    }
    if (pressedKeys[GLFW_KEY_O]) {
        sceneTranslation.x += 0.25f;
    }

    if (pressedKeys[GLFW_KEY_N]) {
        sceneScale -= 0.01f;
        if (sceneScale < 0.3f) sceneScale = 0.3f;
    }
    if (pressedKeys[GLFW_KEY_M]) {
        sceneScale += 0.01f;
        if (sceneScale > 2.5f) sceneScale = 2.5f;
    }

    if (pressedKeys[GLFW_KEY_LEFT_BRACKET]) {
        lightAngle -= 0.8f;
    }
    if (pressedKeys[GLFW_KEY_RIGHT_BRACKET]) {
        lightAngle += 0.8f;
    }

    if (rotated) {
        myCamera.rotate(pitch, yaw);
        updated = true;
    }

	if (updated && !presentationTour) {
        myCamera.cameraPosition.y = 3.0f;

        resolveCollisions(myCamera.cameraPosition);

        if (myCamera.cameraPosition.x > 38.0f) myCamera.cameraPosition.x = 38.0f;
        if (myCamera.cameraPosition.x < -38.0f) myCamera.cameraPosition.x = -38.0f;
        if (myCamera.cameraPosition.z > 38.0f) myCamera.cameraPosition.z = 38.0f;
        if (myCamera.cameraPosition.z < -38.0f) myCamera.cameraPosition.z = -38.0f;

		view = myCamera.getViewMatrix();
		myBasicShader.useShaderProgram();
		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));
	}
}

void initOpenGLWindow() {
    myWindow.Create(1920, 1080, "Jungle Arena - OpenGL");
    glfwMaximizeWindow(myWindow.getWindow());
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);
}

void setWindowCallbacks() {
	glfwSetWindowSizeCallback(myWindow.getWindow(), windowResizeCallback);
    glfwSetKeyCallback(myWindow.getWindow(), keyboardCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
    glfwSetScrollCallback(myWindow.getWindow(), scrollCallback);
}

void initOpenGLState() {
	glClearColor(0.55f, 0.65f, 0.60f, 1.0f);
	glViewport(0, 0, myWindow.getWindowDimensions().width, myWindow.getWindowDimensions().height);
    glEnable(GL_FRAMEBUFFER_SRGB);
	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
}

void initFBO() {
    glGenFramebuffers(1, &shadowMapFBO);

    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

glm::mat4 computeLightSpaceTrMatrix() {
    glm::vec3 currentLightDir = glm::normalize(glm::vec3(
        sin(glm::radians(lightAngle)),
        1.15f,
        cos(glm::radians(lightAngle))
    ));

    glm::vec3 target = glm::vec3(0.0f, 0.0f, -10.0f);
    glm::vec3 lightPos = target + currentLightDir * 45.0f;

    glm::mat4 lightView = glm::lookAt(lightPos, target, glm::vec3(0.0f, 1.0f, 0.0f));
    const GLfloat near_plane = 1.0f, far_plane = 120.0f;
    glm::mat4 lightProjection = glm::ortho(-42.0f, 42.0f, -42.0f, 42.0f, near_plane, far_plane);

    return lightProjection * lightView;
}

void initModels() {
    std::cout << "Se incarca modelele..." << std::endl;
    ground.LoadModel("models/ground/ground.obj");
    temple.LoadModel("models/temple/temple.obj");
    faceStatue.LoadModel("models/faceStatue/faceStatue.obj");
    tree.LoadModel("models/tree/tree.obj");
    noLeafTree.LoadModel("models/noLeafTree/noLeafTree.obj");
    jungleVine.LoadModel("models/jungle_vine/jungle_vine.obj");
    torchModel.LoadModel("models/torch/torch.obj");
    dirtTexture = loadTexture("models/ground/dirt.jpg");
    std::cout << "Modelele au fost incarcate!" << std::endl;
}

void initShaders() {
	myBasicShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
    depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag");
    rainShader.loadShader("shaders/rain.vert", "shaders/rain.frag");
    skyboxShader.loadShader("shaders/skybox.vert", "shaders/skybox.frag");
    waterShader.loadShader("shaders/water.vert", "shaders/water.frag");
}

void initUniforms() {
	myBasicShader.useShaderProgram();

	modelLoc = glGetUniformLocation(myBasicShader.shaderProgram, "model");

    myCamera.rotate(pitch, yaw);
	view = myCamera.getViewMatrix();
	viewLoc = glGetUniformLocation(myBasicShader.shaderProgram, "view");
    glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

	normalMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "normalMatrix");

	projection = glm::perspective(glm::radians(fov),
                               (float)myWindow.getWindowDimensions().width / (float)myWindow.getWindowDimensions().height,
                               0.1f, 500.0f);
	projectionLoc = glGetUniformLocation(myBasicShader.shaderProgram, "projection");
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	lightDir = glm::vec3(0.4f, 1.0f, 0.6f);
	lightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightDir");
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

	lightColor = glm::vec3(1.0f, 0.98f, 0.92f);
	lightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightColor");
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

    dirLightEnabledLoc = glGetUniformLocation(myBasicShader.shaderProgram, "dirLightEnabled");

    pointLightPosLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightPos");
    pointLightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightColor");
    pointLightEnabledLoc = glGetUniformLocation(myBasicShader.shaderProgram, "pointLightEnabled");

    spotLightPosLoc = glGetUniformLocation(myBasicShader.shaderProgram, "spotLightPos");
    spotLightDirLoc = glGetUniformLocation(myBasicShader.shaderProgram, "spotLightDir");
    spotLightColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "spotLightColor");
    spotLightEnabledLoc = glGetUniformLocation(myBasicShader.shaderProgram, "spotLightEnabled");

    flatShadingLoc = glGetUniformLocation(myBasicShader.shaderProgram, "flatShading");
    fogEnabledLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fogEnabled");
    fogColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "fogColor");

    isEmissiveLoc = glGetUniformLocation(myBasicShader.shaderProgram, "isEmissive");
    emissiveColorLoc = glGetUniformLocation(myBasicShader.shaderProgram, "emissiveColor");
    isTorchLoc = glGetUniformLocation(myBasicShader.shaderProgram, "isTorch");

    secondGroundTexLoc = glGetUniformLocation(myBasicShader.shaderProgram, "secondGroundTex");
    isGroundLoc = glGetUniformLocation(myBasicShader.shaderProgram, "isGround");

    shadowMapLoc = glGetUniformLocation(myBasicShader.shaderProgram, "shadowMap");
    lightSpaceTrMatrixLoc = glGetUniformLocation(myBasicShader.shaderProgram, "lightSpaceTrMatrix");
}

void drawObject(gps::Model3D& obj, gps::Shader& shader, glm::vec3 position, float rotationY, glm::vec3 scale, bool depthPass) {
    shader.useShaderProgram();

    glm::mat4 m = glm::mat4(1.0f);
    m = glm::translate(m, sceneTranslation);
    m = glm::rotate(m, glm::radians(sceneRotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::scale(m, glm::vec3(sceneScale));

    m = glm::translate(m, position);
    m = glm::rotate(m, glm::radians(rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::scale(m, scale);

    glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(m));

    if (!depthPass) {
        glm::mat3 normMat = glm::mat3(glm::inverseTranspose(view * m));
        glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normMat));
    }

    obj.Draw(shader);
}

void drawSceneObjects(gps::Shader& shader, bool depthPass) {
    shader.useShaderProgram();
    float t = objectAnimationEnabled ? (float)glfwGetTime() : 0.0f;
    glUniform1f(glGetUniformLocation(shader.shaderProgram, "time"), t);
    glUniform1i(glGetUniformLocation(shader.shaderProgram, "isTree"), 0);
    if (!depthPass) {
        glUniform1i(isEmissiveLoc, 0);
        glUniform1i(isTorchLoc, 0);
    }

    if (!depthPass) {
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_2D, dirtTexture);
        glUniform1i(secondGroundTexLoc, 2);
        glUniform1i(isGroundLoc, 1);

        for (int x = -5; x <= 5; x++) {
            for (int z = -5; z <= 5; z++) {
                drawObject(ground, shader, glm::vec3(x * 8.0f, 0.0f, z * 8.0f), 0.0f, glm::vec3(8.0f, 1.0f, 8.0f), false);
            }
        }
        glUniform1i(isGroundLoc, 0);
    }

    drawObject(temple, shader, glm::vec3(0.0f, -2.2f, -15.0f), 0.0f, glm::vec3(22.0f), depthPass);

    float hoverY = 2.6f + sin(t * 2.5f) * 0.35f;
    float spinAngle = t * 55.0f;
    drawObject(faceStatue, shader, glm::vec3(0.0f, hoverY, -9.5f), spinAngle, glm::vec3(0.22f), depthPass);

    for (int i = 0; i < 3; i++) {
        drawObject(faceStatue, shader, glm::vec3(-7.5f, 0.0f, STATUE_Z[i]),  32.0f, glm::vec3(0.62f), depthPass);
        drawObject(faceStatue, shader, glm::vec3( 7.5f, 0.0f, STATUE_Z[i]), -32.0f, glm::vec3(0.62f), depthPass);
    }

    if (!depthPass) glUniform1i(isTorchLoc, 1);
    for (int i = 0; i < 3; i++) {
        drawObject(torchModel, shader, glm::vec3(-5.6f, 0.0f, STATUE_Z[i] + 1.1f),  45.0f, glm::vec3(0.04f), depthPass);
        drawObject(torchModel, shader, glm::vec3( 5.6f, 0.0f, STATUE_Z[i] + 1.1f), -45.0f, glm::vec3(0.04f), depthPass);
    }
    if (!depthPass) glUniform1i(isTorchLoc, 0);

    glUniform1i(glGetUniformLocation(shader.shaderProgram, "isTree"), 1);

    int innerTrees = 12;
    float innerRadius = 25.0f;
    for (int i = 0; i < innerTrees; i++) {
        float angle = glm::radians((360.0f / innerTrees) * i);
        float x = cos(angle) * innerRadius + sin(i * 3.1f) * 2.5f;
        float z = sin(angle) * innerRadius - 8.0f + cos(i * 2.7f) * 2.5f;
        if (isBlockingEntrance(x, z)) continue;
        pushOutOfRiver(x, z, 6.5f);
        float scaleVar = 0.30f + (i % 4) * 0.04f;
        drawObject(tree, shader, glm::vec3(x, 0.0f, z), (float)(i * 53), glm::vec3(scaleVar), depthPass);
    }

    int outerTrees = 18;
    float outerRadius = 35.0f;
    for (int i = 0; i < outerTrees; i++) {
        float angle = glm::radians((360.0f / outerTrees) * i + 12.0f);
        float x = cos(angle) * outerRadius + cos(i * 1.9f) * 2.0f;
        float z = sin(angle) * outerRadius - 8.0f + sin(i * 2.3f) * 2.0f;
        if (isBlockingEntrance(x, z)) continue;
        pushOutOfRiver(x, z, 6.5f);
        float scaleVar = 0.34f + (i % 3) * 0.05f;
        drawObject(tree, shader, glm::vec3(x, 0.0f, z), (float)(i * 37), glm::vec3(scaleVar), depthPass);
    }

    int dryInner = 8;
    for (int i = 0; i < dryInner; i++) {
        float angle = glm::radians((360.0f / dryInner) * i + 22.0f);
        float x = cos(angle) * 21.0f;
        float z = sin(angle) * 21.0f - 8.0f;
        if (isBlockingEntrance(x, z)) continue;
        pushOutOfRiver(x, z, 11.5f);
        float dryScale = 1.9f + (i % 3) * 0.3f;
        drawObject(noLeafTree, shader, glm::vec3(x, dryScale * 1.25f, z), (float)(i * 71), glm::vec3(dryScale), depthPass);
    }

    int dryOuter = 10;
    for (int i = 0; i < dryOuter; i++) {
        float angle = glm::radians((360.0f / dryOuter) * i + 8.0f);
        float x = cos(angle) * 30.0f;
        float z = sin(angle) * 30.0f - 8.0f;
        if (isBlockingEntrance(x, z)) continue;
        pushOutOfRiver(x, z, 11.5f);
        float dryScale = 2.1f + (i % 3) * 0.35f;
        drawObject(noLeafTree, shader, glm::vec3(x, dryScale * 1.25f, z), (float)(i * 47), glm::vec3(dryScale), depthPass);
    }

    glUniform1i(glGetUniformLocation(shader.shaderProgram, "isTree"), 0);
}

void drawWaterPool(glm::vec3 currentFogColor, glm::vec3 transformedTorchPos, glm::vec3 camForward, glm::mat4 lightSpaceTrMatrix) {
    waterShader.useShaderProgram();

    glm::mat4 m = glm::mat4(1.0f);
    m = glm::translate(m, sceneTranslation);
    m = glm::rotate(m, glm::radians(sceneRotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::scale(m, glm::vec3(sceneScale));

    m = glm::translate(m, glm::vec3(-13.5f, 0.14f, 0.0f));
    m = glm::rotate(m, glm::radians(6.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    m = glm::scale(m, glm::vec3(4.2f, 1.0f, 96.0f));

    glUniformMatrix4fv(glGetUniformLocation(waterShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(m));
    glUniformMatrix4fv(glGetUniformLocation(waterShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(waterShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(glGetUniformLocation(waterShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glUniform1i(glGetUniformLocation(waterShader.shaderProgram, "shadowMap"), 3);

    glUniform3fv(glGetUniformLocation(waterShader.shaderProgram, "cameraPos"), 1, glm::value_ptr(myCamera.cameraPosition));
    glUniform1f(glGetUniformLocation(waterShader.shaderProgram, "time"), objectAnimationEnabled ? (float)glfwGetTime() : 0.0f);

    glUniform3fv(glGetUniformLocation(waterShader.shaderProgram, "lightDir"), 1, glm::value_ptr(lightDir));
    glUniform3fv(glGetUniformLocation(waterShader.shaderProgram, "lightColor"), 1, glm::value_ptr(lightColor));
    glUniform1i(glGetUniformLocation(waterShader.shaderProgram, "dirLightEnabled"), dirLightEnabled ? 1 : 0);

    glUniform3fv(glGetUniformLocation(waterShader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(transformedTorchPos));
    glUniform3fv(glGetUniformLocation(waterShader.shaderProgram, "pointLightColor"), 1, glm::value_ptr(pointLightColor));
    glUniform1i(glGetUniformLocation(waterShader.shaderProgram, "pointLightEnabled"), pointLightEnabled ? 1 : 0);

    glUniform3fv(glGetUniformLocation(waterShader.shaderProgram, "spotLightPos"), 1, glm::value_ptr(myCamera.cameraPosition));
    glUniform3fv(glGetUniformLocation(waterShader.shaderProgram, "spotLightDir"), 1, glm::value_ptr(camForward));
    glUniform3fv(glGetUniformLocation(waterShader.shaderProgram, "spotLightColor"), 1, glm::value_ptr(spotLightColor));
    glUniform1i(glGetUniformLocation(waterShader.shaderProgram, "spotLightEnabled"), spotLightEnabled ? 1 : 0);

    glUniform1i(glGetUniformLocation(waterShader.shaderProgram, "fogEnabled"), fogEnabled ? 1 : 0);
    glUniform3fv(glGetUniformLocation(waterShader.shaderProgram, "fogColor"), 1, glm::value_ptr(currentFogColor));

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glBindVertexArray(waterVAO);
    glDrawArrays(GL_TRIANGLES, 0, waterVertexCount);
    glBindVertexArray(0);

    glDisable(GL_BLEND);
}

void drawSkybox(glm::vec3 currentFogColor) {
    glDepthFunc(GL_LEQUAL);
    skyboxShader.useShaderProgram();

    glm::mat4 skyView = glm::mat4(glm::mat3(view));
    glUniformMatrix4fv(glGetUniformLocation(skyboxShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(skyView));
    glUniformMatrix4fv(glGetUniformLocation(skyboxShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

    glUniform1i(glGetUniformLocation(skyboxShader.shaderProgram, "dirLightEnabled"), dirLightEnabled ? 1 : 0);
    glUniform1i(glGetUniformLocation(skyboxShader.shaderProgram, "fogEnabled"), fogEnabled ? 1 : 0);
    glUniform3fv(glGetUniformLocation(skyboxShader.shaderProgram, "fogColor"), 1, glm::value_ptr(currentFogColor));
    glUniform1f(glGetUniformLocation(skyboxShader.shaderProgram, "time"), 0.0f);

    glBindVertexArray(skyboxVAO);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);

    glDepthFunc(GL_LESS);
}

void renderScene() {
    glm::mat4 lightSpaceTrMatrix = computeLightSpaceTrMatrix();

    depthMapShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));

    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);
    drawSceneObjects(depthMapShader, true);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    glm::vec3 currentFogColor;
    if (dirLightEnabled) {
        currentFogColor = fogEnabled ? glm::vec3(0.55f, 0.65f, 0.60f) : glm::vec3(0.53f, 0.81f, 0.92f);
    } else {
        currentFogColor = glm::vec3(0.03f, 0.04f, 0.09f);
    }
    glClearColor(currentFogColor.r, currentFogColor.g, currentFogColor.b, 1.0f);

    int width, height;
    glfwGetFramebufferSize(myWindow.getWindow(), &width, &height);
    glViewport(0, 0, width, height);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    myBasicShader.useShaderProgram();
    glUniformMatrix4fv(lightSpaceTrMatrixLoc, 1, GL_FALSE, glm::value_ptr(lightSpaceTrMatrix));

    lightDir = glm::normalize(glm::vec3(
        sin(glm::radians(lightAngle)),
        1.15f,
        cos(glm::radians(lightAngle))
    ));
    glUniform3fv(lightDirLoc, 1, glm::value_ptr(lightDir));

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glUniform1i(shadowMapLoc, 3);

    glUniform1i(dirLightEnabledLoc, dirLightEnabled ? 1 : 0);
    glUniform1i(flatShadingLoc, flatShading ? 1 : 0);
    glUniform1i(fogEnabledLoc, fogEnabled ? 1 : 0);
    glUniform3fv(fogColorLoc, 1, glm::value_ptr(currentFogColor));

    float flicker = objectAnimationEnabled ? (0.9f + 0.1f * sin((float)glfwGetTime() * 8.0f)) : 1.0f;
    glm::mat4 sceneTransform = glm::translate(glm::mat4(1.0f), sceneTranslation);
    sceneTransform = glm::rotate(sceneTransform, glm::radians(sceneRotationY), glm::vec3(0.0f, 1.0f, 0.0f));
    sceneTransform = glm::scale(sceneTransform, glm::vec3(sceneScale));
    glm::vec3 transformedTorchPos = glm::vec3(sceneTransform * glm::vec4(pointLightPos, 1.0f));

    glUniform3fv(pointLightPosLoc, 1, glm::value_ptr(transformedTorchPos));
    glUniform3fv(pointLightColorLoc, 1, glm::value_ptr(pointLightColor * flicker));
    glUniform1i(pointLightEnabledLoc, pointLightEnabled ? 1 : 0);

    glm::vec3 camForward = -glm::vec3(view[0][2], view[1][2], view[2][2]);
    glUniform3fv(spotLightPosLoc, 1, glm::value_ptr(myCamera.cameraPosition));
    glUniform3fv(spotLightDirLoc, 1, glm::value_ptr(camForward));
    glUniform3fv(spotLightColorLoc, 1, glm::value_ptr(spotLightColor));
    glUniform1i(spotLightEnabledLoc, spotLightEnabled ? 1 : 0);

    drawSceneObjects(myBasicShader, false);

    drawWaterPool(currentFogColor, transformedTorchPos, camForward, lightSpaceTrMatrix);

    drawSkybox(currentFogColor);

    updateAndDrawRain();
}

void cleanup() {
    glDeleteVertexArrays(1, &skyboxVAO);
    glDeleteBuffers(1, &skyboxVBO);
    glDeleteTextures(1, &cubemapTexture);
    glDeleteVertexArrays(1, &waterVAO);
    glDeleteBuffers(1, &waterVBO);
    glDeleteVertexArrays(1, &rainVAO);
    glDeleteBuffers(1, &rainVBO);
    glDeleteTextures(1, &depthMapTexture);
    glDeleteFramebuffers(1, &shadowMapFBO);
    myWindow.Delete();
}

int main(int argc, const char * argv[]) {
    try {
        initOpenGLWindow();
    } catch (const std::exception& e) {
        std::cerr << e.what() << std::endl;
        return EXIT_FAILURE;
    }

    initOpenGLState();
    initFBO();
    initSkybox();
    initWater();
    initColliders();
    initRain();
	initModels();
	initShaders();
	initUniforms();
    setWindowCallbacks();

	glCheckError();
	while (!glfwWindowShouldClose(myWindow.getWindow())) {
        processMovement();
	    renderScene();

		glfwPollEvents();
		glfwSwapBuffers(myWindow.getWindow());

		glCheckError();
	}

	cleanup();

    return EXIT_SUCCESS;
}