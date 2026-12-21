
all: cpu vulkan

cpu:
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/main.cpp -o main.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/vector.cpp -o vector.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/matrix.cpp -o matrix.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/mesh.cpp -o mesh.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/camera.cpp -o camera.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/pipeline.cpp -o pipeline.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/rasterizer.cpp -o rasterizer.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/image.cpp -o image.o
	g++ main.o vector.o matrix.o mesh.o camera.o pipeline.o rasterizer.o image.o -o geometry_lab.exe

vulkan:
	glslc shaders/vertex.vert -o shaders/vertex.spv
	glslc shaders/fragment.frag -o shaders/fragment.spv
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/vulkan/vulkan_main.cpp -o vulkan_main.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/vulkan/vulkan_context.cpp -o vulkan_context.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/vulkan/vulkan_buffer.cpp -o vulkan_buffer.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/vulkan/vulkan_pipeline.cpp -o vulkan_pipeline.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/vulkan/vulkan_renderer.cpp -o vulkan_renderer.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/vector.cpp -o vulkan_vector.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/matrix.cpp -o vulkan_matrix.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/mesh.cpp -o vulkan_mesh.o
	g++ -std=c++17 -Wall -Wextra -Wpedantic -Iinclude -c src/camera.cpp -o vulkan_camera.o
	g++ vulkan_main.o vulkan_context.o vulkan_buffer.o vulkan_pipeline.o vulkan_renderer.o vulkan_vector.o vulkan_matrix.o vulkan_mesh.o vulkan_camera.o -o geometry_lab_vulkan.exe -lglfw3 -lvulkan-1 -lgdi32 -luser32 -lshell32

clean:
	rm -f *.o geometry_lab.exe geometry_lab_vulkan.exe shaders/vertex.spv shaders/fragment.spv

.PHONY: all cpu vulkan clean
