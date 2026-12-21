
#include "image.hpp"

#include <fstream>
#include <cstddef>
#include <stdexcept>
#include <limits>

Image::Image(int width, int height) {
    if (width <= 0 || height <= 0) {
        throw std::invalid_argument("Image dimensions must be positive");
    }

    this->width = width;
    this->height = height;

    try {
        pixels = new Color[static_cast<std::size_t>(width * height)];
        depthBuffer = new double[static_cast<std::size_t>(width * height)];
    }
    catch (...) {
        delete[] pixels;
        pixels = nullptr;
        depthBuffer = nullptr;
        throw std::runtime_error("Not enough memory");
    }

    clear({ 0, 0, 0 });
    clearDepth();

}

Image::~Image() {
    delete[] pixels;
    delete[] depthBuffer;
}

void Image::setPixelIfCloser(int x, int y, double depth, Color color) {
    if (x < 0 || x >= width || y < 0 || y >= height) {
        return;
    }

    std::size_t index = static_cast<std::size_t>(y) * width + x;

    if (depth < depthBuffer[index]) {
        depthBuffer[index] = depth;
        pixels[index] = color;
    }   
}

void Image::clearDepth() {
    std::size_t pixelCount = static_cast<std::size_t>(width * height);

    for (std::size_t i = 0; i < pixelCount; i++) {
        depthBuffer[i] = std::numeric_limits<double>::infinity();
    }
}

void Image::setPixel(int x, int y, Color color) {
	if (x < 0 || x >= width || y < 0 || y >= height) {
		return;
	}
	std::size_t index = static_cast<std::size_t>(y) * width + x;
	pixels[index] = color;
}

void Image::clear(Color color) {
    std::size_t pixelCount = static_cast<std::size_t>(width * height);

    for (std::size_t i = 0; i < pixelCount; i++) {
        pixels[i] = color;
    }
}

int Image::getWidth() const {
    return width;
}

int Image::getHeight() const {
    return height;
}

void Image::savePPM(const std::string& filename) const {
    std::size_t i;

    std::ofstream file(filename);


    if (!file.is_open()) {
        throw std::runtime_error("Cannot open output file");
    }

    file << "P3\n";
    file << width << " " << height << "\n";
    file << "255\n";

    std::size_t pixelCount = static_cast<std::size_t>(width * height);

    for (i = 0; i < pixelCount; i++) {
        file << static_cast<int>(pixels[i].red) << " " << static_cast<int>(pixels[i].green) << " " << static_cast<int>(pixels[i].blue) << "\n";
    }
}
