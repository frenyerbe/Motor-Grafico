#ifndef MODEL_H
#define MODEL_H

#include <string>
#include <vector>
#include <glm/glm.hpp>
#include "Shader.h"

// Si ya tienes una clase Mesh en tu motor, la usas aquí
class Model {
public:
    Model() {}
    Model(const std::string& path) {
        loadFromFile(path);
    }

    bool loadFromFile(const std::string& path) {
        // Aquí irá tu código de carga de .obj si usas tinyobjloader o lectura manual
        return true;
    }

    void draw(Shader& shader) {
        // Código para llamar al render de las mallas (Mesh::draw)
    }
};

#endif