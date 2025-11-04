#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <filesystem>
#include <map>

#include "Shader.h"
#include "Mesh.h"
#include "Camera.h"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

Camera camera(glm::vec3(0.0f, 0.0f, 3.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

float deltaTime = 0.0f;
float lastFrame = 0.0f;

enum class DrawingMode { SOLID, WIREFRAME };
DrawingMode currentDrawingMode = DrawingMode::SOLID;

enum class ShadingMode { BASIC, PHONG, GOURAUD, FLAT };
ShadingMode currentShadingMode = ShadingMode::PHONG;

bool cursor_locked = true;
static bool m_key_pressed_last_frame = false;
static bool escape_key_pressed_last_frame = false;

bool enableBackfaceCulling = true;
enum class FrustumProjectionMode { CAMERA_FOV_DEFAULT_PLANES, CUSTOM_FOV, CUSTOM_NEAR_FAR_PLANES };
FrustumProjectionMode currentFrustumProjectionMode = FrustumProjectionMode::CAMERA_FOV_DEFAULT_PLANES;
float customFOV = 45.0f;
float customNearPlane = 0.1f;
float customFarPlane = 100.0f;
bool enableAdditionalClipPlane = false;
float additionalClipZOffset = 2.0f;

void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void processInput(GLFWwindow *window);

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "My 3D Engine", NULL, NULL);
    if (window == NULL) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    // *** KLJUČNA IZMJENA ZA KURSOR #1: Recite ImGui-u da ne mijenja vidljivost sistemskog kursora ***
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;
    ImGui_ImplGlfw_InitForOpenGL(window, false);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    ImGui::StyleColorsDark();

    glEnable(GL_DEPTH_TEST);
    glEnable(GL_CULL_FACE);
    glCullFace(GL_BACK);
    glFrontFace(GL_CCW);

    Shader basicShader("shaders/basic_shader.vert", "shaders/basic_shader.frag");
    Shader phongShader("shaders/phong_shader.vert", "shaders/phong_shader.frag");
    Shader gouraudShader("shaders/gouraud_shader.vert", "shaders/gouraud_shader.frag");
    Shader flatShader("shaders/flat_shader.vert", "shaders/flat_shader.frag");

    std::map<ShadingMode, Shader*> shaders;
    shaders[ShadingMode::BASIC] = &basicShader;
    shaders[ShadingMode::PHONG] = &phongShader;
    shaders[ShadingMode::GOURAUD] = &gouraudShader;
    shaders[ShadingMode::FLAT] = &flatShader;

    Mesh porscheMesh("assets/models/porsche.obj");

    while (!glfwWindowShouldClose(window)) {
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        processInput(window);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        // *** KLJUČNA IZMJENA ZA KURSOR #2: Logika je sada jednostavnija ***
        if (cursor_locked) {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // Sakrij sistemski kursor
        } else {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL); // Pokaži sistemski kursor
        }
        // Uvijek recite ImGui-u da NE crta svoj kursor. Mi upravljamo sistemskim kursorom.
        ImGui::GetIO().MouseDrawCursor = false;


        ImGui::Begin("Engine Controls");
        ImGui::Text("Shading Model");
        const char* shadingItems[] = { "Basic", "Phong (Per-Pixel)", "Gouraud (Per-Vertex)", "Flat" };
        ImGui::Combo("Shading", reinterpret_cast<int*>(&currentShadingMode), shadingItems, IM_ARRAYSIZE(shadingItems));
        ImGui::Separator();
        ImGui::Text("Drawing Mode:");
        if (ImGui::Button("Solid Faces")) { currentDrawingMode = DrawingMode::SOLID; }
        ImGui::SameLine();
        if (ImGui::Button("Wireframe")) { currentDrawingMode = DrawingMode::WIREFRAME; }
        ImGui::Text("Press 'M' to toggle mode");
        ImGui::Text("Press 'Escape' to toggle mouse/UI");
        ImGui::Text("Click on background to resume camera");
        ImGui::Separator();
        ImGui::Checkbox("Enable Back-face Culling", &enableBackfaceCulling);
        ImGui::Separator();
        ImGui::Text("View Frustum Definition:");
        ImGui::RadioButton("Camera FOV (Default Near/Far)", reinterpret_cast<int*>(&currentFrustumProjectionMode), static_cast<int>(FrustumProjectionMode::CAMERA_FOV_DEFAULT_PLANES));
        ImGui::RadioButton("Custom FOV", reinterpret_cast<int*>(&currentFrustumProjectionMode), static_cast<int>(FrustumProjectionMode::CUSTOM_FOV));
        if (currentFrustumProjectionMode == FrustumProjectionMode::CUSTOM_FOV) {
            ImGui::SliderFloat("FOV Angle", &customFOV, 1.0f, 90.0f);
        }
        ImGui::RadioButton("Custom Near/Far Planes", reinterpret_cast<int*>(&currentFrustumProjectionMode), static_cast<int>(FrustumProjectionMode::CUSTOM_NEAR_FAR_PLANES));
        if (currentFrustumProjectionMode == FrustumProjectionMode::CUSTOM_NEAR_FAR_PLANES) {
            ImGui::SliderFloat("Near Plane", &customNearPlane, 0.01f, 10.0f);
            ImGui::SliderFloat("Far Plane", &customFarPlane, 10.0f, 500.0f);
            if (customNearPlane >= customFarPlane) customFarPlane = customNearPlane + 0.1f;
        }
        ImGui::Separator();
        ImGui::Checkbox("Enable Additional Clip Plane", &enableAdditionalClipPlane);
        if (enableAdditionalClipPlane) {
            ImGui::SliderFloat("Clip Plane Z Offset", &additionalClipZOffset, -5.0f, 5.0f);
        }
        ImGui::End();

        glClearColor(0.1f, 0.2f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        if (currentDrawingMode == DrawingMode::WIREFRAME) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
        } else {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        }

        if (enableBackfaceCulling) {
            glEnable(GL_CULL_FACE);
        } else {
            glDisable(GL_CULL_FACE);
        }

        Shader* activeShader = shaders.at(currentShadingMode);
        activeShader->use();

        glm::vec3 lightPos(1.2f, 1.0f, 2.0f);
        glm::vec3 lightColor(1.0f, 1.0f, 1.0f);
        // *** IZMJENA: Malo tamnija boja objekta da odsjaj bude izraženiji ***
        glm::vec3 objectColor(0.75f, 0.75f, 0.75f);
        activeShader->setVec3("objectColor", objectColor);
        activeShader->setVec3("lightColor", lightColor);
        activeShader->setVec3("lightPos", lightPos);
        activeShader->setVec3("viewPos", camera.Position);

        glm::mat4 projection;
        float aspectRatio = (float)SCR_WIDTH / (float)SCR_HEIGHT;
        switch (currentFrustumProjectionMode) {
            case FrustumProjectionMode::CAMERA_FOV_DEFAULT_PLANES:
                projection = glm::perspective(glm::radians(camera.Zoom), aspectRatio, 0.1f, 100.0f);
                break;
            case FrustumProjectionMode::CUSTOM_FOV:
                projection = glm::perspective(glm::radians(customFOV), aspectRatio, 0.1f, 100.0f);
                break;
            case FrustumProjectionMode::CUSTOM_NEAR_FAR_PLANES:
                projection = glm::perspective(glm::radians(camera.Zoom), aspectRatio, customNearPlane, customFarPlane);
                break;
        }
        activeShader->setMat4("projection", projection);

        glm::mat4 view = camera.getViewMatrix();
        activeShader->setMat4("view", view);

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::rotate(model, (float)glfwGetTime() * glm::radians(25.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        model = glm::scale(model, glm::vec3(2.0f));
        activeShader->setMat4("model", model);

        if (enableAdditionalClipPlane) {
            glEnable(GL_CLIP_DISTANCE0);
            activeShader->setVec4("viewClipPlane", glm::vec4(0.0f, 0.0f, 1.0f, additionalClipZOffset));
        } else {
            glDisable(GL_CLIP_DISTANCE0);
        }

        porscheMesh.Draw();

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}

void processInput(GLFWwindow *window) {
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        if (!escape_key_pressed_last_frame) {
            cursor_locked = !cursor_locked;
            firstMouse = true;
            escape_key_pressed_last_frame = true;
        }
    } else {
        escape_key_pressed_last_frame = false;
    }
    if (cursor_locked && !ImGui::GetIO().WantCaptureKeyboard) {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) camera.processKeyboard(FORWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) camera.processKeyboard(BACKWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) camera.processKeyboard(LEFT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) camera.processKeyboard(RIGHT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS) camera.processKeyboard(UP, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS) camera.processKeyboard(DOWN, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS) {
            if (!m_key_pressed_last_frame) {
                currentDrawingMode = (currentDrawingMode == DrawingMode::SOLID) ? DrawingMode::WIREFRAME : DrawingMode::SOLID;
                m_key_pressed_last_frame = true;
            }
        } else {
            m_key_pressed_last_frame = false;
        }
    }
}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    ImGui_ImplGlfw_CursorPosCallback(window, xposIn, yposIn);
    if (!cursor_locked || ImGui::GetIO().WantCaptureMouse) {
        firstMouse = true;
        return;
    }
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }
    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos;
    lastX = xpos;
    lastY = ypos;
    camera.processMouseMovement(xoffset, yoffset);
}

void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);
    if (!cursor_locked || ImGui::GetIO().WantCaptureMouse) {
        return;
    }
    camera.processMouseScroll(static_cast<float>(yoffset));
}

void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (!cursor_locked && !ImGui::GetIO().WantCaptureMouse) {
            cursor_locked = true;
            firstMouse = true;
        }
    }
}