#include <glad/glad.h> // Always include GLAD before GLFW
#include <GLFW/glfw3.h>

#include <iostream>
#include <filesystem> // For std::filesystem::current_path()

// Include your custom classes
#include "Shader.h"
#include "Mesh.h"
#include "Camera.h"

// --- ImGui Includes ---
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
// ----------------------

// --- Global variables ---
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 720;

// Camera
Camera camera(glm::vec3(0.0f, 0.0f, 3.0f)); // Initial camera position (pulled back on Z)
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;

// Timing
float deltaTime = 0.0f; // Time between current frame and last frame
float lastFrame = 0.0f;

// --- Drawing Mode Enum (for toggling solid/wireframe) ---
enum class DrawingMode {
    SOLID,
    WIREFRAME
};
DrawingMode currentDrawingMode = DrawingMode::SOLID; // Default to solid drawing

// --- Cursor State ---
bool cursor_locked = true; // True when mouse is captured for camera, false when visible for UI

// --- Input Debounce Flags ---
static bool m_key_pressed_last_frame = false;
static bool escape_key_pressed_last_frame = false;
// --------------------------------------------------------

// --- NEW: Culling and Clipping Flags ---
bool enableBackfaceCulling = true; // Toggle for back-face culling

// Enum for how the main frustum projection is calculated
enum class FrustumProjectionMode {
    CAMERA_FOV_DEFAULT_PLANES, // Use camera.Zoom, default 0.1/100 near/far
    CUSTOM_FOV,                // Use custom FOV value
    CUSTOM_NEAR_FAR_PLANES     // Use camera.Zoom, custom near/far values
};
FrustumProjectionMode currentFrustumProjectionMode = FrustumProjectionMode::CAMERA_FOV_DEFAULT_PLANES;

float customFOV = 45.0f; // Default custom FOV value
float customNearPlane = 0.1f; // Default custom near plane
float customFarPlane = 100.0f; // Default custom far plane

// Toggle for an *additional* clipping plane using gl_ClipDistance
bool enableAdditionalClipPlane = false;
float additionalClipZOffset = 2.0f; // Offset for the additional Z-plane in view space

// ---------------------------------------


// --- Function Prototypes ---
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods);
void processInput(GLFWwindow *window);


