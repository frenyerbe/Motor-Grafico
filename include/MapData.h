#ifndef MAPDATA_H
#define MAPDATA_H

#include <vector>
#include <string>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <glm/glm.hpp>

// Estructura de cabecera fija para validar el archivo binario
struct MapHeader {
    char magic[4] = {'R', 'T', 'S', 'M'}; // Identificador (.rtsmap)
    uint32_t version = 1;                 // Versión del formato
    uint32_t width = 0;                   // Ancho en celdas
    uint32_t height = 0;                  // Alto en celdas
    uint32_t biome = 0;                   // Bioma base
};

// Datos que almacena cada celda del mapa
struct Tile {
    uint8_t terrainType = 0; // 0: Pasto, 1: Arena, 2: Agua, 3: Roca
    uint8_t height = 0;      // Elevar terreno para rampas/colinas (0 a 255)
    uint16_t objectID = 0;   // 0: Vacío, 1: Árbol, 2: Mina de oro, etc.
    uint8_t playerOwner = 0; // 0: Neutral, 1: Jugador 1, 2: Jugador 2...
};

// Tipos de objetos que podemos colocar
enum class PropType {
    Tree,
    Rock,
    Building
};

struct Prop {
    PropType type;
    glm::vec3 position; // X, Z en el plano, Y calculada según el terreno
    float rotationY;    // Ángulo en grados para variaciones
    float scale;
};

// En tu estado global o dentro de MapData:
std::vector<Prop> placedProps;
int selectedPropType = 0; // 0: Árbol, 1: Roca, 2: Edificio

inline bool savePropsToFile(const char* filename, const std::vector<Prop>& props) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) return false;

    uint32_t count = static_cast<uint32_t>(props.size());
    file.write(reinterpret_cast<const char*>(&count), sizeof(count));

    if (count > 0) {
        file.write(reinterpret_cast<const char*>(props.data()), count * sizeof(Prop));
    }

    file.close();
    return true;
}

inline bool loadPropsFromFile(const char* filename, std::vector<Prop>& props) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        props.clear();
        return false;
    }

    uint32_t count = 0;
    file.read(reinterpret_cast<char*>(&count), sizeof(count));

    props.resize(count);
    if (count > 0) {
        file.read(reinterpret_cast<char*>(props.data()), count * sizeof(Prop));
    }

    file.close();
    return true;
}

class MapData {
private:
    uint32_t width;
    uint32_t height;
    uint32_t biome;
    std::vector<Tile> tiles; // Arreglo continuo 1D para la grilla

public:
    MapData() : width(0), height(0), biome(0) {}
    MapData(uint32_t w, uint32_t h, uint32_t b) { createNewMap(w, h, b); }

    // Inicializar o reiniciar memoria del mapa
    void createNewMap(uint32_t w, uint32_t h, uint32_t b) {
        width = w;
        height = h;
        biome = b;
        tiles.assign(width * height, Tile{static_cast<uint8_t>(biome), 0, 0, 0});
    }

    // Acceso seguro a las celdas mediante (x, y)
    // Versión normal para modificar
    Tile* getTile(uint32_t x, uint32_t y) {
        if (x >= width || y >= height) return nullptr;
        return &tiles[y * width + x];
    }

    // Agregar esta versión CONST para lecturas de solo lectura (usada por TerrainMesh)
    const Tile* getTile(uint32_t x, uint32_t y) const {
        if (x >= width || y >= height) return nullptr;
        return &tiles[y * width + x];
    }

    // Getters básicos
    uint32_t getWidth() const { return width; }
    uint32_t getHeight() const { return height; }
    uint32_t getBiome() const { return biome; }

    // ----------------------------------------------------------------
    // GUARDAR EN ARCHIVO BINARIO (.rtsmap)
    // ----------------------------------------------------------------
    bool saveToFile(const std::string& filename) {
        std::ofstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "[MapData] Error al abrir archivo para guardar: " << filename << std::endl;
            return false;
        }

        // 1. Escribir Cabecera
        MapHeader header;
        header.width = width;
        header.height = height;
        header.biome = biome;

        file.write(reinterpret_cast<const char*>(&header), sizeof(MapHeader));

        // 2. Escribir todo el bloque de memoria de celdas en un solo pase
        file.write(reinterpret_cast<const char*>(tiles.data()), tiles.size() * sizeof(Tile));

        file.close();
        std::cout << "[MapData] Mapa guardado exitosamente en: " << filename << std::endl;
        return true;
    }

    // ----------------------------------------------------------------
    // CARGAR DESDE ARCHIVO BINARIO (.rtsmap)
    // ----------------------------------------------------------------
    bool loadFromFile(const std::string& filename) {
        std::ifstream file(filename, std::ios::binary);
        if (!file.is_open()) {
            std::cerr << "[MapData] Error al abrir archivo para cargar: " << filename << std::endl;
            return false;
        }

        // 1. Leer y validar Cabecera
        MapHeader header;
        file.read(reinterpret_cast<char*>(&header), sizeof(MapHeader));

        if (header.magic[0] != 'R' || header.magic[1] != 'T' || 
            header.magic[2] != 'S' || header.magic[3] != 'M') {
            std::cerr << "[MapData] El archivo no es un mapa RTS valido." << std::endl;
            return false;
        }

        // 2. Reservar memoria con las dimensiones leídas
        width = header.width;
        height = header.height;
        biome = header.biome;
        tiles.resize(width * height);

        // 3. Leer todo el bloque de datos directamente a la memoria de C++
        file.read(reinterpret_cast<char*>(tiles.data()), tiles.size() * sizeof(Tile));

        file.close();
        std::cout << "[MapData] Mapa cargado exitosamente: " << width << "x" << height << std::endl;
        return true;
    }
};

#endif // MAPDATA_H