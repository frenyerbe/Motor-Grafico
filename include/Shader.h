#ifndef SHADER_H
#define SHADER_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <iostream>
#include <string>

class Shader {
public:
    GLuint ID;

    Shader() : ID(0) {}

    void init() {
        const char* vertexCode = R"(
            #version 330 core
            layout (location = 0) in vec3 aPos;
            layout (location = 1) in vec3 aColor;
            layout (location = 2) in vec3 aNormal;

            out vec3 FragColor;
            out vec3 WorldPos;
            out vec3 Normal;

            uniform mat4 model;
            uniform mat4 view;
            uniform mat4 projection;

            void main() {
                FragColor = aColor;
                vec4 worldPos4 = model * vec4(aPos, 1.0);
                WorldPos = worldPos4.xyz;
                Normal = mat3(transpose(inverse(model))) * aNormal;
                gl_Position = projection * view * worldPos4;
            }
        )";

        const char* fragmentCode = R"(
            #version 330 core
            in vec3 FragColor;
            in vec3 WorldPos;
            in vec3 Normal;

            out vec4 FragColorOut;

            uniform bool showGrid;
            uniform bool showHover;
            uniform vec2 hoveredTile; // (mapX, mapY)
            uniform int brushSize;

            void main() {
                vec3 baseColor = FragColor;

                // 1. REJILLA EXACTA
                if (showGrid) {
                    // Rejilla alineada exactamente a los enteros 0, 1, 2, 3...
                    vec2 grid = abs(fract(WorldPos.xz));
                    vec2 delta = fwidth(WorldPos.xz);
                    vec2 line = smoothstep(delta, delta * 1.5, grid);
                    float lineFactor = 1.0 - min(line.x, line.y);

                    baseColor = mix(baseColor, vec3(0.0, 0.0, 0.0), lineFactor * 0.4);
                }

                // 2. HIGHLIGHT / HOVER EXACTO
                if (showHover) {
                    // Obtenemos la celda actual donde cae este píxel
                    float currentTileX = floor(WorldPos.x);
                    float currentTileZ = floor(WorldPos.z);

                    // Calculamos el rango de celdas cubiertas por el pincel
                    int halfB = brushSize / 2;
                    float minX = hoveredTile.x - float(halfB);
                    float maxX = hoveredTile.x + float(halfB);
                    float minZ = hoveredTile.y - float(halfB);
                    float maxZ = hoveredTile.y + float(halfB);

                    if (currentTileX >= minX && currentTileX <= maxX &&
                        currentTileZ >= minZ && currentTileZ <= maxZ) {
                        
                        // Resaltado cian brillante
                        baseColor = mix(baseColor, vec3(0.1, 0.85, 1.0), 0.5);
                    }
                }

                // Iluminación direccional
                vec3 lightDir = normalize(vec3(0.4, 1.0, 0.3));
                vec3 norm = length(Normal) > 0.001 ? normalize(Normal) : vec3(0.0, 1.0, 0.0);
                float diff = max(dot(norm, lightDir), 0.35);

                FragColorOut = vec4(baseColor * diff, 1.0);
            }
        )";

        GLuint vertex = glCreateShader(GL_VERTEX_SHADER);
        glShaderSource(vertex, 1, &vertexCode, NULL);
        glCompileShader(vertex);

        GLuint fragment = glCreateShader(GL_FRAGMENT_SHADER);
        glShaderSource(fragment, 1, &fragmentCode, NULL);
        glCompileShader(fragment);

        ID = glCreateProgram();
        glAttachShader(ID, vertex);
        glAttachShader(ID, fragment);
        glLinkProgram(ID);

        glDeleteShader(vertex);
        glDeleteShader(fragment);
    }

    void use() const {
        glUseProgram(ID);
    }

    // --- MÉTODOS PARA ENVIAR UNIFORMS A OPENGL ---

    void setBool(const std::string &name, bool value) const {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), (int)value);
    }

    void setInt(const std::string &name, int value) const {
        glUniform1i(glGetUniformLocation(ID, name.c_str()), value);
    }

    void setVec2(const std::string &name, const glm::vec2 &value) const {
        glUniform2fv(glGetUniformLocation(ID, name.c_str()), 1, &value[0]);
    }

    void setMat4(const std::string &name, const glm::mat4 &mat) const {
        glUniformMatrix4fv(glGetUniformLocation(ID, name.c_str()), 1, GL_FALSE, glm::value_ptr(mat));
    }

private:
    // Auxiliar para depurar errores de compilación de shaders
    void checkCompileErrors(GLuint shader, std::string type) {
        GLint success;
        GLchar infoLog[1024];
        if (type != "PROGRAM") {
            glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
            if (!success) {
                glGetShaderInfoLog(shader, 1024, NULL, infoLog);
                std::cout << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n" << infoLog << "\n";
            }
        } else {
            glGetProgramiv(shader, GL_LINK_STATUS, &success);
            if (!success) {
                glGetProgramInfoLog(shader, 1024, NULL, infoLog);
                std::cout << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n" << infoLog << "\n";
            }
        }
    }
};

#endif