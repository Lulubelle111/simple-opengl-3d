#version 330 core
layout (location = 0) in vec3 aPos;    // Vertex position (x, y, z)
layout (location = 1) in vec3 aNormal;   // Vertex normal (nx, ny, nz) - for lighting, not yet used for color

uniform mat4 model;       // Transforms object from its local space to world space
uniform mat4 view;        // Transforms object from world space to camera's view space
uniform mat4 projection;  // Transforms object from camera's view space to clip space (what's visible)

void main()
{
    // Multiply the vertex position by the model, view, and projection matrices
    // to get its final position in clip space (which OpenGL then renders).
    gl_Position = projection * view * model * vec4(aPos, 1.0);
}