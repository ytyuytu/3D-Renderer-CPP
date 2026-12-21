#include "rasterizer.hpp"
#include <cstdlib>
#include <cmath>
#include <algorithm>


void drawLine(Image& image, ScreenVertex start, ScreenVertex end, Color color) {
    int x0 = static_cast<int>(start.x + 0.5f);
    int y0 = static_cast<int>(start.y + 0.5f);

    int x1 = static_cast<int>(end.x + 0.5f);
    int y1 = static_cast<int>(end.y + 0.5f);

    int deltaX = std::abs(x1 - x0);
    int deltaY = std::abs(y1 - y0);

    int stepX;
    int stepY;

    int error = deltaX - deltaY;

    if (x0 < x1) {
        stepX = 1;
    }
    else {
        stepX = -1;
    }

    if (y0 < y1) {
        stepY = 1;
    }
    else {
        stepY = -1;
    }

    while (true) {
        image.setPixel(x0, y0, color);

        if (x0 == x1 && y0 == y1) {
            break;
        }

        int doubleError = 2 * error;

        if (doubleError > -deltaY) {
            error -= deltaY;
            x0 += stepX;
        }

        if (doubleError < deltaX) {
            error += deltaX;
            y0 += stepY;
        }
    }
}



void drawTriangle(Image& image,ScreenVertex v0,ScreenVertex v1,ScreenVertex v2,Color color,bool lightingModePhong,const LightingContext& lightingContext) {
    double depth;
    double lighting;
    double denominator;

    double weight0;
    double weight1;
    double weight2;

    Vec4 interpolatedNormal;
    Vec4 interpolatedPosition;

    Color currentColor;



    int minX = static_cast<int>(std::min({ v0.x, v1.x, v2.x }));
    int maxX = static_cast<int>(std::max({ v0.x, v1.x, v2.x }) + 1.0);

    int minY = static_cast<int>(std::min({ v0.y, v1.y, v2.y }));
    int maxY = static_cast<int>(std::max({ v0.y, v1.y, v2.y }) + 1.0);

    denominator = (v1.y - v2.y) * (v0.x - v2.x) +(v2.x - v1.x) * (v0.y - v2.y);

    if (std::abs(denominator) < 1e-10) {
        return;
    }

    if (!lightingModePhong) {
		v0.lighting = calculateLighting({ v0.worldPosition, v0.normal }, lightingContext.light, lightingContext.cameraPosition, lightingContext.material);
		v1.lighting = calculateLighting({ v1.worldPosition, v1.normal }, lightingContext.light, lightingContext.cameraPosition, lightingContext.material);
		v2.lighting = calculateLighting({ v2.worldPosition, v2.normal }, lightingContext.light, lightingContext.cameraPosition, lightingContext.material);
    }

    for (int y = minY; y <= maxY; y++) {
        for (int x = minX; x <= maxX; x++) {

            weight0 =((v1.y - v2.y) * (x - v2.x) + (v2.x - v1.x) * (y - v2.y)) / denominator;

            weight1 =((v2.y - v0.y) * (x - v2.x) + (v0.x - v2.x) * (y - v2.y)) / denominator;

            weight2 = 1.0 - weight0 - weight1;

            if (weight0 < 0 ||weight1 < 0 || weight2 < 0) {
                continue;
            }

            depth = weight0 * v0.z + weight1 * v1.z +weight2 * v2.z;

            if (lightingModePhong) {
                interpolatedPosition = {
                    weight0 * v0.worldPosition.x + weight1 * v1.worldPosition.x + weight2 * v2.worldPosition.x,
                    weight0 * v0.worldPosition.y + weight1 * v1.worldPosition.y + weight2 * v2.worldPosition.y,
                    weight0 * v0.worldPosition.z + weight1 * v1.worldPosition.z + weight2 * v2.worldPosition.z,
                    1.0
                };

                interpolatedNormal = {
                    weight0 * v0.normal.x + weight1 * v1.normal.x + weight2 * v2.normal.x,
                    weight0 * v0.normal.y + weight1 * v1.normal.y + weight2 * v2.normal.y,
                    weight0 * v0.normal.z + weight1 * v1.normal.z + weight2 * v2.normal.z,
                    0.0
                };

                interpolatedNormal = normalize(interpolatedNormal);

                lighting = calculateLighting( { interpolatedPosition, interpolatedNormal },lightingContext.light,lightingContext.cameraPosition, lightingContext.material);
            }
            else {
                lighting = weight0 * v0.lighting + weight1 * v1.lighting + weight2 * v2.lighting;
            }


            currentColor = {static_cast<unsigned char>(color.red * lighting),static_cast<unsigned char>(color.green * lighting),static_cast<unsigned char>(color.blue * lighting)};

            image.setPixelIfCloser(x, y, depth, currentColor);
        }
    }
}

bool isFrontFace(Vec4 p0, Vec4 p1, Vec4 p2, Vec4 viewDirection) {

    Vec4 edge1 = subtract(p1, p0);
    Vec4 edge2 = subtract(p2, p0);
    Vec4 normal = cross(edge1, edge2);

    return dot(normal, viewDirection) < 1e-8;
}

void drawWireframe(Image& image,const std::vector<ScreenVertex>& vertices,const std::vector<Triangle>& triangles,Color color) {

    for (const Triangle& triangle : triangles) {
        drawLine(image, vertices[triangle.a], vertices[triangle.b], color);
        drawLine(image, vertices[triangle.b], vertices[triangle.c], color);
        drawLine(image, vertices[triangle.c], vertices[triangle.a], color);
    }
}