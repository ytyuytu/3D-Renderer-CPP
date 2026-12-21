
#include "vulkan/vulkan_renderer.h"
#include <iostream>
#include <exception>

constexpr double TORUS_MAJOR_RADIUS = 2.0;
constexpr double TORUS_MINOR_RADIUS = 0.7;

constexpr int TORUS_SEGMENTS_U = 64;
constexpr int TORUS_SEGMENTS_V = 32;

constexpr double MATERIAL_AMBIENT = 0.18;
constexpr double MATERIAL_DIFFUSE = 0.75;
constexpr double MATERIAL_SPECULAR = 0.45;
constexpr double MATERIAL_SHININESS = 32.0;


int main() {
    try {
        Material material{
            MATERIAL_AMBIENT,
            MATERIAL_DIFFUSE,
            MATERIAL_SPECULAR,
            MATERIAL_SHININESS
        };

        Mesh torus = createTorus(TORUS_MAJOR_RADIUS, TORUS_MINOR_RADIUS, 
            TORUS_SEGMENTS_U, TORUS_SEGMENTS_V, material);

        VulkanRenderer renderer;
        renderer.run(torus);

    }
    catch (const std::exception& error) {
        std::cerr << "Ошибка Vulkan: " << error.what() << '\n';
        return 1;
    }

    return 0;
}
