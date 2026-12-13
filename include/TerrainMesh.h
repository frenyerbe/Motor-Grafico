#ifndef TERRAIN_MESH_H
#define TERRAIN_MESH_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <vector>
#include <cstddef>
#include "MapData.h"

struct TerrainVertex {
    glm::vec3 position;
    glm::vec3 color;
    glm::vec3 normal;
};

class TerrainMesh {
private:
    GLuint VAO, VBO, EBO;
    size_t indexCount;

public:
    TerrainMesh() : VAO(0), VBO(0), EBO(0), indexCount(0) {}
    ~TerrainMesh() { cleanup(); }

    void buildFromMap(const MapData& map) {
        std::vector<TerrainVertex> vertices;
        std::vector<GLuint> indices;

        uint32_t width = map.getWidth();
        uint32_t height = map.getHeight();

        // Función lambda auxiliar para obtener la altura en un punto arbitrario (x, y)
        auto getHeightAt = [&](int x, int y) -> float {
            const Tile* tile = map.getTile(std::clamp(x, 0, static_cast<int>(width) - 1),
                                            std::clamp(y, 0, static_cast<int>(height) - 1));
            return tile ? static_cast<float>(tile->height) * 0.1f : 0.0f;
        };

        GLuint currentIndex = 0;

        for (uint32_t y = 0; y < height; y++) {
            for (uint32_t x = 0; x < width; x++) {
                const Tile* tile = map.getTile(x, y);

                // 1. Obtener la altura de las 4 esquinas promediando con los vecinos
                // Esto asegura que las esquinas se conecten perfectamente sin huecos
                float hTL = (getHeightAt(x-1, y-1) + getHeightAt(x, y-1) + getHeightAt(x-1, y) + getHeightAt(x, y)) * 0.25f;
                float hTR = (getHeightAt(x, y-1) + getHeightAt(x+1, y-1) + getHeightAt(x, y) + getHeightAt(x+1, y)) * 0.25f;
                float hBL = (getHeightAt(x-1, y) + getHeightAt(x, y) + getHeightAt(x-1, y+1) + getHeightAt(x, y+1)) * 0.25f;
                float hBR = (getHeightAt(x, y) + getHeightAt(x+1, y) + getHeightAt(x, y+1) + getHeightAt(x+1, y+1)) * 0.25f;

                // 2. Color según el bioma/terreno
                glm::vec3 color;
                if (!tile || tile->terrainType == 0)      color = glm::vec3(0.2f, 0.6f, 0.2f); // Pasto
                else if (tile->terrainType == 1)          color = glm::vec3(0.8f, 0.7f, 0.4f); // Arena
                else if (tile->terrainType == 2)          color = glm::vec3(0.2f, 0.4f, 0.8f); // Agua
                else                                      color = glm::vec3(0.5f, 0.5f, 0.5f); // Roca

                float x0 = static_cast<float>(x);
                float x1 = static_cast<float>(x + 1);
                float z0 = static_cast<float>(y);
                float z1 = static_cast<float>(y + 1);

                // 3. Crear vértices con sus alturas calculadas
                TerrainVertex v0, v1, v2, v3;

                v0.position = glm::vec3(x0, hTL, z0); // Top-Left
                v1.position = glm::vec3(x1, hTR, z0); // Top-Right
                v2.position = glm::vec3(x0, hBL, z1); // Bottom-Left
                v3.position = glm::vec3(x1, hBR, z1); // Bottom-Right

                v0.color = v1.color = v2.color = v3.color = color;

                // 4. Calcular Normales reales para la iluminación 3D
                // Normal del Triángulo 1 (v0, v2, v1)
                glm::vec3 n1 = glm::normalize(glm::cross(v2.position - v0.position, v1.position - v0.position));
                // Normal del Triángulo 2 (v1, v2, v3)
                glm::vec3 n2 = glm::normalize(glm::cross(v2.position - v1.position, v3.position - v1.position));

                v0.normal = n1;
                v1.normal = glm::normalize((n1 + n2) * 0.5f);
                v2.normal = glm::normalize((n1 + n2) * 0.5f);
                v3.normal = n2;

                vertices.push_back(v0);
                vertices.push_back(v1);
                vertices.push_back(v2);
                vertices.push_back(v3);

                // 5. Índices de los dos triángulos
                indices.push_back(currentIndex + 0);
                indices.push_back(currentIndex + 2);
                indices.push_back(currentIndex + 1);

                indices.push_back(currentIndex + 1);
                indices.push_back(currentIndex + 2);
                indices.push_back(currentIndex + 3);

                currentIndex += 4;
            }
        }

        indexCount = indices.size();

        // Carga de Buffers OpenGL...
        if (VAO == 0) {
            glGenVertexArrays(1, &VAO);
            glGenBuffers(1, &VBO);
            glGenBuffers(1, &EBO);
        }

        glBindVertexArray(VAO);

        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(TerrainVertex), vertices.data(), GL_DYNAMIC_DRAW);

        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), indices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex), reinterpret_cast<void*>(offsetof(TerrainVertex, position)));

        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex), reinterpret_cast<void*>(offsetof(TerrainVertex, color)));

        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(TerrainVertex), reinterpret_cast<void*>(offsetof(TerrainVertex, normal)));

        glBindVertexArray(0);
    }

    void draw() const {
        if (VAO == 0 || indexCount == 0) return;
        glBindVertexArray(VAO);
        glDrawElements(GL_TRIANGLES, static_cast<GLsizei>(indexCount), GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    void cleanup() {
        if (VAO) { glDeleteVertexArrays(1, &VAO); VAO = 0; }
        if (VBO) { glDeleteBuffers(1, &VBO); VBO = 0; }
        if (EBO) { glDeleteBuffers(1, &EBO); EBO = 0; }
    }
};

#endif