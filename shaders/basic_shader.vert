#version 330 core
layout (location = 0) in vec3 aPos;    // Vertex position (x, y, z)
layout (location = 1) in vec3 aNormal;   // Vertex normal (nx, ny, nz) - for lighting, not yet used for color

uniform mat4 model;       // Transforms object from its local space to world space
uniform mat4 view;        // Transforms object from world space to camera's view space
uniform mat4 projection;  // Transforms object from camera's view space to clip space (what's visible)

uniform vec4 viewClipPlane; // Custom clipping plane defined in view space

void main()
{
    gl_Position = projection * view * model * vec4(aPos, 1.0);

    // Calculate the signed distance from the vertex to the custom clipping plane.
    // If this value is positive, the fragment will be clipped by OpenGL.
    gl_ClipDistance[0] = dot(view * model * vec4(aPos, 1.0), viewClipPlane);
}