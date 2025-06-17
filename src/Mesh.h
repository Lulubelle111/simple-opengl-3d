#ifndef MESH_H
#define MESH_H

#include <string>
#include <vector>
#include <iostream>
#include <fstream>
#include <sstream>

#include <glad/glad.h>
#include <glm/glm.hpp>

class Mesh {
public:
    // Constructor takes OBJ file path and loads it
    Mesh(const std::string& filePath);
    // Destructor to clean up OpenGL resources
    ~Mesh();

    // Renders the mesh
    void Draw();

private:
    // OpenGL render data
    unsigned int VAO, VBO;
    size_t vertexCount;

    // Custom OBJ loading
    bool loadObj(const std::string& path, std::vector<float>& out_vertices);
    // Initializes VAO/VBO with loaded data
    void setupMesh(const std::vector<float>& vertices);
};

#endif