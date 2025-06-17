cmake_minimum_required(VERSION 3.10)
project(My3DEngine C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_BUILD_TYPE Debug)

# Find GLFW
find_package(glfw3 CONFIG REQUIRED)

# GLM is header-only, just need to include its path
set(GLM_INCLUDE_DIR /usr/include/glm)

# Define ALL C++ source files for the executable
set(SOURCE_FILES
    src/main.cpp
    src/Shader.cpp
    src/Mesh.cpp
    src/Camera.cpp

    # ImGui core sources
    external/imgui/imgui.cpp
    # external/imgui/imgui_demo.cpp
    external/imgui/imgui_draw.cpp
    external/imgui/imgui_widgets.cpp
    external/imgui/imgui_tables.cpp

    # ImGui backend sources (paths adjusted for the `backends` subfolder)
    external/imgui/backends/imgui_impl_glfw.cpp    # CHANGED PATH
    external/imgui/backends/imgui_impl_opengl3.cpp # CHANGED PATH
)

add_executable(${PROJECT_NAME} ${SOURCE_FILES})

# --- CRUCIAL GLAD-SPECIFIC CONFIGURATION ---
# Compile glad.c into an object library, forcing C language and define.
add_library(glad_loader OBJECT src/glad.c)
set_source_files_properties(src/glad.c PROPERTIES LANGUAGE C)
target_compile_definitions(glad_loader PRIVATE GLAD_GL_IMPLEMENTATION)
target_include_directories(glad_loader PRIVATE src) # <--- THIS IS THE CHANGED LINE

# Link the compiled GLAD object into your main executable
target_link_libraries(${PROJECT_NAME} PRIVATE glad_loader)
# --- END CRUCIAL GLAD CONFIG ---


# Add general include directories for the main executable (My3DEngine)
target_include_directories(${PROJECT_NAME} PRIVATE
    src
    src/glad
    ${GLM_INCLUDE_DIR}
    external/imgui                # <--- ADD THIS: For core ImGui headers like imgui.h
    external/imgui/backends       # <--- ADD THIS: For backend headers like imgui_impl_glfw.h
)

# Link general libraries
target_link_libraries(${PROJECT_NAME} PRIVATE
    glfw
    GL
    X11 Xi Xrandr Xcursor dl pthread
)

# Optional: Set output directory for executable
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)