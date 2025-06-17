#ifndef SHADER_H // This is the start of the include guard
#define SHADER_H // This is the end of the include guard

#include <string>
#include <fstream>
#include <sstream>
#include <iostream>

#include <glad/glad.h> // Include glad.h before GLFW/any GL library

#include <glm/glm.hpp>

class Shader {
public:
    unsigned int ID;

    // Constructor reads and builds the shader
    Shader(const char* vertexPath, const char* fragmentPath);

    // Use/activate the shader
    void use();

    // Utility uniform functions
    void setBool(const std::string &name, bool value) const;
    void setInt(const std::string &name, int value) const;
    void setFloat(const std::string &name, float value) const;
    void setVec3(const std::string &name, const glm::vec3 &value) const;
    void setVec3(const std::string &name, float x, float y, float z) const;
    void setMat4(const std::string &name, const glm::mat4 &mat) const;

private:
    // Utility function for checking shader compilation/linking errors
    void checkCompileErrors(unsigned int shader, std::string type);
};

#endif // This is the closing #endif for the include guard