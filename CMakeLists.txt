cmake_minimum_required(VERSION 3.10)
project(MotorGrafico CXX C)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Directorios de cabeceras
include_directories(include)
include_directories(thirdparty/imgui)
include_directories(thirdparty/imgui/backends)

# Archivos fuente de ImGui
set(IMGUI_SOURCES
    thirdparty/imgui/imgui.cpp
    thirdparty/imgui/imgui_draw.cpp
    thirdparty/imgui/imgui_widgets.cpp
    thirdparty/imgui/imgui_tables.cpp
    thirdparty/imgui/imgui_demo.cpp
    thirdparty/imgui/backends/imgui_impl_glfw.cpp
    thirdparty/imgui/backends/imgui_impl_opengl3.cpp
)

# Buscar librerías del sistema
find_package(OpenGL REQUIRED)
find_package(glfw3 REQUIRED)

# Compilar ejecutable
add_executable(MotorGrafico src/main.cpp src/glad.c ${IMGUI_SOURCES})

# Enlazar librerías
target_link_libraries(MotorGrafico PRIVATE glfw OpenGL::GL ${CMAKE_DL_LIBS})