#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <iostream>
#include <cmath>
#include <algorithm>

// Incluir cabeceras de Dear ImGui y sus backends
#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "MapData.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "TerrainMesh.h"
#include "Shader.h"
#include "Raycast.h"
#include "map_io.h"

// Configuración de la cámara isométrica 3D y controles
glm::vec3 cameraPos = glm::vec3(32.0f, 30.0f, 32.0f); 
glm::vec3 cameraTarget = glm::vec3(32.0f, 0.0f, 32.0f);
glm::vec3 cameraUp = glm::vec3(0.0f, 1.0f, 0.0f);

// Posición actual del centro de la cámara en el mapa
float cameraPosX = 32.0f; 
float cameraPosY = 32.0f;

// Ángulo de rotación de la cámara (en grados) y distancia
float cameraAngle = 45.0f; 
float cameraDistance = 35.0f;
float cameraHeight = 25.0f;

// Dimensiones de la vista ortográfica
float cameraViewWidth = 16.0f;
float cameraViewHeight = 12.0f;

// Instancia global del mapa y malla 3D
MapData currentMap(64, 64, 0);
TerrainMesh terrainMesh;
Shader terrainShader;

// Variables de estado del mapa actual
int mapWidth = 64;
int mapHeight = 64;
int selectedBiome = 0;
const char* biomes[] = { "Pradera / Grass", "Desierto / Sand", "Nieve / Snow", "Roca / Mountain" };

// Estado de las herramientas
int currentTool = 0;      // 0: Pintar Terreno, 1: Modificar Altura, 2: Colocar Objetos
int selectedTileType = 0; // 0: Pasto, 1: Arena, 2: Agua, 3: Roca
int brushSize = 1;        

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    glViewport(0, 0, width, height);
}

void drawCube() {
    static GLuint cubeVAO = 0;
    static GLuint cubeVBO = 0;

    if (cubeVAO == 0) {
        float vertices[] = {
            // Posiciones          // Normales
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
             0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
            -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
            -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,

            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
             0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
            -0.5f,  0.5f,  0.5f,  0.0f,  0.0f,  1.0f,
            -0.5f, -0.5f,  0.5f,  0.0f,  0.0f,  1.0f,

            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
            -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
            -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
            -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
            -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,

             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
             0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
             0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
             0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
             0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,

            -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
             0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
             0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
             0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
            -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
            -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,

            -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
             0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
             0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
            -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
            -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f
        };

        glGenVertexArrays(1, &cubeVAO);
        glGenBuffers(1, &cubeVBO);

        glBindVertexArray(cubeVAO);
        glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

        // Posición
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
        
        // Normales
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));

        glBindVertexArray(0);
    }

    glBindVertexArray(cubeVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);
}


// Devuelve la altura real calculada en la superficie de la celda (x, y)
float getInterpolatedTerrainHeight(const MapData& map, int x, int y) {
    uint32_t width = map.getWidth();
    uint32_t height = map.getHeight();

    auto getHeightAt = [&](int bx, int by) -> float {
        const Tile* tile = map.getTile(std::clamp(bx, 0, static_cast<int>(width) - 1),
                                       std::clamp(by, 0, static_cast<int>(height) - 1));
        return tile ? static_cast<float>(tile->height) * 0.1f : 0.0f;
    };

    // Calculamos las 4 esquinas exactamente igual a como lo hace TerrainMesh::buildFromMap
    float hTL = (getHeightAt(x-1, y-1) + getHeightAt(x, y-1) + getHeightAt(x-1, y) + getHeightAt(x, y)) * 0.25f;
    float hTR = (getHeightAt(x, y-1) + getHeightAt(x+1, y-1) + getHeightAt(x, y) + getHeightAt(x+1, y)) * 0.25f;
    float hBL = (getHeightAt(x-1, y) + getHeightAt(x, y) + getHeightAt(x-1, y+1) + getHeightAt(x, y+1)) * 0.25f;
    float hBR = (getHeightAt(x, y) + getHeightAt(x+1, y) + getHeightAt(x, y+1) + getHeightAt(x+1, y+1)) * 0.25f;

    // Como el objeto está en el centro de la casilla (offset 0.5, 0.5), promediamos las 4 esquinas
    return (hTL + hTR + hBL + hBR) * 0.25f;
}


