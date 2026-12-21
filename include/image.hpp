#ifndef IMAGE_HPP
#define IMAGE_HPP

#include <string>
#include "vector.hpp"


struct Color {
    unsigned char red;
    unsigned char green;
    unsigned char blue;
};


class Image {
private:
    int width;
    int height;
    Color* pixels = nullptr;
    double* depthBuffer = nullptr;

public:

    Image(int width, int height);
    ~Image();

    Image(const Image&) = delete;
    Image& operator = (const Image&) = delete;

    void clear(Color color);
    void clearDepth();
    void setPixel(int x, int y, Color color);
    void setPixelIfCloser(int x, int y,double depth, Color color);

    void savePPM(const std::string& filename) const;

    int getWidth() const;
    int getHeight() const;
};

#endif