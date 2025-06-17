#include "Mesh.h"

// Mesh constructor
Mesh::Mesh(const std::string& filePath) {
    std::vector<float> loadedVertices;
    if (loadObj(filePath, loadedVertices)) {
        vertexCount = loadedVertices.size() / 6; // 3 pos + 3 normal = 6 floats per vertex
        setupMesh(loadedVertices);
        std::cout << "Mesh loaded successfully: " << filePath << ". Total vertices: " << vertexCount << std::endl;
    } else {
        std::cerr << "Failed to load mesh: " << filePath << std::endl;
        VAO = 0; // Indicate invalid mesh
        VBO = 0;
        vertexCount = 0;
    }
}

// Mesh destructor
Mesh::~Mesh() {
    if (VAO != 0) glDeleteVertexArrays(1, &VAO);
    if (VBO != 0) glDeleteBuffers(1, &VBO);
}

// Draw method
void Mesh::Draw() {
    if (VAO == 0 || vertexCount == 0) {
        // std::cerr << "Attempted to draw an invalid or empty mesh." << std::endl;
        return;
    }
    glBindVertexArray(VAO);
    glDrawArrays(GL_TRIANGLES, 0, vertexCount);
    glBindVertexArray(0);
}

// Custom OBJ loader
bool Mesh::loadObj(const std::string& path, std::vector<float>& out_vertices) {
    std::vector<glm::vec3> temp_positions;
    std::vector<glm::vec2> temp_texcoords; // Not used for now, but parsed
    std::vector<glm::vec3> temp_normals;

    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open OBJ file: " << path << std::endl;
        return false;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::stringstream ss(line);
        std::string type;
        ss >> type;

        if (type == "v") {
            glm::vec3 pos;
            ss >> pos.x >> pos.y >> pos.z;
            temp_positions.push_back(pos);
        } else if (type == "vt") {
            glm::vec2 uv;
            ss >> uv.x >> uv.y;
            temp_texcoords.push_back(uv);
        } else if (type == "vn") {
            glm::vec3 normal;
            ss >> normal.x >> normal.y >> normal.z;
            temp_normals.push_back(normal);
        } else if (type == "f") {
            std::string vertexStr;
            int posIndex, uvIndex, normalIndex;

            // Assuming triangulated faces (v/vt/vn v/vt/vn v/vt/vn)
            for (int i = 0; i < 3; ++i) { // Process 3 vertices per face
                ss >> vertexStr;
                std::stringstream vss(vertexStr);
                std::string segment;

                std::getline(vss, segment, '/'); // Position index
                posIndex = std::stoi(segment);

                if (std::getline(vss, segment, '/')) { // UV index (can be empty)
                    if (!segment.empty()) uvIndex = std::stoi(segment); else uvIndex = -1;
                } else uvIndex = -1;

                if (std::getline(vss, segment, '/')) { // Normal index (can be empty)
                    if (!segment.empty()) normalIndex = std::stoi(segment); else normalIndex = -1;
                } else normalIndex = -1;

                // OBJ indices are 1-based, convert to 0-based
                // Add position
                if (posIndex > 0 && posIndex <= temp_positions.size()) {
                    out_vertices.push_back(temp_positions[posIndex - 1].x);
                    out_vertices.push_back(temp_positions[posIndex - 1].y);
                    out_vertices.push_back(temp_positions[posIndex - 1].z);
                } else {
                    std::cerr << "Warning: Invalid position index for face." << std::endl;
                    out_vertices.push_back(0.0f); out_vertices.push_back(0.0f); out_vertices.push_back(0.0f);
                }

                // Add normal
                if (normalIndex > 0 && normalIndex <= temp_normals.size()) {
                    out_vertices.push_back(temp_normals[normalIndex - 1].x);
                    out_vertices.push_back(temp_normals[normalIndex - 1].y);
                    out_vertices.push_back(temp_normals[normalIndex - 1].z);
                } else {
                    // Provide a default normal if missing (e.g., up-vector or (0,0,0) - (0,0,0) is bad for lighting)
                    out_vertices.push_back(0.0f); out_vertices.push_back(1.0f); out_vertices.push_back(0.0f);
                }
                // If you had texcoords:
                // if (uvIndex > 0 && uvIndex <= temp_texcoords.size()) {
                //     out_vertices.push_back(temp_texcoords[uvIndex - 1].x);
                //     out_vertices.push_back(temp_texcoords[uvIndex - 1].y);
                // } else { out_vertices.push_back(0.0f); out_vertices.push_back(0.0f); }
            }
        }
    }
    file.close();
    return true;
}

// Setup VAO/VBO
void Mesh::setupMesh(const std::vector<float>& vertices) {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    // Position attribute (layout location 0)
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Normal attribute (layout location 1)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0); // Unbind VAO
}