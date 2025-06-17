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

// --- Cursor State (NEW) ---
bool cursor_locked = true; // True when mouse is captured for camera, false when visible for UI

// --- Input Debounce Flags ---
static bool m_key_pressed_last_frame = false;
static bool escape_key_pressed_last_frame = false;
// --------------------------------------------------------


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

    // Initial cursor mode will be set in the main loop, not here (NEW)
    // glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);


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
    // io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;     // Enable Keyboard Controls (can conflict with engine input if not handled carefully)
    // io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;      // Enable Gamepad Controls

    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange;

    // Setup Platform/Renderer backends
    ImGui_ImplGlfw_InitForOpenGL(window, false); // true enables mouse/keyboard callbacks for ImGui to handle
    ImGui_ImplOpenGL3_Init("#version 330 core"); // Match your GLSL version

    // Set ImGui style (optional)
    ImGui::StyleColorsDark(); // Dark theme
    // ----------------------------


    // 4. Enable Depth Testing (important for 3D objects to render correctly)
    glEnable(GL_DEPTH_TEST);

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

        // --- NEW: Set cursor mode and ImGui's internal cursor drawing every frame ---
        if (cursor_locked) {
            // glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // Lock and hide cursor
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED); // Lock and hide cursor
            ImGui::GetIO().MouseDrawCursor = false; // Tell ImGui NOT to draw its own software cursor
        } else {
            glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL); // Unlock and show cursor
            ImGui::GetIO().MouseDrawCursor = false; // Tell ImGui to draw its own software cursor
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
        ImGui::Text("Press 'Escape' to toggle mouse/UI"); // Instructions for user
        ImGui::Text("Click on background to resume camera"); // New instruction

        // You can add more controls here (e.g., sliders for light position, object scale)
        // Example:
        // static float rotationSpeed = 25.0f;
        // ImGui::SliderFloat("Rotation Speed", &rotationSpeed, 0.0f, 100.0f);
        // model = glm::rotate(model, (float)glfwGetTime() * glm::radians(rotationSpeed), glm::vec3(0.0f, 1.0f, 0.0f));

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

        // Use our custom shader program
        ourShader.use();

        // Pass projection matrix to shader (calculated from camera's FOV/Zoom)
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.1f, 100.0f);
        ourShader.setMat4("projection", projection);

        // Pass view matrix to shader (from camera's position and orientation)
        glm::mat4 view = camera.getViewMatrix();
        ourShader.setMat4("view", view);

        // Model matrix (example: rotate the object over time and scale it)
        glm::mat4 model = glm::mat4(1.0f); // Identity matrix
        model = glm::rotate(model, (float)glfwGetTime() * glm::radians(25.0f), glm::vec3(0.0f, 1.0f, 0.0f)); // Rotate around Y-axis
        model = glm::scale(model, glm::vec3(2.0f)); // Model scale
        ourShader.setMat4("model", model);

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
            // glfwSetInputMode and ImGui::GetIO().MouseDrawCursor are now set in main loop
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
    ImGui_ImplGlfw_CursorPosCallback(window, xposIn, yposIn); // <--- ADD THIS LINE

    // Only process mouse movement for camera if the cursor is locked.
    if (!cursor_locked) {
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
    ImGui_ImplGlfw_ScrollCallback(window, xoffset, yoffset); // <--- ADD THIS LINE

    // Only process scroll for camera zoom if the cursor is locked.
    if (!cursor_locked) {
        return;
    }
    camera.processMouseScroll(static_cast<float>(yoffset));
}

// Callback for mouse button presses
void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    // 1. Always forward mouse button events to ImGui first.
    // This allows ImGui to process clicks on its widgets.
    ImGui_ImplGlfw_MouseButtonCallback(window, button, action, mods);

    // 2. Our custom logic: if left click and cursor is unlocked AND ImGui is not capturing mouse, lock cursor
    if (button == GLFW_MOUSE_BUTTON_LEFT && action == GLFW_PRESS) {
        // If cursor is currently UNLOCKED (i.e., we are in UI mode)
        // AND ImGui is NOT actively consuming this click (meaning the click was outside an ImGui widget).
        if (!cursor_locked && !ImGui::GetIO().WantCaptureMouse) {

            cursor_locked = true; // Lock the cursor
            // glfwSetInputMode and ImGui::GetIO().MouseDrawCursor are now set in main loop
            firstMouse = true; // Important: reset firstMouse to prevent camera "jump"
        }
    }
    // You could add a direct 'Exit Program' logic here if you want a quick exit button
    // if (button == GLFW_MOUSE_BUTTON_RIGHT && action == GLFW_PRESS && !cursor_locked && !ImGui::GetIO().WantCaptureMouse) {
    //    glfwSetWindowShouldClose(window, true);
    // }
}