// --- Main Function ---
int main() {
    // 1. Initialize GLFW
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // Required for macOS
#endif

    // 2. Create a GLFW window and set callbacks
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

    // 3. Initialize GLAD: Load all OpenGL function pointers
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // --- DIAGNOSTIC: Print Current Working Directory ---
    try {
        std::cout << "Program's current working directory: " << std::filesystem::current_path() << std::endl;
    } catch (const std::filesystem::filesystem_error& e) {
        std::cerr << "Error getting current path: " << e.what() << std::endl;
    }
    // --- END DIAGNOSTIC ---

    // --- ImGui Initialization ---
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, false); // false: main.cpp handles forwarding callbacks to ImGui
    ImGui_ImplOpenGL3_Init("#version 330 core"); // Match your GLSL version

    // Set ImGui style (optional)
    ImGui::StyleColorsDark(); // Dark theme
    // ----------------------------


    // 4. Enable Depth Testing (important for 3D objects to render correctly)
    glEnable(GL_DEPTH_TEST);
    // Enable initial Back-face Culling setup
    glEnable(GL_CULL_FACE); // Enable face culling
    glCullFace(GL_BACK);    // Specify that back faces are culled
    glFrontFace(GL_CCW);    // Specify that front faces are counter-clockwise (default)


    // 5. Instantiate Shader and Mesh objects
    Shader ourShader("shaders/basic_shader.vert", "shaders/basic_shader.frag");
    Mesh porscheMesh("assets/models/porsche.obj");


    // 6. Main Render Loop
    while (!glfwWindowShouldClose(window)) {
        // Calculate deltaTime for frame-rate independent movement
        float currentFrame = static_cast<float>(glfwGetTime());
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Process user input (keyboard, mouse)
        processInput(window);

        // --- ImGui New Frame ---
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        // -----------------------

        // --- Set cursor mode and ImGui's internal cursor drawing every frame ---
        if (cursor_locked) {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // Lock and hide cursor
            ImGui::GetIO().MouseDrawCursor = false; // Tell ImGui NOT to draw its own software cursor
        } else {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL); // Unlock and show cursor
            ImGui::GetIO().MouseDrawCursor = false; // Tell ImGui to draw its own software cursor (should be true when unlocked)
        }
        // -------------------------------------------------------------------------

        // --- ImGui UI Definition ---
        ImGui::Begin("Engine Controls"); // Create a window titled "Engine Controls"

        ImGui::Text("Drawing Mode:");
        if (ImGui::Button("Solid Faces")) {
            currentDrawingMode = DrawingMode::SOLID;
        }
        ImGui::SameLine(); // Puts the next widget on the same line
        if (ImGui::Button("Wireframe")) {
            currentDrawingMode = DrawingMode::WIREFRAME;
        }
        ImGui::Text("Press 'M' to toggle mode");
        ImGui::Text("Press 'Escape' to toggle mouse/UI");
        ImGui::Text("Click on background to resume camera");
        ImGui::Separator(); // Adds a horizontal line for separation

        // Back-face Culling Toggle
        ImGui::Checkbox("Enable Back-face Culling", &enableBackfaceCulling);
        ImGui::Text("Currently: %s", enableBackfaceCulling ? "Enabled" : "Disabled");
        ImGui::Separator();

        // Frustum Projection Definition
        ImGui::Text("View Frustum Definition:");
        ImGui::Text("(Affects clipping behind camera, FOV, depth)");
        ImGui::RadioButton("Camera FOV (Default Near/Far)", reinterpret_cast<int*>(&currentFrustumProjectionMode), static_cast<int>(FrustumProjectionMode::CAMERA_FOV_DEFAULT_PLANES));
        ImGui::RadioButton("Custom FOV", reinterpret_cast<int*>(&currentFrustumProjectionMode), static_cast<int>(FrustumProjectionMode::CUSTOM_FOV));
        if (currentFrustumProjectionMode == FrustumProjectionMode::CUSTOM_FOV) {
            ImGui::SliderFloat("FOV Angle", &customFOV, 1.0f, 90.0f, "%.1f degrees");
        }
        ImGui::RadioButton("Custom Near/Far Planes", reinterpret_cast<int*>(&currentFrustumProjectionMode), static_cast<int>(FrustumProjectionMode::CUSTOM_NEAR_FAR_PLANES));
        if (currentFrustumProjectionMode == FrustumProjectionMode::CUSTOM_NEAR_FAR_PLANES) {
            ImGui::SliderFloat("Near Plane", &customNearPlane, 0.01f, 10.0f, "%.2f");
            ImGui::SliderFloat("Far Plane", &customFarPlane, 10.0f, 500.0f, "%.1f");
            if (customNearPlane >= customFarPlane) customFarPlane = customNearPlane + 0.1f; // Ensure Far > Near
        }
        ImGui::Text("Note: Frustum clipping is always active.");
        ImGui::Separator();

        // Additional Clipping Plane (using gl_ClipDistance)
        ImGui::Checkbox("Enable Additional Clip Plane (Z-View Space)", &enableAdditionalClipPlane);
        if (enableAdditionalClipPlane) {
            ImGui::SliderFloat("Clip Plane Z Offset", &additionalClipZOffset, -5.0f, 5.0f, "%.3f");
        }
        ImGui::Text("This provides custom 'slicing' functionality.");
        ImGui::Text("The Sutherland-Hodgman algorithm is CPU-based");
        ImGui::Text("and not implemented for real-time mesh modification.");


        ImGui::End(); // End the ImGui window
        // ---------------------------

        // --- Rendering Commands ---
        glClearColor(0.1f, 0.2f, 0.3f, 1.0f); // Dark blue background
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); // Clear both color and depth buffers

        // Apply drawing mode based on selected enum value
        if (currentDrawingMode == DrawingMode::WIREFRAME) {
            glPolygonMode(GL_FRONT_AND_BACK, GL_LINE); // Draw only lines for polygons
        } else {
            glPolygonMode(GL_FRONT_AND_BACK, GL_FILL); // Draw solid polygons
        }

        // Apply Back-face Culling setting
        if (enableBackfaceCulling) {
            glEnable(GL_CULL_FACE);
        } else {
            glDisable(GL_CULL_FACE);
        }

        ourShader.use();

        // Calculate projection matrix based on current frustum mode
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
        ourShader.setMat4("projection", projection);


        // Pass view matrix to shader (from camera's position and orientation)
        glm::mat4 view = camera.getViewMatrix();
        ourShader.setMat4("view", view);

        // Model matrix (example: rotate the object over time and scale it)
        glm::mat4 model = glm::mat4(1.0f); // Identity matrix
        model = glm::rotate(model, (float)glfwGetTime() * glm::radians(25.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotate around Y-axis
        model = glm::scale(model, glm::vec3(2.0f)); // Model scale
        ourShader.setMat4("model", model);

        // Apply Additional Clipping Plane setting
        if (enableAdditionalClipPlane) {
            glEnable(GL_CLIP_DISTANCE0); // Enable clipping distance 0
            // Plane normal (0,0,1) with D=additionalClipZOffset. Clips V_Z > -additionalClipZOffset (in view space).
            ourShader.setVec4("viewClipPlane", glm::vec4(0.0f, 0.0f, 1.0f, additionalClipZOffset));
        } else {
            glDisable(GL_CLIP_DISTANCE0); // Disable clipping distance 0
        }

        // Draw the Porsche mesh
        porscheMesh.Draw();

        // IMPORTANT: Reset glPolygonMode to GL_FILL after drawing your mesh
        // This ensures ImGui (and any other solid objects you might draw) renders correctly.
        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);

        // --- ImGui Render ---
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
        // --------------------

        // Swap the front and back buffers (double buffering)
        glfwSwapBuffers(window);
        // Poll for and process events (like window close, input)
        glfwPollEvents();
    }

    // 7. Cleanup resources before exiting
    // --- ImGui Shutdown ---
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    // --------------------
    glfwTerminate(); // Terminates GLFW, clearing all allocated GLFW resources
    return 0;
}

