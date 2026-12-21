#ifndef RASTERIZER_HPP
#define RASTERIZER_HPP

#include <vector>

#include "image.hpp"
#include "pipeline.hpp"
#include "mesh.hpp"

struct LightingContext {
    Light light;
    Vec4 cameraPosition;
    Material material;
};

void drawLine(Image& image, ScreenVertex start, ScreenVertex end, Color color);
void drawTriangle(Image& image, ScreenVertex v0, ScreenVertex v1, ScreenVertex v2, Color color, bool lightingMode, const LightingContext& lightingContext);
bool isFrontFace(Vec4 p0, Vec4 p1, Vec4 p2, Vec4 viewDirection);
void drawWireframe(Image& image,const std::vector<ScreenVertex>& vertices,const std::vector<Triangle>& triangles,Color color);

#endif