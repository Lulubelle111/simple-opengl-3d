#version 330 core
out vec4 FragColor; // The final color output by this shader for each pixel

void main()
{
    // For now, simply output a solid red color for every pixel.
    // We'll add lighting and shading calculations here later.
    FragColor = vec4(1.0f, 0.0f, 0.0f, 1.0f); // Red color (R, G, B, Alpha)
}