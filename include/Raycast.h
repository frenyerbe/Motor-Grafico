#ifndef RAYCAST_H
#define RAYCAST_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

class Raycast {
public:
    // Calcula el origen del rayo en espacio del mundo para cámaras Ortográficas
    static glm::vec3 getOrthoRayOrigin(
        float mouseX, float mouseY, 
        float viewportWidth, float viewportHeight, 
        const glm::mat4& viewMatrix, 
        const glm::mat4& projectionMatrix
    ) {
        // 1. Convertir coordenadas a espacio NDC (-1 a 1)
        float x = (2.0f * mouseX) / viewportWidth - 1.0f;
        float y = 1.0f - (2.0f * mouseY) / viewportHeight; // Invertir eje Y

        glm::vec4 rayClip = glm::vec4(x, y, -1.0f, 1.0f);

        // 2. Transformar directamente a World Space desde las matrices del viewport
        glm::mat4 invVP = glm::inverse(projectionMatrix * viewMatrix);
        glm::vec4 worldPos = invVP * rayClip;

        return glm::vec3(worldPos);
    }

    // Calcula la intersección del rayo ortográfico con el plano horizontal (Y = planeY)
    static bool getTerrainIntersectionOrtho(
        const glm::vec3& rayOrigin, 
        const glm::vec3& rayDir, 
        float planeY, 
        glm::vec3& outIntersection
    ) {
        if (std::abs(rayDir.y) < 0.0001f) return false;

        float t = (planeY - rayOrigin.y) / rayDir.y;
        outIntersection = rayOrigin + rayDir * t;
        return true;
    }

    static bool getTerrainIntersectionHeightmap(
        const glm::vec3& rayOrigin, 
        const glm::vec3& rayDir, 
        const MapData& map,
        glm::vec3& outIntersection
    ) {
        // Marchado de rayo (Raymarching simple) a lo largo de la dirección de la cámara
        float stepSize = 0.2f;
        glm::vec3 currentPos = rayOrigin;

        for (int i = 0; i < 500; ++i) { // Límite de pasos
            int mapX = static_cast<int>(std::floor(currentPos.x));
            int mapY = static_cast<int>(std::floor(currentPos.z));

            if (mapX >= 0 && mapX < static_cast<int>(map.getWidth()) &&
                mapY >= 0 && mapY < static_cast<int>(map.getHeight())) {

                const Tile* tile = map.getTile(mapX, mapY);
                float terrainHeight = tile ? static_cast<float>(tile->height) * 0.1f : 0.0f;

                // Si el rayo bajó de la altura del terreno en este punto, encontramos el impacto
                if (currentPos.y <= terrainHeight) {
                    outIntersection = currentPos;
                    return true;
                }
            }

            currentPos += rayDir * stepSize;
        }

        // Fallback al plano cero si no impactó una colina
        return getTerrainIntersectionOrtho(rayOrigin, rayDir, 0.0f, outIntersection);
    }
};

#endif