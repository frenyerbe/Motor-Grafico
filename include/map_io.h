#include <fstream>
#include <vector>
#include <iostream>

// Cabecera simple para validar que el archivo es nuestro
const uint32_t MAP_FILE_MAGIC = 0x4D415053; // "MAPS" en Hexadecimal
const uint32_t MAP_FILE_VERSION = 1;

bool saveMapToFile(const MapData& map, const std::vector<Prop>& props, const char* filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error al abrir el archivo para guardar: " << filename << std::endl;
        return false;
    }

    uint32_t width = map.getWidth();
    uint32_t height = map.getHeight();

    // 1. Escribir Cabecera
    file.write(reinterpret_cast<const char*>(&MAP_FILE_MAGIC), sizeof(MAP_FILE_MAGIC));
    file.write(reinterpret_cast<const char*>(&MAP_FILE_VERSION), sizeof(MAP_FILE_VERSION));
    file.write(reinterpret_cast<const char*>(&width), sizeof(width));
    file.write(reinterpret_cast<const char*>(&height), sizeof(height));

    // 2. Escribir los datos de las celdas (MapData)
    for (uint32_t y = 0; y < height; ++y) {
        for (uint32_t x = 0; x < width; ++x) {
            const Tile* t = map.getTile(x, y);
            if (t) {
                file.write(reinterpret_cast<const char*>(t), sizeof(Tile));
            }
        }
    }

    // 3. Escribir la lista de objetos (Props)
    uint32_t propCount = static_cast<uint32_t>(props.size());
    file.write(reinterpret_cast<const char*>(&propCount), sizeof(propCount));

    for (const auto& prop : props) {
        file.write(reinterpret_cast<const char*>(&prop), sizeof(Prop));
    }

    file.close();
    std::cout << "Mapa guardado exitosamente en: " << filename << std::endl;
    return true;
}

bool loadMapFromFile(MapData& map, std::vector<Prop>& props, const char* filename) {
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error al abrir el archivo para cargar: " << filename << std::endl;
        return false;
    }

    uint32_t magic = 0, version = 0;
    uint32_t width = 0, height = 0;

    // 1. Leer y validar la Cabecera
    file.read(reinterpret_cast<char*>(&magic), sizeof(magic));
    file.read(reinterpret_cast<char*>(&version), sizeof(version));

    if (magic != MAP_FILE_MAGIC || version != MAP_FILE_VERSION) {
        std::cerr << "Formato de archivo invalido o version incompatible!" << std::endl;
        return false;
    }

    file.read(reinterpret_cast<char*>(&width), sizeof(width));
    file.read(reinterpret_cast<char*>(&height), sizeof(height));

    // Si tu MapData requiere redimensionar las dimensiones:
    // map.resize(width, height);

    // 2. Leer las celdas (MapData)
    for (uint32_t y = 0; y < height; ++y) {
        for (uint32_t x = 0; x < width; ++x) {
            Tile* t = map.getTile(x, y);
            if (t) {
                file.read(reinterpret_cast<char*>(t), sizeof(Tile));
            }
        }
    }

    // 3. Leer los objetos (Props)
    uint32_t propCount = 0;
    file.read(reinterpret_cast<char*>(&propCount), sizeof(propCount));

    props.clear();
    props.resize(propCount);

    for (uint32_t i = 0; i < propCount; ++i) {
        file.read(reinterpret_cast<char*>(&props[i]), sizeof(Prop));
    }

    file.close();
    std::cout << "Mapa cargado exitosamente desde: " << filename << std::endl;
    return true;
}