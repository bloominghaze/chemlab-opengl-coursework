cmake_minimum_required(VERSION 3.21)
project(ChemLab LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

find_package(glfw3 CONFIG REQUIRED)
find_package(glad CONFIG REQUIRED)
find_package(glm CONFIG REQUIRED)
find_package(assimp CONFIG REQUIRED)
find_path(STB_INCLUDE_DIR "stb_image.h" REQUIRED)

add_executable(ChemLab
    src/main.cpp
    src/App.cpp
    src/Scene.cpp
    src/Shader.cpp
    src/Camera.cpp
    src/Mesh.cpp
    src/Model.cpp
    src/Geometry.cpp
    src/Lights.cpp
    src/TextureCache.cpp
    src/Paths.cpp
)

target_include_directories(ChemLab PRIVATE src ${STB_INCLUDE_DIR})
target_link_libraries(ChemLab PRIVATE glfw glad::glad glm::glm assimp::assimp)

if(MSVC)
    target_compile_options(ChemLab PRIVATE /utf-8 /W4 /permissive-)
    target_compile_definitions(ChemLab PRIVATE NOMINMAX WIN32_LEAN_AND_MEAN _CRT_SECURE_NO_WARNINGS)
endif()

foreach(dir shaders textures models)
    add_custom_command(TARGET ChemLab POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                "${CMAKE_SOURCE_DIR}/${dir}" "$<TARGET_FILE_DIR:ChemLab>/${dir}")
endforeach()