// --- Input Processing and Callbacks Implementation ---

// Processes keyboard input for camera movement and mode toggling
void processInput(GLFWwindow *window) {
    // Handle Escape key to toggle cursor visibility and interaction.
    // This is always processed, regardless of ImGui state.
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        if (!escape_key_pressed_last_frame) { // Only toggle on key press, not while held down
            cursor_locked = !cursor_locked; // Toggle the state of the cursor
            firstMouse = true; // Reset mouse position to prevent jumps when re-capturing
            escape_key_pressed_last_frame = true;
        }
    } else {
        escape_key_pressed_last_frame = false; // Reset debounce flag when key is released
    }

    // Only process engine/camera specific keyboard input if the cursor is locked
    // AND ImGui is not actively capturing keyboard input (e.g., typing in a text field).
    if (cursor_locked && !ImGui::GetIO().WantCaptureKeyboard) {
        // Camera movement with WASD and Shift/Space
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            camera.processKeyboard(FORWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            camera.processKeyboard(BACKWARD, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
            camera.processKeyboard(LEFT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
            camera.processKeyboard(RIGHT, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
            camera.processKeyboard(UP, deltaTime);
        if (glfwGetKey(window, GLFW_KEY_LEFT_SHIFT) == GLFW_PRESS)
            camera.processKeyboard(DOWN, deltaTime);

        // Toggle drawing mode with 'M' key (debounced)
        if (glfwGetKey(window, GLFW_KEY_M) == GLFW_PRESS) {
            if (!m_key_pressed_last_frame) { // Only toggle on key press, not while held down
                if (currentDrawingMode == DrawingMode::SOLID) {
                    currentDrawingMode = DrawingMode::WIREFRAME;
                } else {
                    currentDrawingMode = DrawingMode::SOLID;
                }
                m_key_pressed_last_frame = true;
            }
        } else {
            m_key_pressed_last_frame = false;
        }
    }
}

// Callback for when the window is resized
void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

// Callback for mouse movement (for camera look)
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn) {
    // 1. FORWARD MOUSE POSITION EVENTS TO IMGUI FIRST (REQUIRED when InitForOpenGL is false)
    ImGui_ImplGlfw_CursorPosCallback(window, xposIn, yposIn);

    // Only process mouse movement for camera if the cursor is locked.
    // AND ImGui is not capturing mouse (e.g. dragging a window).
    if (!cursor_locked || ImGui::GetIO().WantCaptureMouse) {
        firstMouse = true; // Reset firstMouse to prevent jump when re-capturing camera control
        return;
    }

    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse) { // Prevent sudden jump when mouse enters window
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // Reversed since y-coordinates go from bottom to top in OpenGL

    lastX = xpos;
    lastY = ypos;

    camera.processMouseMovement(xoffset, yoffset);
}

// Callback for mouse scroll (for camera zoom/FOV)
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset) {
    // 1. FORWARD MOUSE SCROLL EVENTS TO IMGUI FIRST (REQUIRED when InitForOpenGL is false)
    ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset);

    // Only process scroll for camera zoom if the cursor is locked
    // AND ImGui is not capturing scroll (e.g. scrolling in a widget).
    if (!cursor_locked || ImGui::GetIO().WantCaptureMouse) {
        return;
    }
    camera.processMouseScroll(static_cast<float>(yoffset));
}

// Callback for mouse button presses
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    // 1. Always forward mouse button events to ImGui first.
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);

    // 2. Our custom logic: if left click and cursor is unlocked AND ImGui is not capturing mouse, lock cursor
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        if (!cursor_locked && !ImGui::GetIO().WantCaptureMouse) {
            cursor_locked = true; // Lock the cursor
            firstMouse = true; // Important: reset firstMouse to prevent camera "jump"
        }
    }
}