int main() {
    // 1. Inicializar GLFW
    if (!glfwInit()) return -1;

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Editor de Mapas RTS - Creador de Mundos 3D", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // 2. Inicializar GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Error al inicializar GLAD" << std::endl;
        return -1;
    }

    terrainShader.init();

    // 3. Inicializar contexto de Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    // --------------------------------------------------------------------
    // INICIALIZACIÓN DE FRAMEBUFFER (FBO) Y TEXTURA 3D
    // --------------------------------------------------------------------
    GLuint fbo, textureColorBuffer, rbo;
    glGenFramebuffers(1, &fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, fbo);

    glGenTextures(1, &textureColorBuffer);
    glBindTexture(GL_TEXTURE_2D, textureColorBuffer);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB, 1280, 720, 0, GL_RGB, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textureColorBuffer, 0);

    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, 1280, 720);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        std::cerr << "Error: El Framebuffer no está completo!" << std::endl;

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    // Construir la malla por primera vez
    terrainMesh.buildFromMap(currentMap);

    bool showNewMapModal = false;
    float moveSpeed = 0.5f;
    float rotateSpeed = 2.0f;

    // Variables de cámara declaradas FUERA del bucle principal
    float zoom = 15.0f;
    float minZoom = 5.0f;
    float maxZoom = 60.0f;
    float zoomSpeed = 2.5f;

    // --------------------------------------------------------------------
    // ESTADOS DE REJILLA, HOVER Y ARCHIVOS DE GUARDADO
    // --------------------------------------------------------------------
    bool showGrid = true;
    bool showHover = false;
    glm::vec2 hoveredTile = glm::vec2(-1.0f, -1.0f);


    bool showSaveFileDialog = false;
    bool showLoadFileDialog = false;
    char fileNameBuffer[128] = "mi_mapa"; // Nombre por defecto


    // 4. Bucle Principal (Render Loop)
    while (!glfwWindowShouldClose(window)) {
        glfwPollEvents();

        // A. Iniciar Frame de ImGui para capturar eventos de entrada
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGuiIO& io = ImGui::GetIO();

        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_S)) {
            saveMapToFile(currentMap, placedProps, "mapa_guardado.map");
        }

        if (io.KeyCtrl && ImGui::IsKeyPressed(ImGuiKey_O)) {
            if (loadMapFromFile(currentMap, placedProps, "mapa_guardado.map")) {
                terrainMesh.buildFromMap(currentMap);
            }
        }

        // --------------------------------------------------------------------
        // 1. CONTROLES DE CÁMARA Y ZOOM
        // --------------------------------------------------------------------
        if (ImGui::IsKeyDown(ImGuiKey_Q)) cameraAngle -= rotateSpeed;
        if (ImGui::IsKeyDown(ImGuiKey_E)) cameraAngle += rotateSpeed;

        float rad = glm::radians(cameraAngle);

        // 1. Recalcular la posición de la cámara alrededor del objetivo
        cameraPos.x = cameraPosX + cameraDistance * cos(rad);
        cameraPos.z = cameraPosY + cameraDistance * sin(rad);
        cameraPos.y = cameraHeight;

        // 2. Vector 'Forward' REAL: Apunta desde la cámara hacia el centro que miras
        glm::vec3 forward = glm::vec3(cameraPosX - cameraPos.x, 0.0f, cameraPosY - cameraPos.z);
        if (glm::length(forward) > 0.0001f) {
            forward = glm::normalize(forward); // Lo proyectamos plano en X-Z
        }

        // 3. Vector 'Right' REAL: Perpendicular a la mirada (Mano derecha)
        glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0.0f, 1.0f, 0.0f)));

        // 4. Movimiento adaptado al giro de la cámara
        if (ImGui::IsKeyDown(ImGuiKey_W)) {
            cameraPosX += forward.x * moveSpeed;
            cameraPosY += forward.z * moveSpeed;
        }
        if (ImGui::IsKeyDown(ImGuiKey_S)) {
            cameraPosX -= forward.x * moveSpeed;
            cameraPosY -= forward.z * moveSpeed;
        }
        if (ImGui::IsKeyDown(ImGuiKey_A)) {
            cameraPosX -= right.x * moveSpeed;
            cameraPosY -= right.z * moveSpeed;
        }
        if (ImGui::IsKeyDown(ImGuiKey_D)) {
            cameraPosX += right.x * moveSpeed;
            cameraPosY += right.z * moveSpeed;
        }

        // Límite de posición dentro del mapa
        cameraPosX = std::clamp(cameraPosX, 0.0f, static_cast<float>(mapWidth));
        cameraPosY = std::clamp(cameraPosY, 0.0f, static_cast<float>(mapHeight));

        // Captura global de rueda del ratón
        if (!io.WantCaptureKeyboard && io.MouseWheel != 0.0f) {
            zoom -= io.MouseWheel * zoomSpeed;
            zoom = std::clamp(zoom, minZoom, maxZoom);
        }

        // Actualizar el objetivo final para la matriz View
        cameraTarget = glm::vec3(cameraPosX, 0.0f, cameraPosY);

        // Actualizar dimensiones para el recuadro del minimapa
        cameraViewWidth = zoom * 2.0f;
        cameraViewHeight = zoom * 2.0f;

        // --------------------------------------------------------------------
        // 2. RENDERIZADO DE LA ESCENA 3D EN EL FRAMEBUFFER
        // --------------------------------------------------------------------
        glBindFramebuffer(GL_FRAMEBUFFER, fbo);
        glViewport(0, 0, 1280, 720);
        glEnable(GL_DEPTH_TEST);
        glClearColor(0.1f, 0.12f, 0.15f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Reconstruir matrices
        glm::mat4 view = glm::lookAt(cameraPos, cameraTarget, cameraUp);
        glm::mat4 projection = glm::ortho(-zoom, zoom, -zoom, zoom, 0.1f, 1000.0f);
        glm::mat4 model = glm::mat4(1.0f);

        terrainShader.use();

        // Matrices
        terrainShader.setMat4("projection", projection);
        terrainShader.setMat4("view", view);
        terrainShader.setMat4("model", model);

        // Rejilla e Iluminación del Cursor (Usan los valores calculados en el frame anterior)
        terrainShader.setBool("showGrid", showGrid);
        terrainShader.setBool("showHover", showHover);
        terrainShader.setVec2("hoveredTile", hoveredTile);
        terrainShader.setInt("brushSize", brushSize);

        // Renderizado del Mesh
        terrainMesh.draw();

        // DENTRO DEL BUCLE DE RENDERIZADO 3D (después de renderizar el terreno)
        for (const auto& prop : placedProps) {
            int tileX = static_cast<int>(std::floor(prop.position.x));
            int tileZ = static_cast<int>(std::floor(prop.position.z));

            // Obtener la altura promedio real del centro de la celda
            float currentTerrainHeight = getInterpolatedTerrainHeight(currentMap, tileX, tileZ);

            glm::mat4 model = glm::mat4(1.0f);

            // Posicionar el objeto alineado con la superficie interpolada
            float pivotOffsetY = 0.5f * prop.scale;
            glm::vec3 finalPosition = glm::vec3(prop.position.x, currentTerrainHeight + pivotOffsetY, prop.position.z);

            model = glm::translate(model, finalPosition);
            model = glm::rotate(model, glm::radians(prop.rotationY), glm::vec3(0.0f, 1.0f, 0.0f));
            model = glm::scale(model, glm::vec3(prop.scale));

            terrainShader.setMat4("model", model);
            
            if (prop.type == PropType::Tree) {
                terrainShader.setVec2("objectColor", glm::vec3(0.1f, 0.6f, 0.1f));
            } else if (prop.type == PropType::Rock) {
                terrainShader.setVec2("objectColor", glm::vec3(0.5f, 0.5f, 0.5f));
            } else {
                terrainShader.setVec2("objectColor", glm::vec3(0.8f, 0.3f, 0.3f));
            }

            drawCube(); 
        }

        glBindFramebuffer(GL_FRAMEBUFFER, 0);

        // A. Barra de Menú Principal
        if (ImGui::BeginMainMenuBar()) {
            if (ImGui::BeginMenu("Archivo")) {
                if (ImGui::MenuItem("Nuevo Mapa", "Ctrl+N")) {
                    showNewMapModal = true;
                    placedProps.clear();
                }

                // En lugar de cargar directamente, abrimos el modal
                if (ImGui::MenuItem("Abrir Mapa...", "Ctrl+O")) {
                    showLoadFileDialog = true;
                }

                // En lugar de guardar directo, abrimos el modal
                if (ImGui::MenuItem("Guardar Como...", "Ctrl+S")) {
                    showSaveFileDialog = true;
                }

                ImGui::Separator();
                if (ImGui::MenuItem("Salir", "Alt+F4")) glfwSetWindowShouldClose(window, true);
                ImGui::EndMenu();
            }
            ImGui::EndMainMenuBar();
        }

        // B. Modal "Nuevo Mapa"
        if (showNewMapModal) ImGui::OpenPopup("Crear Nuevo Mapa RTS");

        if (ImGui::BeginPopupModal("Crear Nuevo Mapa RTS", &showNewMapModal, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Configuracion inicial del territorio:");
            ImGui::Separator();
            ImGui::SliderInt("Ancho (Celdas)", &mapWidth, 32, 512);
            ImGui::SliderInt("Alto (Celdas)", &mapHeight, 32, 512);
            ImGui::Combo("Bioma Base", &selectedBiome, biomes, IM_ARRAYSIZE(biomes));
            ImGui::Separator();

            if (ImGui::Button("Crear Terreno", ImVec2(120, 0))) {
                currentMap.createNewMap(mapWidth, mapHeight, selectedBiome);
                cameraPosX = mapWidth / 2.0f;
                cameraPosY = mapHeight / 2.0f;
                terrainMesh.buildFromMap(currentMap);
                showNewMapModal = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SameLine();
            if (ImGui::Button("Cancelar", ImVec2(120, 0))) {
                showNewMapModal = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // C. Panel Lateral Derecho
        ImGui::SetNextWindowPos(ImVec2(960, 30), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(300, 660), ImGuiCond_FirstUseEver);
        ImGui::Begin("Panel del Editor RTS");

        ImGui::Text("MINIMAPA");
        ImGui::Separator();

        ImVec2 canvasPos = ImGui::GetCursorScreenPos();
        float minimapSize = 250.0f;
        ImVec2 canvasEnd = ImVec2(canvasPos.x + minimapSize, canvasPos.y + minimapSize);

        ImDrawList* drawList = ImGui::GetWindowDrawList();
        drawList->AddRectFilled(canvasPos, canvasEnd, IM_COL32(30, 40, 30, 255));
        drawList->AddRect(canvasPos, canvasEnd, IM_COL32(200, 200, 200, 255), 0.0f, 0, 2.0f);

        float scaleX = minimapSize / (float)mapWidth;
        float scaleY = minimapSize / (float)mapHeight;

        ImGui::InvisibleButton("MinimapInteractZone", ImVec2(minimapSize, minimapSize));
        if (ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
            ImVec2 mousePos = ImGui::GetIO().MousePos;
            cameraPosX = (mousePos.x - canvasPos.x) / scaleX;
            cameraPosY = (mousePos.y - canvasPos.y) / scaleY;
        }

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("VISUALIZACION");
        ImGui::Separator();

        ImGui::Checkbox("Mostrar Rejilla / Malla", &showGrid);

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Text("HERRAMIENTAS DE EDICION");
        ImGui::Separator();

        ImGui::RadioButton("Pintar Terreno", &currentTool, 0); ImGui::SameLine();
        ImGui::RadioButton("Altura", &currentTool, 1); ImGui::SameLine();
        ImGui::RadioButton("Objetos", &currentTool, 2);

        if (currentTool == 0) {
            const char* tileNames[] = { "Pasto", "Arena", "Agua", "Roca" };
            ImGui::Combo("Tipo Terreno", &selectedTileType, tileNames, IM_ARRAYSIZE(tileNames));
        }
        if (currentTool == 2) {
            ImGui::Separator();
            ImGui::Text("Seleccionar Objeto:");
            const char* propNames[] = { "Árbol", "Roca", "Edificio" };
            ImGui::Combo("Prop", &selectedPropType, propNames, IM_ARRAYSIZE(propNames));
        }

        ImGui::Spacing();
        ImGui::SliderInt("Tamanio Pincel", &brushSize, 1, 5);

        float halfWidth = cameraViewWidth * 0.5f;
        float halfHeight = cameraViewHeight * 0.5f;

        ImVec2 camBoxMin = ImVec2(canvasPos.x + (cameraPosX - halfWidth) * scaleX, canvasPos.y + (cameraPosY - halfHeight) * scaleY);
        ImVec2 camBoxMax = ImVec2(canvasPos.x + (cameraPosX + halfWidth) * scaleX, canvasPos.y + (cameraPosY + halfHeight) * scaleY);
        drawList->AddRect(camBoxMin, camBoxMax, IM_COL32(255, 255, 255, 255), 0.0f, 0, 1.5f);

        ImGui::End();

        // --------------------------------------------------------------------
        // D. Viewport Principal del Mapa (Vista 3D)
        // --------------------------------------------------------------------
        ImGui::SetNextWindowPos(ImVec2(10, 30), ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize(ImVec2(940, 660), ImGuiCond_FirstUseEver);

        ImGui::Begin("Vista del Mapa 3D");

        ImVec2 mapCanvasSize = ImGui::GetContentRegionAvail();

        // Renderizar la textura
        ImGui::Image((void*)(intptr_t)textureColorBuffer, mapCanvasSize, ImVec2(0, 1), ImVec2(1, 0));

        // Obtener límites EXACTOS del recuadro de la textura renderizada
        ImVec2 imageMin = ImGui::GetItemRectMin();

        // Overlay de botón invisible para capturar eventos sobre la imagen
        ImGui::SetCursorScreenPos(imageMin);
        ImGui::InvisibleButton("Map3DViewportTexture", mapCanvasSize, ImGuiButtonFlags_MouseButtonLeft);

        bool isHovered = ImGui::IsItemHovered();
        bool isMouseDown = ImGui::IsItemActive() && ImGui::IsMouseDown(ImGuiMouseButton_Left);

        // RASTREO CONSTANTE DEL CURSOR Y ACCIÓN DE PINTAR
        if (isHovered) {
            ImVec2 mousePos = io.MousePos;
            float localMouseX = mousePos.x - imageMin.x;
            float localMouseY = mousePos.y - imageMin.y;

            glm::vec3 dir = cameraTarget - cameraPos;
            glm::vec3 cameraForward = (glm::length(dir) > 0.0001f) ? glm::normalize(dir) : glm::vec3(0.0f, -1.0f, 0.0f);

            glm::vec3 rayOrigin = Raycast::getOrthoRayOrigin(
                localMouseX, localMouseY, 
                mapCanvasSize.x, mapCanvasSize.y, 
                view, projection
            );

            glm::vec3 hitPoint;
            if (Raycast::getTerrainIntersectionOrtho(rayOrigin, cameraForward, 0.0f, hitPoint)) {
                // Mapeo unificado con std::floor para alineación matemática exacta
                int mapX = static_cast<int>(std::floor(hitPoint.x));
                int mapY = static_cast<int>(std::floor(hitPoint.z));

                if (mapX >= 0 && mapX < mapWidth && mapY >= 0 && mapY < mapHeight) {
                    hoveredTile = glm::vec2(static_cast<float>(mapX), static_cast<float>(mapY));
                    showHover = true;

                    // APLICAR PINCEL AL HACER CLIC
                    if (isMouseDown) {
                        int radius = brushSize / 2;
                        bool mapModified = false;

                        for (int dy = -radius; dy <= radius; dy++) {
                            for (int dx = -radius; dx <= radius; dx++) {
                                Tile* targetTile = currentMap.getTile(mapX + dx, mapY + dy);
                                if (targetTile) {
                                    if (currentTool == 0) {
                                        if (targetTile->terrainType != selectedTileType) {
                                            targetTile->terrainType = selectedTileType;
                                            mapModified = true;
                                        }
                                    } 
                                    else if (currentTool == 1) { // Herramienta de Altura
                                        int radius = brushSize / 2;
                                        
                                        // Si mantenemos presionada la tecla Shift (Izquierdo o Derecho), bajamos la altura
                                        bool isShiftPressed = ImGui::IsKeyDown(ImGuiKey_LeftShift) || ImGui::IsKeyDown(ImGuiKey_RightShift);
                                        float baseStrength = isShiftPressed ? -1.0f : 1.0f; // Incremento más claro

                                        bool mapModified = false;

                                        // Si el pincel es tamaño 1, editamos directamente la casilla sin calcular radio
                                        if (brushSize == 1) {
                                            Tile* targetTile = currentMap.getTile(mapX, mapY);
                                            if (targetTile) {
                                                int newHeight = static_cast<int>(targetTile->height) + static_cast<int>(baseStrength);
                                                targetTile->height = static_cast<uint8_t>(std::clamp(newHeight, 0, 255));
                                                mapModified = true;
                                            }
                                        } 
                                        else {
                                            // Para pinceles más grandes (>1), aplicamos elevación con caída radial
                                            float floatRadius = static_cast<float>(brushSize) * 0.5f;

                                            for (int dy = -radius; dy <= radius; dy++) {
                                                for (int dx = -radius; dx <= radius; dx++) {
                                                    int targetX = mapX + dx;
                                                    int targetY = mapY + dy;

                                                    Tile* targetTile = currentMap.getTile(targetX, targetY);
                                                    if (targetTile) {
                                                        float dist = std::sqrt(static_cast<float>(dx * dx + dy * dy));
                                                        if (dist <= floatRadius) {
                                                            float factor = 1.0f - (dist / floatRadius);
                                                            
                                                            // Escalamos la fuerza para que el centro suba al menos 1 unidad de altura
                                                            float delta = baseStrength * (0.5f + 0.5f * factor);
                                                            
                                                            int currentH = static_cast<int>(targetTile->height);
                                                            int newH = currentH + static_cast<int>(std::round(delta));
                                                            
                                                            // Solo marcamos como modificado si realmente cambió el entero
                                                            newH = std::clamp(newH, 0, 255);
                                                            if (newH != currentH) {
                                                                targetTile->height = static_cast<uint8_t>(newH);
                                                                mapModified = true;
                                                            }
                                                        }
                                                    }
                                                }
                                            }
                                        }

                                        if (mapModified) {
                                            terrainMesh.buildFromMap(currentMap);
                                        }
                                    }
                                    else if (currentTool == 2) { // Herramienta Colocar Objetos
                                        if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                                            int mapX = static_cast<int>(std::floor(hitPoint.x));
                                            int mapY = static_cast<int>(std::floor(hitPoint.z));

                                            if (mapX >= 0 && mapX < mapWidth && mapY >= 0 && mapY < mapHeight) {
                                                Prop newProp;
                                                newProp.type = static_cast<PropType>(selectedPropType);
                                                
                                                // Guardamos X y Z centrados en la casilla (+0.5f).
                                                // Y no importa colocarlo exacto aquí porque el render lo recalculará en tiempo real.
                                                newProp.position = glm::vec3(
                                                    static_cast<float>(mapX) + 0.5f, 
                                                    0.0f, 
                                                    static_cast<float>(mapY) + 0.5f
                                                );
                                                
                                                newProp.rotationY = static_cast<float>(rand() % 360);
                                                newProp.scale = 1.0f;

                                                placedProps.push_back(newProp);
                                            }
                                        }
                                    }
                                }
                            }
                        }

                        if (mapModified) {
                            terrainMesh.buildFromMap(currentMap);
                        }
                    }
                } else {
                    showHover = false;
                }
            } else {
                showHover = false;
            }
        } else {
            showHover = false;
        }

        // Zoom contextual al viewport 3D
        if (isHovered && io.MouseWheel != 0.0f) {
            zoom -= io.MouseWheel * zoomSpeed;
            zoom = std::clamp(zoom, minZoom, maxZoom);
        }

        ImGui::End();

        // --------------------------------------------------------------------
        // MODAL: GUARDAR COMO
        // --------------------------------------------------------------------
        if (showSaveFileDialog) {
            ImGui::OpenPopup("Guardar Mapa Como");
        }

        if (ImGui::BeginPopupModal("Guardar Mapa Como", &showSaveFileDialog, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Introduce el nombre del archivo:");
            ImGui::InputText(".rtsmap", fileNameBuffer, IM_ARRAYSIZE(fileNameBuffer));

            ImGui::Separator();

            if (ImGui::Button("Guardar", ImVec2(120, 0))) {
                std::string mapPath = std::string(fileNameBuffer) + ".rtsmap";
                std::string propsPath = std::string(fileNameBuffer) + ".props";

                // Guardar Terreno
                currentMap.saveToFile(mapPath.c_str());
                // Guardar Objetos
                savePropsToFile(propsPath.c_str(), placedProps);

                showSaveFileDialog = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();
            if (ImGui::Button("Cancelar", ImVec2(120, 0))) {
                showSaveFileDialog = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // --------------------------------------------------------------------
        // MODAL: ABRIR MAPA
        // --------------------------------------------------------------------
        if (showLoadFileDialog) {
            ImGui::OpenPopup("Abrir Mapa");
        }

        if (ImGui::BeginPopupModal("Abrir Mapa", &showLoadFileDialog, ImGuiWindowFlags_AlwaysAutoResize)) {
            ImGui::Text("Nombre del archivo a abrir:");
            ImGui::InputText(".rtsmap", fileNameBuffer, IM_ARRAYSIZE(fileNameBuffer));

            ImGui::Separator();

            if (ImGui::Button("Cargar", ImVec2(120, 0))) {
                std::string mapPath = std::string(fileNameBuffer) + ".rtsmap";
                std::string propsPath = std::string(fileNameBuffer) + ".props";

                if (currentMap.loadFromFile(mapPath.c_str())) {
                    mapWidth = currentMap.getWidth();
                    mapHeight = currentMap.getHeight();
                    selectedBiome = currentMap.getBiome();

                    // Cargar objetos
                    loadPropsFromFile(propsPath.c_str(), placedProps);

                    // Reconstruir la malla en pantalla
                    terrainMesh.buildFromMap(currentMap);
                }

                showLoadFileDialog = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::SetItemDefaultFocus();
            ImGui::SameLine();
            if (ImGui::Button("Cancelar", ImVec2(120, 0))) {
                showLoadFileDialog = false;
                ImGui::CloseCurrentPopup();
            }
            ImGui::EndPopup();
        }

        // Renderizar marco final de OpenGL
        ImGui::Render();
        int display_w, display_h;
        glfwGetFramebufferSize(window, &display_w, &display_h);
        glViewport(0, 0, display_w, display_h);

        glClearColor(0.12f, 0.15f, 0.20f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // 5. Limpieza de memoria
    glDeleteFramebuffers(1, &fbo);
    glDeleteTextures(1, &textureColorBuffer);
    glDeleteRenderbuffers(1, &rbo);

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}